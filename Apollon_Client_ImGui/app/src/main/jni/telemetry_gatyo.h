// Informes de crash y telemetria de rendimiento, enviados a un webhook de Discord.
//
// Crash: un handler de SIGSEGV/SIGABRT/... escribe un informe de texto (pc,
// backtrace por frame pointers, escaneo de la pila, registros, modulos
// activos) solo con llamadas async-signal-safe y despues encadena al handler
// anterior (Breakpad / debuggerd), asi que el minidump y el tombstone siguen
// saliendo. En el siguiente arranque se manda al webhook con el texto completo
// adjunto. Las direcciones van como lib+offset, el mismo offset que en IDA
// (imagebase 0).
//
// Rendimiento: FPS del juego (eglSwapBuffers del hilo del juego), tiempo
// propio de NormalTick (sin contar el tick del juego), tiempo del overlay de
// ImGui y RSS. Se acumula en una ventana que se guarda en disco cada minuto y
// se manda cada TEL_REPORT_SECONDS; si el juego se cierra antes, la ventana
// pendiente sale en el siguiente arranque.
//
// Se envia por JNI (java.net.HttpURLConnection) desde un hilo propio: el
// NDK no trae cliente HTTPS. Se apaga con el ajuste `telemetry`.
#pragma once

#include <jni.h>
#include <signal.h>
#include <fcntl.h>
#include <time.h>
#include <sys/prctl.h>
#include <sys/uio.h>
#include <sys/system_properties.h>
#include <ucontext.h>
#include "build_info.h"
#include <dlfcn.h>
#include <exception>
#include <set>

#define TEL_WEBHOOK OBFUSCATE("https://discord.com/api/webhooks/1564716964054569154/-Ad7HoL7T5vOWLYzAi_P3gv4r8t8qW0b3NfZGQNZ2HWnbVK5QAUiuD7eXPq09-kateK1")
#define TEL_REPORT_SECONDS 1800  // ventana de rendimiento: un mensaje cada 30 min como mucho
#define TEL_HIST 400             // histograma de frames: cubetas de 0.5 ms hasta 200 ms

static JavaVM* g_telVm = nullptr;

// ---------------------------------------------------------------------------
// Medidas (escritas desde los hilos del juego, leidas por el hilo de telemetria)
// ---------------------------------------------------------------------------
static inline uint64_t TelNowUs() {
	timespec ts;
	clock_gettime(CLOCK_MONOTONIC, &ts);
	return (uint64_t)ts.tv_sec * 1000000ull + ts.tv_nsec / 1000;
}

struct TelTimer {
	std::atomic<uint64_t> sumUs{0};
	std::atomic<uint32_t> count{0};
	std::atomic<uint32_t> maxUs{0};
	void add(uint64_t us) {
		sumUs.fetch_add(us, std::memory_order_relaxed);
		count.fetch_add(1, std::memory_order_relaxed);
		uint32_t v = (uint32_t)std::min<uint64_t>(us, UINT32_MAX);
		uint32_t m = maxUs.load(std::memory_order_relaxed);
		while (v > m && !maxUs.compare_exchange_weak(m, v, std::memory_order_relaxed)) {}
	}
};

static TelTimer g_telTick, g_telOverlay, g_telFrame;
static std::atomic<uint32_t> g_telFrameHist[TEL_HIST];
static std::atomic<int> g_telOverlayTid{0};

// Tiempo de las llamadas al juego dentro de un TelScope, que no es del cliente.
static thread_local uint64_t t_telExcludedUs = 0;

struct TelScope {
	TelTimer& timer;
	uint64_t start, excluded;
	explicit TelScope(TelTimer& t) : timer(t), start(TelNowUs()), excluded(t_telExcludedUs) {}
	~TelScope() {
		uint64_t spent = TelNowUs() - start;
		uint64_t game = t_telExcludedUs - excluded;
		timer.add(spent > game ? spent - game : 0);
	}
};

// Llama a la funcion original del juego sin cargarle su tiempo al TelScope actual.
template <class F>
static inline auto TelGameCall(F f) -> decltype(f()) {
	struct Guard {
		uint64_t s = TelNowUs();
		~Guard() { t_telExcludedUs += TelNowUs() - s; }
	} g;
	return f();
}

// Desde el hook de eglSwapBuffers: los swaps que no son del overlay son frames del juego.
static void TelOnSwap() {
	if (gettid() == g_telOverlayTid.load(std::memory_order_relaxed)) return;
	static thread_local uint64_t last = 0;
	uint64_t now = TelNowUs();
	if (last) {
		uint64_t d = now - last;
		// mas de un segundo es una pausa (segundo plano, carga), no un frame
		if (d < 1000000) {
			g_telFrame.add(d);
			g_telFrameHist[std::min<uint64_t>(d / 500, TEL_HIST - 1)].fetch_add(1, std::memory_order_relaxed);
		}
	}
	last = now;
}

static char g_telGpu[160] = "";
static std::atomic<bool> g_telGpuReady{false};

