#pragma once
// GatoAuraX "Mente": observa, recuerda, analiza y decide.
//
//  1. Observar: cada tick compara el estado de cada objetivo con el anterior y
//     anota eventos (golpe confirmado por el salto del hurtTime, fallo, danio
//     recibido, pops, saltos, cambios de direccion del rival...).
//  2. Recordar: memoria de la pelea por actor y memoria larga por nombre en
//     gax_mind.json (carpeta de Gatyo), mas un perfil global "*" que sirve de
//     base para los rivales nuevos. El jugador falso usa "#fake" y no toca el
//     global.
//  3. Analizar: contexto = estilo del rival (HvH God) x distancia x quien
//     esta en el aire, y un estado tactico (presion / intercambio / defensiva).
//  4. Decidir: Thompson sampling (Beta) sobre los modos de rotacion, la
//     politica de golpe (ya / sincronizado con el hurtTime / critico) y las
//     maniobras; con backoff (rival+contexto -> rival -> global) y la tabla de
//     HvH God como conocimiento previo. Tambien reordena los objetivos.
//  5. Moverse: orbitar, cambiar de direccion cuando el rival ya te sigue con la
//     mira, mantener distancia, entrar, salir, w-tap y salto para critico. Gira
//     la aceleracion del joystick (misma velocidad que caminar) y reescribe
//     mMove del PlayerAuthInputPacket para que la entrada cuadre.
//
// Va despues de la base cpvp y de Speed (usa CpOnGround, CpVel, CpSolidAt,
// mvSpeed...). GatoAuraX solo la ve declarada.

#include <atomic>
#include <memory>
#include <random>
#include <thread>
#include <unordered_map>

int FakePlayerHurtTime();  // fakeplayer_gatyo.h (se incluye despues)
std::string GatyoDir();    // gatyo_ui.h

// La base cpvp (bloques, piso, velocidad) solo existe en arm64; en 32 bits
// la Mente decide igual pero no se mueve.
#if defined(__aarch64__)
static bool MindSolidAt(BlockSource* r, int x, int y, int z) { return CpSolidAt(r, x, y, z); }
static GaxBox* MindAABB(Actor* a) { return CpAABB(a); }
static bool MindMovementAllowed(LocalPlayer* lp, BlockSource* r) { return CpMovementAllowed(lp, r); }
static bool MindUsingItem(LocalPlayer* lp) { return CpUsingItem(lp); }
static bool MindOnGround(LocalPlayer* lp, BlockSource* r) { return CpOnGround(lp, r); }
static bool MindHorizontalCollision(LocalPlayer* lp, BlockSource* r) { return CpHorizontalCollision(lp, r); }
static vec3_t* MindVel(Actor* a) { return CpVel(a); }
static bool MindLavaAt(BlockSource* r, int x, int y, int z) { return strstr(ExBlockName(AcBlockAt(r, x, y, z)), "lava") != nullptr; }
#else
static bool MindSolidAt(BlockSource*, int, int, int) { return true; }
static GaxBox* MindAABB(Actor*) { return nullptr; }
static bool MindMovementAllowed(LocalPlayer*, BlockSource*) { return false; }
static bool MindUsingItem(LocalPlayer*) { return false; }
static bool MindOnGround(LocalPlayer*, BlockSource*) { return true; }
static bool MindHorizontalCollision(LocalPlayer*, BlockSource*) { return false; }
static vec3_t* MindVel(Actor*) { return nullptr; }
static bool MindLavaAt(BlockSource*, int, int, int) { return false; }
#endif

