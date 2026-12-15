#pragma once
// +999 Aura portado de GatoClient (Plus999Aura.cpp: el Killaura de
// Rooster.dll reconstruido). Las fases del tick son las del original:
//   sky  : el cielo sobre el objetivo, cada 10 ticks, pasada gruesa (paso 8) y fina
//   wep  : tridente por lluvia o agua, o la mejor arma de la hotbar (Switch)
//   find : jugadores dentro del alcance, el mas cercano primero
//   rot  : rotacion base + 12 modos (None, Silent, Strafe, FrontStrafe, AirHvH
//          Pro, Adaptive, Apex, Spectre, Aegis, Ragnarok, Fenrir, Eclipse)
//   atk  : Single/Multi con Hurttime, Multiplier y NoSwing
// Los cinco modos pesados (AirHvH Pro, Adaptive, Apex, Spectre y Aegis) tienen
// la misma matematica, constantes y quirks del original (los terminos que el
// binario multiplica por 0 se dejan tal cual: tienen efecto con NaN). Ragnarok,
// Fenrir y Eclipse son los de GatoAuraX (en PC tambien los comparten).
//
// Equivalencias con el SDK de PC:
//   stateVector pos/velocity  -> GaxPos/GaxVel (la posicion ya esta a la altura de los ojos)
//   rotation->presentRot.y    -> GaxYaw
//   aabbShape->aabb           -> GaxAABB
//   onGround() (entityFlag)   -> bloque solido bajo los pies (no hay lector del OnGroundFlagComponent)
//   isKeyDown(WASD)           -> GaxKey (el joystick)
//   onUpdateRotation          -> hook Intersects (P9ApplyLocalRotation)
//   onSendPacket              -> hook del PlayerAuthInputPacket (P9SpoofPacket)
//   calculateAttackDamage     -> dano base del arma por nombre (P9WeaponScore)
//
// Lluvia: Rooster lee el rainStrength del Weather, el port de PC no lo tenia y
// el modo quedaba como "cielo abierto en el Overworld". Aca se lee el clima
// real: Dimension (BlockSource + 56) + 0x1A0 -> Weather, nivel de lluvia en
// +0x38 y "la dimension tiene clima" en Dimension + 0xE0; el juego llama
// isRaining a lluvia > 0.2 (Weather::isRaining 0xD66CA1C, getRainLevel
// 0xD66C9B0, el Weather se crea en 0xD7A48E0). El Impaling de Bedrock pega mas
// a quien esta en el agua o bajo la lluvia, asi que el cielo y el agua se miran
// sobre el objetivo, no sobre uno mismo.

#if defined(__aarch64__)
#include <deque>

int FakePlayerHurtTime();  // fakeplayer_gatyo.h (se incluye despues)

namespace P9 {
	static const int kDimWeather = 0x1A0;   // Dimension -> Weather* (unique_ptr)
	static const int kDimHasWeather = 0xE0; // Dimension: byte "tiene clima" (el Nether y el End no)
	static const int kWeatherRain = 0x38;   // Weather: nivel de lluvia actual
}

enum P9Rotation {
	P9_ROT_NONE, P9_ROT_SILENT, P9_ROT_STRAFE, P9_ROT_FRONTSTRAFE, P9_ROT_AIRHVH, P9_ROT_ADAPTIVE,
	P9_ROT_APEX, P9_ROT_SPECTRE, P9_ROT_AEGIS, P9_ROT_RAGNAROK, P9_ROT_FENRIR, P9_ROT_ECLIPSE, P9_ROT_COUNT
};
static const char* const kP9RotNames[P9_ROT_COUNT] = {
	"None", "Silent", "Strafe", "FrontStrafe", "AirHvH Pro", "Adaptive", "Apex", "Spectre", "Aegis",
	"Ragnarok", "Fenrir", "Eclipse",
};

// ---------------------------------------------------------------------------
// Arma, tridente y clima (tambien los usa GatoAuraX)
// ---------------------------------------------------------------------------
// Dano base de Bedrock por nombre; el original simula cada slot con
// calculateAttackDamage, que aca no esta ubicado. 0 = no es un arma.
static float P9WeaponScore(const char* name) {
	static const struct { const char* name; float damage; } kWeapons[] = {
		{"netherite_sword", 8}, {"diamond_sword", 7}, {"iron_sword", 6}, {"stone_sword", 5},
		{"golden_sword", 4}, {"wooden_sword", 4}, {"trident", 8}, {"mace", 6},
		{"netherite_axe", 7}, {"diamond_axe", 6}, {"iron_axe", 5}, {"stone_axe", 4},
		{"golden_axe", 3}, {"wooden_axe", 3},
	};
	for (const auto& w : kWeapons) {
		if (strcmp(name, w.name) == 0) return w.damage;
	}
	return 0.0f;
}

// Mejor arma de la hotbar; -1 si no hay ninguna. A igual dano gana la de la
// mano. Sin `allowTrident` el tridente no cuenta (el KillAura lo usa solo
// cuando el contexto lo pide).
static int AuraBestWeaponSlot(LocalPlayer* lp, bool allowTrident = true) {
	void* container = AcContainer(lp);
	if (!container) return -1;
	int client = AcClientSlot(lp), best = -1;
	float bestScore = 0.0f;
	for (int i = 0; i < kAcHotbarSlots; i++) {
		const char* name = AcItemName(AcItemInSlot(container, i));
		if (!allowTrident && strcmp(name, "trident") == 0) continue;
		float score = P9WeaponScore(name);
		if (score > bestScore || (score == bestScore && score > 0.0f && i == client)) {
			bestScore = score;
			best = i;
		}
	}
	return best;
}

static int AuraTridentSlot(LocalPlayer* lp) {
	void* container = AcContainer(lp);
	if (!container) return -1;
	int client = AcClientSlot(lp);
	if (client >= 0 && client < kAcHotbarSlots && strcmp(AcItemName(AcItemInSlot(container, client)), "trident") == 0) return client;
	for (int i = 0; i < kAcHotbarSlots; i++) {
		if (strcmp(AcItemName(AcItemInSlot(container, i)), "trident") == 0) return i;
	}
	return -1;
}

static float AuraRainLevel(BlockSource* region) {
	uintptr_t dim = 0, weather = 0;
	uint8_t hasWeather = 0;
	float rain = 0.0f;
	if (!region || !ExSafeRead((uintptr_t)region + Ex::kBlockSourceDimension, &dim, 8) || !dim) return 0.0f;
	if (!ExSafeRead(dim + P9::kDimHasWeather, &hasWeather, 1) || !hasWeather) return 0.0f;
	if (!ExSafeRead(dim + P9::kDimWeather, &weather, 8) || !weather) return 0.0f;
	if (!ExSafeRead(weather + P9::kWeatherRain, &rain, 4) || !(rain >= 0.0f && rain <= 1.0f)) return 0.0f;
	return rain;
}

static bool AuraRaining(BlockSource* region) {
	float rain = AuraRainLevel(region);
	// GATYO_PROBE: el nivel de lluvia leido, solo cuando cambia de estado
	static int logged = -1;
	int state = rain > 0.2f ? 1 : 0;
	if (state != logged) {
		logged = state;
		__android_log_print(ANDROID_LOG_INFO, "Savage", "aura: lluvia %.2f (%s)", rain, state ? "llueve" : "sin lluvia");
	}
	return state == 1;
}

// Cielo abierto sobre la cabeza de `eye` (cualquier bloque que no sea aire lo
// tapa). Doble pasada como el original: gruesa de 8 en 8 y, si no encontro
// nada, fina bloque por bloque.
static bool AuraSkyOpen(BlockSource* region, const GaxV3& eye) {
	if (!region) return false;
	int x = (int)floorf(eye.x), y0 = (int)floorf(eye.y) + 1, z = (int)floorf(eye.z);
	for (int y = y0; y <= 320; y += 8) {
		if (!AcIsAir(AcBlockAt(region, x, y, z))) return false;
	}
	for (int y = y0; y <= 320; y++) {
		if (!AcIsAir(AcBlockAt(region, x, y, z))) return false;
	}
	return true;
}

// Agua en los pies o en el cuerpo de `eye`.
static bool AuraInWater(BlockSource* region, const GaxV3& eye) {
	if (!region) return false;
	int x = (int)floorf(eye.x), feet = (int)floorf(eye.y - 1.62f), z = (int)floorf(eye.z);
	for (int dy = 0; dy < 2; dy++) {
		if (strstr(ExBlockName(AcBlockAt(region, x, feet + dy, z)), "water")) return true;
	}
	return false;
}

// Slot que el aura quiere en la mano para pegarle a `target`: tridente si
// llueve sobre el (Rain Mode) o si esta en el agua (Auto Trident), y si no la
// mejor arma cuando hay Switch. -1 = no cambiar. `sky` guarda el ultimo
// escaneo del cielo (se repite cada 10 ticks, como el original); el struct
// vive en gatoaurax_gatyo.h.
static int AuraWantedSlot(LocalPlayer* lp, BlockSource* region, Actor* target, bool rainMode, bool autoTrident,
                          int switchMode, AuraSkyCache& sky) {
	GaxV3 eye = GaxPos(target);
	if (rainMode) {
		if (sky.cooldown > 0) sky.cooldown--;
		else {
			sky.open = AuraSkyOpen(region, eye);
			sky.cooldown = 10;
		}
	}
	int slot = -1;
	if (rainMode && sky.open && AuraRaining(region)) slot = AuraTridentSlot(lp);
	if (slot < 0 && autoTrident && AuraInWater(region, eye)) slot = AuraTridentSlot(lp);
	if (slot < 0 && switchMode > 0) slot = AuraBestWeaponSlot(lp);
	return slot;
}

// KillAura: el arma segun el contexto. Tridente si llueve sobre el rival con
// el cielo abierto (Rain Mode) o si esta en el agua (Auto Trident); si no, la
// mejor espada o hacha. -1 = no cambiar.
static int AuraContextSlot(LocalPlayer* lp, BlockSource* region, Actor* target, bool rainMode, bool autoTrident, AuraSkyCache& sky) {
	int slot = AuraWantedSlot(lp, region, target, rainMode, autoTrident, 0, sky);
	if (slot < 0) slot = AuraBestWeaponSlot(lp, false);
	return slot;
}

