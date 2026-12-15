#pragma once
// PacketMine: termina de minar un bloque por su cuenta. Portado del PacketMine
// de GatoClient (modo AuthInput: progreso propio + GameMode::destroyBlock) con
// las rutas de esta suite.
//
//   Como funciona:
//   1. El inicio lo manda el juego: GameMode::startDestroyBlock (el toque del
//      usuario, o AutoCity por PmBegin). Un gancho en esa funcion anota el
//      bloque.
//   2. Cada tick se suma el ritmo de minado (GameMode::getDestroyRate con la
//      mejor herramienta de la hotbar, probando slot por slot como el
//      original) por la Velocidad. Mientras el bloque es de PacketMine, los
//      ganchos de continueDestroyBlock y stopDestroyBlock no dejan que el juego
//      avance ni cancele el minado por su cuenta: soltar el dedo ya no aborta.
//   3. Con progreso 1 se cambia a la herramienta (modo de slot elegido), se deja
//      el progreso del GameMode en 1 (en server-auth destroyBlock lo exige) y
//      se llama destroyBlock; despues se restaura el slot.
//
//   Tipos (como el original): Normal termina al romper; Continuo se queda en el
//   bloque y lo vuelve a romper cuando reaparece (el progreso arranca en
//   Reinicio); Instantaneo salta el minado; Reintento revisa si el bloque sigue
//   ahi y repite. Multitarea: Normal pausa el golpe final mientras comes,
//   Estricto reinicia, Ninguno ignora.
//
//   AutoCity usa este mismo motor aunque PacketMine este apagado (PmBegin).

enum PmStatus { PM_ST_IDLE, PM_ST_MINING, PM_ST_WAITING, PM_ST_PAUSED, PM_ST_RANGE, PM_ST_UNBREAKABLE, PM_ST_DONE };
static std::atomic<int> g_pmStatus{PM_ST_IDLE};

static const char* PacketMineStatusText() {
	switch (g_pmStatus.load()) {
		case PM_ST_MINING: return T(S_PmStMining);
		case PM_ST_WAITING: return T(S_PmStWaiting);
		case PM_ST_PAUSED: return T(S_PmStPaused);
		case PM_ST_RANGE: return T(S_PmStRange);
		case PM_ST_UNBREAKABLE: return T(S_PmStUnbreakable);
		case PM_ST_DONE: return T(S_PmStDone);
	}
	return T(S_PmStIdle);
}

// Lo que dibuja el overlay (copia bajo mutex, sin punteros del juego).
struct PmView {
	bool active = false;
	vec3_ti pos{0, 0, 0};
	float progress = 0.0f;
	float perSecond = 0.0f;  // progreso por segundo mientras se mina (0: en espera)
	double stamp = 0.0;      // cuando se publico (PmClock)
	bool city = false;       // el bloque es de AutoCity
};
// Reloj comun al tick y al render para interpolar el progreso entre ticks.
static double PmClock() {
	using namespace std::chrono;
	return duration<double>(steady_clock::now().time_since_epoch()).count();
}
static std::mutex g_pmMutex;
static PmView g_pmShared;

#if defined(__aarch64__)

enum PmPhase { PM_PH_MINE, PM_PH_DELAY, PM_PH_VERIFY, PM_PH_REAPPEAR };
enum PmOwner { PM_OWNER_USER = 0, PM_OWNER_CITY = 1 };

struct PmTarget {
	bool active = false;
	vec3_ti pos{0, 0, 0};
	unsigned char face = 1;
	float progress = 0.0f;
	int owner = PM_OWNER_USER;
	int phase = PM_PH_MINE;
	int wait = 0;
	int tries = 0;
	int bestSlot = -1;
	float rate = 0.0f;
	uint32_t rateTick = 0;   // ultima vez que se probaron las herramientas
	double lastTime = 0.0;   // ultimo instante procesado: el progreso va en ticks reales (s * 20)
	uint32_t startTick = 0;
};
static PmTarget g_pm;
static bool g_pmWas = false;
static bool g_pmInternal = false;            // llamada propia a startDestroyBlock / destroyBlock
static LocalPlayer* g_pmPlayer = nullptr;    // un cambio de jugador (otro mundo) reinicia

// Intencion del usuario: la anota el gancho de startDestroyBlock y la recoge el tick.
static std::mutex g_pmIntentMutex;
static bool g_pmIntentValid = false;
static vec3_ti g_pmIntentPos{0, 0, 0};
static unsigned char g_pmIntentFace = 1;