namespace GaxMind {

enum Event : uint8_t {
	EV_ATTACK, EV_HIT, EV_MISS, EV_TAKEN, EV_POP, EV_POPPED, EV_DEATH, EV_JUMP, EV_LAND, EV_APPROACH, EV_RETREAT,
	EV_STYLE, EV_FLIP, EV_THEIR_FLIP, EV_COUNT
};
enum Timing { TIM_ASAP, TIM_SYNC, TIM_CRIT, TIM_COUNT };
enum Maneuver { MAN_ORBIT, MAN_FLIP, MAN_SPACE, MAN_ENGAGE, MAN_RETREAT, MAN_COUNT };
enum Tactic { TAC_PRESSURE, TAC_TRADE, TAC_DEFENSIVE };

// Los modos que la Mente puede usar (los que giran y no son selectores).
static const int kArms[] = {
	GAX_ROT_ATOMIC, GAX_ROT_RAGNAROK, GAX_ROT_NEMESIS, GAX_ROT_AIRHVH, GAX_ROT_FRONTSTRAFE, GAX_ROT_ASTRAL,
	GAX_ROT_LYNX, GAX_ROT_FRONTSX, GAX_ROT_ABYSM, GAX_ROT_SNAP, GAX_ROT_CLOSEST, GAX_ROT_ECLIPSE,
};
static const int kArmCount = (int)(sizeof(kArms) / sizeof(kArms[0]));
static const int kCellsPerStyle = 9;  // 3 distancias x 3 alturas
static const int kCtxCount = GAX_STYLE_COUNT * kCellsPerStyle;
static const int kHurtLevels = 11;    // hurtTime 0..10
static const int kMaxProfiles = 300;
static const int kManWindow = 40;     // ticks que se evalua una maniobra
static const int kMaxPending = 20;
static const int kFileVersion = 1;
static const char* const kGlobalKey = "*";
static const char* const kFakeKey = "#fake";
static const float kAimLockDeg = 12.0f;  // el rival "te sigue" si su error de mira es menor
static const float kHitReach = 3.0f;    // alcance de golpe de Bedrock (gaxRange puede ser mayor para apuntar antes)
static const int kAuthSprinting = 20, kAuthJumping = 6, kAuthStartJumping = 31;  // PlayerAuthInputData (protocolo)

struct Beta {
	float a = 0.0f, b = 0.0f;
	float n() const { return a + b; }
	void add(float r, float w = 1.0f) {
		a += r * w;
		b += (1.0f - r) * w;
	}
	void scale(float f) {
		a *= f;
		b *= f;
	}
};

struct Profile {
	int encounters = 0, kills = 0, deaths = 0, popsDealt = 0, popsTaken = 0;
	int64_t lastSeen = 0;  // epoch en segundos
	float style[GAX_STYLE_COUNT] = {};
	Beta rot[kCtxCount][kArmCount];
	Beta man[kCtxCount][MAN_COUNT];
	Beta timing[TIM_COUNT];
	Beta wtap[2];
	float hurtHit[kHurtLevels] = {}, hurtTry[kHurtLevels] = {};
	float reaction = 6.0f;      // ticks hasta que te vuelve a apuntar despues de un cambio de direccion
	float flipPeriod = 0.0f;    // cada cuantos ticks cambia el de direccion (0 = no se sabe)
	float retreatOnHit = 0.5f;  // probabilidad de que se aleje cuando lo golpeas
	float aimSkill = 0.5f;      // fraccion del tiempo que te tiene en la mira
	double sessionSeen = -1e9;  // GaxClock() de la ultima vez que fue objetivo (no se guarda)
};

struct Ev {
	int tick;
	uint8_t type;
	float a, b;
};

struct Pending {
	int tick, hurt, arm, ctx, timing, sync, wait;
	bool falling;
};

// Memoria de la pelea con un actor.
struct Work {
	std::string name;
	Profile* prof = nullptr;
	bool learn = false;   // jugador o jugador falso (los mobs no se aprenden)
	bool global = false;  // tambien alimenta el perfil "*"
	bool fake = false;
	Ev ring[256];
	int ringHead = 0, ringCount = 0;
	bool init = false;
	GaxV3 pos = {0, 0, 0}, vel = {0, 0, 0};
	int hurt = 0, hp = -1;
	bool air = false;
	float dist = 0.0f, aimErr = 180.0f;
	int aimLockTicks = 0;
	std::deque<Pending> pending;
	int hits = 0, misses = 0;
	int lastHitTick = -1000, lastHitMeTick = -1000, lastPopTick = -1000;
	int lateralSign = 0, lateralSince = 0;
	int flipMeasureFrom = -1;              // nuestro FLIP: ticks hasta que vuelve a apuntarte
	int retreatCheckTick = -1;
	float retreatCheckDist = 0.0f;
	int lastStyle = GAX_STYLE_UNKNOWN;
};

struct NetEvent {
	std::string name;
	bool self;
	bool death;
};

struct Status {
	bool active = false;
	std::string target;
	int style = GAX_STYLE_UNKNOWN, mode = -1, modeN = 0, timing = -1, sync = 1, man = -1, tactic = TAC_TRADE;
	float modeRate = 0.0f, reaction = 0.0f;
	int hits = 0, misses = 0, encounters = 0, profiles = 0;
	bool moving = false;
};

static std::unordered_map<std::string, std::unique_ptr<Profile>> g_profiles;
static Profile* g_global = nullptr;
static bool g_loaded = false, g_dirty = false;
static double g_lastSave = 0.0;
static std::atomic<bool> g_saving(false);
static std::atomic<bool> g_running(false);
static std::atomic<int> g_forget(0);  // 1 = rival actual, 2 = todo
static std::mutex g_netMutex;
static std::vector<NetEvent> g_netEvents;
static std::unordered_map<std::string, int> g_deathSeen;

static std::map<Actor*, Work> g_work;
static int g_tick = 0;
static std::mt19937 g_rng(0x6a7959u);
static LocalPlayer* g_lp = nullptr;      // los del tick actual
static BlockSource* g_region = nullptr;
static Actor* g_focus = nullptr;
static std::string g_focusName;
static std::string g_lastFocusName;  // el ultimo rival (para pops y muertes que llegan tarde)
static int g_lastFocusTick = -1000;
static int g_focusSince = 0;
static int g_ctx = 0;
static int g_tactic = TAC_TRADE;
// rotacion y golpe
static int g_arm = -1, g_armCtx = -1, g_armSince = 0, g_armEvals = 0;
static int g_timing = TIM_SYNC, g_timingUsed = TIM_ASAP, g_wait = 0;
static float g_latency = 3.0f;  // ticks entre nuestro golpe y el salto del hurtTime
// maniobra
static int g_man = MAN_ORBIT, g_manCtx = -1, g_manSince = -1000;
static int g_manDealt = 0, g_manTaken = 0, g_manPopsD = 0, g_manPopsT = 0;
static int g_strafeDir = 1, g_lastFlip = -1000, g_flipTrigger = 6, g_lastWallFlip = -1000, g_nextOrbitFlip = 80;
// propio
static int g_selfHurt = 0;
static std::deque<int> g_dealtTicks, g_takenTicks;
static int g_popDealtTick = -1000, g_popTakenTick = -1000;
static bool g_prevApplied = false;
// salida del movimiento (la lee el hook del paquete)
static bool g_moveActive = false, g_moveUser = false, g_jumpBits = false;
static float g_moveDirX = 0.0f, g_moveDirZ = 0.0f, g_moveScale = 1.0f;
static int g_lastJump = -1000, g_wtapTicks = 0;
static bool g_wtapRestore = false;
static int g_wtapArmed = -1;  // -1 sin evaluar; 0/1 = se uso o no tras el ultimo golpe
static Status g_status;

// ---------------------------------------------------------------------------
// Utilidades
// ---------------------------------------------------------------------------
static float Rand01() {
	return std::uniform_real_distribution<float>(0.0f, 1.0f)(g_rng);
}

static float SampleBeta(float a, float b) {
	std::gamma_distribution<float> ga(ImMax(a, 0.05f), 1.0f), gb(ImMax(b, 0.05f), 1.0f);
	float x = ga(g_rng), y = gb(g_rng);
	return x + y > 0.0f ? x / (x + y) : 0.5f;
}

static bool IsFakeAny(Actor* a) {
	return GaxIsFake(a) || FakePlayerIsNpc(a);
}

static int HurtOf(Actor* a) {
	return IsFakeAny(a) ? FakePlayerHurtTime() : ((Mob*)a)->getHurtTime();
}

static int HpOf(Actor* a) {
	return IsFakeAny(a) ? FakePlayerHealth() : ((Mob*)a)->getHealth();
}

static bool IsPlayerLike(Actor* a) {
	return IsFakeAny(a) || a->getEntityTypeId() == kGaxPlayerType;
}

static float Dist3(const GaxV3& a, const GaxV3& b) {
	float dx = a.x - b.x, dy = a.y - b.y, dz = a.z - b.z;
	return sqrtf(dx * dx + dy * dy + dz * dz);
}

static int DistBucket(float d) {
	return d <= 2.2f ? 0 : (d <= 3.0f ? 1 : 2);
}

static int MakeCtx(int style, float dist, bool theyAir, bool meAir) {
	int h = theyAir ? 1 : (meAir ? 2 : 0);
	return (ImClamp(style, 0, GAX_STYLE_COUNT - 1) * 3 + DistBucket(dist)) * 3 + h;
}

static void Log(Work& w, Event type, float a = 0.0f, float b = 0.0f) {
	w.ring[w.ringHead] = {g_tick, (uint8_t)type, a, b};
	w.ringHead = (w.ringHead + 1) % 256;
	if (w.ringCount < 256) w.ringCount++;
}

static int CountRecent(const Work& w, Event type, int ticks) {
	int n = 0;
	for (int i = 0; i < w.ringCount; i++) {
		const Ev& e = w.ring[(w.ringHead - 1 - i + 256) % 256];
		if (g_tick - e.tick > ticks) break;
		if (e.type == type) n++;
	}
	return n;
}

static void PruneTicks(std::deque<int>& q, int window) {
	while (!q.empty() && g_tick - q.front() > window) q.pop_front();
}

// Actualiza el perfil del rival y, si corresponde, el global.
template <typename F>
static void Learn(Work& w, F fn) {
	if (!gaxMindLearn || !w.learn) return;
	if (w.prof) fn(*w.prof);
	if (w.global && g_global && g_global != w.prof) fn(*g_global);
	g_dirty = true;
}

// ---------------------------------------------------------------------------
// Memoria larga
// ---------------------------------------------------------------------------
static std::string MindPath() {
	return GatyoDir() + "/gax_mind.json";
}

static Profile* GetProfile(const std::string& key) {
	auto it = g_profiles.find(key);
	if (it != g_profiles.end()) return it->second.get();
	Profile* p = new Profile();
	g_profiles[key].reset(p);
	if (key == kGlobalKey) g_global = p;
	return p;
}

static float R2(float v) {
	return std::isfinite(v) ? roundf(v * 100.0f) / 100.0f : 0.0f;
}

static json BetaJ(const Beta& b) {
	return json::array({R2(b.a), R2(b.b)});
}

static void BetaFrom(Beta& b, const json& j) {
	if (!j.is_array() || j.size() != 2 || !j[0].is_number() || !j[1].is_number()) return;
	b.a = ImClamp(j[0].get<float>(), 0.0f, 1e5f);
	b.b = ImClamp(j[1].get<float>(), 0.0f, 1e5f);
}

template <int N>
static json SparseJ(const Beta (&cells)[kCtxCount][N]) {
	json out = json::object();
	for (int c = 0; c < kCtxCount; c++) {
		json row = json::array();
		for (int i = 0; i < N; i++) {
			if (cells[c][i].n() > 0.01f) row.push_back(json::array({i, R2(cells[c][i].a), R2(cells[c][i].b)}));
		}
		if (!row.empty()) out[std::to_string(c)] = row;
	}
	return out;
}

template <int N>
static void SparseFrom(Beta (&cells)[kCtxCount][N], const json& j) {
	if (!j.is_object()) return;
	for (auto it = j.begin(); it != j.end(); ++it) {
		int c = atoi(it.key().c_str());
		if (c < 0 || c >= kCtxCount || !it.value().is_array()) continue;
		for (const json& e : it.value()) {
			if (!e.is_array() || e.size() != 3 || !e[0].is_number_integer()) continue;
			int i = e[0].get<int>();
			if (i < 0 || i >= N || !e[1].is_number() || !e[2].is_number()) continue;
			cells[c][i].a = ImClamp(e[1].get<float>(), 0.0f, 1e5f);
			cells[c][i].b = ImClamp(e[2].get<float>(), 0.0f, 1e5f);
		}
	}
}

static json ProfileJ(const Profile& p) {
	json j;
	j["enc"] = p.encounters;
	j["k"] = p.kills;
	j["d"] = p.deaths;
	j["pd"] = p.popsDealt;
	j["pt"] = p.popsTaken;
	j["seen"] = p.lastSeen;
	json sty = json::array();
	for (float v : p.style) sty.push_back(R2(v));
	j["sty"] = sty;
	j["rot"] = SparseJ(p.rot);
	j["man"] = SparseJ(p.man);
	json tim = json::array();
	for (const Beta& b : p.timing) tim.push_back(BetaJ(b));
	j["tim"] = tim;
	j["wt"] = json::array({BetaJ(p.wtap[0]), BetaJ(p.wtap[1])});
	json hh = json::array(), ht = json::array();
	for (int i = 0; i < kHurtLevels; i++) {
		hh.push_back(R2(p.hurtHit[i]));
		ht.push_back(R2(p.hurtTry[i]));
	}
	j["hh"] = hh;
	j["ht"] = ht;
	j["re"] = R2(p.reaction);
	j["fp"] = R2(p.flipPeriod);
	j["roh"] = R2(p.retreatOnHit);
	j["aim"] = R2(p.aimSkill);
	return j;
}

static float JF(const json& j, const char* key, float def, float lo, float hi) {
	auto it = j.find(key);
	if (it == j.end() || !it->is_number()) return def;
	float v = it->get<float>();
	return std::isfinite(v) ? ImClamp(v, lo, hi) : def;
}

static void ProfileFrom(Profile& p, const json& j) {
	p.encounters = (int)JF(j, "enc", 0, 0, 1e7f);
	p.kills = (int)JF(j, "k", 0, 0, 1e7f);
	p.deaths = (int)JF(j, "d", 0, 0, 1e7f);
	p.popsDealt = (int)JF(j, "pd", 0, 0, 1e7f);
	p.popsTaken = (int)JF(j, "pt", 0, 0, 1e7f);
	auto seen = j.find("seen");
	if (seen != j.end() && seen->is_number_integer()) p.lastSeen = seen->get<int64_t>();
	auto sty = j.find("sty");
	if (sty != j.end() && sty->is_array()) {
		for (int i = 0; i < GAX_STYLE_COUNT && i < (int)sty->size(); i++) {
			if ((*sty)[i].is_number()) p.style[i] = ImClamp((*sty)[i].get<float>(), 0.0f, 1e6f);
		}
	}
	if (j.contains("rot")) SparseFrom(p.rot, j["rot"]);
	if (j.contains("man")) SparseFrom(p.man, j["man"]);
	auto tim = j.find("tim");
	if (tim != j.end() && tim->is_array()) {
		for (int i = 0; i < TIM_COUNT && i < (int)tim->size(); i++) BetaFrom(p.timing[i], (*tim)[i]);
	}
	auto wt = j.find("wt");
	if (wt != j.end() && wt->is_array() && wt->size() == 2) {
		BetaFrom(p.wtap[0], (*wt)[0]);
		BetaFrom(p.wtap[1], (*wt)[1]);
	}
	auto hh = j.find("hh"), ht = j.find("ht");
	if (hh != j.end() && ht != j.end() && hh->is_array() && ht->is_array()) {
		for (int i = 0; i < kHurtLevels && i < (int)hh->size() && i < (int)ht->size(); i++) {
			if ((*hh)[i].is_number()) p.hurtHit[i] = ImClamp((*hh)[i].get<float>(), 0.0f, 1e6f);
			if ((*ht)[i].is_number()) p.hurtTry[i] = ImClamp((*ht)[i].get<float>(), 0.0f, 1e6f);
		}
	}
	p.reaction = JF(j, "re", 6.0f, 0.0f, 20.0f);
	p.flipPeriod = JF(j, "fp", 0.0f, 0.0f, 60.0f);
	p.retreatOnHit = JF(j, "roh", 0.5f, 0.0f, 1.0f);
	p.aimSkill = JF(j, "aim", 0.5f, 0.0f, 1.0f);
}

static void Load() {
	g_loaded = true;
	g_profiles.clear();
	g_global = nullptr;
	std::string data = readFile(MindPath());
	if (!data.empty()) {
		json j = json::parse(data, nullptr, false);
		// archivo roto o de otra version: se arranca de cero (se sobreescribe al guardar)
		if (!j.is_discarded() && j.is_object() && j.value("v", 0) == kFileVersion && j.contains("profiles") &&
		    j["profiles"].is_object()) {
			for (auto it = j["profiles"].begin(); it != j["profiles"].end(); ++it) {
				if (!it.value().is_object() || it.key().empty()) continue;
				try {
					ProfileFrom(*GetProfile(it.key()), it.value());
				} catch (const json::exception&) {
				}
			}
		}
	}
	GetProfile(kGlobalKey);
	__android_log_print(ANDROID_LOG_INFO, "SavageMind", "memoria: %d perfiles", (int)g_profiles.size());
}

// Tope de perfiles: se van los que hace mas tiempo que no se ven.
static void TrimProfiles() {
	if ((int)g_profiles.size() <= kMaxProfiles) return;
	std::vector<std::pair<int64_t, std::string>> order;
	for (auto& kv : g_profiles) {
		if (kv.first == kGlobalKey || kv.first == kFakeKey || kv.first == g_focusName) continue;
		order.push_back({kv.second->lastSeen, kv.first});
	}
	std::sort(order.begin(), order.end());
	size_t drop = g_profiles.size() - kMaxProfiles;
	for (size_t i = 0; i < drop && i < order.size(); i++) {
		Profile* gone = g_profiles[order[i].second].get();
		for (auto& kv : g_work) {
			if (kv.second.prof == gone) kv.second.prof = nullptr;
		}
		g_profiles.erase(order[i].second);
	}
}

// Se serializa en el tick (una copia) y se escribe en otro hilo.
static void Save(bool force) {
	if (!g_loaded || (!g_dirty && !force) || g_saving.load()) return;
	TrimProfiles();
	json j;
	j["v"] = kFileVersion;
	json profiles = json::object();
	for (auto& kv : g_profiles) profiles[kv.first] = ProfileJ(*kv.second);
	j["profiles"] = profiles;
	std::string data = j.dump(-1, ' ', false, json::error_handler_t::replace);
	g_dirty = false;
	g_lastSave = GaxClock();
	g_saving = true;
	std::thread([data]() {
		if (!writeFile(MindPath(), data)) __android_log_print(ANDROID_LOG_WARN, "SavageMind", "no se pudo guardar la memoria");
		g_saving = false;
	}).detach();
}

static void DecayProfile(Profile& p, float f) {
	for (auto& row : p.rot)
		for (Beta& b : row) b.scale(f);
	for (auto& row : p.man)
		for (Beta& b : row) b.scale(f);
	for (Beta& b : p.timing) b.scale(f);
	for (Beta& b : p.wtap) b.scale(f);
	for (int i = 0; i < kHurtLevels; i++) {
		p.hurtHit[i] *= f;
		p.hurtTry[i] *= f;
	}
}

// ---------------------------------------------------------------------------
// Estimaciones con backoff: rival+contexto -> rival (todo el estilo) ->
// global+contexto -> global (estilo). Lo general pesa menos y tiene tope.
// ---------------------------------------------------------------------------
static void Accum(float& A, float& B, const Beta& s, float weight, float cap) {
	float n = s.n();
	if (n <= 0.0f) return;
	float f = weight * (n > cap ? cap / n : 1.0f);
	A += s.a * f;
	B += s.b * f;
}

template <int N>
static Beta CellEstimate(const Work& w, Beta (Profile::*cells)[kCtxCount][N], int ctx, int i, float priorA,
                         float priorB) {
	int style = ctx / kCellsPerStyle;
	float A = priorA, B = priorB;
	const Profile* layers[2] = {g_global && g_global != w.prof ? g_global : nullptr, w.prof};
	const float styleW[2] = {0.125f, 0.5f}, ctxW[2] = {0.25f, 1.0f}, caps[2] = {20.0f, 40.0f};
	for (int l = 0; l < 2; l++) {
		const Profile* p = layers[l];
		if (!p) continue;
		Beta agg;
		for (int c = 0; c < kCellsPerStyle; c++) {
			const Beta& b = (p->*cells)[style * kCellsPerStyle + c][i];
			agg.a += b.a;
			agg.b += b.b;
		}
		Accum(A, B, agg, styleW[l], caps[l]);
		Accum(A, B, (p->*cells)[ctx][i], ctxW[l], l == 1 ? 1e9f : caps[l]);
	}
	return {A, B};
}

static Beta FlatEstimate(const Work& w, const Beta* (*pick)(const Profile&), float priorA, float priorB) {
	float A = priorA, B = priorB;
	if (g_global && g_global != w.prof) Accum(A, B, *pick(*g_global), 0.25f, 30.0f);
	if (w.prof) Accum(A, B, *pick(*w.prof), 1.0f, 1e9f);
	return {A, B};
}

// El mayor hurtTime del rival (como lo ve el cliente) al que todavia entran los
// golpes: con ping el servidor va adelantado. Sin datos, 1.
static int HurtSync(const Work& w) {
	float hit[kHurtLevels] = {}, tries[kHurtLevels] = {};
	const Profile* layers[2] = {g_global && g_global != w.prof ? g_global : nullptr, w.prof};
	for (int l = 0; l < 2; l++) {
		if (!layers[l]) continue;
		float f = l == 0 ? 0.25f : 1.0f;
		for (int i = 0; i < kHurtLevels; i++) {
			hit[i] += layers[l]->hurtHit[i] * f;
			tries[i] += layers[l]->hurtTry[i] * f;
		}
	}
	float base = (hit[0] + 1.0f) / (tries[0] + 2.0f);
	int best = 0;
	for (int h = 1; h <= 7; h++) {
		if (tries[h] < 3.0f) {
			if (h == 1 && best == 0) best = 1;  // sin datos en 1: el default
			break;
		}
		float rate = (hit[h] + 0.5f) / (tries[h] + 1.0f);
		if (rate >= base * 0.5f) best = h;
		else break;
	}
	return best;
}

// ---------------------------------------------------------------------------
// Observar
// ---------------------------------------------------------------------------
static void ConsumeNetEvents() {
	std::vector<NetEvent> events;
	{
		std::lock_guard<std::mutex> lock(g_netMutex);
		events.swap(g_netEvents);
	}
	for (const NetEvent& e : events) {
		// el rival se busca por nombre: cuando muere ya salio de la lista de objetivos
		std::string key = e.name == kFakePlayerName ? std::string(kFakeKey) : e.name;
		bool recent = !g_lastFocusName.empty() && g_tick - g_lastFocusTick < 200;
		const std::string& rivalKey = e.self ? g_lastFocusName : key;
		if (e.self && !recent) {
			if (!e.death) {
				g_popTakenTick = g_tick;
				g_manPopsT++;
			}
			continue;
		}
		auto pit = g_profiles.find(rivalKey);
		Profile* prof = pit != g_profiles.end() ? pit->second.get() : nullptr;
		bool global = rivalKey != kFakeKey && g_global && g_global != prof;
		bool isFocus = rivalKey == g_lastFocusName && recent;
		auto learn = [&](void (*fn)(Profile&)) {
			if (!gaxMindLearn) return;
			if (prof) fn(*prof);
			if (prof && global) fn(*g_global);
			g_dirty = true;
		};
		auto work = [&]() -> Work* {
			for (auto& kv : g_work) {
				if (kv.second.name == rivalKey) return &kv.second;
			}
			return nullptr;
		};
		if (e.death) {
			// CharmsOnDeath repite cada tick con la vida en 0
			std::string seenKey = e.self ? std::string("#self") : key;
			auto seen = g_deathSeen.find(seenKey);
			if (seen != g_deathSeen.end() && g_tick - seen->second < 100) continue;
			g_deathSeen[seenKey] = g_tick;
			if (e.self) {
				learn([](Profile& p) { p.deaths++; });
				g_manTaken += 6;
			} else {
				if (!isFocus && !work()) continue;  // no era pelea nuestra
				learn([](Profile& p) { p.kills++; });
				if (isFocus) g_manDealt += 6;
			}
			if (Work* w = work()) Log(*w, EV_DEATH, e.self ? 1.0f : 0.0f);
			Save(true);
			continue;
		}
		if (e.self) {
			g_popTakenTick = g_tick;
			g_manPopsT++;
			learn([](Profile& p) { p.popsTaken++; });
			if (Work* w = work()) Log(*w, EV_POPPED);
		} else {
			Work* w = work();
			if (!w && !isFocus) continue;
			learn([](Profile& p) { p.popsDealt++; });
			if (w) {
				w->lastPopTick = g_tick;
				Log(*w, EV_POP);
			}
			if (isFocus) {
				g_popDealtTick = g_tick;
				g_manPopsD++;
			}
		}
	}
}

static void Resolve(Work& w, const Pending& p, bool hit);

static void InitWork(Work& w, Actor* a) {
	w.init = true;
	w.fake = IsFakeAny(a);
	w.learn = IsPlayerLike(a);
	if (w.learn) {
		w.name = w.fake ? std::string(kFakeKey) : ((Player*)a)->getName();
		if (w.name.empty()) w.learn = false;
	}
	w.global = w.learn && !w.fake;
	w.prof = w.learn ? GetProfile(w.name) : nullptr;
	w.pos = GaxPos(a);
	w.hurt = HurtOf(a);
	w.hp = HpOf(a);
	w.lateralSince = g_tick;
	if (w.prof) {
		double now = GaxClock();
		// pelea nueva (30 s sin verlo): cuenta el encuentro y olvida un poco
		if (now - w.prof->sessionSeen > 30.0) {
			w.prof->encounters++;
			if (gaxMindLearn) DecayProfile(*w.prof, 0.98f);
			g_dirty = true;
		}
		w.prof->sessionSeen = now;
		w.prof->lastSeen = (int64_t)time(nullptr);
	}
}

static void Observe(LocalPlayer* lp, Actor* a, Work& w) {
	if (!w.init) InitWork(w, a);
	if (w.learn && !w.prof) w.prof = GetProfile(w.name);  // se olvido desde el menu
	GaxV3 me = GaxPos(lp), pos = GaxPos(a);
	GaxV3 vel = {pos.x - w.pos.x, pos.y - w.pos.y, pos.z - w.pos.z};
	if (fabsf(vel.x) > 3.0f || fabsf(vel.y) > 3.0f || fabsf(vel.z) > 3.0f) vel = {0, 0, 0};  // teleport
	float prevDist = w.dist;
	w.pos = pos;
	w.vel = vel;
	w.dist = Dist3(me, pos);
	bool air = fabsf(vel.y) > 0.05f;
	if (air && !w.air && vel.y > 0.2f) Log(w, EV_JUMP);
	if (!air && w.air) Log(w, EV_LAND);
	w.air = air;
	if (prevDist > 0.0f && fabsf(w.dist - prevDist) > 0.25f) Log(w, w.dist < prevDist ? EV_APPROACH : EV_RETREAT, w.dist);

	// su mira: hacia donde mira contra la direccion hacia nosotros
	float bearing = -atan2f(me.x - pos.x, me.z - pos.z) * kGaxRad2Deg;
	w.aimErr = fabsf(GaxWrap180(GaxYaw(a) - bearing));
	bool locked = w.aimErr < kAimLockDeg;
	w.aimLockTicks = locked ? w.aimLockTicks + 1 : 0;
	if (w.prof && w.dist < 6.0f) {
		float on = locked ? 0.01f : 0.0f;
		Learn(w, [on](Profile& p) { p.aimSkill = p.aimSkill * 0.99f + on; });
	}
	// reaccion a nuestro cambio de direccion
	if (w.flipMeasureFrom >= 0) {
		int dt = g_tick - w.flipMeasureFrom;
		if ((dt >= 1 && locked) || dt >= 20) {
			float sample = (float)dt;
			Learn(w, [sample](Profile& p) { p.reaction = p.reaction * 0.7f + sample * 0.3f; });
			w.flipMeasureFrom = -1;
		}
	}

	// sus cambios de direccion (movimiento lateral respecto a nosotros)
	float toMeX = me.x - pos.x, toMeZ = me.z - pos.z;
	float flat = ImMax(0.001f, sqrtf(toMeX * toMeX + toMeZ * toMeZ));
	float lateral = vel.x * (-toMeZ / flat) + vel.z * (toMeX / flat);
	if (fabsf(lateral) > 0.04f) {
		int sign = lateral > 0.0f ? 1 : -1;
		if (w.lateralSign != 0 && sign != w.lateralSign) {
			float period = (float)(g_tick - w.lateralSince);
			if (period >= 3.0f && period <= 60.0f) {
				Learn(w, [period](Profile& p) { p.flipPeriod = p.flipPeriod <= 0.0f ? period : p.flipPeriod * 0.8f + period * 0.2f; });
				Log(w, EV_THEIR_FLIP, period);
			}
			w.lateralSince = g_tick;
		}
		if (w.lateralSign == 0) w.lateralSince = g_tick;
		w.lateralSign = sign;
	}

	// si se aleja cuando lo golpeas
	if (w.retreatCheckTick >= 0 && g_tick >= w.retreatCheckTick) {
		float r = w.dist - w.retreatCheckDist > 0.6f ? 1.0f : 0.0f;
		Learn(w, [r](Profile& p) { p.retreatOnHit = p.retreatOnHit * 0.85f + r * 0.15f; });
		w.retreatCheckTick = -1;
	}

	// golpe confirmado: el hurtTime vuelve a subir (a 10) despues de un ataque
	int hurt = HurtOf(a);
	bool jumped = hurt > w.hurt && hurt >= 8;
	if (jumped && !w.pending.empty()) {
		// el ataque cuya demora se parece mas a la latencia medida se lleva el credito
		size_t best = 0;
		float bestErr = 1e9f;
		for (size_t i = 0; i < w.pending.size(); i++) {
			float err = fabsf((float)(g_tick - w.pending[i].tick) - g_latency);
			if (err < bestErr) {
				bestErr = err;
				best = i;
			}
		}
		Pending p = w.pending[best];
		g_latency = ImClamp(g_latency * 0.8f + (float)(g_tick - p.tick) * 0.2f, 1.0f, 12.0f);
		// los anteriores ya vencieron sin entrar; los posteriores no se saben
		for (size_t i = 0; i < best; i++) Resolve(w, w.pending[i], false);
		w.pending.clear();
		Resolve(w, p, true);
	}
	int window = ImClamp((int)(g_latency + 0.5f) + 3, 3, 14);
	while (!w.pending.empty() && g_tick - w.pending.front().tick > window) {
		Pending p = w.pending.front();
		w.pending.pop_front();
		Resolve(w, p, false);
	}
	w.hurt = hurt;
	w.hp = HpOf(a);
}

// Un golpe propio que tuvo resultado.
static void Resolve(Work& w, const Pending& p, bool hit) {
	int h = ImClamp(p.hurt, 0, kHurtLevels - 1);
	Learn(w, [h, hit](Profile& pr) {
		pr.hurtTry[h] += 1.0f;
		if (hit) pr.hurtHit[h] += 1.0f;
	});
	if (p.timing >= 0) {
		float r = hit ? (p.falling ? 1.0f : 0.6f) * ImMax(0.2f, 1.0f - 0.04f * (float)p.wait) : 0.0f;
		int t = p.timing;
		Learn(w, [t, r](Profile& pr) { pr.timing[t].add(r); });
	}
	// la rotacion solo responde por los golpes que podian entrar
	if (p.arm >= 0 && p.hurt <= p.sync) {
		int ctx = p.ctx, arm = p.arm;
		Learn(w, [ctx, arm, hit](Profile& pr) { pr.rot[ctx][arm].add(hit ? 1.0f : 0.0f); });
		if (p.arm == g_arm) g_armEvals++;
	}
	bool isFocus = g_focus && w.name == g_focusName;
	// el w-tap (o no) del golpe anterior se juzga por si entro este
	if (g_wtapArmed >= 0 && isFocus) {
		int used = g_wtapArmed;
		Learn(w, [used, hit](Profile& pr) { pr.wtap[used].add(hit ? 1.0f : 0.0f); });
		g_wtapArmed = -1;
	}
	if (hit) {
		w.hits++;
		w.lastHitTick = g_tick;
		Log(w, EV_HIT, (float)p.hurt, (float)(g_tick - p.tick));
		if (isFocus) {
			g_dealtTicks.push_back(g_tick);
			g_manDealt++;
			w.retreatCheckTick = g_tick + 10;
			w.retreatCheckDist = w.dist;
			// w-tap: soltar el avance y el sprint un tick (mas knockback en el siguiente)
			if (gaxMindMove != 0 && w.dist < 3.2f && g_lp) {
				Beta off = FlatEstimate(w, [](const Profile& pr) { return (const Beta*)&pr.wtap[0]; }, 1.0f, 1.0f);
				Beta on = FlatEstimate(w, [](const Profile& pr) { return (const Beta*)&pr.wtap[1]; },
				                       g_tactic == TAC_PRESSURE ? 2.0f : 1.0f, 1.0f);
				bool use = gaxMindLearn ? SampleBeta(on.a, on.b) > SampleBeta(off.a, off.b) : on.a / on.n() > off.a / off.n();
				g_wtapArmed = use ? 1 : 0;
				if (use) {
					g_wtapTicks = 1;
					if (AuthBitOf(g_authInputBits, kAuthSprinting)) {
						g_lp->setSprinting(false);
						g_wtapRestore = true;
					}
				}
			}
		}
	} else {
		w.misses++;
		Log(w, EV_MISS, (float)p.hurt);
	}
}

// Danio recibido: se lo cuelga al rival cercano que te esta mirando.
static void ObserveSelf(LocalPlayer* lp) {
	int hurt = ((Mob*)lp)->getHurtTime();
	bool hit = hurt > g_selfHurt && hurt >= 8;
	g_selfHurt = hurt;
	if (!hit) return;
	Work* attacker = nullptr;
	for (auto& kv : g_work) {
		Work& w = kv.second;
		if (w.dist > 4.5f || w.aimErr > 35.0f) continue;
		if (!attacker || w.dist < attacker->dist) attacker = &w;
	}
	if (!attacker) return;
	attacker->lastHitMeTick = g_tick;
	Log(*attacker, EV_TAKEN);
	if (attacker->name == g_focusName) {
		g_takenTicks.push_back(g_tick);
		g_manTaken++;
	}
}

// ---------------------------------------------------------------------------
// Analizar
// ---------------------------------------------------------------------------
static int ComputeTactic(LocalPlayer* lp, const Work& w) {
	PruneTicks(g_dealtTicks, 100);
	PruneTicks(g_takenTicks, 100);
	int dealt = (int)g_dealtTicks.size(), taken = (int)g_takenTicks.size();
	int myHp = lp->getHealth();
	if (myHp <= 8 || taken >= dealt + 3 || g_tick - g_popTakenTick < 200) return TAC_DEFENSIVE;
	bool theirLow = w.hp > 0 && w.hp <= 8;  // muchos servidores no mandan la vida (queda en 20)
	if (theirLow || g_tick - g_popDealtTick < 200 || dealt >= taken + 3) return TAC_PRESSURE;
	return TAC_TRADE;
}

// Nuestra mira (la que recibio el servidor el tick anterior) contra el hitbox
// actual del objetivo: si la prediccion del modo acerto.
static bool RayHitsBox(const GaxV3& eye, float pitch, float yaw, GaxBox b, float maxDist) {
	float p = pitch / kGaxRad2Deg, y = yaw / kGaxRad2Deg;
	float d[3] = {-sinf(y) * cosf(p), -sinf(p), cosf(y) * cosf(p)};
	float o[3] = {eye.x, eye.y, eye.z};
	float lo[3] = {b.lower.x - 0.1f, b.lower.y - 0.1f, b.lower.z - 0.1f};
	float hi[3] = {b.upper.x + 0.1f, b.upper.y + 0.1f, b.upper.z + 0.1f};
	float tmin = 0.0f, tmax = maxDist;
	for (int i = 0; i < 3; i++) {
		if (fabsf(d[i]) < 1e-6f) {
			if (o[i] < lo[i] || o[i] > hi[i]) return false;
			continue;
		}
		float t1 = (lo[i] - o[i]) / d[i], t2 = (hi[i] - o[i]) / d[i];
		if (t1 > t2) std::swap(t1, t2);
		tmin = ImMax(tmin, t1);
		tmax = ImMin(tmax, t2);
		if (tmin > tmax) return false;
	}
	return true;
}

// ---------------------------------------------------------------------------
// Decidir
// ---------------------------------------------------------------------------
static const Beta* TimingOf(const Profile& p, int i) {
	return &p.timing[i];
}

static void DecideRotationAndTiming(Work& w) {
	bool due = g_arm < 0 || g_armEvals >= 6 || (g_ctx != g_armCtx && g_tick - g_armSince >= 20);
	if (!due) return;
	int style = g_ctx / kCellsPerStyle;
	int best = 0;
	bool explore = gaxMindLearn && Rand01() * 100.0f < gaxMindExplore;
	if (explore) {
		best = (int)(Rand01() * kArmCount) % kArmCount;
	} else {
		float bestV = -1.0f;
		for (int i = 0; i < kArmCount; i++) {
			float prior = kGaxHvhProfile[style] == kArms[i] ? 4.0f : 1.0f;
			Beta e = CellEstimate(w, &Profile::rot, g_ctx, i, prior, 1.0f);
			// aprendizaje apagado: lo mejor que se sabe, sin azar
			float v = gaxMindLearn ? SampleBeta(e.a, e.b) : e.a / (e.a + e.b);
			if (v > bestV) {
				bestV = v;
				best = i;
			}
		}
	}
	if (best != g_arm) GaxResetPickHistories();
	g_arm = best;
	g_armCtx = g_ctx;
	g_armSince = g_tick;
	g_armEvals = 0;

	// politica de golpe
	if (!gaxMindTiming) {
		g_timing = TIM_ASAP;
		return;
	}
	float bestT = -1.0f;
	for (int t = 0; t < TIM_COUNT; t++) {
		static const Beta* (*const picks[TIM_COUNT])(const Profile&) = {
			[](const Profile& p) { return TimingOf(p, TIM_ASAP); },
			[](const Profile& p) { return TimingOf(p, TIM_SYNC); },
			[](const Profile& p) { return TimingOf(p, TIM_CRIT); },
		};
		Beta e = FlatEstimate(w, picks[t], t == TIM_SYNC ? 3.0f : 1.0f, 1.0f);
		float v = gaxMindLearn ? SampleBeta(e.a, e.b) : e.a / (e.a + e.b);
		if (v > bestT) {
			bestT = v;
			g_timing = t;
		}
	}
}

static float ManPrior(int man, const Work& w) {
	int style = g_ctx / kCellsPerStyle;
	float p = 1.0f;
	float aim = w.prof ? w.prof->aimSkill : 0.5f;
	switch (man) {
		case MAN_ORBIT: if (style == GAX_STYLE_LOCKED || style == GAX_STYLE_IDLE) p += 2.0f; break;
		case MAN_FLIP: if (style == GAX_STYLE_STRAFER || style == GAX_STYLE_LOCKED || aim > 0.6f) p += 2.0f; break;
		case MAN_SPACE: if (g_tactic == TAC_TRADE) p += 1.0f; break;
		case MAN_ENGAGE: if (w.dist > ImMin(gaxRange, kHitReach) || (w.prof && w.prof->retreatOnHit > 0.65f)) p += 3.0f; break;
		case MAN_RETREAT: if (g_tactic == TAC_DEFENSIVE) p += 3.0f; break;
	}
	return p;
}

static void DecideManeuver(LocalPlayer* lp, Work& w, bool focusChanged) {
	bool due = focusChanged || g_tick - g_manSince >= kManWindow;
	if (!due) return;
	// recompensa de la ventana: golpes dados contra recibidos (y pops)
	if (!focusChanged && g_manCtx >= 0 && g_tick - g_manSince < kManWindow * 3) {
		float r = ImClamp(0.5f + (float)(g_manDealt - g_manTaken) * 0.15f + (float)(g_manPopsD - g_manPopsT) * 0.3f, 0.0f, 1.0f);
		int ctx = g_manCtx, man = g_man;
		Learn(w, [ctx, man, r](Profile& p) { p.man[ctx][man].add(r); });
	}
	g_manDealt = g_manTaken = g_manPopsD = g_manPopsT = 0;
	g_manSince = g_tick;
	g_manCtx = g_ctx;

	int forced = -1;
	if (g_tactic == TAC_DEFENSIVE && lp->getHealth() <= 6) forced = MAN_RETREAT;
	else if (w.dist > ImMin(gaxRange, kHitReach) + 0.5f && g_tactic != TAC_DEFENSIVE) forced = MAN_ENGAGE;
	if (forced >= 0) {
		g_man = forced;
		return;
	}
	float bestV = -1.0f;
	bool explore = gaxMindLearn && Rand01() * 100.0f < gaxMindExplore;
	for (int m = 0; m < MAN_COUNT; m++) {
		Beta e = CellEstimate(w, &Profile::man, g_ctx, m, ManPrior(m, w), 1.0f);
		float v = explore ? Rand01() : (gaxMindLearn ? SampleBeta(e.a, e.b) : e.a / (e.a + e.b));
		if (v > bestV) {
			bestV = v;
			g_man = m;
		}
	}
}

static void ResetFlipTrigger(const Work& w) {
	float reaction = w.prof ? w.prof->reaction : 6.0f;
	// si reacciona lento, flipear seguido; si es rapido, esperar y meter ruido
	g_flipTrigger = ImClamp((int)(reaction * 0.8f), 2, 12) + (int)(Rand01() * 4.0f);
}

static void DoFlip(Work& w) {
	g_strafeDir = -g_strafeDir;
	g_lastFlip = g_tick;
	w.flipMeasureFrom = g_tick;
	Log(w, EV_FLIP);
	ResetFlipTrigger(w);
}

// ---------------------------------------------------------------------------
// Moverse
// ---------------------------------------------------------------------------
static bool LavaAt(BlockSource* region, int x, int y, int z) {
	return MindLavaAt(region, x, y, z);
}

// Columna segura: piso a 3 bloques o menos y sin lava.
static bool SafeColumn(BlockSource* region, float fx, float fz, int feetY) {
	int x = (int)floorf(fx), z = (int)floorf(fz);
	if (LavaAt(region, x, feetY, z) || LavaAt(region, x, feetY - 1, z)) return false;
	for (int dy = 1; dy <= 3; dy++) {
		if (MindSolidAt(region, x, feetY - dy, z)) return true;
	}
	return false;
}

static bool SafeStep(LocalPlayer* lp, BlockSource* region, float dx, float dz) {
	GaxBox* b = MindAABB(lp);
	if (!b) return false;
	float cx = (b->lower.x + b->upper.x) * 0.5f, cz = (b->lower.z + b->upper.z) * 0.5f;
	int feetY = (int)floorf(b->lower.y + 0.01f);
	return SafeColumn(region, cx + dx * 0.6f, cz + dz * 0.6f, feetY) && SafeColumn(region, cx + dx * 1.2f, cz + dz * 1.2f, feetY);
}

static void ManeuverDir(int man, const Work& w, float tx, float tz, float hd, float& outX, float& outZ) {
	float sx = -tz * (float)g_strafeDir, sz = tx * (float)g_strafeDir;
	float reach = ImMin(gaxRange, kHitReach);
	float radial = 0.0f, side = 1.0f;
	switch (man) {
		case MAN_ORBIT:
		case MAN_FLIP: {
			float R = ImClamp(reach - 0.4f, 1.8f, 3.0f);
			radial = ImClamp((hd - R) * 0.8f, -1.0f, 1.0f);
			break;
		}
		case MAN_SPACE: {
			// al borde del alcance: le llegas tu y a el le cuesta
			float R = ImClamp(reach - 0.15f, 2.0f, 2.9f);
			radial = ImClamp((hd - R) * 1.5f, -1.0f, 1.0f);
			side = 0.5f;
			break;
		}
		case MAN_ENGAGE:
			radial = 1.0f;
			side = 0.35f * sinf((float)g_tick * 0.5f);
			break;
		case MAN_RETREAT:
			radial = -0.8f;
			side = 0.6f;
			break;
	}
	outX = tx * radial + sx * side;
	outZ = tz * radial + sz * side;
	float len = sqrtf(outX * outX + outZ * outZ);
	if (len < 0.001f) {
		outX = sx;
		outZ = sz;
	} else {
		outX /= len;
		outZ /= len;
	}
}

static void StopMove(LocalPlayer* lp) {
	g_moveActive = false;
	if (g_wtapRestore && lp) {
		lp->setSprinting(true);
		g_wtapRestore = false;
	}
	g_wtapTicks = 0;
}

static void Move(LocalPlayer* lp, BlockSource* region, Work& w) {
	g_moveActive = false;
	if (gaxMindMove == 0 || !region || inMenu || !MindMovementAllowed(lp, region) || MindUsingItem(lp)) {
		StopMove(lp);
		return;
	}
	GaxV3 me = GaxPos(lp);
	float dx = w.pos.x - me.x, dz = w.pos.z - me.z;
	float hd = sqrtf(dx * dx + dz * dz);
	if (hd < 0.05f) return;
	float tx = dx / hd, tz = dz / hd;
	float ux = g_moveInputX, uz = g_moveInputZ;
	float um = sqrtf(ux * ux + uz * uz);
	bool userMoving = um > g_moveDeadzone;
	if (gaxMindMove == 1 && !userMoving) {
		StopMove(lp);
		return;
	}
	bool ground = MindOnGround(lp, region);
	bool sprint = AuthBitOf(g_authInputBits, kAuthSprinting);
	int man = g_man;
	// asistido: si tiras el joystick para atras, la intencion es salir
	if (userMoving && (ux * tx + uz * tz) / um < -0.5f) man = MAN_RETREAT;

	// cambio de direccion
	if (man == MAN_FLIP && w.aimLockTicks >= g_flipTrigger && g_tick - g_lastFlip >= 6) DoFlip(w);
	if (man == MAN_ORBIT && g_tick - g_lastFlip >= g_nextOrbitFlip) {
		DoFlip(w);
		g_nextOrbitFlip = 60 + (int)(Rand01() * 40.0f);
	}
	if (MindHorizontalCollision(lp, region) && g_tick - g_lastWallFlip > 10) {
		g_strafeDir = -g_strafeDir;
		g_lastWallFlip = g_tick;
	}

	float dirX, dirZ;
	ManeuverDir(man, w, tx, tz, hd, dirX, dirZ);
	if (gaxMindEdgeSafe && !SafeStep(lp, region, dirX, dirZ)) {
		// el otro sentido del strafe, y si no hay salida no se toca nada
		g_strafeDir = -g_strafeDir;
		ManeuverDir(man, w, tx, tz, hd, dirX, dirZ);
		if (!SafeStep(lp, region, dirX, dirZ)) {
			StopMove(lp);
			return;
		}
	}

	// w-tap: un tick sin avanzar y sin sprint, despues se devuelve
	float scale = 1.0f;
	if (g_wtapTicks > 0) {
		g_wtapTicks--;
		scale = 0.0f;
	} else if (g_wtapRestore) {
		lp->setSprinting(true);
		g_wtapRestore = false;
	}

	vec3_t* v = MindVel(lp);
	if (!v) return;
	if (mvSpeed && spMode == 0 && userMoving) {
		// Speed (Motion) ya puso la velocidad: se conserva y solo se gira
		float hv = sqrtf(v->x * v->x + v->z * v->z) * scale;
		v->x = dirX * hv;
		v->z = dirZ * hv;
	} else {
		// misma aceleracion que el joystick (o la de caminar), en nuestra direccion
		float mag = userMoving ? um : (ground ? 0.1f : 0.02f) * (sprint ? 1.3f : 1.0f);
		float ax = dirX * mag * scale, az = dirZ * mag * scale;
		if (userMoving) {
			v->x += ax - ux;
			v->z += az - uz;
		} else {
			v->x += ax;
			v->z += az;
		}
	}
	g_moveActive = true;
	g_moveUser = userMoving;
	g_moveDirX = dirX;
	g_moveDirZ = dirZ;
	g_moveScale = scale;
}

static void TryJump(LocalPlayer* lp, BlockSource* region) {
	if (gaxMindMove == 0 || !region || g_tick - g_lastJump < 10 || !MindMovementAllowed(lp, region) || !MindOnGround(lp, region)) return;
	vec3_t* v = MindVel(lp);
	if (!v) return;
	v->y = 0.42f;
	g_lastJump = g_tick;
	g_jumpBits = true;
}

// ---------------------------------------------------------------------------
// Estado para el menu y el logcat
// ---------------------------------------------------------------------------
static void Publish(LocalPlayer* lp, Work* w) {
	Status s;
	s.active = true;
	s.profiles = (int)g_profiles.size();
	if (w) {
		s.target = w->fake ? std::string(kFakePlayerName) : w->name;
		if (s.target.empty()) s.target = "mob";
		s.style = g_gaxStyle;
		s.mode = g_arm >= 0 ? kArms[g_arm] : -1;
		if (g_arm >= 0) {
			Beta e = CellEstimate(*w, &Profile::rot, g_ctx, g_arm, 1.0f, 1.0f);
			s.modeRate = e.a / (e.a + e.b);
			s.modeN = (int)(e.n() - 2.0f + 0.5f);
		}
		s.timing = gaxMindTiming ? (g_tactic == TAC_DEFENSIVE ? TIM_SYNC : g_timing) : -1;
		s.sync = HurtSync(*w);
		s.man = gaxMindMove ? g_man : -1;
		s.moving = g_moveActive;
		s.reaction = w->prof ? w->prof->reaction : 0.0f;
		s.tactic = g_tactic;
		s.hits = w->hits;
		s.misses = w->misses;
		s.encounters = w->prof ? w->prof->encounters : 0;
	}
	{
		std::lock_guard<std::mutex> lock(g_gaxStatusMutex);
		g_status = s;
	}
	if (w && g_tick % 40 == 0) {
		__android_log_print(ANDROID_LOG_INFO, "SavageMind",
			"%s ctx %d estilo %d dist %.2f | modo %d (%.0f%% n%d) evals %d | golpe %d sync %d lat %.1f | man %d dir %d mov %d | "
			"tac %d | hits %d miss %d | su mira %.0f° reac %.1f flipP %.1f | mMove %.2f %.2f",
			s.target.c_str(), g_ctx, g_gaxStyle, w->dist, s.mode, s.modeRate * 100.0f, s.modeN, g_armEvals, g_timing, s.sync,
			g_latency, g_man, g_strafeDir, g_moveActive ? 1 : 0, g_tactic, w->hits, w->misses, w->aimErr, s.reaction,
			w->prof ? w->prof->flipPeriod : 0.0f, g_moveDirX, g_moveDirZ);
	}
}

static void ResetFight() {
	g_work.clear();
	g_focus = nullptr;
	g_focusName.clear();
	g_arm = -1;
	g_armCtx = -1;
	g_armEvals = 0;
	g_timing = TIM_SYNC;
	g_wait = 0;
	g_man = MAN_ORBIT;
	g_manCtx = -1;
	g_manSince = -1000;
	g_manDealt = g_manTaken = g_manPopsD = g_manPopsT = 0;
	g_dealtTicks.clear();
	g_takenTicks.clear();
	g_moveActive = false;
	g_jumpBits = false;
	g_wtapTicks = 0;
	g_wtapArmed = -1;
	g_prevApplied = false;
}

static void HandleForget() {
	int req = g_forget.exchange(0);
	if (req == 0) return;
	if (req == 2) {
		ResetFight();
		g_profiles.clear();
		g_global = nullptr;
		GetProfile(kGlobalKey);
		remove(MindPath().c_str());
		g_dirty = false;
		return;
	}
	if (g_focusName.empty() || g_focusName == kGlobalKey) return;
	auto it = g_profiles.find(g_focusName);
	if (it == g_profiles.end()) return;
	for (auto& kv : g_work) {
		if (kv.second.prof == it->second.get()) kv.second.prof = nullptr;
	}
	g_profiles.erase(it);
	g_dirty = true;
}

}  // namespace GaxMind