// Cambio de slot del aura. El tridente cambia aunque el Switch este en None
// (en PC la lluvia y el agua mandan siempre). Al terminar el ataque se
// devuelve cliente y servidor al slot previo, tambien en modo Normal.
static int AuraSwitchTo(LocalPlayer* lp, int slot, int switchMode) {
	int original = AcClientSlot(lp);
	if (slot < 0 || original < 0 || slot == original) return -1;
	AcSlotsBegin(lp);
	return ExSwitchTo(lp, CI, AC_SW_NORMAL, slot) >= 0 ? original : -1;
}

static void AuraSwitchRestore(LocalPlayer* lp, int original) {
	if (original < 0 || original >= kAcHotbarSlots) return;
	// El ataque nativo puede terminar despues de otros modulos. Su slot
	// previo pertenece a este ataque, no al ultimo AcSlotsBegin global.
	if (AcClientSlot(lp) != original) AcWriteClientSlot(lp, original);
	AcSendMobEquipment(lp, CI, original);
	AcSlotsBegin(lp);
}

// ---------------------------------------------------------------------------
// Utilidades del original
// ---------------------------------------------------------------------------
static void P9WrapRot(float& pitch, float& yaw) {
	while (pitch > 90.f) pitch -= 180.f;
	while (pitch < -90.f) pitch += 180.f;
	while (yaw > 180.f) yaw -= 360.f;
	while (yaw < -180.f) yaw += 360.f;
}

static float P9Wrap180(float a) {
	while (a > 180.f) a -= 360.f;
	while (a < -180.f) a += 360.f;
	return a;
}

// clamp3 del binario: con NaN devuelve lo
static float P9Clamp3(float v, float lo, float hi) {
	float c1 = (lo <= v) ? v : lo;
	return (c1 <= hi) ? c1 : hi;
}

static float P9Median(std::vector<float>& v) {
	std::sort(v.begin(), v.end());
	size_t n = v.size();
	if (n == 0) return 0.f;
	if (n & 1) return v[n / 2];
	return (v[n / 2] + v[n / 2 - 1]) * 0.5f;
}

// wrapA/wrapP del binario: lazos do-while al rango opuesto
static void P9WrapA(float& a) {
	if (a > 180.0f) do { a += -360.0f; } while (a > 180.0f);
	if (-180.0f > a) do { a += 360.0f; } while (-180.0f > a);
}
static void P9WrapP(float& p) {
	if (p > 90.0f) do { p += -180.0f; } while (p > 90.0f);
	if (-90.0f > p) do { p += 180.0f; } while (-90.0f > p);
}

static bool P9CalcAngle(const GaxV3& from, const GaxV3& to, float& pitch, float& yaw) {
	float dx = to.x - from.x, dy = to.y - from.y, dz = to.z - from.z;
	float dist = sqrtf(dx * dx + dy * dy + dz * dz);
	if (dist <= 0.001f) return false;
	pitch = asinf(dy / dist) * -57.295776f;
	yaw = -atan2f(dx, dz) * 57.295776f;
	return true;
}

static int P9HurtTime(Actor* a) {
	if (FakePlayerIsNpc(a)) return FakePlayerHurtTime();
	return ((Mob*)a)->getHurtTime();  // el actor del jugador falso virtual tambien lo tiene en memoria
}

// entityFlag del original (onGround): un bloque no-aire justo bajo los pies.
static BlockSource* g_p9Region = nullptr;
static bool P9OnGround(Actor* a) {
	if (!g_p9Region) return false;
	const GaxBox& box = GaxAABB(a);
	int x = (int)floorf((box.lower.x + box.upper.x) * 0.5f);
	int z = (int)floorf((box.lower.z + box.upper.z) * 0.5f);
	int y = (int)floorf(box.lower.y - 0.05f);
	return !AcIsAir(AcBlockAt(g_p9Region, x, y, z));
}

// ---------------------------------------------------------------------------
// Estado de los modos pesados (uno por modo, se resetea al cambiar de objetivo)
// ---------------------------------------------------------------------------
struct P9AirHvHState {
	std::deque<GaxV3> posRing;
	std::deque<float> yawRing;
	float lastTargetYaw = 0.f;
	float lastTgtPosX = 0.f, lastTgtPosY = 0.f, lastTgtPosZ = 0.f;
	float lastLocalPosX = 0.f, lastLocalPosY = 0.f, lastLocalPosZ = 0.f;
	float lastYawDelta = 0.f;
	int phase = 0;
	float detMult = 0.5f;
	bool extrapolate = true;
	bool detect = true;
	bool limBonus = false;
	float speedMult = 1.0f;
	float limBonusAmt = 0.f;
	float scratchVelX = 0.f;
};

struct P9AdaptiveState {
	std::deque<GaxV3> posRing;
	std::deque<float> yawRing;
	std::deque<uint8_t> hitRing;
	float dynMult = 1.0f;
	Actor* lastTarget = nullptr;
};

struct P9ApexState {
	std::deque<GaxV3> posHist;
	std::deque<float> rotHist;
	std::deque<uint8_t> hitRing;
	float dynMult = 1.0f;
	Actor* lastTarget = nullptr;
	GaxV3 dirAcc = {0.f, 0.f, 0.f};
	size_t maxHistLen = 0;  // no se resetea al cambiar de objetivo
	bool snapDone = false;
	int cntTgtHurt = 0, cntLpHurt = 0;
	uint16_t prevTgtHurt = 0, prevLpHurt = 0;
	float hurtMult = 1.0f;
};

struct P9SpectreState {
	std::deque<GaxV3> posRing;
	std::deque<float> yawRing;
	GaxV3 velEMA = {0.f, 0.f, 0.f};
	float spdEMA = 2.0f;
	float hitRatio = 1.0f;
	std::deque<uint8_t> hitRing;
	Actor* lastTarget = nullptr;
	bool firstTickDone = false;
	int myHitStreak = 0, targetHitStreak = 0;
	uint16_t lastTargetHurtTime = 0, lastMyHurtTime = 0;
	float reachMult = 1.0f;
	float yawRateEMA = 0.f, yawAccelEMA = 0.f;
};

struct P9OscAxis {
	float pos = 0.f, f1 = 0.f, f2 = 0.f;
	float w0 = 100.f, w1 = 100.f, w2 = 100.f;
};

struct P9AegisState {
	P9OscAxis rx, ry, rz;
	Actor* lastTarget = nullptr;
	std::deque<GaxV3> posRing;
	float latRing[32] = {};
	int latHead = 0, latCount = 0;
	float lastTargetYaw = 0.f;
	int hurtCountA = 0, hurtCountB = 0;
	uint16_t prevHurtT = 0, prevHurtLp = 0;
	float mult = 1.0f;
	std::deque<uint8_t> hitRing;
	float hitFactor = 1.0f;
};

static GaxRot g_p9Rot = {0.f, 0.f};  // rotOut {pitch, yaw}
static GaxRot g_p9Ctx = {0.f, 0.f};  // rotCtx: el rotCache del cliente en el original
static std::map<Actor*, float> g_p9FsYaw;
static P9AirHvHState g_p9Air;
static P9AdaptiveState g_p9Adaptive;
static P9ApexState g_p9Apex;
static P9SpectreState g_p9Spectre;
static P9AegisState g_p9Aegis;
static bool g_p9HasTargets = false;
static int g_p9TickCtr = 0;
static AuraSkyCache g_p9Sky;
// copia para el Target Visualize: el Actor* puede morir antes del frame
static GaxBox g_p9TvBox;
static bool g_p9TvValid = false;

static void P9ResetModes() {
	g_p9FsYaw.clear();
	g_p9Air = P9AirHvHState();
	g_p9Adaptive = P9AdaptiveState();
	g_p9Apex = P9ApexState();
	g_p9Spectre = P9SpectreState();
	g_p9Aegis = P9AegisState();
}

static void P9ResetState(LocalPlayer* lp) {
	g_p9TickCtr = 0;
	g_p9HasTargets = false;
	g_p9TvValid = false;
	g_p9Sky = AuraSkyCache();
	P9ResetModes();
	if (lp && lp->getRotation()) {
		vec2_t* rot = lp->getRotation();
		g_p9Rot = {rot->x, rot->y};  // seed = rotacion actual
		g_p9Ctx = g_p9Rot;
	}
}

// ---------------------------------------------------------------------------
// FrontStrafe (modo 3)
// ---------------------------------------------------------------------------
static void P9FrontStrafe(Actor* tgt, LocalPlayer* lp) {
	GaxV3 myPos = GaxPos(lp), tPos = GaxPos(tgt), tVel = GaxVel(tgt);
	GaxV3 d = {tPos.x - myPos.x, tPos.y - myPos.y, tPos.z - myPos.z};
	float dist = sqrtf(d.x * d.x + d.y * d.y + d.z * d.z);
	float speed = sqrtf(tVel.x * tVel.x + tVel.z * tVel.z);
	const float REACH = 3.0f;
	float pitch = g_p9Rot.x, yaw = g_p9Rot.y;

	if (dist <= REACH) {
		if (GaxKey(kGaxKeyW) || GaxKey(kGaxKeyA) || GaxKey(kGaxKeyS) || GaxKey(kGaxKeyD)) {
			// moviendose: orbita temporal alrededor del objetivo
			float t = (float)GaxClock() * 3.0f;
			const float R = 0.9f;
			float ox = cosf(t) * R + (tPos.x - myPos.x);
			float oz = sinf(t) * R + (tPos.z - myPos.z);
			float dist2 = sqrtf(ox * ox + d.y * d.y + oz * oz);
			if (dist2 > 0.001f) {
				pitch = asinf(d.y / dist2) * -57.295776f;
				yaw = -atan2f(ox, oz) * 57.295776f;
			}
		} else {
			// quieto: un bloque delante de yawNow + delta
			float yawNow = g_p9Ctx.y;
			auto it = g_p9FsYaw.find(tgt);
			float yawPrev = it != g_p9FsYaw.end() ? it->second : yawNow;
			float phase = P9Wrap180(yawNow - yawPrev);
			phase = (phase * 1.0f + yawNow) * 0.0174533f;
			float px = tPos.x - sinf(phase) - myPos.x;
			float pz = tPos.z + cosf(phase) - myPos.z;
			float dist2 = sqrtf(px * px + d.y * d.y + pz * pz);
			if (dist2 > 0.001f) {
				pitch = asinf(d.y / dist2) * -57.295776f;
				yaw = -atan2f(px, pz) * 57.295776f;
			}
		}
	} else {
		// lejos: prediccion lineal con lead proporcional a la distancia
		bool done = false;
		if (speed > 0.1f) {
			float dot = (d.x / dist) * tVel.x + (d.y / dist) * tVel.y + (d.z / dist) * tVel.z;
			if (dot > 0.f) {
				const float K = 0.125f, LEAD_X = 2.5f;  // lead extra solo en X, como el binario
				GaxV3 p = {tPos.x + tVel.x * (dist * K) + tVel.x * LEAD_X, tPos.y, tPos.z + tVel.z * (dist * K)};
				if (P9CalcAngle(myPos, p, pitch, yaw)) P9WrapRot(pitch, yaw);
				done = true;
			}
		}
		if (!done && P9CalcAngle(myPos, tPos, pitch, yaw)) P9WrapRot(pitch, yaw);
	}
	P9WrapRot(pitch, yaw);
	g_p9Rot = {pitch, yaw};
	g_p9Ctx = g_p9Rot;
	if (g_p9FsYaw.size() > 64) g_p9FsYaw.clear();  // el original nunca lo limpia
	g_p9FsYaw[tgt] = g_p9Rot.y;
}