// Desde el hilo del overlay (tiene contexto GL).
static void TelCaptureGpu() {
	if (g_telGpuReady.load(std::memory_order_relaxed)) return;
	const char* r = (const char*)glGetString(GL_RENDERER);
	const char* v = (const char*)glGetString(GL_VERSION);
	snprintf(g_telGpu, sizeof(g_telGpu), "%s | %s", r ? r : "?", v ? v : "?");
	g_telGpuReady = true;
}

// ---------------------------------------------------------------------------
// Datos que el handler de crash lee: preparados de antemano, sin malloc
// ---------------------------------------------------------------------------
struct TelMap {
	uintptr_t start, end, base;
	char name[48];
};
static const int kTelMaxMaps = 768;
static TelMap g_telMaps[2][kTelMaxMaps];
static int g_telMapCount[2] = {0, 0};
static std::atomic<int> g_telMapCur{0};

static char g_telCrashPath[160];
static char g_telHeader[256];       // build, sesion e id de instalacion
static char g_telSelfLib[48] = "";  // nombre de nuestro .so
static char g_telModSnap[2][1536];  // modulos activos, para saber que estaba encendido al crashear
static std::atomic<int> g_telModCur{0};
static char g_telTerminateMsg[512] = "";
static char g_telAbortMsg[512] = "";  // android_set_abort_message: scudo, fortify, libc++abi del juego
// memoria muestreada por el hilo de telemetria, para el informe de crash
static std::atomic<uint32_t> g_telRssKb{0}, g_telAvailKb{0}, g_telVmas{0}, g_telThreads{0};
static uint64_t g_telStartUs = 0;
static pid_t g_telPid = 0;

static struct sigaction g_telOldAction[32];
static std::atomic<int> g_telCrashDepth{0};
static std::terminate_handler g_telOldTerminate = nullptr;

static const char* TelBaseName(const char* path) {
	const char* s = strrchr(path, '/');
	return s ? s + 1 : path;
}

// Mapas ejecutables del proceso. Se rehace cada minuto en el buffer que no
// esta en uso, por las librerias que se cargan tarde.
static void TelRefreshMaps() {
	int next = g_telMapCur.load() ^ 1;
	FILE* f = fopen("/proc/self/maps", "r");
	if (!f) return;
	char line[512], basePath[256] = "";
	uintptr_t baseStart = 0;
	int n = 0;
	uint32_t vmas = 0;
	while (fgets(line, sizeof(line), f)) {
		vmas++;
		if (n >= kTelMaxMaps) continue;
		unsigned long start, end, offset;
		char perms[5];
		int pathPos = 0;
		if (sscanf(line, "%lx-%lx %4s %lx %*s %*s %n", &start, &end, perms, &offset, &pathPos) < 4) continue;
		char* path = line + pathPos;
		path[strcspn(path, "\n")] = 0;
		// el primer mapeo (offset 0) de cada archivo es su base de carga
		if (offset == 0 && path[0]) {
			baseStart = start;
			snprintf(basePath, sizeof(basePath), "%s", path);
		}
		if (perms[2] != 'x' || !path[0]) continue;
		TelMap& m = g_telMaps[next][n++];
		m.start = start;
		m.end = end;
		m.base = strcmp(path, basePath) == 0 ? baseStart : start - offset;
		snprintf(m.name, sizeof(m.name), "%s", TelBaseName(path));
	}
	fclose(f);
	g_telVmas = vmas;
	g_telMapCount[next] = n;
	g_telMapCur = next;
}

static const TelMap* TelFindMap(uintptr_t addr) {
	int cur = g_telMapCur.load();
	for (int i = 0; i < g_telMapCount[cur]; i++) {
		const TelMap& m = g_telMaps[cur][i];
		if (addr >= m.start && addr < m.end) return &m;
	}
	return nullptr;
}

// Guarda el primer mensaje de abort (lo que bionic pone en el tombstone como
// "Abort message"). Solo copia: se llama justo antes de abort().
typedef void (*TelSetAbortMessage_t)(const char* msg);
static TelSetAbortMessage_t old_android_set_abort_message = nullptr;
static void TelSetAbortMessage(const char* msg) {
	if (msg && !g_telAbortMsg[0]) {
		size_t i = 0;
		for (; msg[i] && i < sizeof(g_telAbortMsg) - 1; i++) g_telAbortMsg[i] = msg[i];
		g_telAbortMsg[i] = 0;
	}
	if (old_android_set_abort_message) old_android_set_abort_message(msg);
}

static void TelUpdateModuleSnapshot() {
	int next = g_telModCur.load() ^ 1;
	char* out = g_telModSnap[next];
	size_t cap = sizeof(g_telModSnap[next]), len = 0;
	out[0] = 0;
	if (panic) len += snprintf(out, cap, "[panic] ");
	for (int i = 0; i < MOD_COUNT && len + 2 < cap; i++) {
		if (!*kModules[i].value) continue;
		int w = snprintf(out + len, cap - len, "%s ", kModules[i].key);
		if (w < 0) break;
		len = std::min(len + (size_t)w, cap - 1);
	}
	g_telModCur = next;
}

