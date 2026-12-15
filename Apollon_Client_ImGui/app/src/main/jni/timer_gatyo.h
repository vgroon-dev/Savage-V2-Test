#pragma once
// Timer portado de GatoClient (Misc/Timer.cpp): cambia los ticks por segundo
// de los relojes del juego. Con mas TPS todo lo del cliente corre mas rapido
// (movimiento, golpes, uso de items) y se mandan mas PlayerAuthInput por
// segundo. El modo Balance es el del original: cuenta en tiempo real los ticks
// de ventaja y, al llegar al maximo, vuelve a 20 TPS hasta devolverlos, asi el
// servidor no corrige la posicion. Recibir daño fuerza una pausa corta.
// (La pausa por lagback del original salia del MovePlayerPacket; aca no hay
// hook de ese paquete.)
//
// Direcciones de libminecraftpe.so 1.21.111 arm64 (IDA):
//   - Timer::Timer(float tps, std::function<int64()>) en 0xCB9BE70: los TPS
//     son el primer float del objeto (los dos relojes se crean con 20.0).
//   - Los dos Timer (simulacion y tiempo real) se crean en 0xC3D7E94 y
//     0xC3D7F2C y se le pasan al ctor de Minecraft (0xC9272C4), que los guarda
//     en Minecraft + 0xE8 y + 0xF0 (en PC: minecraftTimer y minecraftRenderTimer).
//   - Minecraft se reconoce por su vtable (_ZTV9Minecraft + 0x10 = 0x10347218):
//     se busca una sola vez entre los punteros del ClientInstance (o un nivel
//     mas adentro) y se recuerda donde estaba.

#if defined(__aarch64__)
namespace GatyoTimer {
	static const uintptr_t kMinecraftVtable = 0x10347218;
	static const int kSimTimer = 0xE8;
	static const int kRealTimer = 0xF0;
	static const int kAlpha = 8;                // Timer: tps + 0, ticks del frame + 4, alpha + 8
	static const int kScanFields = 0x1000 / 8;  // punteros del ClientInstance que se revisan
	static const int kScanInner = 0x400 / 8;    // y de cada objeto al que apuntan
	static const float kNormalTps = 20.0f;
	static const int kEmergencyMs = 600;        // pausa tras recibir daño
	static const int kMaxStepMs = 250;          // tope del paso (pausas, cambio de app)
}

struct TimerState {
	int offset = -1;        // Minecraft* en el ClientInstance (-1 sin buscar, -2 no se encontro)
	int inner = -1;         // si esta un nivel mas adentro: CI + offset -> objeto + inner
	double retryAt = 0.0;   // reintento de la busqueda
	int searches = 0;
	bool applied = false;   // los relojes tienen algo distinto de 20
	float balance = 0.0f;   // ticks de ventaja sin devolver
	bool coasting = false;
	int emergencyMs = 0;
	float lastHealth = -1.0f;
	double lastStep = 0.0;
	float target = 20.0f;   // lo que se escribio la ultima vez (para la lista de modulos)
};
static TimerState g_timer;

static double TimerNowMs() {
	return std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now().time_since_epoch()).count();
}

static bool TimerIsMinecraft(uintptr_t p) {
	if (p < 0x10000 || (p & 7)) return false;
	uintptr_t vtable = 0;
	return ExSafeRead(p, &vtable, 8) && vtable == OffhandBase() + GatyoTimer::kMinecraftVtable;
}