// ---------------------------------------------------------------------------
// AirHvH Pro (modo 4): unico consumidor del Vertical Offset
// ---------------------------------------------------------------------------
static float P9AirYawDeltaVariance(P9AirHvHState& st) {
	if (st.yawRing.size() < 3) return 999.0f;
	std::vector<float> d;
	for (size_t i = 1; i < st.yawRing.size(); i++) {
		float delta = st.yawRing[i] - st.yawRing[i - 1];
		if (delta > 180.0f) delta += -360.0f;
		if (delta < -180.0f) delta += 360.0f;
		d.push_back(delta);
	}
	float n = (float)d.size(), mean = 0.f, var = 0.f;
	for (float v : d) mean += v;
	mean /= n;
	for (float v : d) var += (v - mean) * (v - mean);
	return var / n;
}

static int P9AirCountReversals(P9AirHvHState& st) {
	if (st.posRing.size() < 4) return 0;
	int reversals = 0;
	float state = 0.0f;
	for (size_t i = 0; i + 2 < st.posRing.size(); i++) {
		const GaxV3 &p0 = st.posRing[i], &p1 = st.posRing[i + 1], &p2 = st.posRing[i + 2];
		float acc = ((p2.z - p1.z) - (p1.z - p0.z)) + ((p2.x - p1.x) - (p1.x - p0.x));
		if (state != 0.0f && acc * state < 0.0f) reversals++;
		if (acc != 0.0f) state = (acc > 0.0f) ? 1.0f : -1.0f;  // acc == 0 no cambia el estado
	}
	return reversals;
}

static float P9AirAccelVariance(P9AirHvHState& st) {
	if (st.posRing.size() < 4) return 0.0f;
	std::vector<float> mags;
	for (size_t i = 2; i < st.posRing.size(); i++) {
		const GaxV3 &p2 = st.posRing[i], &p1 = st.posRing[i - 1], &p0 = st.posRing[i - 2];
		double d2x = (p2.x - p1.x) - (p1.x - p0.x);
		double d2y = (p2.y - p1.y) - (p1.y - p0.y);
		double d2z = (p2.z - p1.z) - (p1.z - p0.z);
		mags.push_back((float)sqrt(d2y * d2y + d2x * d2x + d2z * d2z));
	}
	float n = (float)mags.size(), mean = 0.f, var = 0.f;
	for (float v : mags) mean += v;
	mean /= n;
	for (float v : mags) var += (v - mean) * (v - mean);
	return var / n;
}

static void P9AirHvHPro(Actor* tgt, LocalPlayer* lp) {
	P9AirHvHState& m = g_p9Air;
	GaxV3 tPos = GaxPos(tgt), tVel = GaxVel(tgt), lPos = GaxPos(lp), lVel = GaxVel(lp);
	float tYaw = GaxYaw(tgt);

	m.posRing.push_back(tPos);
	m.yawRing.push_back(tYaw);
	if (m.posRing.size() > 10) m.posRing.pop_front();
	if (m.yawRing.size() > 10) m.yawRing.pop_front();

	float vX = tVel.x, vY = tVel.y, vZ = tVel.z;
	m.scratchVelX = vX;
	float accelX = 0.f, accelY = 0.f, accelZ = 0.f;
	float d3X = 0.f, d3Y = 0.f, d3Z = 0.f;
	size_t n = m.posRing.size();
	if (m.extrapolate && n >= 3) {
		const GaxV3 &p1 = m.posRing[n - 1], &p2 = m.posRing[n - 2], &p3 = m.posRing[n - 3];
		vX = p1.x - p2.x; vY = p1.y - p2.y; vZ = p1.z - p2.z;
		m.scratchVelX = vX;
		accelX = vX - (p2.x - p3.x);
		accelY = vY - (p2.y - p3.y);
		accelZ = vZ - (p2.z - p3.z);
		if (n >= 4) {
			const GaxV3& p4 = m.posRing[n - 4];
			d3X = accelX - ((p2.x - p3.x) - (p3.x - p4.x));
			d3Y = accelY - ((p2.y - p3.y) - (p3.y - p4.y));
			d3Z = accelZ - ((p2.z - p3.z) - (p3.z - p4.z));
		}
	}
	if (m.yawRing.size() >= 2) {
		float d = m.yawRing[m.yawRing.size() - 1] - m.yawRing[m.yawRing.size() - 2];
		if (d > 180.0f) d += -360.0f;
		if (d < -180.0f) d += 360.0f;
		m.lastYawDelta = d;
	}

	// deteccion de fase
	int phase = 0;
	float detMult = 0.5f;
	if (m.detect) {
		if (fabsf(m.lastYawDelta) > 5.0f && 3.0f > P9AirYawDeltaVariance(m)) {
			detMult = 0.9f;
			phase = 1 + (m.lastYawDelta <= 0.0f ? 1 : 0);
		}
		if (P9AirCountReversals(m) >= 3 && phase == 0) {
			detMult = 0.8f;
			phase = 3;
		}
		float hspd = sqrtf(vX * vX + vZ * vZ);
		if (fabsf(vY) > 0.7f * hspd) {
			detMult = 0.85f;
			phase = 1 + (0.0f <= vY ? 1 : 0);
		}
		if (P9AirAccelVariance(m) > 2.0f) {
			detMult = 0.6f;
			phase = 6;
		}
	}
	m.phase = phase;
	m.detMult = detMult;

	float speed = (float)sqrt((double)vY * vY + (double)vX * vX + (double)vZ * vZ);
	float accelMag = (float)sqrt((double)accelY * accelY + (double)accelX * accelX + (double)accelZ * accelZ);
	speed = (speed * 0.5f) + (speed * 0.5f);  // no-op del binario
	speed += 3.0f;
	if (accelMag > 0.5f) speed *= 0.8f;
	float fPhase;
	switch (phase) {
		case 0: fPhase = 1.2f; break;
		case 3: fPhase = 0.7f; break;
		case 4: case 5: fPhase = 0.9f; break;
		case 6: fPhase = 0.5f; break;
		default: fPhase = 1.0f; break;
	}
	float lim = detMult * m.speedMult * (speed * fPhase);
	if (m.limBonus) lim += m.limBonusAmt / 50.0f;
	float mm = (1.0f <= lim) ? lim : 1.0f;
	mm = (mm <= 10.0f) ? mm : 10.0f;

	float predY = (vY * 0.0f) + tPos.y;
	float predZ = (vZ * 0.0f) + tPos.z;
	float predX = (mm * m.scratchVelX) + tPos.x;
	if (m.extrapolate) {
		float t1 = ((mm * (1.0f / 6.0f)) * mm) * mm;
		float t2 = (mm * 0.5f) * mm;
		predX = (predX + accelX * t2) + d3X * t1;
		predY = ((predY + accelZ * 0.0f) + d3Z * 0.0f) + accelY * 0.0f;
		predZ = (accelY * 0.0f + predZ) + d3Y * 0.0f;
	}
	if (phase == 4) predY -= 0.5f;
	else if (phase == 5) predY += 0.5f;
	else if (phase == 1 || phase == 2) {
		float ang = atan2f(predZ - m.lastTgtPosZ, predX - m.lastTgtPosX);
		ang = (phase == 1) ? ang + 0.3f : ang - 0.3f;
		predX += 0.5f * cosf(ang);
		predZ += 0.5f * sinf(ang);
	}
	predY += p9VertOffset;

	predX -= lPos.x + ((mm * 0.3f) * lVel.x);
	predY -= lPos.y + (lVel.y * 0.0f);
	predZ -= lPos.z + (lVel.z * 0.0f);

	float dist = (float)sqrt((double)predY * predY + (double)predX * predX + (double)predZ * predZ);
	float pitch = asinf(predY / dist) * -57.29578f;
	float yaw = -atan2f(predX, predZ) * 57.29578f;
	P9WrapP(pitch);
	P9WrapA(yaw);

	g_p9Rot = {pitch, yaw};
	g_p9Ctx = g_p9Rot;
	m.lastTgtPosX = tPos.x; m.lastTgtPosY = tPos.y; m.lastTgtPosZ = tPos.z;
	m.lastLocalPosX = lPos.x; m.lastLocalPosY = lPos.y; m.lastLocalPosZ = lPos.z;
	m.lastTargetYaw = tYaw;
}

// ---------------------------------------------------------------------------
// Adaptive (modo 5)
// ---------------------------------------------------------------------------
// Media exponencial ponderada; solo X sobrevive (Y/Z por 0 en el binario)
static GaxV3 P9WeightedAvgX(float alpha, const std::vector<GaxV3>& v) {
	size_t n = v.size();
	float base = 1.0f - alpha;
	float sumX = 0.f, sumY = 0.f, sumZ = 0.f, wsum = 0.f;
	for (size_t i = 0; i < n; i++) {
		float w = powf(base, (float)(n - 1 - i));
		wsum += w;
		sumX += w * v[i].x;
		sumY += w * v[i].y * 0.0f;
		sumZ += w * v[i].z * 0.0f;
	}
	if (wsum > 0.0f) return {sumX / wsum, sumY * 0.0f, sumZ * 0.0f};
	return {sumX, sumY, sumZ};
}

static std::vector<GaxV3> P9Deltas(const std::vector<GaxV3>& v) {
	std::vector<GaxV3> out;
	for (size_t i = 1; i < v.size(); i++) out.push_back({v[i].x - v[i - 1].x, v[i].y - v[i - 1].y, v[i].z - v[i - 1].z});
	return out;
}