// ---------------------------------------------------------------------------
// Entradas desde GatoAuraX
// ---------------------------------------------------------------------------

// Antes de clasificar estilos: el objetivo principal lo elige la Mente.
static void GaxMindSelectTargets(LocalPlayer* lp, std::vector<Actor*>& targets) {
	using namespace GaxMind;
	if (!gaxMindTargeting || targets.size() < 2) return;
	GaxV3 me = GaxPos(lp);
	std::vector<std::pair<float, Actor*>> scored;
	scored.reserve(targets.size());
	for (Actor* a : targets) {
		float s = -Dist3(me, GaxPos(a));
		auto it = g_work.find(a);
		const Work* w = it != g_work.end() ? &it->second : nullptr;
		int hp = HpOf(a);
		if (hp > 0 && hp < 20) s += (float)(20 - hp) * 0.15f;
		if (w && g_tick - w->lastHitMeTick < 60) s += 2.5f;  // el que te esta pegando
		if (w && g_tick - w->lastPopTick < 200) s += 1.0f;
		if (w && w->prof) {
			float hit = 0.0f, tries = 0.0f;
			for (int i = 0; i < kHurtLevels; i++) {
				hit += w->prof->hurtHit[i];
				tries += w->prof->hurtTry[i];
			}
			s += 2.0f * (hit + 1.0f) / (tries + 2.0f);
		}
		if (a == g_focus) s += 1.5f;  // histeresis
		if (HurtOf(a) == 0) s += 0.5f;
		if (!IsPlayerLike(a)) s -= 3.0f;
		scored.push_back({s, a});
	}
	std::stable_sort(scored.begin(), scored.end(), [](const std::pair<float, Actor*>& x, const std::pair<float, Actor*>& y) {
		return x.first > y.first;
	});
	for (size_t i = 0; i < scored.size(); i++) targets[i] = scored[i].second;
}