// Puntero a Minecraft desde el ClientInstance. La primera vez recorre sus
// punteros (y los de cada objeto al que apuntan) buscando la vtable.
static uintptr_t TimerMinecraft(void* ci) {
	uintptr_t base = (uintptr_t)ci;
	if (g_timer.offset >= 0) {
		uintptr_t p = 0;
		if (!ExSafeRead(base + g_timer.offset, &p, 8)) return 0;
		if (g_timer.inner >= 0 && (!p || !ExSafeRead(p + g_timer.inner, &p, 8))) return 0;
		return TimerIsMinecraft(p) ? p : 0;
	}
	double now = TimerNowMs();
	if (g_timer.offset == -2 && (g_timer.searches >= 3 || now < g_timer.retryAt)) return 0;
	g_timer.searches++;
	uintptr_t fields[GatyoTimer::kScanFields] = {};
	for (int i = 0; i < GatyoTimer::kScanFields; i++) ExSafeRead(base + i * 8, &fields[i], 8);
	for (int i = 0; i < GatyoTimer::kScanFields; i++) {
		if (!TimerIsMinecraft(fields[i])) continue;
		g_timer.offset = i * 8;
		g_timer.inner = -1;
		__android_log_print(ANDROID_LOG_WARN, "Savage", "timer: Minecraft en CI+0x%X", g_timer.offset);
		return fields[i];
	}
	for (int i = 0; i < GatyoTimer::kScanFields; i++) {
		uintptr_t obj = fields[i];
		if (obj < 0x10000 || (obj & 7) || obj == base) continue;
		uintptr_t inner[GatyoTimer::kScanInner];
		if (!ExSafeRead(obj, inner, sizeof(inner))) continue;
		for (int j = 0; j < GatyoTimer::kScanInner; j++) {
			if (!TimerIsMinecraft(inner[j])) continue;
			g_timer.offset = i * 8;
			g_timer.inner = j * 8;
			__android_log_print(ANDROID_LOG_WARN, "Savage", "timer: Minecraft en CI+0x%X -> +0x%X", g_timer.offset, g_timer.inner);
			return inner[j];
		}
	}
	g_timer.offset = -2;
	g_timer.retryAt = now + 10000.0;
	__android_log_print(ANDROID_LOG_WARN, "Savage", "timer: Minecraft no encontrado (intento %d)", g_timer.searches);
	// las Nametags tambien buscan (por el alpha): el aviso solo con el Timer prendido
	if (g_timer.searches >= 3 && timer) Notify(T(S_TimerNotFound), NOTIFY_ERROR);
	return 0;
}

// Avance entre ticks del reloj de simulacion (Timer + 8, lo escribe
// Timer::advanceTime 0xCB9BFB4 al empezar cada frame): con el el juego dibuja
// cada entidad entre su posicion anterior y la actual.
bool TimerAlpha(void* ci, float& alpha) {
	uintptr_t mc = TimerMinecraft(ci);
	uintptr_t clock = 0;
	if (!mc || !ExSafeRead(mc + GatyoTimer::kSimTimer, &clock, 8) || !clock) return false;
	if (!ExSafeRead(clock + GatyoTimer::kAlpha, &alpha, 4)) return false;
	return alpha >= 0.0f && alpha <= 1.0f;
}

// Escribe los TPS en los dos relojes, solo si de verdad parecen un Timer.
static void TimerWrite(uintptr_t mc, float tps) {
	for (int off : {GatyoTimer::kSimTimer, GatyoTimer::kRealTimer}) {
		uintptr_t clock = 0;
		float current = 0.0f;
		if (!ExSafeRead(mc + off, &clock, 8) || !clock || !ExSafeRead(clock, &current, 4)) continue;
		if (!(current > 0.5f && current < 1000.0f)) continue;
		if (current != tps) *(float*)clock = tps;
	}
}

static void TimerResetBalance() {
	g_timer.balance = 0.0f;
	g_timer.coasting = false;
	g_timer.emergencyMs = 0;
	g_timer.lastHealth = -1.0f;
	g_timer.lastStep = 0.0;
}