// 3 liquido bajo el jugador, 2 alguno en el aire, 1 lejos (>= 4), 0 cerca
static int P9AdaptiveClassify(LocalPlayer* lp, Actor* tgt) {
	GaxV3 p = GaxPos(lp);
	if (g_p9Region && strstr(ExBlockName(AcBlockAt(g_p9Region, (int)p.x, (int)p.y, (int)p.z)), "water")) return 3;
	if (!P9OnGround(lp) || !P9OnGround(tgt)) return 2;
	GaxV3 c = GaxPos(tgt);
	double d0 = p.y - c.y, d1 = p.x - c.x, d2 = p.z - c.z;
	float dist = (float)sqrt(d0 * d0 + d1 * d1 + d2 * d2);
	return dist >= 4.0f ? 1 : 0;
}

static void P9AdaptiveOffsets(P9AdaptiveState& st, GaxV3& oVel, GaxV3& oAcc, GaxV3& oJerk, float& oYawVel) {
	oVel = oAcc = oJerk = {0.f, 0.f, 0.f};
	oYawVel = 0.0f;
	if (st.posRing.size() < 2) return;  // sin posiciones tampoco mira el yaw
	std::vector<GaxV3> pos(st.posRing.begin(), st.posRing.end());
	std::vector<GaxV3> vels = P9Deltas(pos);
	oVel = P9WeightedAvgX(0.3f, vels);
	if (vels.size() >= 2) {
		std::vector<GaxV3> accs = P9Deltas(vels);
		oAcc = P9WeightedAvgX(0.3f, accs);
		if (accs.size() >= 2) oJerk = P9WeightedAvgX(0.3f, P9Deltas(accs));
	}
	if (st.yawRing.size() >= 2) {
		std::vector<float> dy;
		for (size_t i = 1; i < st.yawRing.size(); i++) {
			float d = st.yawRing[i] - st.yawRing[i - 1];
			if (d > 180.0f) d -= 360.0f;
			if (d < -180.0f) d += 360.0f;
			dy.push_back(d);
		}
		float acc = 0.f, wsum = 0.f;
		for (size_t i = 0; i < dy.size(); i++) {
			float w = powf(0.6f, (float)(dy.size() - 1 - i));
			acc += w * dy[i];
			wsum += w;
		}
		oYawVel = wsum > 0.0f ? acc / wsum : acc;
	}
}

static void P9PredictTarget(P9AdaptiveState& st, GaxV3& out, const GaxV3& tp, const GaxV3& vel, const GaxV3& acc,
                            const GaxV3& jerk, float L, int cls, float yawVel, float curYaw) {
	float t1 = (L * 0.5f) * L * acc.x;
	out.x = vel.x * L + t1;  // sin tp.x: quirk del binario
	out.y = tp.y + vel.y * 0.0f + acc.y * 0.0f;
	out.z = tp.z + vel.z * 0.0f + acc.z * 0.0f;
	if (cls == 2) {
		out.x += ((L * (1.0f / 6.0f)) * L) * L * jerk.x;
		out.z += jerk.z * 0.0f;
		out.y += jerk.y * 0.0f;
		if (fabsf(yawVel) > 6.0f && st.yawRing.size() >= 5) {
			size_t n = st.yawRing.size();
			float sum = 0.0f;
			for (size_t i = 1; i < n; i++) {
				float d = st.yawRing[i] - st.yawRing[i - 1];
				if (d > 180.0f) d += -360.0f;
				if (d < -180.0f) d += 360.0f;
				d -= yawVel;
				sum += d * d;
			}
			if (sum / (float)(n - 1) < 5.0f) {
				float rad = (curYaw + (L * yawVel) * 0.5f) * 0.0174532924f;
				float hs = sqrtf(vel.z * vel.z + vel.x * vel.x) * 0.35f;
				out.x += cosf(rad) * hs;
				out.z += sinf(rad) * hs;
			}
		}
		if (fabsf(vel.y) > 0.7f * sqrtf(vel.x * vel.x + vel.z * vel.z)) out.y += (vel.y > 0.0f) ? 0.4f : -0.4f;
	} else if (cls == 0) {
		if (fabsf(yawVel) > 5.0f) {
			float t = 1.0f / (fabsf(yawVel) / 15.0f + 1.0f);
			out.x = tp.x + (out.x - tp.x) * t;
			out.z = tp.z + (out.z - tp.z) * t;
		}
	} else if (cls == 3) {
		out.x = tp.x + 0.6f * (out.x - tp.x);
		out.y = tp.y + 0.0f * (out.y - tp.y);
		out.z = tp.z + 0.0f * (out.z - tp.z);
	}
}

static int P9HitRatioCount(const std::deque<uint8_t>& ring) {
	int hits = 0;
	for (uint8_t v : ring) if (v != 0) hits++;
	return hits;
}

static void P9Adaptive(Actor* tgt, LocalPlayer* lp) {
	P9AdaptiveState& ka = g_p9Adaptive;
	GaxV3 lmPos = GaxPos(lp), lmVel = GaxVel(lp), tmPos = GaxPos(tgt), tmVel = GaxVel(tgt);
	float tgtYaw = GaxYaw(tgt);

	if (tgt != ka.lastTarget) {
		ka.posRing.clear();
		ka.yawRing.clear();
		ka.hitRing.clear();
		ka.dynMult = 1.0f;
		ka.lastTarget = tgt;
	}
	ka.posRing.push_back(tmPos);
	ka.yawRing.push_back(tgtYaw);
	if (ka.posRing.size() > 15) ka.posRing.pop_front();
	if (ka.yawRing.size() > 15) ka.yawRing.pop_front();

	int cls = P9AdaptiveClassify(lp, tgt);
	GaxV3 vel, acc, jerk;
	float yawVel = 0.0f;
	P9AdaptiveOffsets(ka, vel, acc, jerk, yawVel);

	double dMy = tmVel.y - lmVel.y, dMx = tmVel.x - lmVel.x, dMz = tmVel.z - lmVel.z;
	float motDist = (float)sqrt(dMy * dMy + dMx * dMx + dMz * dMz);
	float accMag = (float)sqrt((double)acc.y * acc.y + (double)acc.x * acc.x + (double)acc.z * acc.z);

	float clsFactor;
	if (cls == 0) clsFactor = 1.5f;
	else if (cls == 1) {
		double a = lmPos.y - tmPos.y, b = lmPos.x - tmPos.x, c = lmPos.z - tmPos.z;
		clsFactor = (float)sqrt(a * a + b * b + c * c) * 0.1f + 2.5f;
	}
	else if (cls == 2) clsFactor = 3.5f;
	else if (cls == 3) clsFactor = 1.0f;
	else clsFactor = 2.0f;

	float w = fminf(0.4f * motDist, 2.0f);
	w = (w + 1.0f) * clsFactor;
	w = w * (1.0f / (accMag * 1.5f + 1.0f));
	w = w * ka.dynMult;
	float L = (w > 8.0f) ? 8.0f : ((w >= 0.5f) ? w : 0.5f);

	float curX = lmPos.x + (L * 0.2f) * lmVel.x;
	float curY = lmPos.y + 0.0f * lmVel.y;
	float curZ = lmPos.z + 0.0f * lmVel.z;

	GaxV3 pred;
	P9PredictTarget(ka, pred, tmPos, vel, acc, jerk, L, cls, yawVel, tgtYaw);

	float dx = pred.x - curX, dy = pred.y - curY, dz = pred.z - curZ;
	float dist = (float)sqrt((double)dy * dy + (double)dx * dx + (double)dz * dz);
	float pitch = asinf(dy / dist) * -57.29578f;
	P9WrapP(pitch);
	float yaw = -atan2f(dx, dz) * 57.29578f;
	P9WrapA(yaw);

	float lpPitch = g_p9Ctx.x, lpYaw = g_p9Ctx.y;
	float yawDelta = yaw - lpYaw;
	if (yawDelta > 180.0f) yawDelta += -360.0f;
	if (yawDelta < -180.0f) yawDelta += 360.0f;
	float pitchDelta = pitch - lpPitch;
	float angDist = sqrtf(pitchDelta * pitchDelta + yawDelta * yawDelta);
	float turn = (angDist > 30.0f) ? 0.95f : ((angDist > 10.0f) ? 0.8f : 0.55f);
	float factor = cls == 0 ? fmaxf(0.85f, turn) : (cls == 2 ? fmaxf(0.90f, turn) : turn);

	g_p9Rot = {lpPitch + pitchDelta * factor, lpYaw + yawDelta * factor};
	g_p9Ctx = g_p9Rot;

	uint16_t hurtTime = (uint16_t)P9HurtTime(tgt);
	if ((uint16_t)(hurtTime - 1) <= 1) ka.hitRing.push_back(1);
	if (ka.hitRing.size() > 30) ka.hitRing.pop_front();
	if (ka.hitRing.size() >= 5) ka.dynMult = ((float)P9HitRatioCount(ka.hitRing) / (float)ka.hitRing.size()) * 0.8f + 0.6f;
}

// ---------------------------------------------------------------------------
// Apex (modo 6)
// ---------------------------------------------------------------------------
static void P9ApexPredict(P9ApexState& st, GaxV3& outVel, GaxV3& outAcc, GaxV3& outJerk, float& outAngVel) {
	outAngVel = 0.0f;
	outVel = outAcc = outJerk = {0.f, 0.f, 0.f};
	if (st.posHist.size() >= 2) {
		std::vector<GaxV3> pos(st.posHist.begin(), st.posHist.end());
		std::vector<GaxV3> d1 = P9Deltas(pos);
		outVel = P9WeightedAvgX(0.35f, d1);
		if (d1.size() >= 2) {
			std::vector<GaxV3> d2 = P9Deltas(d1);
			outAcc = P9WeightedAvgX(0.35f, d2);
			if (d2.size() >= 2) {
				std::vector<GaxV3> d3 = P9Deltas(d2);
				float sumX = 0.f, sumW = 0.f;
				for (size_t j = 0; j < d3.size(); j++) {
					float wj = powf(0.75f, (float)(d3.size() - j - 1));
					sumW += wj;
					sumX += wj * d3[j].x;
				}
				outJerk = {sumW > 0.0f ? (1.0f / sumW) * sumX : sumX, 0.0f, 0.0f};
			}
		}
	}
	if (st.rotHist.size() >= 2) {
		std::vector<float> dr;
		for (size_t i = 1; i < st.rotHist.size(); i++) {
			float d = st.rotHist[i] - st.rotHist[i - 1];
			if (d > 180.0f) d -= 360.0f;
			if (d < -180.0f) d += 360.0f;
			dr.push_back(d);
		}
		float accv = 0.f, sumW = 0.0f;
		for (size_t j = 0; j < dr.size(); j++) {
			float wj = powf(0.65f, (float)(dr.size() - j - 1));
			accv += wj * dr[j];
			sumW += wj;
		}
		outAngVel = sumW > 0.0f ? accv / sumW : accv;
	}
}