// ---------------------------------------------------------------------------
// Handler de crash (solo llamadas async-signal-safe)
// ---------------------------------------------------------------------------
struct TelOut {
	int fd;
	char buf[1024];
	size_t n = 0;
	explicit TelOut(int f) : fd(f) {}
	void flush() {
		if (n && fd >= 0) write(fd, buf, n);
		n = 0;
	}
	void ch(char c) {
		if (n == sizeof(buf)) flush();
		buf[n++] = c;
	}
	TelOut& s(const char* str) {
		while (str && *str) ch(*str++);
		return *this;
	}
	TelOut& hex(uintptr_t v) {
		char tmp[2 + sizeof(v) * 2];
		int i = sizeof(tmp);
		do { tmp[--i] = "0123456789abcdef"[v & 15]; v >>= 4; } while (v);
		s("0x");
		while (i < (int)sizeof(tmp)) ch(tmp[i++]);
		return *this;
	}
	TelOut& dec(int64_t v) {
		char tmp[24];
		int i = sizeof(tmp);
		bool neg = v < 0;
		uint64_t u = neg ? -(uint64_t)v : (uint64_t)v;
		do { tmp[--i] = '0' + u % 10; u /= 10; } while (u);
		if (neg) ch('-');
		while (i < (int)sizeof(tmp)) ch(tmp[i++]);
		return *this;
	}
};

static bool TelSafeRead(uintptr_t addr, void* out, size_t n) {
	iovec local{out, n}, remote{(void*)addr, n};
	return process_vm_readv(g_telPid, &local, 1, &remote, 1, 0) == (ssize_t)n;
}

static uintptr_t TelStripPac(uintptr_t a) {
#if defined(__aarch64__)
	return a & 0x0000ffffffffffffull;
#else
	return a;
#endif
}

static void TelWriteAddr(TelOut& o, uintptr_t addr) {
	o.hex(addr);
	if (const TelMap* m = TelFindMap(addr)) o.s("  ").s(m->name).s("+").hex(addr - m->base);
}

static const char* TelSignalName(int sig) {
	switch (sig) {
		case SIGSEGV: return "SIGSEGV";
		case SIGBUS: return "SIGBUS";
		case SIGFPE: return "SIGFPE";
		case SIGILL: return "SIGILL";
		case SIGABRT: return "SIGABRT";
		case SIGTRAP: return "SIGTRAP";
	}
	return "?";
}

static void TelWriteCrash(int sig, siginfo_t* si, ucontext_t* uc) {
	int fd = open(g_telCrashPath, O_CREAT | O_WRONLY | O_TRUNC | O_CLOEXEC, 0644);
	if (fd < 0) return;
	TelOut o(fd);
	char thread[17] = "";
	prctl(PR_GET_NAME, thread, 0, 0, 0);
	uint64_t now = TelNowUs();

	o.s("signal: ").s(TelSignalName(sig)).s(" (").dec(sig).s(") code ").dec(si ? si->si_code : 0);
	o.s(" fault ").hex(si ? (uintptr_t)si->si_addr : 0).s("\n");
	o.s("thread: ").s(thread).s(" (tid ").dec(gettid()).s(")\n");
	o.s("uptime: ").dec((int64_t)((now - g_telStartUs) / 1000000)).s(" s\n");
	o.s(g_telHeader);
	if (g_telAbortMsg[0]) o.s("abort: ").s(g_telAbortMsg).s("\n");
	if (g_telTerminateMsg[0]) o.s("terminate: ").s(g_telTerminateMsg).s("\n");
	o.s("memory: rss ").dec(g_telRssKb.load() / 1024).s(" MB, ram libre ").dec(g_telAvailKb.load() / 1024);
	o.s(" MB, vmas ").dec(g_telVmas.load()).s(", hilos ").dec(g_telThreads.load()).s("\n");

	uintptr_t pc = 0, sp = 0, fp = 0, lr = 0;
	const mcontext_t& mc = uc->uc_mcontext;
#if defined(__aarch64__)
	pc = mc.pc; sp = mc.sp; fp = mc.regs[29]; lr = mc.regs[30];
#elif defined(__arm__)
	pc = mc.arm_pc; sp = mc.arm_sp; fp = mc.arm_fp; lr = mc.arm_lr;
#elif defined(__x86_64__)
	pc = mc.gregs[REG_RIP]; sp = mc.gregs[REG_RSP]; fp = mc.gregs[REG_RBP];
#endif

	o.s("\nbacktrace:\n");
	int frame = 0;
	o.s("#").dec(frame++).s(" pc ");
	TelWriteAddr(o, pc);
	o.s("\n");
#if defined(__aarch64__)
	// frame records [fp anterior, lr]: el lr apunta despues del bl, -4 es la llamada
	uintptr_t firstRet = 0;
	uintptr_t walk = fp;
	uintptr_t rets[32];
	int nrets = 0;
	for (int i = 0; i < 32 && walk && !(walk & 7) && walk >= sp && walk - sp < (8u << 20); i++) {
		uintptr_t rec[2];
		if (!TelSafeRead(walk, rec, sizeof(rec))) break;
		uintptr_t ret = TelStripPac(rec[1]);
		if (!ret) break;
		rets[nrets++] = ret;
		if (rec[0] <= walk) break;
		walk = rec[0];
	}
	if (nrets) firstRet = rets[0];
	// en una funcion hoja el llamador solo esta en lr
	lr = TelStripPac(lr);
	if (lr && lr != firstRet) {
		o.s("#").dec(frame++).s(" lr ");
		TelWriteAddr(o, lr - 4);
		o.s("\n");
	}
	for (int i = 0; i < nrets; i++) {
		o.s("#").dec(frame++).s(" fp ");
		TelWriteAddr(o, rets[i] - 4);
		o.s("\n");
	}
#else
	if (lr) {
		o.s("#").dec(frame++).s(" lr ");
		TelWriteAddr(o, lr);
		o.s("\n");
	}
#endif

	// direcciones de retorno candidatas en la pila: cuando la cadena de fp se
	// corta (codigo sin frame pointer) suelen ser los llamadores reales
	o.s("\nstack scan (minecraftpe / client):\n");
	int found = 0;
	for (uintptr_t at = sp & ~(uintptr_t)(sizeof(uintptr_t) - 1); found < 24 && at < sp + 8192; at += 512) {
		uintptr_t words[512 / sizeof(uintptr_t)];
		if (!TelSafeRead(at, words, sizeof(words))) break;
		for (size_t i = 0; i < sizeof(words) / sizeof(words[0]) && found < 24; i++) {
			uintptr_t v = TelStripPac(words[i]);
			const TelMap* m = TelFindMap(v);
			if (!m) continue;
			if (strcmp(m->name, "libminecraftpe.so") != 0 && strcmp(m->name, g_telSelfLib) != 0) continue;
			o.s("  sp+").hex(at + i * sizeof(uintptr_t) - sp).s(" ");
			TelWriteAddr(o, v);
			o.s("\n");
			found++;
		}
	}

	o.s("\nregisters:\n");
#if defined(__aarch64__)
	for (int i = 0; i < 31; i++) {
		o.s(i < 10 ? " x" : "x").dec(i).s(" ").hex(mc.regs[i]).s((i % 4 == 3) ? "\n" : "  ");
	}
	o.s("\n sp ").hex(sp).s("  pc ").hex(pc).s("\n");
#elif defined(__arm__)
	const unsigned long* r = &mc.arm_r0;
	for (int i = 0; i < 16; i++) o.s("r").dec(i).s(" ").hex(r[i]).s((i % 4 == 3) ? "\n" : "  ");
#else
	o.s("pc ").hex(pc).s(" sp ").hex(sp).s(" fp ").hex(fp).s("\n");
#endif

	o.s("\nmodules: ").s(g_telModSnap[g_telModCur.load()]).s("\n");
	o.flush();
	fsync(fd);
	close(fd);
}