// Despues de clasificar estilos: observar, analizar, decidir y moverse.
static void GaxMindTick(LocalPlayer* lp, BlockSource* region, const std::vector<Actor*>& targets) {
	using namespace GaxMind;
	g_running = true;
	if (!g_loaded) Load();
	HandleForget();
	g_tick++;
	g_lp = lp;
	g_region = region;
	g_jumpBits = false;  // el del tick anterior ya salio (o no hubo paquete)
	ConsumeNetEvents();

	for (auto it = g_work.begin(); it != g_work.end();) {
		if (std::find(targets.begin(), targets.end(), it->first) == targets.end()) it = g_work.erase(it);
		else ++it;
	}
	for (Actor* a : targets) Observe(lp, a, g_work[a]);
	ObserveSelf(lp);

	Actor* focus = targets.empty() ? nullptr : targets[0];
	bool focusChanged = focus != g_focus;
	if (focusChanged) {
		g_focus = focus;
		g_focusSince = g_tick;
		g_arm = -1;
		g_wtapArmed = -1;
	}
	if (!focus) {
		g_focusName.clear();
		StopMove(lp);
		Publish(lp, nullptr);
		if (g_dirty && GaxClock() - g_lastSave > 60.0) Save(false);
		return;
	}
	Work& w = g_work[focus];
	g_focusName = w.name;
	if (w.learn) {
		g_lastFocusName = w.name;
		g_lastFocusTick = g_tick;
	}
	if (w.prof && g_gaxStyle >= 0 && g_gaxStyle < GAX_STYLE_COUNT) {
		int st = g_gaxStyle;
		Learn(w, [st](Profile& p) { p.style[st] += 0.01f; });
		if (st != w.lastStyle) {
			Log(w, EV_STYLE, (float)st);
			w.lastStyle = st;
		}
	}

	bool meAir = region ? !MindOnGround(lp, region) : false;
	g_ctx = MakeCtx(g_gaxStyle, w.dist, w.air, meAir);
	g_tactic = ComputeTactic(lp, w);

	// premio denso de la rotacion: la mira del tick anterior sobre el hitbox actual
	if (g_prevApplied && g_arm >= 0 && w.dist <= gaxRange + 0.5f) {
		bool on = RayHitsBox(GaxPos(lp), g_gaxRot.x, g_gaxRot.y, GaxAABB(focus), gaxRange + 1.0f);
		int ctx = g_ctx, arm = g_arm;
		Learn(w, [ctx, arm, on](Profile& p) { p.rot[ctx][arm].add(on ? 1.0f : 0.0f, 0.05f); });
	}

	DecideRotationAndTiming(w);
	DecideManeuver(lp, w, focusChanged);
	if (focusChanged) ResetFlipTrigger(w);

	// saltos: para estar cayendo cuando vuelva a ser golpeable (critico) o para
	// esquivar un combo
	int sync = HurtSync(w);
	int policy = g_tactic == TAC_DEFENSIVE ? TIM_SYNC : g_timing;
	if (gaxMindTiming && policy == TIM_CRIT && w.hurt >= sync + 4 && w.hurt <= sync + 6 && w.dist <= gaxRange + 0.5f) TryJump(lp, region);
	if (g_tactic == TAC_DEFENSIVE && w.dist < 3.5f && w.aimErr < 10.0f && CountRecent(w, EV_TAKEN, 30) >= 2 && Rand01() < 0.15f)
		TryJump(lp, region);

	Move(lp, region, w);
	g_prevApplied = g_gaxApplyRotation;

	if (g_dirty && GaxClock() - g_lastSave > 60.0) Save(false);
	Publish(lp, &w);
}