static bool PmIsLocalGameMode(void* gm) {
	return localPlayer && gm && (void*)localPlayer->getGameMode() == gm;
}

static void PmWriteProgress(void* gm, float v) {
	if (gm) *(float*)((char*)gm + Ex::kGameModeProgress) = v;
}

static void PmPublish() {
	std::lock_guard<std::mutex> lock(g_pmMutex);
	g_pmShared.active = g_pm.active;
	g_pmShared.pos = g_pm.pos;
	g_pmShared.progress = g_pm.progress;
	// el render sigue subiendo la barra entre ticks solo mientras se mina de verdad
	bool mining = g_pm.active && g_pm.phase == PM_PH_MINE && g_pmStatus.load() == PM_ST_MINING && pmType != 2;
	g_pmShared.perSecond = mining ? g_pm.rate * pmSpeed * 20.0f : 0.0f;
	g_pmShared.stamp = PmClock();
	g_pmShared.city = g_pm.owner == PM_OWNER_CITY;
}

// Onda chica del color de "terminado" cuando el bloque se rompe.
static void PmBrokeBurst() {
	ExBurstAtCell(g_pm.pos, pmEndColor, 0.55f);
}

static void PmReset() {
	g_pm = PmTarget();
	{
		std::lock_guard<std::mutex> lock(g_pmIntentMutex);
		g_pmIntentValid = false;
	}
	PmPublish();
}

// --- ganchos (los llama main.cpp desde el hilo del juego) ---------------------
// startDestroyBlock: el usuario empezo a minar un bloque.
static void PacketMineOnStart(void* gm, const vec3_ti& pos, unsigned char face) {
	if (!packetMine || g_pmInternal || panic || inMenu) return;
	if (!PmIsLocalGameMode(gm)) return;
	std::lock_guard<std::mutex> lock(g_pmIntentMutex);
	g_pmIntentValid = true;
	g_pmIntentPos = pos;
	g_pmIntentFace = face;
}

// continueDestroyBlock / stopDestroyBlock: mientras PacketMine tiene el bloque,
// el juego no avanza ni aborta el minado.
static bool PacketMineOwns(void* gm, const vec3_ti* pos) {
	if (!g_pm.active || g_pmInternal || panic) return false;
	if (!PmIsLocalGameMode(gm)) return false;
	return !pos || ExSameCell(g_pm.pos, *pos);
}

// --- API para AutoCity --------------------------------------------------------
static bool PmActive() { return g_pm.active; }
static bool PmActiveOn(const vec3_ti& p) { return g_pm.active && ExSameCell(g_pm.pos, p); }
static float PmProgress() { return g_pm.active ? g_pm.progress : 0.0f; }

static void PmCancel(GameMode* gm) {
	PmWriteProgress(gm, 0.0f);
	PmReset();
}

// Mejor slot de la hotbar para el bloque y su ritmo (progreso por tick). Prueba
// cada slot escribiendo el seleccionado del cliente (como el original) y deja
// el que estaba. Con cambio en Ninguno solo cuenta la mano.
static float PmBestTool(LocalPlayer* lp, GameMode* gm, Block* block, int& bestSlot) {
	int original = AcClientSlot(lp);
	auto rate = OffhandFn<float (*)(void*, Block*)>(Ex::GameModeDestroyRate);
	bestSlot = original;
	float best = original >= 0 ? rate(gm, block) : 0.0f;
	if (pmSwitch != AC_SW_NONE && original >= 0) {
		for (int i = 0; i < kAcHotbarSlots; i++) {
			if (i == original) continue;
			AcWriteClientSlot(lp, i);
			float r = rate(gm, block);
			if (r > best + 0.0001f) {
				best = r;
				bestSlot = i;
			}
		}
		AcWriteClientSlot(lp, original);
	}
	return best;
}