static void TelSignalHandler(int sig, siginfo_t* si, void* ctx) {
	int depth = g_telCrashDepth.fetch_add(1);
	if (depth == 0) TelWriteCrash(sig, si, (ucontext_t*)ctx);
	if (sig > 0 && sig < 32 && depth < 2) {
		// encadena al handler que estaba antes (Breakpad / debuggerd)
		const struct sigaction& old = g_telOldAction[sig];
		if ((old.sa_flags & SA_SIGINFO) && old.sa_sigaction) {
			old.sa_sigaction(sig, si, ctx);
			return;
		}
		if (old.sa_handler != SIG_DFL && old.sa_handler != SIG_IGN && old.sa_handler) {
			old.sa_handler(sig);
			return;
		}
	}
	// sin handler anterior (o se repitio): accion por defecto. Un fallo
	// sincronico se repite al volver; una señal enviada hay que reenviarla.
	signal(sig, SIG_DFL);
	if (!si || si->si_code <= 0) raise(sig);
}

// Excepciones de C++ sin capturar en nuestro codigo: el mensaje va al informe.
static void TelTerminate() {
	try {
		if (std::exception_ptr e = std::current_exception()) std::rethrow_exception(e);
	} catch (const std::exception& e) {
		snprintf(g_telTerminateMsg, sizeof(g_telTerminateMsg), "%s", e.what());
	} catch (...) {
		snprintf(g_telTerminateMsg, sizeof(g_telTerminateMsg), "excepcion desconocida");
	}
	if (g_telOldTerminate) g_telOldTerminate();
	abort();
}

// ---------------------------------------------------------------------------
// HTTP por JNI
// ---------------------------------------------------------------------------
static bool TelJniFailed(JNIEnv* env) {
	if (!env->ExceptionCheck()) return false;
	env->ExceptionClear();
	return true;
}