// 3 iteraciones de Newton para el tiempo de intercepcion (C = (Cx, 0, 0))
static float P9ApexBlend(const GaxV3& A, const GaxV3& B, const GaxV3& C) {
	float lenB = (float)sqrt((double)B.x * B.x + (double)B.y * B.y + (double)B.z * B.z);
	float lenA = (float)sqrt((double)A.x * A.x + (double)A.y * A.y + (double)A.z * A.z);
	float ratio = (lenB > 0.5f) ? (lenA / lenB) : (lenA + lenA);
	float k = P9Clamp3(ratio, 0.5f, 15.0f);
	for (int it = 0; it < 3; it++) {
		k = P9Clamp3(k, 0.5f, 15.0f);
		float Bx = B.x + k * C.x;
		float denom = Bx * Bx + B.y * B.y + B.z * B.z;
		if (fabsf(denom) > 0.001f) {
			float g = ((0.5f * k * k) * C.x + (A.x + k * B.x)) * Bx;
			g = (g + A.y * B.y) + A.z * B.z;
			k = k - g / denom;
		}
	}
	return P9Clamp3(k, 0.5f, 15.0f);
}

// EMA 0.8/0.2 de la direccion del objetivo
static GaxV3 P9PredictAimPoint(P9ApexState& st, Actor* target) {
	GaxV3 v = GaxVel(target);
	size_t n = st.posHist.size();
	if (n < 2) return v;
	const GaxV3 &last = st.posHist[n - 1], &prev = st.posHist[n - 2];
	float dx1 = last.x - prev.x, dy1 = last.y - prev.y, dz1 = last.z - prev.z;
	float dist1 = (float)sqrt((double)dy1 * dy1 + (double)dx1 * dx1 + (double)dz1 * dz1);
	double ex = v.x - dx1, ey = v.y - dy1, ez = v.z - dz1;
	float dist2 = (float)sqrt(ey * ey + ex * ex + ez * ez);
	float distV = (float)sqrt((double)v.y * v.y + (double)v.x * v.x + (double)v.z * v.z);
	float den = fmaxf((0.01f <= dist1) ? dist1 : 0.01f, distV);
	float t = fminf(1.0f, dist2 / den);
	float blendK = (1.0f - t) * 0.7f;
	st.dirAcc = {
		(dx1 + (v.x - dx1) * blendK) * 0.8f + st.dirAcc.x * 0.2f,
		(dy1 + (v.y - dy1) * blendK) * 0.8f + st.dirAcc.y * 0.2f,
		(dz1 + (v.z - dz1) * blendK) * 0.8f + st.dirAcc.z * 0.2f,
	};
	return st.dirAcc;
}

static void P9Apex(Actor* tgt, LocalPlayer* lp) {
	P9ApexState& m = g_p9Apex;
	GaxV3 tPos = GaxPos(tgt), tVel = GaxVel(tgt), lPos = GaxPos(lp), lVel = GaxVel(lp);
	float lpX = lPos.x, lpY = lPos.y, lpZ = lPos.z;
	float eyeY = lpY + 1.62f;  // el original suma el ojo sobre una posicion que ya es de los ojos
	float tgtX = tPos.x, tgtY = tPos.y, tgtZ = tPos.z;
	float tgtYaw = GaxYaw(tgt);

	uint16_t tHurt = (uint16_t)P9HurtTime(tgt);
	uint16_t lHurt = (uint16_t)lp->getHurtTime();
	if (tHurt > 0 && m.prevTgtHurt == 0) { m.cntTgtHurt++; m.cntLpHurt = 0; }
	if (lHurt > 0 && m.prevLpHurt == 0) { m.cntLpHurt++; m.cntTgtHurt = 0; }
	m.prevTgtHurt = tHurt;
	m.prevLpHurt = lHurt;
	if (m.cntTgtHurt >= 2) m.hurtMult = 1.0f + fminf(0.3f, (float)m.cntTgtHurt * 0.08f);
	else if (m.cntLpHurt >= 2) m.hurtMult = 1.0f - fminf(0.35f, (float)m.cntLpHurt * 0.1f);
	else m.hurtMult = 1.0f;

	if (tgt != m.lastTarget) {
		m.posHist.clear();
		m.rotHist.clear();
		m.hitRing.clear();
		m.dynMult = 1.0f;
		m.dirAcc = {0.f, 0.f, 0.f};
		m.snapDone = false;
		m.cntTgtHurt = m.cntLpHurt = 0;
		m.prevTgtHurt = m.prevLpHurt = 0;
		m.hurtMult = 1.0f;  // pisa el recien escrito, como el binario
		m.lastTarget = tgt;
	}

	// muestra del tick, recortada con el largo del tick anterior
	m.posHist.push_back({tgtX, tgtY, tgtZ});
	m.rotHist.push_back(tgtYaw);
	while (m.posHist.size() > m.maxHistLen) m.posHist.pop_front();
	while (m.rotHist.size() > m.maxHistLen) m.rotHist.pop_front();

	double dvx = tVel.x - lVel.x, dvy = tVel.y - lVel.y, dvz = tVel.z - lVel.z;
	float relSpeed = (float)sqrt(dvy * dvy + dvx * dvx + dvz * dvz);
	m.maxHistLen = (relSpeed > 1.5f) ? 8 : ((relSpeed > 0.5f) ? 12 : 18);

	GaxV3 predHead = P9PredictAimPoint(m, tgt);
	GaxV3 vel, acc, jerk;
	float angVel = 0.0f;
	P9ApexPredict(m, vel, acc, jerk, angVel);

	GaxV3 A = {tgtX - lpX, tgtY - lpY, tgtZ - lpZ};
	GaxV3 B = {predHead.x - lVel.x, predHead.y - lVel.y, predHead.z - lVel.z};
	float k = P9ApexBlend(A, B, acc) * ((0.3f * m.dynMult) + 0.7f);
	k = k * m.hurtMult;
	float k2 = P9Clamp3(k, 0.5f, 15.0f);

	float Px = tgtX + k2 * predHead.x + (0.5f * k2 * k2) * acc.x;
	float Py = tgtY + k2 * predHead.y;
	float Pz = tgtZ + k2 * predHead.z;
	if (!P9OnGround(tgt)) {
		Px += jerk.x * ((k2 * 0.16666667f) * k2 * k2);
		Py = Py - (k2 * 0.04f) * k2;  // caida: 0.5 g por tick^2
		if (fabsf(angVel) > 6.0f && m.rotHist.size() >= 5) {
			float sum = 0.0f;
			for (size_t i = 1; i < m.rotHist.size(); i++) {
				float d = m.rotHist[i] - m.rotHist[i - 1];
				if (d > 180.0f) d += -360.0f;
				if (d < -180.0f) d += 360.0f;
				d -= angVel;
				sum += d * d;
			}
			if (sum / (float)(m.rotHist.size() - 1) < 5.0f) {
				float a = (tgtYaw + k2 * angVel * 0.5f) * 0.0174532924f;
				float r = 0.3f * sqrtf(predHead.x * predHead.x + predHead.z * predHead.z);
				Px += cosf(a) * r;
				Pz += sinf(a) * r;
			}
		}
	}

	const GaxBox& tbb = GaxAABB(tgt);
	float halfW = (tbb.upper.x - tbb.lower.x) * 0.5f;
	float halfD = (tbb.upper.z - tbb.lower.z) * 0.5f;
	float bbH = tbb.upper.y - tbb.lower.y;
	float Lx = lpX + k2 * 0.3f * lVel.x;
	float ax = P9Clamp3(Lx, Px - halfW, Px + halfW), dx = ax - Lx;
	float ay = P9Clamp3(eyeY, Py, Py + bbH - 0.15f), dy = ay - eyeY;
	float az = P9Clamp3(lpZ, Pz - halfD, Pz + halfD), dz = az - lpZ;
	float dist = (float)sqrt((double)dy * dy + (double)dx * dx + (double)dz * dz);
	float pitch = asinf(dy / dist) * -57.29578f;
	float yaw = -atan2f(dx, dz) * 57.29578f;
	P9WrapP(pitch);
	P9WrapA(yaw);

	if (std::isnan(pitch) || std::isnan(yaw)) {
		// a la posicion actual del objetivo
		float fdx = tgtX - lpX, fdy = tgtY - eyeY, fdz = tgtZ - lpZ;
		float fdist = (float)sqrt((double)fdy * fdy + (double)fdx * fdx + (double)fdz * fdz);
		pitch = asinf(fdy / fdist) * -57.29578f;
		yaw = -atan2f(fdx, fdz) * 57.29578f;
		P9WrapP(pitch);
		P9WrapA(yaw);
		if (std::isnan(pitch) || std::isnan(yaw)) return;
	}

	float curPitch = g_p9Ctx.x, curYaw = g_p9Ctx.y;
	float pitchDelta = pitch - curPitch;
	float yawDelta = yaw - curYaw;
	if (yawDelta > 180.0f) yawDelta += -360.0f;
	if (yawDelta < -180.0f) yawDelta += 360.0f;
	float angDist = sqrtf(pitchDelta * pitchDelta + yawDelta * yawDelta);
	float base;
	if (!m.snapDone || angDist > 45.0f) {
		m.snapDone = true;
		base = 1.0f;
	}
	else if (angDist > 15.0f) base = 0.92f;
	else if (angDist > 5.0f) base = 0.8f;
	else base = 0.65f;
	float factor = base * ((m.dynMult * 0.15f) + 0.85f);
	if (m.cntLpHurt >= 3) factor = fmaxf(0.93f, factor);
	factor = P9Clamp3(factor, 0.5f, 1.0f);

	g_p9Rot = {curPitch + factor * pitchDelta, curYaw + factor * yawDelta};
	g_p9Ctx = g_p9Rot;

	uint16_t ht = (uint16_t)P9HurtTime(tgt);
	if ((uint16_t)(ht - 1) <= 1) m.hitRing.push_back(1);
	if (m.hitRing.size() > 30) m.hitRing.pop_front();
	if (m.hitRing.size() >= 5) m.dynMult = ((float)P9HitRatioCount(m.hitRing) / (float)m.hitRing.size()) * 0.8f + 0.6f;
}