// TPS que tocan ahora (modo Balance del original).
static float TimerTarget() {
	float tps = (float)ImClamp(timerTps, 1, 60);
	if (timerMode != 1) return tps;
	double now = TimerNowMs();
	double stepMs = g_timer.lastStep > 0.0 ? ImMin(now - g_timer.lastStep, (double)GatyoTimer::kMaxStepMs) : 0.0;
	g_timer.lastStep = now;
	float dt = (float)(stepMs / 1000.0);
	if (timerResyncDamage && g_timer.emergencyMs <= 0 && localPlayer) {
		float health = (float)localPlayer->getHealth();
		if (g_timer.lastHealth >= 0.0f && health < g_timer.lastHealth - 0.01f) {
			g_timer.emergencyMs = GatyoTimer::kEmergencyMs;
			g_timer.coasting = false;
			g_timer.balance = (float)timerMaxBalance;  // despues del golpe se arranca con cuidado
		}
		if (health > 0.0f) g_timer.lastHealth = health;
	}
	if (g_timer.emergencyMs > 0) {
		g_timer.emergencyMs -= (int)stepMs;
		return GatyoTimer::kNormalTps;
	}
	if (g_timer.coasting) {
		// a 20 TPS el servidor perdona unos 20 ticks de ventaja por segundo
		g_timer.balance -= dt * GatyoTimer::kNormalTps;
		if (g_timer.balance <= 0.0f) {
			g_timer.balance = 0.0f;
			g_timer.coasting = false;
		}
		return GatyoTimer::kNormalTps;
	}
	if (tps > GatyoTimer::kNormalTps) {
		g_timer.balance += dt * (tps - GatyoTimer::kNormalTps);
		if (g_timer.balance >= timerMaxBalance) {
			g_timer.balance = (float)timerMaxBalance;
			g_timer.coasting = true;
		}
		return tps;
	}
	g_timer.balance = 0.0f;  // con 20 o menos nunca se va adelantado
	return tps;
}

// Desde ClientInstance::onTick (hilo del juego).
void TimerOnClientTick(void* ci) {
	// Speed (modos Timer y TickShift) pide sus TPS cuando el Timer esta apagado
	float speedTps = timer ? 0.0f : g_speedTps.load();
	bool want = (timer || speedTps > 0.0f) && !panic && !inMenu && !isLANGame && localPlayer;
	if (!want) {
		if (g_timer.applied) {
			if (uintptr_t mc = TimerMinecraft(ci)) TimerWrite(mc, GatyoTimer::kNormalTps);
			g_timer.applied = false;
		}
		g_timer.target = GatyoTimer::kNormalTps;
		TimerResetBalance();
		return;
	}
	uintptr_t mc = TimerMinecraft(ci);
	if (!mc) return;
	g_timer.target = speedTps > 0.0f ? speedTps : TimerTarget();
	TimerWrite(mc, g_timer.target);
	g_timer.applied = true;
}

// Al salir del mundo: el Minecraft del menu es el mismo, solo se reinicia el balance.
void TimerReset() {
	TimerResetBalance();
}

// Texto para la lista de modulos activos.
std::string TimerSuffix() {
	if (timerMode == 1 && (g_timer.coasting || g_timer.emergencyMs > 0)) return T(S_TimerCooldown);
	return TF(S_TimerSuffix, ImClamp(timerTps, 1, 60));
}
#else
void TimerOnClientTick(void*) {}
bool TimerAlpha(void*, float&) { return false; }
void TimerReset() {}
std::string TimerSuffix() { return ""; }
#endif

// Ajustes (pestaña Velocidad de Movimiento y fila del ClickGUI). `narrow`:
// cada control en su linea, con la etiqueta arriba.
void DrawTimerSettings(float width, bool narrow) {
	static const StrId modes[] = {S_TimerFixed, S_TimerBalance};
	ImGui::PushID("timer");
	ImGui::PushItemWidth(width);
	if (narrow) MutedText(T(S_TimerTps));
	ImGui::SliderInt(narrow ? "##tps" : TL(S_TimerTps), &timerTps, 1, 60, "%d TPS");
	Tip(S_TipTimerTps);
	if (narrow) MutedText(T(S_TimerMode));
	ComboT(narrow ? "##mode" : TL(S_TimerMode), &timerMode, modes, IM_ARRAYSIZE(modes));
	Tip(S_TipTimerMode);
	if (timerMode == 1) {
		if (narrow) MutedText(T(S_TimerMaxBalance));
		ImGui::SliderInt(narrow ? "##balance" : TL(S_TimerMaxBalance), &timerMaxBalance, 1, 40);
		Tip(S_TipTimerMaxBalance);
		ModToggle(MOD_timerResyncDamage);
	}
	ImGui::PopItemWidth();
	ImGui::PopID();
}