// Devuelve el codigo HTTP, o -1 si no hubo respuesta.
static int TelHttpPost(const std::string& url, const std::string& contentType, const std::string& body) {
	if (!g_telVm) return -1;
	JNIEnv* env = nullptr;
	bool attached = false;
	if (g_telVm->GetEnv((void**)&env, JNI_VERSION_1_6) != JNI_OK) {
		if (g_telVm->AttachCurrentThread(&env, nullptr) != JNI_OK) return -1;
		attached = true;
	}
	int code = -1;
	if (env->PushLocalFrame(32) == 0) {
		do {
			jclass urlCls = env->FindClass("java/net/URL");
			if (TelJniFailed(env) || !urlCls) break;
			jobject u = env->NewObject(urlCls, env->GetMethodID(urlCls, "<init>", "(Ljava/lang/String;)V"), env->NewStringUTF(url.c_str()));
			if (TelJniFailed(env) || !u) break;
			jobject conn = env->CallObjectMethod(u, env->GetMethodID(urlCls, "openConnection", "()Ljava/net/URLConnection;"));
			if (TelJniFailed(env) || !conn) break;

			jclass http = env->FindClass("java/net/HttpURLConnection");
			if (TelJniFailed(env) || !http) break;
			auto setProp = [&](const char* k, const char* v) {
				env->CallVoidMethod(conn, env->GetMethodID(http, "setRequestProperty", "(Ljava/lang/String;Ljava/lang/String;)V"), env->NewStringUTF(k), env->NewStringUTF(v));
			};
			env->CallVoidMethod(conn, env->GetMethodID(http, "setRequestMethod", "(Ljava/lang/String;)V"), env->NewStringUTF("POST"));
			env->CallVoidMethod(conn, env->GetMethodID(http, "setDoOutput", "(Z)V"), JNI_TRUE);
			env->CallVoidMethod(conn, env->GetMethodID(http, "setConnectTimeout", "(I)V"), 15000);
			env->CallVoidMethod(conn, env->GetMethodID(http, "setReadTimeout", "(I)V"), 15000);
			env->CallVoidMethod(conn, env->GetMethodID(http, "setFixedLengthStreamingMode", "(I)V"), (jint)body.size());
			setProp("Content-Type", contentType.c_str());
			setProp("User-Agent", "GatyoClient (telemetry, " GATYO_VERSION ")");
			if (TelJniFailed(env)) break;

			jobject os = env->CallObjectMethod(conn, env->GetMethodID(http, "getOutputStream", "()Ljava/io/OutputStream;"));
			if (TelJniFailed(env) || !os) break;
			jbyteArray bytes = env->NewByteArray((jsize)body.size());
			if (TelJniFailed(env) || !bytes) break;
			env->SetByteArrayRegion(bytes, 0, (jsize)body.size(), (const jbyte*)body.data());
			jclass osCls = env->GetObjectClass(os);
			env->CallVoidMethod(os, env->GetMethodID(osCls, "write", "([B)V"), bytes);
			env->CallVoidMethod(os, env->GetMethodID(osCls, "close", "()V"));
			if (TelJniFailed(env)) break;

			code = env->CallIntMethod(conn, env->GetMethodID(http, "getResponseCode", "()I"));
			if (TelJniFailed(env)) code = -1;
			env->CallVoidMethod(conn, env->GetMethodID(http, "disconnect", "()V"));
			TelJniFailed(env);
		} while (false);
		env->PopLocalFrame(nullptr);
	}
	if (attached) g_telVm->DetachCurrentThread();
	return code;
}

static bool TelPost(const json& payload, const std::string& fileName = "", const std::string& fileBody = "") {
	std::string pj = payload.dump(-1, ' ', false, json::error_handler_t::replace);
	int code;
	if (fileName.empty()) {
		code = TelHttpPost(TEL_WEBHOOK, "application/json", pj);
	} else {
		const std::string b = "gatyo7f3a91c2e8d4";
		std::string body;
		body += "--" + b + "\r\nContent-Disposition: form-data; name=\"payload_json\"\r\nContent-Type: application/json\r\n\r\n" + pj + "\r\n";
		body += "--" + b + "\r\nContent-Disposition: form-data; name=\"files[0]\"; filename=\"" + fileName + "\"\r\nContent-Type: text/plain\r\n\r\n" + fileBody + "\r\n";
		body += "--" + b + "--\r\n";
		code = TelHttpPost(TEL_WEBHOOK, "multipart/form-data; boundary=" + b, body);
	}
	return code >= 200 && code < 300;
}

// ---------------------------------------------------------------------------
// Informes
// ---------------------------------------------------------------------------
static std::string g_telDir, g_telInstallId, g_telSession;

static std::string TelProp(const char* key) {
	char v[PROP_VALUE_MAX] = "";
	__system_property_get(key, v);
	return v;
}

static std::string TelDevice() {
	std::string soc = TelProp("ro.soc.model");
	if (soc.empty()) soc = TelProp("ro.board.platform");
	std::string s = TelProp("ro.product.manufacturer") + " " + TelProp("ro.product.model") +
		" · Android " + TelProp("ro.build.version.release") + " (API " + TelProp("ro.build.version.sdk") + ")\nSoC " + soc;
#if defined(__aarch64__)
	s += " · arm64";
#elif defined(__arm__)
	s += " · armv7";
#else
	s += " · x86_64";
#endif
	if (g_telGpuReady.load()) s += std::string("\nGPU ") + g_telGpu;
	if (screenWidth > 0) s += "\n" + std::to_string(screenWidth) + "x" + std::to_string(screenHeight);
	return s;
}

static std::string TelIsoTime() {
	time_t t = time(nullptr);
	tm g;
	gmtime_r(&t, &g);
	char b[32];
	strftime(b, sizeof(b), "%Y-%m-%dT%H:%M:%SZ", &g);
	return b;
}