// Puerta del golpe: true = pegar este tick.
static bool GaxMindWantsAttack(LocalPlayer* lp, Actor* target) {
	using namespace GaxMind;
	auto it = g_work.find(target);
	if (!gaxMindTiming || it == g_work.end()) {
		g_timingUsed = gaxMindTiming ? TIM_ASAP : -1;
		return true;
	}
	Work& w = it->second;
	int hurt = w.hurt;
	int sync = HurtSync(w);
	int policy = g_tactic == TAC_DEFENSIVE ? TIM_SYNC : g_timing;
	g_timingUsed = policy;
	bool want = true;
	switch (policy) {
		case TIM_SYNC:
			// de vez en cuando prueba un tick antes, para aprender hasta donde entra
			want = hurt <= sync || (hurt == sync + 1 && gaxMindLearn && Rand01() < 0.1f);
			break;
		case TIM_CRIT: {
			if (hurt > sync) {
				want = false;
				break;
			}
			// pega si ya esta cayendo; si no, espera hasta 8 ticks a que el salto baje
			vec3_t* v = MindVel(lp);
			bool falling = v && v->y < -0.05f && g_region && !MindOnGround(lp, g_region);
			bool rising = g_tick - g_lastJump < 9 && !falling;
			want = falling || g_wait >= 8 || (!rising && g_wait >= 2);
			break;
		}
		default:
			want = true;
			break;
	}
	if (!want) g_wait++;
	return want;
}