// Empieza a minar "pos" desde fuera (AutoCity): manda el inicio por la funcion
// del juego, que es la que arma el paquete que el servidor espera.
static bool PmBegin(LocalPlayer* lp, GameMode* gm, const vec3_ti& pos, unsigned char face, int owner) {
	if (!lp || !gm) return false;
	if (g_pm.active && ExSameCell(g_pm.pos, pos)) return true;  // ya va
	BlockSource* region = lp->getDimensionBlockSource();
	Block* block = AcBlockAt(region, pos);
	if (AcIsAir(block)) return false;
	int slot = -1;
	float rate = PmBestTool(lp, gm, block, slot);
	if (rate <= 0.0f) {
		g_pmStatus = PM_ST_UNBREAKABLE;
		return false;
	}
	if (g_pm.active) PmWriteProgress(gm, 0.0f);
	bool destroyedAtOnce = false;
	g_pmInternal = true;
	OffhandFn<bool (*)(void*, const vec3_ti*, unsigned char, bool*)>(Ex::GameModeStartDestroy)((void*)gm, &pos, face, &destroyedAtOnce);
	g_pmInternal = false;
	if (destroyedAtOnce) return true;  // creativo: el juego ya lo rompio
	g_pm = PmTarget();
	g_pm.active = true;
	g_pm.pos = pos;
	g_pm.face = face;
	g_pm.owner = owner;
	g_pm.bestSlot = slot;
	g_pm.rate = rate;
	g_pm.rateTick = g_acTick;
	g_pm.lastTime = AcNow();
	g_pm.startTick = g_acTick;
	PmPublish();
	return true;
}

// Golpe final: herramienta, progreso 1 y destroyBlock.
static bool PmDestroy(LocalPlayer* lp, GameMode* gm) {
	void* ci = (void*)CI;
	AcSlotsBegin(lp);
	if (pmSwitch != AC_SW_NONE && g_pm.bestSlot >= 0) ExSwitchTo(lp, ci, pmSwitch, g_pm.bestSlot);
	PmWriteProgress(gm, 1.0f);
	g_pmInternal = true;
	bool ok = OffhandFn<bool (*)(void*, const vec3_ti*, unsigned char)>(Ex::GameModeDestroyBlock)((void*)gm, &g_pm.pos, g_pm.face);
	g_pmInternal = false;
	PmWriteProgress(gm, 0.0f);
	AcSlotsEnd(lp, ci);
	lp->swing();
	return ok;
}