static std::string TelClip(const std::string& s, size_t max) {
	if (s.size() <= max) return s.empty() ? "-" : s;
	size_t cut = max - 3;
	while (cut > 0 && (s[cut] & 0xC0) == 0x80) cut--;  // sin partir un caracter UTF-8
	return s.substr(0, cut) + "...";
}

static json TelField(const std::string& name, const std::string& value, bool inl = true) {
	return {{"name", name}, {"value", TelClip(value, 1024)}, {"inline", inl}};
}

static std::string TelFooter(const std::string& session) {
	return "install " + g_telInstallId + " · sesión " + session + " · Gatyo " GATYO_VERSION " build " + std::to_string(GATYO_BUILD);
}

// Ventana de rendimiento acumulada por el hilo de telemetria.
struct TelWindow {
	int part = 1;
	double seconds = 0;
	uint64_t frames = 0, frameSumUs = 0;
	uint32_t frameMaxUs = 0;
	uint32_t hist[TEL_HIST] = {};
	uint64_t ticks = 0, tickSumUs = 0;
	uint32_t tickMaxUs = 0;
	uint64_t overlays = 0, overlaySumUs = 0;
	uint32_t overlayMaxUs = 0;
	uint32_t rssMaxKb = 0;
	std::vector<uint32_t> rssPerMinMb;  // para ver si la memoria crece (fuga) o se queda estable
	uint32_t vmaMax = 0, threadsMax = 0;
	uint32_t availMinKb = UINT32_MAX;
	std::set<std::string> modules;
};
static TelWindow g_telWin;

static void TelDrain(TelTimer& t, uint64_t& count, uint64_t& sum, uint32_t& max) {
	count += t.count.exchange(0);
	sum += t.sumUs.exchange(0);
	max = std::max(max, t.maxUs.exchange(0));
}

static uint32_t TelRssKb() {
	long pages = 0, resident = 0;
	FILE* f = fopen("/proc/self/statm", "r");
	if (!f) return 0;
	if (fscanf(f, "%ld %ld", &pages, &resident) != 2) resident = 0;
	fclose(f);
	return (uint32_t)(resident * (sysconf(_SC_PAGESIZE) / 1024));
}

// Primer valor numerico de la linea "<key>" de un archivo de /proc.
static uint32_t TelProcValue(const char* path, const char* key) {
	FILE* f = fopen(path, "r");
	if (!f) return 0;
	char line[256];
	size_t kl = strlen(key);
	uint32_t v = 0;
	while (fgets(line, sizeof(line), f)) {
		if (strncmp(line, key, kl) == 0) {
			v = (uint32_t)strtoul(line + kl, nullptr, 10);
			break;
		}
	}
	fclose(f);
	return v;
}

static void TelSampleMemory(TelWindow& w) {
	g_telRssKb = TelRssKb();
	g_telAvailKb = TelProcValue("/proc/meminfo", "MemAvailable:");
	g_telThreads = TelProcValue("/proc/self/status", "Threads:");
	w.rssMaxKb = std::max(w.rssMaxKb, g_telRssKb.load());
	w.vmaMax = std::max(w.vmaMax, g_telVmas.load());
	w.threadsMax = std::max(w.threadsMax, g_telThreads.load());
	if (g_telAvailKb.load()) w.availMinKb = std::min(w.availMinKb, g_telAvailKb.load());
}

static json TelWindowJson(const TelWindow& w) {
	json j;
	j["session"] = g_telSession;
	j["part"] = w.part;
	j["seconds"] = (int)w.seconds;
	j["device"] = TelDevice();
	j["frames"] = w.frames;
	j["fpsAvg"] = w.frameSumUs ? w.frames * 1e6 / w.frameSumUs : 0.0;
	// 1% low: el frame del percentil 99 del histograma
	uint64_t total = 0, acc = 0, hitches = 0;
	for (int i = 0; i < TEL_HIST; i++) total += w.hist[i];
	for (int i = 100; i < TEL_HIST; i++) hitches += w.hist[i];  // > 50 ms
	double low = 0;
	for (int i = 0; i < TEL_HIST && total; i++) {
		acc += w.hist[i];
		if (acc * 100 >= total * 99) { low = 1000.0 / ((i + 1) * 0.5); break; }
	}
	j["fpsLow1"] = low;
	j["frameMaxMs"] = w.frameMaxUs / 1000.0;
	j["hitches"] = hitches;
	j["ticks"] = w.ticks;
	j["tickAvgUs"] = w.ticks ? (double)w.tickSumUs / w.ticks : 0.0;
	j["tickMaxMs"] = w.tickMaxUs / 1000.0;
	j["overlayAvgMs"] = w.overlays ? w.overlaySumUs / 1000.0 / w.overlays : 0.0;
	j["overlayMaxMs"] = w.overlayMaxUs / 1000.0;
	j["rssMaxMb"] = w.rssMaxKb / 1024;
	j["rssPerMinMb"] = w.rssPerMinMb;
	j["vmaMax"] = w.vmaMax;
	j["threadsMax"] = w.threadsMax;
	j["availMinMb"] = w.availMinKb == UINT32_MAX ? 0 : w.availMinKb / 1024;
	j["modules"] = w.modules;
	return j;
}