// Despues de cada ataque que salio (GaxAttack devolvio true).
static void GaxMindOnAttack(LocalPlayer* lp, Actor* target) {
	using namespace GaxMind;
	auto it = g_work.find(target);
	if (it == g_work.end()) return;
	Work& w = it->second;
	vec3_t* v = MindVel(lp);
	Pending p;
	p.tick = g_tick;
	p.hurt = w.hurt;
	p.arm = target == g_focus ? g_arm : -1;
	p.ctx = g_ctx;
	p.timing = gaxMindTiming ? g_timingUsed : -1;
	p.sync = HurtSync(w);
	p.wait = g_wait;
	p.falling = v && v->y < -0.05f && g_region && !MindOnGround(lp, g_region);
	if ((int)w.pending.size() >= kMaxPending) w.pending.pop_front();
	w.pending.push_back(p);
	Log(w, EV_ATTACK, (float)w.hurt, (float)(p.arm >= 0 ? kArms[p.arm] : -1));
	g_wait = 0;
}

// Rotacion: el modo que eligio la Mente (o el de HvH God hasta que decida). Si
// el rival suele cambiar de direccion y le toca, se adelanta menos.
static void GaxMindRotate(GaxRotCtx& c, Actor* target, LocalPlayer* lp) {
	using namespace GaxMind;
	int pick = g_arm >= 0 ? kArms[g_arm] : kGaxHvhProfile[ImClamp((int)g_gaxStyle, 0, GAX_STYLE_COUNT - 1)];
	float lead = 1.0f;
	auto it = g_work.find(target);
	if (it != g_work.end() && it->second.prof && it->second.prof->flipPeriod > 0.0f &&
	    (float)(g_tick - it->second.lateralSince) >= it->second.prof->flipPeriod - 2.0f)
		lead = 0.4f;
	g_gaxLeadScale = lead;
	GaxRunRotation(pick, c, target, lp);
	g_gaxLeadScale = 1.0f;
}