static void PacketMineOnNormalTick(LocalPlayer* lp, Level* level, GameMode* gm) {
	bool userOn = packetMine;
	bool cityOwned = g_pm.active && g_pm.owner == PM_OWNER_CITY;
	if (!userOn && !cityOwned) {
		if (g_pmWas) {
			PmWriteProgress(gm, 0.0f);
			PmReset();
		}
		g_pmWas = false;
		g_pmStatus = PM_ST_IDLE;
		return;
	}
	g_pmWas = true;
	uint32_t now = AcAdvanceTick();
	if (panic || inMenu || !lp || !level || !gm || !GaxValid(lp) || lp->getHealth() <= 0) return;
	if (g_pmPlayer != lp) {  // otro mundo u otra sesion
		g_pmPlayer = lp;
		PmReset();
	}
	BlockSource* region = lp->getDimensionBlockSource();
	if (!region) return;

	// El toque del usuario: reemplaza el bloque actual salvo que sea de AutoCity.
	{
		bool valid = false;
		vec3_ti pos{0, 0, 0};
		unsigned char face = 1;
		{
			std::lock_guard<std::mutex> lock(g_pmIntentMutex);
			valid = g_pmIntentValid;
			pos = g_pmIntentPos;
			face = g_pmIntentFace;
			g_pmIntentValid = false;
		}
		if (valid && userOn && !(g_pm.active && g_pm.owner == PM_OWNER_CITY)) {
			Block* block = AcBlockAt(region, pos);
			int slot = -1;
			float rate = AcIsAir(block) ? 0.0f : PmBestTool(lp, gm, block, slot);
			if (rate > 0.0f) {
				g_pm = PmTarget();
				g_pm.active = true;
				g_pm.pos = pos;
				g_pm.face = face;
				g_pm.owner = PM_OWNER_USER;
				g_pm.bestSlot = slot;
				g_pm.rate = rate;
				g_pm.rateTick = now;
				g_pm.lastTime = AcNow();
				g_pm.startTick = now;
				g_pm.progress = pmType == 2 ? 1.0f : 0.0f;
			} else if (!AcIsAir(block)) {
				g_pmStatus = PM_ST_UNBREAKABLE;
			}
		}
	}
	if (!g_pm.active) {
		if (g_pmStatus.load() != PM_ST_UNBREAKABLE) g_pmStatus = PM_ST_IDLE;
		PmPublish();
		return;
	}
	if (g_pm.owner == PM_OWNER_USER && !userOn) {
		PmWriteProgress(gm, 0.0f);
		PmReset();
		return;
	}

	// ticks reales desde la ultima vez (el juego corre a ~20 Hz con algo de
	// jitter); dos llamadas casi seguidas no cuentan dos veces
	double nowSec = AcNow();
	float elapsed = (float)((nowSec - g_pm.lastTime) * 20.0);
	if (elapsed < 0.3f) return;
	if (elapsed > 3.0f) elapsed = 3.0f;
	g_pm.lastTime = nowSec;

	GaxV3 eye = GaxPos(lp);
	Block* block = AcBlockAt(region, g_pm.pos);
	bool air = AcIsAir(block);
	bool inRange = ExDistToBlock(eye, g_pm.pos) <= pmRange;
	bool eating = AcEatingActive(lp);

	// Multitarea Estricto: comer o usar un item reinicia el minado.
	if (eating && pmMultitask == 1) {
		PmWriteProgress(gm, 0.0f);
		PmReset();
		g_pmStatus = PM_ST_IDLE;
		return;
	}

	switch (g_pm.phase) {
		case PM_PH_MINE: {
			if (air) {
				if (pmType == 1 && g_pm.owner == PM_OWNER_USER) {  // Continuo: espera a que reaparezca
					g_pm.phase = PM_PH_REAPPEAR;
					g_pm.wait = 0;
				} else {
					g_pmStatus = PM_ST_DONE;
					PmWriteProgress(gm, 0.0f);
					PmReset();
					return;
				}
				break;
			}
			if (!inRange) {
				g_pmStatus = PM_ST_RANGE;
				break;
			}
			// Las herramientas se vuelven a probar de vez en cuando (efectos, agua, suelo)
			if (AcTicksSince(g_pm.rateTick) >= 10) {
				int slot = g_pm.bestSlot;
				float rate = PmBestTool(lp, gm, block, slot);
				if (rate > 0.0f) {
					g_pm.bestSlot = slot;
					g_pm.rate = rate;
				}
				g_pm.rateTick = now;
			}
			if (pmType == 2) {
				g_pm.progress = 1.0f;
			} else {
				g_pm.progress += g_pm.rate * pmSpeed * elapsed;
			}
			if (g_pm.progress > 1.0f) g_pm.progress = 1.0f;
			PmWriteProgress(gm, g_pm.progress);
			g_pmStatus = PM_ST_MINING;
			if (g_pm.progress >= 1.0f) {
				g_pm.phase = pmDelay > 0 ? PM_PH_DELAY : PM_PH_VERIFY;
				g_pm.wait = pmDelay;
				if (g_pm.phase == PM_PH_VERIFY) goto attempt;
			}
			break;
		}
		case PM_PH_DELAY: {
			if (air) {
				g_pm.phase = PM_PH_MINE;
				break;
			}
			if (--g_pm.wait > 0) {
				g_pmStatus = PM_ST_WAITING;
				break;
			}
			goto attempt;
		}
		case PM_PH_VERIFY: {
			if (--g_pm.wait > 0) {
				g_pmStatus = PM_ST_WAITING;
				break;
			}
			if (air) {  // el bloque se fue
				g_pm.tries = 0;
				PmBrokeBurst();
				if (pmType == 1 && g_pm.owner == PM_OWNER_USER) {
					g_pm.phase = PM_PH_REAPPEAR;
					g_pm.wait = 0;
					g_pm.progress = pmContinueReset;
				} else {
					g_pmStatus = PM_ST_DONE;
					PmWriteProgress(gm, 0.0f);
					PmReset();
					return;
				}
				break;
			}
			// sigue ahi: el servidor lo nego. Reintento vuelve a minar desde el
			// Reinicio; los demas repiten el golpe final.
			if (g_pm.tries >= (pmType == 3 ? 8 : 3)) {
				g_pmStatus = PM_ST_IDLE;
				PmWriteProgress(gm, 0.0f);
				PmReset();
				return;
			}
			if (pmType == 3) {
				g_pm.progress = pmContinueReset;
				g_pm.phase = g_pm.progress >= 1.0f ? PM_PH_VERIFY : PM_PH_MINE;
				if (g_pm.phase == PM_PH_VERIFY) goto attempt;
				break;
			}
			goto attempt;
		}
		case PM_PH_REAPPEAR: {
			if (air) {
				g_pmStatus = PM_ST_WAITING;
				break;
			}
			if (g_pm.wait++ < pmContinueDelay) {
				g_pmStatus = PM_ST_WAITING;
				break;
			}
			g_pm.progress = pmContinueReset;
			g_pm.phase = g_pm.progress >= 1.0f ? PM_PH_VERIFY : PM_PH_MINE;
			g_pm.tries = 0;
			if (g_pm.phase == PM_PH_VERIFY) goto attempt;
			break;
		}
	}
	PmPublish();
	return;

attempt:
	// Golpe final. Con Multitarea Normal se espera a que termine de comer.
	if (!inRange) {
		g_pmStatus = PM_ST_RANGE;
		PmPublish();
		return;
	}
	if (eating && pmMultitask == 0) {
		g_pm.phase = PM_PH_VERIFY;
		g_pm.wait = 1;
		g_pm.tries = ImMax(0, g_pm.tries - 1);  // la espera no cuenta como intento
		g_pmStatus = PM_ST_PAUSED;
		PmPublish();
		return;
	}
	PmDestroy(lp, gm);
	g_pm.tries++;
	g_pm.phase = PM_PH_VERIFY;
	g_pm.wait = ImMax(1, pmRetryDelay);
	g_pmStatus = PM_ST_WAITING;
	PmPublish();
}