static std::string TelFmt(const char* fmt, double v) {
	char b[48];
	snprintf(b, sizeof(b), fmt, v);
	return b;
}

static json TelSessionEmbed(const json& j, const char* title, bool crashed) {
	std::string mods;
	for (const auto& m : j.value("modules", json::array())) mods += m.get<std::string>() + " ";
	int secs = j.value("seconds", 0);
	std::string mem = "RSS máx " + std::to_string(j.value("rssMaxMb", 0)) + " MB";
	json perMin = j.value("rssPerMinMb", json::array());
	if (!perMin.empty()) {
		mem += "\npor minuto:";
		for (size_t i = 0; i < perMin.size(); i++) mem += (i ? "→" : " ") + std::to_string(perMin[i].get<int>());
	}
	// las ventanas guardadas por builds anteriores (<= 81) no traen estos campos
	if (j.contains("vmaMax")) {
		mem += "\nRAM libre mín " + std::to_string(j.value("availMinMb", 0)) + " MB · " + std::to_string(j.value("vmaMax", 0)) +
			" mapeos · " + std::to_string(j.value("threadsMax", 0)) + " hilos";
	}
	json e;
	e["title"] = title;
	e["color"] = crashed ? 0xE67E22 : 0x3498DB;
	e["fields"] = json::array({
		TelField("FPS del juego", TelFmt("%.1f", j.value("fpsAvg", 0.0)) + " media · " + TelFmt("%.1f", j.value("fpsLow1", 0.0)) + " 1% low\npeor frame " + TelFmt("%.0f", j.value("frameMaxMs", 0.0)) + " ms · " + std::to_string(j.value("hitches", 0)) + " tirones >50 ms"),
		TelField("NormalTick (cliente)", TelFmt("%.0f", j.value("tickAvgUs", 0.0)) + " µs media\nmáx " + TelFmt("%.2f", j.value("tickMaxMs", 0.0)) + " ms · " + std::to_string(j.value("ticks", 0)) + " ticks"),
		TelField("Overlay ImGui", TelFmt("%.2f", j.value("overlayAvgMs", 0.0)) + " ms media\nmáx " + TelFmt("%.1f", j.value("overlayMaxMs", 0.0)) + " ms"),
		TelField("Memoria", mem, false),
		TelField("Duración", std::to_string(secs / 60) + " min " + std::to_string(secs % 60) + " s" + (crashed ? "\n**terminó en crash**" : "")),
		TelField("Dispositivo", j.value("device", std::string("?")), false),
		TelField("Módulos usados", mods, false),
	});
	e["footer"] = {{"text", TelFooter(j.value("session", std::string("?")) + " #" + std::to_string(j.value("part", 1)))}};
	e["timestamp"] = TelIsoTime();
	return e;
}

static bool TelSendSession(const json& j, const char* title, bool crashed) {
	json payload;
	payload["username"] = "Gatyo Telemetry";
	payload["embeds"] = json::array({TelSessionEmbed(j, title, crashed)});
	return TelPost(payload);
}

static bool TelSendCrash(const std::string& report) {
	// resumen: cabecera y backtrace (hasta la seccion del escaneo de pila)
	std::string summary = report.substr(0, report.find("\nstack scan"));
	std::string title = "Crash";
	size_t sp = report.find("signal: ");
	if (sp != std::string::npos) title += " · " + report.substr(sp + 8, report.find(' ', sp + 8) - sp - 8);
	json e;
	e["title"] = title;
	e["color"] = 0xE74C3C;
	e["description"] = "```\n" + TelClip(summary, 3900) + "\n```";
	std::string mods;
	size_t mp = report.find("\nmodules: ");
	if (mp != std::string::npos) mods = report.substr(mp + 10);
	e["fields"] = json::array();
	size_t ap = report.find("\nabort: ");
	if (ap != std::string::npos) {
		size_t end = report.find('\n', ap + 1);
		e["fields"].push_back(TelField("Mensaje de abort", report.substr(ap + 8, end - ap - 8), false));
	}
	e["fields"].push_back(TelField("Dispositivo", TelDevice(), false));
	e["fields"].push_back(TelField("Módulos activos", mods, false));
	e["footer"] = {{"text", TelFooter("del crash en el adjunto")}};
	e["timestamp"] = TelIsoTime();
	json payload;
	payload["username"] = "Gatyo Telemetry";
	payload["embeds"] = json::array({e});
	return TelPost(payload, "crash.txt", report);
}

static bool TelFileExists(const std::string& p) { return access(p.c_str(), F_OK) == 0; }

// La config la carga el overlay; hasta entonces se lee el ajuste del archivo
// para poder mandar el crash del arranque anterior lo antes posible.
static bool TelEnabled() {
	if (g_Initialized) return telemetry;
	std::string raw = readFile(oxorany("/data/data/") + GameName + oxorany("/xal/config.json"));
	if (!json::accept(raw)) return true;
	json c = json::parse(raw, nullptr, false);
	return c.is_object() ? c.value("telemetry", true) : true;
}