// Desde el hook del PlayerAuthInputPacket, despues del spoof de rotacion: la
// entrada tiene que cuadrar con el movimiento que hizo la Mente.
static void GaxMindSpoofPacket(void* packet) {
	using namespace GaxMind;
#if defined(__aarch64__)
	char* p = (char*)packet;
	if (g_moveActive) {
		float yaw = *(float*)(p + kAuthYaw) / kGaxRad2Deg;
		float mx = *(float*)(p + kAuthMove), my = *(float*)(p + kAuthMove + 4);
		float mag = g_moveUser && std::isfinite(mx) && std::isfinite(my) ? ImMin(1.0f, sqrtf(mx * mx + my * my)) : 1.0f;
		mag *= g_moveScale;
		// adelante (-sin, cos) e izquierda (cos, sin), como GaxUpdateKeys
		float forward = g_moveDirX * -sinf(yaw) + g_moveDirZ * cosf(yaw);
		float left = g_moveDirX * cosf(yaw) + g_moveDirZ * sinf(yaw);
		*(float*)(p + kAuthMove) = left * g_authStrafeSign * mag;
		*(float*)(p + kAuthMove + 4) = forward * mag;
	}
	if (g_jumpBits) {
		uint64_t* bits = (uint64_t*)(p + kAuthInputBits);
		AuthMark(bits, kAuthJumping);
		AuthMark(bits, kAuthStartJumping);
		AuthMark(bits, AUTH_JUMP_DOWN);
		g_jumpBits = false;
	}
#else
	(void)packet;
#endif
}