#else
static bool PacketMineOwns(void*, const vec3_ti*) { return false; }
static void PacketMineOnNormalTick(LocalPlayer*, Level*, GameMode*) {}
#endif

// ---------------------------------------------------------------------------
// Overlay: el bloque crece desde el centro con el color que va del de inicio
// al de final, la barra sube sin saltos entre ticks (se interpola con el ritmo
// de minado) y encima va el porcentaje. Al romperse deja una onda chica.
// ---------------------------------------------------------------------------
static float g_pmShown = 0.0f;  // progreso dibujado (solo el hilo de ImGui)

static void RenderPacketMine(ImDrawList* dl) {
	if (!pmRender || !g_viewValid) return;
	PmView v;
	{
		std::lock_guard<std::mutex> lock(g_pmMutex);
		v = g_pmShared;
	}
	if (!v.active) {
		g_pmShown = 0.0f;
		return;
	}
	float target = ImClamp(v.progress + v.perSecond * (float)ImClamp(PmClock() - v.stamp, 0.0, 0.25), 0.0f, 1.0f);
	// la barra solo sube suave; si el progreso volvio a 0 (otro bloque) salta
	if (target < g_pmShown - 0.2f) g_pmShown = target;
	g_pmShown += (target - g_pmShown) * ImMin(1.0f, ImGui::GetIO().DeltaTime * 18.0f);
	float p = ImClamp(g_pmShown, 0.0f, 1.0f);
	float now = (float)ImGui::GetTime();

	glm::vec3 base((float)v.pos.x, (float)v.pos.y, (float)v.pos.z);
	ImVec4 col = ExLerpColor(pmStartColor, pmEndColor, p);
	float inset = 0.5f * (1.0f - (0.15f + 0.85f * p));
	float pulse = fxPulse ? 0.85f + 0.15f * sinf(now * 5.0f) : 1.0f;
	ImVec4 fill(col.x, col.y, col.z, col.w * (0.22f + 0.18f * p) * pulse);
	ImVec4 line(col.x, col.y, col.z, ImMin(1.0f, col.w * 1.1f));
	float th = ImMax(1.0f, 1.4f * scaleGlobal);
	ExDrawBox(dl, base + glm::vec3(inset), base + glm::vec3(1.0f - inset), fill, line, th);
	// contorno tenue del bloque entero
	ExDrawBox(dl, base, base + glm::vec3(1.0f), ImVec4(0, 0, 0, 0), ImVec4(line.x, line.y, line.z, 0.35f), ImMax(1.0f, scaleGlobal));
	ExDrawProgress(dl, base, base + glm::vec3(1.0f), p, 1.0f);
	if (fxText) {
		ImVec2 s;
		if (GatyoWorldToScreen(g_view, base + glm::vec3(0.5f, 1.25f, 0.5f), s)) {
			char buf[24];
			snprintf(buf, sizeof(buf), v.city ? "CITY %d%%" : "%d%%", (int)(p * 100.0f));
			ExText(dl, s, buf, GatyoU32(ImVec4(fxTextColor[0], fxTextColor[1], fxTextColor[2], fxTextColor[3])), 11.0f * ImMax(0.6f, scaleGlobal));
		}
	}
}