static void TelSendPending() {
	std::string crashPath = g_telCrashPath;
	std::string winPath = g_telDir + "gatyo_telemetry.json";
	bool crashed = TelFileExists(crashPath);
	if (crashed) {
		std::string report = readFile(crashPath);
		if (report.empty() || TelSendCrash(report)) remove(crashPath.c_str());
	}
	if (TelFileExists(winPath)) {
		std::string raw = readFile(winPath);
		json j = json::parse(raw, nullptr, false);
		if (!j.is_object() || TelSendSession(j, "Sesión anterior (final)", crashed)) remove(winPath.c_str());
	}
}

static void* TelThread(void*) {
	prctl(PR_SET_NAME, "GatyoTelemetry", 0, 0, 0);
	try {
		if (TelEnabled()) TelSendPending();
	} catch (...) {}

	std::string winPath = g_telDir + "gatyo_telemetry.json";
	uint64_t windowStart = TelNowUs();
	for (unsigned step = 1;; step++) {
		sleep(2);
		try {
			TelUpdateModuleSnapshot();
			TelSampleMemory(g_telWin);
			if (step % 5 == 0) TelRefreshMaps();  // tambien cuenta los VMAs
			if (!panic) {
				for (int i = 0; i < MOD_COUNT; i++) if (*kModules[i].value) g_telWin.modules.insert(kModules[i].key);
			}
			if (step % 30) continue;

			// cada minuto: se vacian los contadores en la ventana y se guarda
			TelWindow& w = g_telWin;
			w.rssPerMinMb.push_back(g_telRssKb.load() / 1024);
			TelDrain(g_telTick, w.ticks, w.tickSumUs, w.tickMaxUs);
			TelDrain(g_telOverlay, w.overlays, w.overlaySumUs, w.overlayMaxUs);
			TelDrain(g_telFrame, w.frames, w.frameSumUs, w.frameMaxUs);
			for (int i = 0; i < TEL_HIST; i++) w.hist[i] += g_telFrameHist[i].exchange(0, std::memory_order_relaxed);
			w.seconds = (TelNowUs() - windowStart) / 1e6;

			if (!TelEnabled()) {
				remove(winPath.c_str());
				continue;
			}
			json j = TelWindowJson(w);
			if (w.seconds >= TEL_REPORT_SECONDS && TelSendSession(j, "Sesión en curso", false)) {
				remove(winPath.c_str());
				int part = w.part + 1;
				w = TelWindow();
				w.part = part;
				windowStart = TelNowUs();
			} else {
				writeFile(winPath, j.dump(-1, ' ', false, json::error_handler_t::replace));
			}
		} catch (...) {}
	}
	return nullptr;
}

// ---------------------------------------------------------------------------
// Arranque
// ---------------------------------------------------------------------------
static std::string TelRandomHex(int n) {
	std::random_device rd;
	std::string s;
	for (int i = 0; i < n; i++) s += "0123456789abcdef"[rd() & 15];
	return s;
}

// Desde hack_thread, con libminecraftpe ya cargada.
static void TelemetryInit() {
	static bool done = false;
	if (done) return;
	done = true;
	g_telPid = getpid();
	g_telStartUs = TelNowUs();
	g_telDir = std::string(oxorany("/data/data/")) + GameName + oxorany("/xal/");
	snprintf(g_telCrashPath, sizeof(g_telCrashPath), "%sgatyo_crash.txt", g_telDir.c_str());

	std::string idPath = g_telDir + "gatyo_install_id";
	g_telInstallId = readFile(idPath);
	if (g_telInstallId.size() != 8) {
		g_telInstallId = TelRandomHex(8);
		writeFile(idPath, g_telInstallId);
	}
	g_telSession = TelRandomHex(6);
	snprintf(g_telHeader, sizeof(g_telHeader), "build: Gatyo %s #%d (%s)\nsession: %s | install %s\n",
		GATYO_VERSION, GATYO_BUILD, GATYO_BUILD_DATE, g_telSession.c_str(), g_telInstallId.c_str());

	Dl_info self;
	if (dladdr((void*)&TelemetryInit, &self) && self.dli_fname) {
		snprintf(g_telSelfLib, sizeof(g_telSelfLib), "%s", TelBaseName(self.dli_fname));
	}
	TelRefreshMaps();
	TelUpdateModuleSnapshot();

	void* setAbort = dlsym(RTLD_DEFAULT, "android_set_abort_message");
	if (setAbort) DobbyHook(setAbort, (void*)TelSetAbortMessage, (void**)&old_android_set_abort_message);

	struct sigaction sa;
	memset(&sa, 0, sizeof(sa));
	sigemptyset(&sa.sa_mask);
	sa.sa_sigaction = TelSignalHandler;
	sa.sa_flags = SA_SIGINFO | SA_ONSTACK | SA_RESTART;
	for (int sig : {SIGSEGV, SIGBUS, SIGFPE, SIGILL, SIGABRT, SIGTRAP}) sigaction(sig, &sa, &g_telOldAction[sig]);
	g_telOldTerminate = std::set_terminate(TelTerminate);

	pthread_t t;
	if (pthread_create(&t, nullptr, TelThread, nullptr) == 0) pthread_detach(t);
}