// ---------------------------------------------------------------------------
// Spectre (modo 7): mediana + MAD*1.4826 por componente
// ---------------------------------------------------------------------------
static void P9Spectre(Actor* tgt, LocalPlayer* lp) {
	P9SpectreState& st = g_p9Spectre;
	GaxV3 Pmy = GaxPos(lp), Qmy = GaxVel(lp), Pt = GaxPos(tgt), Qt = GaxVel(tgt);
	float eyeY = Pmy.y + 1.62f;
	float tYaw = GaxYaw(tgt);
	uint16_t tHurt = (uint16_t)P9HurtTime(tgt);
	uint16_t mHurt = (uint16_t)lp->getHurtTime();

	if (tHurt > 0 && st.lastTargetHurtTime == 0) { st.myHitStreak++; st.targetHitStreak = 0; }
	if (mHurt > 0 && st.lastMyHurtTime == 0) { st.targetHitStreak++; st.myHitStreak = 0; }
	st.lastTargetHurtTime = tHurt;
	st.lastMyHurtTime = mHurt;
	if (st.myHitStreak >= 2) st.reachMult = 1.0f + fminf(0.3f, (float)st.myHitStreak * 0.08f);
	else if (st.targetHitStreak >= 2) st.reachMult = 1.0f - fminf(0.35f, (float)st.targetHitStreak * 0.1f);
	else st.reachMult = 1.0f;

	if (tgt != st.lastTarget) {
		st.posRing.clear();
		st.yawRing.clear();
		st.velEMA = {0.f, 0.f, 0.f};
		st.spdEMA = 2.0f;
		st.hitRatio = 1.0f;
		st.hitRing.clear();
		st.firstTickDone = false;
		st.myHitStreak = st.targetHitStreak = 0;
		st.lastTargetHurtTime = 0;
		st.reachMult = 1.0f;
		st.yawRateEMA = st.yawAccelEMA = 0.0f;
		st.lastTarget = tgt;
	}
	st.posRing.push_back(Pt);
	st.yawRing.push_back(tYaw);
	if (st.posRing.size() > 16) st.posRing.pop_front();
	if (st.yawRing.size() > 16) st.yawRing.pop_front();

	float avgX, avgY, avgZ;
	if (st.posRing.size() < 2) {
		avgX = Qt.x; avgY = Qt.y; avgZ = Qt.z;
	} else {
		std::vector<GaxV3> pos(st.posRing.begin(), st.posRing.end());
		std::vector<GaxV3> d = P9Deltas(pos);
		std::vector<float> vX, vY, vZ;
		for (auto& e : d) { vX.push_back(e.x); vY.push_back(e.y); vZ.push_back(e.z); }
		float medX = P9Median(vX), medY = P9Median(vY), medZ = P9Median(vZ);
		std::vector<float> aX, aY, aZ;
		for (auto& e : d) { aX.push_back(fabsf(e.x - medX)); aY.push_back(fabsf(e.y - medY)); aZ.push_back(fabsf(e.z - medZ)); }
		float MADx = P9Median(aX) * 1.4826f, MADy = P9Median(aY) * 1.4826f, MADz = P9Median(aZ) * 1.4826f;

		float sumX = 0.f, sumY = 0.f, sumZ = 0.f;
		int kept = 0;
		for (auto& e : d) {
			bool outlier = false;
			if (MADx > 0.01f) outlier |= (fabsf(e.x - medX) > MADx * 3.0f);
			if (MADz > 0.01f) outlier |= (fabsf(e.z - medZ) > MADz * 3.0f);
			if (MADy > 0.01f && fabsf(e.y - medY) > MADy * 4.5f) continue;
			if (outlier) continue;
			sumX += e.x; sumY += e.y; sumZ += e.z; kept++;
		}
		if (kept > 0) {
			avgX = sumX * (1.0f / (float)kept);
			avgY = sumY * 0.0f;  // quirk del binario
			avgZ = sumZ * 0.0f;
		} else {
			avgX = medX; avgY = medY; avgZ = medZ;
		}
		float distF = (float)sqrt((double)avgY * avgY + (double)avgX * avgX + (double)avgZ * avgZ);
		float ema = distF * 0.05f + st.spdEMA * 0.95f;
		st.spdEMA = (distF > ema) ? distF : ema;
	}

	st.velEMA.x = 0.9f * avgX + 0.15f * st.velEMA.x;
	st.velEMA.y = 0.9f * avgY + 0.15f * st.velEMA.y;
	st.velEMA.z = 0.9f * avgZ + 0.15f * st.velEMA.z;
	float velX = st.velEMA.x, velY = st.velEMA.y, velZ = st.velEMA.z;

	// deteccion de giro
	float predX = velX, predZ = velZ;
	size_t yn = st.yawRing.size();
	if (yn >= 3) {
		float d1 = P9Wrap180(st.yawRing[yn - 1] - st.yawRing[yn - 2]);
		float d0 = P9Wrap180(st.yawRing[yn - 2] - st.yawRing[yn - 3]);
		st.yawRateEMA = 0.7f * d1 + 0.3f * st.yawRateEMA;
		st.yawAccelEMA = 0.7f * (d1 - d0) + 0.3f * st.yawAccelEMA;
		float rate = st.yawRateEMA, accel = st.yawAccelEMA;
		if (fabsf(rate) > 2.0f) {
			float ang = (tYaw + rate) * 0.0174532924f;
			float scale = fmaxf(0.5f, sqrtf(velX * velX + velZ * velZ));
			float boostA = cosf(ang) * scale;
			float boostB = -sinf(ang) * scale;
			float t = P9Clamp3(fabsf(rate) / 15.0f, 0.0f, 0.6f);
			if (fabsf(accel) > 3.0f) t = fminf(0.7f, t + 0.15f);
			predX = velX * (1.0f - t) + boostB * t;
			predZ = velZ * (1.0f - t) + boostA * t;
		}
	}

	float SDxH = 0.f;
	size_t pn = st.posRing.size();
	if (pn >= 3) {
		const GaxV3 &p1 = st.posRing[pn - 1], &p2 = st.posRing[pn - 2], &p3 = st.posRing[pn - 3];
		SDxH = ((p1.x - p2.x) - (p2.x - p3.x)) * 0.5f;  // Y/Z por 0 en el binario
	}

	float rawDx = Pt.x - Pmy.x, rawDy = Pt.y - Pmy.y, rawDz = Pt.z - Pmy.z;
	float relX2 = predX - Qmy.x, relY2 = velY - Qmy.y, relZ2 = predZ - Qmy.z;

	float dist = (float)sqrt((double)rawDx * rawDx + (double)rawDy * rawDy + (double)rawDz * rawDz);
	float relY3 = 0.0f;
	if (dist > 0.01f) relY3 = -((rawDx * relX2) + (rawDy * 0.0f) * relY2 + (rawDz * 0.0f) * relZ2) / dist;
	if (dist > 0.01f && relY3 > 0.5f) {
		dist = dist / relY3;
	} else {
		float horiz = (float)sqrt((double)relY2 * relY2 + (double)relX2 * relX2 + (double)relZ2 * relZ2);
		dist = horiz > 0.3f ? dist / horiz : dist * 1.5f;
	}
	dist = dist * st.reachMult;
	dist = dist * (st.hitRatio * 0.3f + 0.7f);
	float r = P9Clamp3(dist, 0.5f, 12.0f);

	bool tFlag = P9OnGround(tgt);
	float aimX = (0.5f * r * r) * SDxH + (Pt.x + r * predX);
	float aimY = Pt.y, aimZ = Pt.z;
	float aimYeff = tFlag ? aimY : (aimY - 0.04f * r * r);
	float aimY2 = r * (st.spdEMA + 0.5f);
	float aimDX = aimX - Pt.x, aimDY = aimYeff - Pt.y, aimDZ = aimZ - Pt.z;
	float hReach = (float)sqrt((double)aimDY * aimDY + (double)aimDX * aimDX + (double)aimDZ * aimDZ);
	if (hReach > aimY2 && hReach > 0.01f) {
		aimX = Pt.x + (aimY2 / hReach) * aimDX;  // solo reescala X
		aimY = Pt.y;
		aimZ = Pt.z;
	}

	const GaxBox& bb = GaxAABB(tgt);
	float extX = (bb.upper.x - bb.lower.x) * 0.5f, extY = bb.upper.y - bb.lower.y, extZ = (bb.upper.z - bb.lower.z) * 0.5f;
	float loX = aimX - extX, hiX = aimX + extX;
	float loY = aimY, hiY = aimY + extY - 0.15f;
	float loZ = aimZ - extZ, hiZ = aimZ + extZ;
	float ptAx = Pmy.x + (0.25f * relY2) * Qmy.x, ptAy = eyeY, ptAz = Pmy.z;

	float penX = P9Clamp3(ptAx, loX, hiX) - ptAx;
	float penY = P9Clamp3(ptAy, loY, hiY) - ptAy;
	float penZ = P9Clamp3(ptAz, loZ, hiZ) - ptAz;
	float penD = (float)sqrt((double)penY * penY + (double)penX * penX + (double)penZ * penZ);
	float pitch = asinf(penY / penD) * -57.29578f;
	float yaw = -atan2f(penX, penZ) * 57.29578f;
	P9WrapRot(pitch, yaw);
	if (std::isnan(pitch) || std::isnan(yaw)) {
		float fdx = Pt.x - Pmy.x, fdy = Pt.y - eyeY, fdz = Pt.z - Pmy.z;
		float dRaw = (float)sqrt((double)fdy * fdy + (double)fdx * fdx + (double)fdz * fdz);
		pitch = asinf(fdy / dRaw) * -57.29578f;
		yaw = -atan2f(fdx, fdz) * 57.29578f;
		P9WrapRot(pitch, yaw);
		if (std::isnan(pitch) || std::isnan(yaw)) return;
	}

	float curPitch = g_p9Ctx.x, curYaw = g_p9Ctx.y;
	float dPitch = pitch - curPitch;
	float dYaw = yaw - curYaw;
	if (dYaw > 180.0f) dYaw -= 360.0f;
	if (dYaw < -180.0f) dYaw += 360.0f;
	float turnMag = sqrtf(dPitch * dPitch + dYaw * dYaw);
	float speedScale;
	if (!st.firstTickDone || turnMag > 50.0f) {
		st.firstTickDone = true;
		speedScale = 1.0f;
	} else {
		float tier = turnMag > 20.0f ? 0.95f : (turnMag > 8.0f ? 0.9f : (turnMag > 3.0f ? 0.72f : 0.55f));
		if (relY3 > 3.0f) speedScale = fmaxf(0.93f, tier);
		else if (relY3 > 1.0f) speedScale = fmaxf(0.86f, tier);
		else speedScale = tier;
	}
	float blend = (0.9f + st.hitRatio * 0.15f) * speedScale;
	if (st.targetHitStreak >= 3) blend = fmaxf(0.93f, blend);
	float k = P9Clamp3(blend, 0.4f, 1.0f);
	g_p9Rot = {k * dPitch + curPitch, k * dYaw + curYaw};
	g_p9Ctx = g_p9Rot;

	if ((uint16_t)(tHurt - 1) <= 1) st.hitRing.push_back(1);
	while (st.hitRing.size() > 30) st.hitRing.pop_front();
	if (st.hitRing.size() >= 5) st.hitRatio = 0.6f + 0.8f * ((float)P9HitRatioCount(st.hitRing) / (float)st.hitRing.size());
}