// Al prender/apagar el modulo o cambiar de modo: la pelea se olvida, la
// memoria larga queda (y se guarda).
static void GaxMindReset(LocalPlayer* lp) {
	using namespace GaxMind;
	if (g_wtapRestore && lp) lp->setSprinting(true);
	g_wtapRestore = false;
	ResetFight();
	Save(false);
	g_running = false;
	std::lock_guard<std::mutex> lock(g_gaxStatusMutex);
	g_status = Status();
}

// Al salir del mundo: los Actor* ya no valen.
static void GaxMindWorldLeft() {
	using namespace GaxMind;
	g_wtapRestore = false;
	ResetFight();
	Save(false);
	g_running = false;
}

// Pops y muertes (popcounter_gatyo.h, puede venir de otro hilo): se encolan.
void GaxMindOnPop(const std::string& name, bool self) {
	if (!GaxMind::g_running.load()) return;
	std::lock_guard<std::mutex> lock(GaxMind::g_netMutex);
	if (GaxMind::g_netEvents.size() < 64) GaxMind::g_netEvents.push_back({name, self, false});
}

void GaxMindOnDeath(const std::string& name, bool self) {
	if (!GaxMind::g_running.load()) return;
	std::lock_guard<std::mutex> lock(GaxMind::g_netMutex);
	if (GaxMind::g_netEvents.size() < 64) GaxMind::g_netEvents.push_back({name, self, true});
}

// Desde el menu (hilo de ImGui). Si la Mente no esta corriendo se hace ya.
static void GaxMindForget(bool all) {
	using namespace GaxMind;
	g_forget = all ? 2 : 1;
	if (!g_running.load()) {
		if (!all) {
			g_forget = 0;
			return;
		}
		if (!g_loaded) {
			// nunca se cargo: alcanza con borrar el archivo
			g_forget = 0;
			remove(MindPath().c_str());
			return;
		}
		HandleForget();
	}
}

static GaxMind::Status GaxMindStatus() {
	std::lock_guard<std::mutex> lock(g_gaxStatusMutex);
	return GaxMind::g_status;
}