// ---------------------------------------------------------------------------
// Aegis (modo 8): 3 osciladores, autocorrelacion lateral y 15 candidatos
// ---------------------------------------------------------------------------
static void P9SmoothAxis(P9OscAxis& s, float target, float alpha) {
	float delta = target - s.pos;
	float k0 = s.w0 / (s.w0 + alpha);
	float k1 = s.w1 / (s.w1 + alpha + alpha);
	float k2 = s.w2 / (s.w2 + alpha * 4.0f);
	s.pos = s.pos + k0 * delta;
	s.f1 = s.f1 + k1 * delta;
	s.f2 = s.f2 + k2 * delta;
	s.w0 = fmaxf(0.001f, s.w0 * (1.0f - k0));
	s.w1 = fmaxf(0.001f, s.w1 * (1.0f - k1));
	s.w2 = fmaxf(0.001f, s.w2 * (1.0f - k2));
}

// dead-reckoning de n = clamp(step, 1, 15) ticks con gravedad y drag
static GaxV3 P9IntegratePath(GaxV3 pos, GaxV3 off, float step, bool noVertical) {
	float v1 = (1.0f > step) ? 1.0f : step;
	float v = (step > 15.0f) ? 15.0f : v1;
	int n = (int)v;
	for (int i = 0; i < n; i++) {
		off.y = noVertical ? 0.0f : (off.y - 0.08f) * 0.98f;
		off.x *= 0.91f;
		off.z *= 0.91f;
		pos.x += off.x; pos.y += off.y; pos.z += off.z;
	}
	return pos;
}

// pts = {minX, baseY, minZ, maxX, topY, maxZ}; gana el de menor error angular
// contra la rotacion previa
static GaxV3 P9PickBestAimPoint(const GaxRot& curRot, const GaxV3& origin, const float* pts) {
	const float centerX = (pts[0] + pts[3]) * 0.5f, topY = pts[4], centerZ = (pts[2] + pts[5]) * 0.5f;
	const float midY = (topY + pts[1]) * 0.5f;
	GaxV3 best = {centerX, midY, centerZ};
	float bestErr = 999999.0f;
	const GaxV3 cand[15] = {
		{pts[0], pts[1], pts[2]}, {pts[3], pts[1], pts[2]}, {pts[0], topY, pts[2]}, {pts[3], topY, pts[2]},
		{pts[0], pts[1], pts[5]}, {pts[3], pts[1], pts[5]}, {pts[0], topY, pts[5]}, {pts[3], topY, pts[5]},
		{centerX, midY, pts[2]}, {centerX, midY, pts[5]}, {pts[0], midY, centerZ}, {pts[3], midY, centerZ},
		{centerX, pts[1], centerZ}, {centerX, topY - 0.15f, centerZ}, {centerX, midY, centerZ},
	};
	for (const GaxV3& c : cand) {
		float dx = c.x - origin.x, dy = c.y - origin.y, dz = c.z - origin.z;
		double dist = sqrt((double)dx * dx + (double)dy * dy + (double)dz * dz);
		float pitch = asinf((float)((double)dy / dist)) * -57.29578f;
		float yaw = -atan2f(dx, dz) * 57.29578f;
		P9WrapRot(pitch, yaw);
		if (std::isnan(pitch) || std::isnan(yaw)) continue;
		float dPitch = pitch - curRot.x;
		float dYaw = P9Wrap180(yaw - curRot.y);
		float err = dYaw * dYaw + dPitch * dPitch;
		if (err < bestErr) {
			bestErr = err;
			best = c;
		}
	}
	return best;
}

static void P9Aegis(Actor* tgt, LocalPlayer* lp) {
	P9AegisState& m = g_p9Aegis;
	GaxV3 Cpos = GaxPos(lp), Cvel = GaxVel(lp), Apos = GaxPos(tgt), Avel = GaxVel(tgt);
	const float Cx = Cpos.x, Cy = Cpos.y, Cz = Cpos.z;
	const float eyeY = Cy + 1.62f;
	const float tYaw = GaxYaw(tgt);
	const uint16_t hurtT = (uint16_t)P9HurtTime(tgt);

	if (tgt != m.lastTarget) {
		m.rx = {Apos.x, Avel.x, 0.0f, 100.0f, 100.0f, 100.0f};
		m.ry = {Apos.y, Avel.y, 0.0f, 100.0f, 100.0f, 100.0f};
		m.rz = {Apos.z, Avel.z, 0.0f, 100.0f, 100.0f, 100.0f};
		m.posRing.clear();
		for (float& v : m.latRing) v = 0.f;
		m.latHead = m.latCount = 0;
		m.lastTargetYaw = tYaw;
		m.hurtCountA = m.hurtCountB = 0;
		m.prevHurtT = m.prevHurtLp = 0;
		m.mult = 1.0f;
		m.hitFactor = 1.0f;
		m.hitRing.clear();
		m.lastTarget = tgt;
	}

	const uint16_t lpHurtT = (uint16_t)lp->getHurtTime();
	if (hurtT > 0 && m.prevHurtT == 0) { m.hurtCountA++; m.hurtCountB = 0; }
	if (lpHurtT > 0 && m.prevHurtLp == 0) { m.hurtCountB++; m.hurtCountA = 0; }
	m.prevHurtT = hurtT;
	m.prevHurtLp = lpHurtT;
	if (m.hurtCountA >= 2) m.mult = 1.0f + fminf(0.4f, (float)m.hurtCountA * 0.1f);
	else m.mult = m.hurtCountB >= 2 ? 1.0f - fminf(0.4f, (float)m.hurtCountB * 0.12f) : 1.0f;

	// dead-reckoning del oscilador y crecimiento de pesos
	const float delta = (hurtT > 0) ? 0.5f : 0.05f;
	for (P9OscAxis* s : {&m.rx, &m.ry, &m.rz}) {
		const float f1o = s->f1, f2o = s->f2;
		s->pos = s->pos + f2o * 0.5f + f1o;
		s->f1 = f2o + f1o;
		s->f2 = f2o * 0.9f;
		const float w0o = s->w0, w1o = s->w1, w2o = s->w2;
		s->w0 = w0o + w1o + delta;
		s->w1 = w2o + w1o + delta * 0.5f;
		s->w2 = w2o + delta * 0.25f;
	}
	P9SmoothAxis(m.rx, Apos.x, 0.1f);
	P9SmoothAxis(m.ry, Apos.y, 0.1f);
	P9SmoothAxis(m.rz, Apos.z, 0.1f);

	// muestra lateral al anillo de 32
	const float yawRad = tYaw * 0.0174532924f;
	const float cosY = cosf(yawRad), sinY = -sinf(yawRad);
	const float dot = cosY * m.rx.f1 + sinY * m.rz.f1;
	m.latRing[m.latHead & 31] = dot;
	m.latHead = (m.latHead + 1) & 31;
	if (m.latCount < 32) m.latCount++;

	// media, varianza y autocorrelacion
	int period = 0;
	float bestCorr = 0.0f, phase = 0.0f;
	int n = m.latCount;
	if (n >= 8) {
		if (n > 32) n = 32;
		auto lat = [&](int i) { return m.latRing[(m.latHead - n + i) & 31]; };
		float mean = 0.0f;
		for (int i = 0; i < n; i++) mean += lat(i);
		mean /= (float)n;
		float var = 0.0f;
		for (int i = 0; i < n; i++) var += (lat(i) - mean) * (lat(i) - mean);
		if (var >= 0.001f) {
			for (int lag = 4; lag < n && lag <= 20; lag++) {
				float acc = 0.0f;
				for (int i = 0; i + lag < n; i++) acc += (lat(i + lag) - mean) * (lat(i) - mean);
				const float corr = acc / var;  // var sin dividir por n, como el binario
				if (corr > bestCorr) { bestCorr = corr; period = lag; }
			}
			if (bestCorr > 0.5f && period > 0) phase = fmodf((float)m.latCount, (float)period) / (float)period;
			else period = 0;
		}
	}

	const float dx = m.rx.pos - Cx, dy = m.ry.pos - Cy, dz = m.rz.pos - Cz;
	const float dx2 = m.rx.f1 - Cvel.x, dy2 = m.ry.f1 - Cvel.y, dz2 = m.rz.f1 - Cvel.z;
	float dist = (float)sqrt((double)dx * dx + (double)dy * dy + (double)dz * dz);
	float base = 0.0f;
	bool haveBase = false;
	if (dist > 0.01f) {
		float cosdot = (dx / dist) * dx2;
		cosdot += (dy * 0.0f) * dy2;
		cosdot += (dz * 0.0f) * dz2;
		const float neg = -cosdot;
		if (neg > 0.5f) {
			base = dist / neg;
			haveBase = true;
		}
	}
	if (!haveBase) {
		float d2 = (float)sqrt((double)dx2 * dx2 + (double)dy2 * dy2 + (double)dz2 * dz2);
		base = d2 > 0.3f ? dist / d2 : dist * 1.5f;
	}
	base = base * m.mult;
	base = base * (0.7f + m.hitFactor * 0.3f);
	const float step = (base <= 15.0f) ? ((1.0f <= base) ? base : 1.0f) : 15.0f;

	const bool flag = P9OnGround(tgt);
	float offX = m.rx.f1, offY = m.ry.f1, offZ = m.rz.f1;
	if (bestCorr > 0.5f && period > 0) {
		float v = (bestCorr - 0.5f) * 2.0f;
		v = (v <= 0.7f) ? fmaxf(0.0f, v) : 0.7f;
		const float osc = sinf(fmodf(step / (float)period + phase, 1.0f) * 2.0f * 3.1415927f);
		const float offset = osc * fabsf(dot) * v + (1.0f - v) * dot;
		const float P = offZ * cosY + offX * sinY;
		offX = offset * cosY + P * sinY;
		offZ = P * cosY - offset * sinY;
	}
	GaxV3 pred = P9IntegratePath({m.rx.pos, m.ry.pos, m.rz.pos}, {offX, offY, offZ}, step, flag);

	const GaxBox& box = GaxAABB(tgt);
	const float halfWx = (box.upper.x - box.lower.x) * 0.5f;
	const float halfWz = (box.upper.z - box.lower.z) * 0.5f;
	float amp = sqrtf(m.rz.w0 + m.rx.w0) * 0.15f;
	amp = (amp <= 0.35f) ? fmaxf(0.0f, amp) : 0.35f;
	const float pts[6] = {
		pred.x - halfWx - amp, pred.y, pred.z - halfWz - amp,
		halfWx + pred.x + amp, (box.upper.y - box.lower.y) + pred.y, halfWz + pred.z + amp,
	};
	const GaxV3 origin = {Cx + step * 0.25f * Cvel.x, eyeY, Cz};
	GaxV3 aim = P9PickBestAimPoint(g_p9Rot, origin, pts);

	const float adx = aim.x - origin.x, ady = aim.y - origin.y, adz = aim.z - origin.z;
	double dA = sqrt((double)adx * adx + (double)ady * ady + (double)adz * adz);
	float pitch = asinf((float)((double)ady / dA)) * -57.29578f;
	float yaw = -atan2f(adx, adz) * 57.29578f;
	P9WrapRot(pitch, yaw);
	if (std::isnan(pitch) || std::isnan(yaw)) {
		const float fdx = Apos.x - Cx, fdy = Apos.y - eyeY, fdz = Apos.z - Cz;
		double dF = sqrt((double)fdx * fdx + (double)fdy * fdy + (double)fdz * fdz);
		pitch = asinf((float)((double)fdy / dF)) * -57.29578f;
		yaw = -atan2f(fdx, fdz) * 57.29578f;
		P9WrapRot(pitch, yaw);
		if (std::isnan(pitch) || std::isnan(yaw)) return;
	}
	g_p9Rot = {pitch, yaw};
	g_p9Ctx = g_p9Rot;

	if ((uint16_t)(hurtT - 1) <= 1) m.hitRing.push_back(1);
	bool skipRate = false;
	if (m.hitRing.size() > 30) {
		m.hitRing.pop_front();
		skipRate = m.hitRing.empty();
	}
	if (!skipRate && m.hitRing.size() >= 5) m.hitFactor = (float)P9HitRatioCount(m.hitRing) / (float)m.hitRing.size() * 0.8f + 0.6f;

	m.posRing.push_back(Apos);
	while (m.posRing.size() > 16) m.posRing.pop_front();
	m.lastTargetYaw = tYaw;
}

// ---------------------------------------------------------------------------
// Modulo
// ---------------------------------------------------------------------------
static void P9Attack(LocalPlayer* lp, GameMode* gm, Actor* target) {
	if (p9Hurttime && P9HurtTime(target) > 8) return;
	bool fake = GaxIsFake(target);
	for (int i = 0; i < p9Multiplier; i++) {
		if (!p9NoSwing) lp->swing();
		if (fake) FakePlayerAuraHit(lp);
		else gm->attack(target, true);
	}
}

// Desde normalTick, despues de GatoAuraX.
static void Plus999AuraOnNormalTick(LocalPlayer* lp, Level* level, GameMode* gm, BlockSource* region) {
	static bool wasEnabled = false;
	static int lastMode = -1;
	if (!plus999Aura || !level || !gm || !GaxValid(lp)) {
		if (wasEnabled) P9ResetState(nullptr);
		wasEnabled = false;
		g_p9HasTargets = false;
		g_p9TvValid = false;
		return;
	}
	int mode = ImClamp(p9RotationMode, 0, P9_ROT_COUNT - 1);
	if (!wasEnabled) {
		P9ResetState(lp);
		wasEnabled = true;
	}
	if (mode != lastMode) {
		P9ResetModes();  // el modo nuevo arranca sin la historia del anterior
		lastMode = mode;
	}
	g_p9Region = region;
	GaxUpdateKeys(lp);

	std::vector<Actor*> targets;
	GaxCollectTargets(lp, level, targets, p9Range, false);
	g_p9TickCtr++;
	g_p9HasTargets = !targets.empty();
	g_p9TvValid = g_p9HasTargets;
	if (g_p9TvValid) g_p9TvBox = GaxAABB(targets[0]);
	if (targets.empty() || g_p9TickCtr < p9Interval) return;

	Actor* tgt = targets[0];
	int slot = AuraWantedSlot(lp, region, tgt, p9RainMode, p9AutoTrident, p9SwitchMode, g_p9Sky);
	int restore = AuraSwitchTo(lp, slot, p9SwitchMode);

	// rotacion base (todos los modos)
	GaxV3 l = GaxPos(lp), t = GaxPos(tgt);
	float pitch = g_p9Rot.x, yaw = g_p9Rot.y;
	if (P9CalcAngle(l, t, pitch, yaw)) P9WrapRot(pitch, yaw);
	g_p9Rot = {pitch, yaw};

	switch (mode) {
		case P9_ROT_STRAFE: {
			float tt = (float)GaxClock() * 0.1f;
			g_p9Rot = {pitch + sinf(tt) * 10.f, yaw + cosf(tt) * 10.f};
			g_p9Ctx = g_p9Rot;
			break;
		}
		case P9_ROT_FRONTSTRAFE: P9FrontStrafe(tgt, lp); break;
		case P9_ROT_AIRHVH: P9AirHvHPro(tgt, lp); break;
		case P9_ROT_ADAPTIVE: P9Adaptive(tgt, lp); break;
		case P9_ROT_APEX: P9Apex(tgt, lp); break;
		case P9_ROT_SPECTRE: P9Spectre(tgt, lp); break;
		case P9_ROT_AEGIS: P9Aegis(tgt, lp); break;
		case P9_ROT_RAGNAROK:
		case P9_ROT_FENRIR:
		case P9_ROT_ECLIPSE: {
			float headOut = g_p9Rot.y;
			GaxRotCtx ctx = {50.0f, 0.9f, 8.0f, 1.0f, 3.0f, 0.7f, 1.5f, 0.1f, 0.1f, 8, 20, false, &g_p9Rot, &headOut, 1.0f};
			if (mode == P9_ROT_RAGNAROK) GaxRagnarok(ctx, tgt, lp);
			else if (mode == P9_ROT_FENRIR) GaxFenrir(ctx, tgt, lp);
			else GaxEclipse(ctx, tgt, lp);
			g_p9Ctx = g_p9Rot;
			break;
		}
		default: break;  // None y Silent: solo la rotacion base
	}

	if (p9TargetMode == 0) {
		P9Attack(lp, gm, tgt);
	} else {
		for (Actor* a : targets) P9Attack(lp, gm, a);
	}
	AuraSwitchRestore(lp, restore);
	g_p9TickCtr = 0;
}

static bool P9RotationFinite() {
	return std::isfinite(g_p9Rot.x) && std::isfinite(g_p9Rot.y);
}

static bool Plus999AuraMovesCamera() {
	return plus999Aura && g_p9HasTargets && p9RotationMode >= P9_ROT_STRAFE && p9MoveCamera && P9RotationFinite();
}

// Desde el hook Intersects: lo que en PC hace onUpdateRotation (modo >= Strafe).
static void Plus999AuraApplyLocalRotation(LocalPlayer* lp) {
	if (!plus999Aura || !g_p9HasTargets || p9RotationMode < P9_ROT_STRAFE || !P9RotationFinite()) return;
	if (p9MoveCamera) {
		lp->setRotationX(g_p9Rot.x);
		lp->setRotationY(g_p9Rot.y);
	}
	lp->setYHeadRot(g_p9Rot.y);
	lp->setYBodyRotation(g_p9Rot.y);
}

// Desde el hook del PlayerAuthInputPacket: Silent y FrontStrafe en adelante (None y Strafe no).
static void Plus999AuraSpoofPacket(void* packet) {
	if (!plus999Aura || !g_p9HasTargets || !P9RotationFinite()) return;
	if (p9RotationMode < P9_ROT_SILENT || p9RotationMode == P9_ROT_STRAFE) return;
	*(float*)((char*)packet + 0x2C) = g_p9Rot.x;
	*(float*)((char*)packet + 0x30) = g_p9Rot.y;
	*(float*)((char*)packet + 0x40) = g_p9Rot.y;
}

// Target Visualize del original: circulo de 36 puntos, radio 0.7, que sube y
// baja por el cuerpo del objetivo.
static void RenderPlus999AuraTarget(ImDrawList* dl) {
	if (!plus999Aura || !p9TargetVisualize || !g_p9TvValid) return;
	const GaxBox& b = g_p9TvBox;
	float height = b.upper.y - b.lower.y;
	float bob = sinf((float)GaxClock() * 3.14159265f * 0.8f) * (height * 0.5f);
	float cy = b.lower.y + height * 0.5f + bob;
	float cx = (b.lower.x + b.upper.x) * 0.5f, cz = (b.lower.z + b.upper.z) * 0.5f;
	ImU32 color = ImGui::ColorConvertFloat4ToU32(ImVec4(p9TvColor[0], p9TvColor[1], p9TvColor[2], p9TvColor[3]));
	float thickness = ImMax(1.0f, 2.0f * scaleGlobal);
	glm::vec3 prev;
	for (int i = 0; i <= 36; i++) {
		float ang = (i * 10.f + 90.f) * (3.14159265f / 180.f);
		glm::vec3 p(cx + cosf(ang) * 0.7f, cy, cz + sinf(ang) * 0.7f);
		if (i > 0) GatyoLine3D(dl, g_view, prev, p, color, thickness);
		prev = p;
	}
}
#else
static int AuraWantedSlot(LocalPlayer*, BlockSource*, Actor*, bool, bool, int, AuraSkyCache&) { return -1; }
static int AuraContextSlot(LocalPlayer*, BlockSource*, Actor*, bool, bool, AuraSkyCache&) { return -1; }
static int AuraSwitchTo(LocalPlayer*, int, int) { return -1; }
static void AuraSwitchRestore(LocalPlayer*, int) {}
static void Plus999AuraOnNormalTick(LocalPlayer*, Level*, GameMode*, BlockSource*) {}
static bool Plus999AuraMovesCamera() { return false; }
static void Plus999AuraApplyLocalRotation(LocalPlayer*) {}
static void Plus999AuraSpoofPacket(void*) {}
static void RenderPlus999AuraTarget(ImDrawList*) {}
#endif
