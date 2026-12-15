#pragma once
// Combate auxiliar de la suite cpvp, portado por RE con los mismos ajustes:
//
//   Criticals   Packet Fall: el primer golpe se retiene, los dos paquetes de
//               movimiento siguientes suben el Y (+0.42 y +0.3, un salto
//               falso) y recien ahi sale el golpe, ya cayendo
//   Hitbox      agranda la caja (ancho y alto) de los jugadores, y de los mobs
//               si se pide; al apagarlo cada actor vuelve a su tamaño
//   BlockReach  alcance de colocar y romper (GameMode::getPickRange)
//   FastUse     mientras usas un item (botellas de experiencia con OnlyXP),
//               cada Delay ticks lo usa UsePerTick veces
//   Switcher    recorre los slots de la hotbar al pegar (o solo, cada Delay
//               ticks); DoubleSwitch alterna entre el 1 y el 2
//   EatFix      si comiendo una manzana dorada deja de sonar el mordisco por
//               Timeout ticks, suelta el item y vuelve a empezar a comer
//   AutoBowRelease  mientras mantienes el arco lo suelta tras Delay ticks
//               tensando y lo vuelve a usar (GameMode::baseUseItem): flechas
//               seguidas. El "boton derecho apretado" del original sale de
//               los hooks: el juego usa el arco (lo tocaste) y no lo solto
//               (no levantaste el dedo). Tras una suelta propia, si el juego no
//               lo volvio a tensar solo (lo hace cada 200 ms mientras el dedo
//               sigue abajo), se toma como dedo levantado.
//
// AntiCrystal, CrystalPlacer y AutoTotem (el Offhand) usan esta misma tabla de
// ajustes pero viven en sus archivos.

float hbHeight = 2.0f, hbWidth = 4.0f;
bool hbMobs = false;
float blockReachValue = 7.0f;
int fuDelay = 1, fuUsePerTick = 1;
bool fuOnlyXP = false;
bool swDoubleSwitch = false, swAutoSwitch = false;
int swSlots = 0, swDelay = 0;
float efTimeout = 10.0f;
int abrDelay = 5;

static bool SwShowSlots() { return !swDoubleSwitch; }
static bool SwShowDelay() { return swAutoSwitch; }

static const MsItem kHitboxItems[] = {
	MsFloat("hbHeight", &hbHeight, 1.2f, 5.0f, "%.1f", "Alto|Height"),
	MsFloat("hbWidth", &hbWidth, 0.6f, 5.0f, "%.1f", "Ancho|Width"),
	MsBool("hbMobs", &hbMobs, "Mobs|Mobs", "También agranda a los mobs.|Also enlarges mobs."),
};
static const MsItem kBlockReachItems[] = {
	MsFloat("blockReachValue", &blockReachValue, 7.0f, 20.0f, "%.1f", "Alcance|Reach", "Hasta dónde llegas para colocar y romper bloques.|How far you reach to place and break blocks."),
};
static const MsItem kFastUseItems[] = {
	MsInt("fuDelay", &fuDelay, 0, 20, "Espera|Delay"),
	MsInt("fuUsePerTick", &fuUsePerTick, 1, 64, "Usos por tick|UsePerTick", "Cuántas veces se usa el item en cada ronda.|How many times to use each tick."),
	MsBool("fuOnlyXP", &fuOnlyXP, "Solo XP|OnlyXP", "Solo con botellas de experiencia.|Only fast use for xp bottle."),
};
static const MsItem kSwitcherItems[] = {
	MsBool("swDoubleSwitch", &swDoubleSwitch, "Doble cambio|DoubleSwitch", "Alterna entre los slots 1 y 2.|Alternate between slots 1 and 2."),
	MsBool("swAutoSwitch", &swAutoSwitch, "Cambio automático|AutoSwitch", "Cambia solo en vez de esperar a pegar.|Switch automatically instead of only after attacks."),
	MsInt("swSlots", &swSlots, 0, 8, "Slots|Slots", "Último slot de la hotbar en el ciclo (0 = el primero).|Last hotbar slot included in the cycle (0 = the first).", SwShowSlots),
	MsInt("swDelay", &swDelay, 0, 5, "Espera|Delay", "Ticks entre cambios automáticos.|Ticks between automatic switches.", SwShowDelay),
};
static const MsItem kAutoBowReleaseItems[] = {
	MsLabel("General|General"),
	MsInt("abrDelay", &abrDelay, 5, 32, "Espera|Delay", "Ticks tensando el arco antes de soltarlo.|Ticks the bow is drawn before it is released."),
};
static const MsItem kEatFixItems[] = {
	MsFloat("efTimeout", &efTimeout, 3.0f, 20.0f, "%.0f", "Tiempo de espera|Timeout", "Ticks sin sonido de comer antes de volver a empezar.|Ticks without eat sound before restarting."),
};

#if defined(__aarch64__)
namespace Cp {
	enum : uintptr_t {
		// GameMode (vtable 0x1037C3A8): 12 useItem(ItemStack&), 17 releaseUsingItem()
		GameModeUseItem = 0xCCC4438,
		GameModeReleaseUsingItem = 0xCCC4C38,
	};
	static const int kAuthPosY = 0x38;  // PlayerAuthInputPacket: Y (ver anticrystal_gatyo.h)
	static const uint32_t kSoundEat = 31;  // LevelSoundEvent::Eat
	static const int kSoundEvent = 80, kSoundPos = 84;  // LevelSoundEventPacket (los de GatyoNet)
}

// ---------------------------------------------------------------------------
// Criticals (Packet Fall)
// ---------------------------------------------------------------------------
static std::atomic<int> g_critState{0};   // 0 libre, 1 y 2 subiendo, 3 listo para pegar
static std::atomic<bool> g_critDone{false};

// Desde GameMode::attack (visuals_gatyo.h). true = el golpe se retiene.
static bool CriticalsOnAttack(Actor* target) {
	if (!criticals || panic || isLANGame || !localPlayer || !target) return false;
	BlockSource* region = localPlayer->getDimensionBlockSource();
	if (CpInWater(localPlayer, region) || CpInLava(localPlayer, region)) {
		g_critState = 0;
		g_critDone = false;
		return false;
	}
	int state = g_critState.load();
	if (state == 3) {
		g_critDone = true;
		return false;
	}
	if (state == 0) {
		g_critDone = false;
		g_critState = 1;
	}
	return true;
}

// Desde el PlayerAuthInputPacket: el salto falso.
static void CriticalsOnAuthInput(void* packet) {
	if (!criticals || panic || !packet) return;
	float* y = (float*)((char*)packet + Cp::kAuthPosY);
	switch (g_critState.load()) {
		case 1:
			*y += 0.42f;
			g_critState = 2;
			break;
		case 2:
			*y += 0.3f;
			g_critState = 3;
			break;
		case 3:
			if (g_critDone.load()) {
				g_critState = 0;
				g_critDone = false;
			}
			break;
	}
}

// Las auras: el golpe saldra con el critico listo.
static bool CriticalsHolding() {
	return criticals && g_critState.load() != 0 && g_critState.load() != 3;
}

// ---------------------------------------------------------------------------
// Hitbox
// ---------------------------------------------------------------------------
static std::unordered_map<Actor*, vec2_t> g_hbOriginal;

static void HitboxRestore(Level* level) {
	if (g_hbOriginal.empty()) return;
	if (level) {
		for (Mob* mob : level->getRuntimeActorList()) {
			auto it = g_hbOriginal.find((Actor*)mob);
			if (it == g_hbOriginal.end()) continue;
			vec2_t* dim = mob->getAABBDim();
			if (dim) *dim = it->second;
		}
	}
	g_hbOriginal.clear();
}

static bool HitboxTargetValid(Actor* a, LocalPlayer* lp) {
	if (!a || a == (Actor*)lp || !GaxValid(a)) return false;
	if (a->getEntityTypeId() == kGaxPlayerType) {
		AcEntity e;
		return AcCheckPlayer((Player*)a, lp, e);
	}
	return hbMobs && MobDetected(a->getEntityTypeId()) && ((Mob*)a)->getHealth() > 0;
}

static void HitboxOnNormalTick(LocalPlayer* lp, Level* level) {
	static bool wasOn = false;
	if (!hitBox || panic || !lp || !level) {
		if (wasOn) HitboxRestore(level);  // onDisable
		wasOn = false;
		return;
	}
	wasOn = true;
	for (Mob* mob : level->getRuntimeActorList()) {
		if (!HitboxTargetValid(mob, lp)) continue;
		vec2_t* dim = mob->getAABBDim();
		if (!dim) continue;
		if (g_hbOriginal.find((Actor*)mob) == g_hbOriginal.end()) g_hbOriginal[(Actor*)mob] = *dim;
		dim->y = hbHeight;
		dim->x = hbWidth;
	}
	// actores que ya no estan: se olvidan
	if (g_hbOriginal.size() > 256) g_hbOriginal.clear();
}

// ---------------------------------------------------------------------------
// FastUse y EatFix: GameMode::useItem
// ---------------------------------------------------------------------------
static std::atomic<uint32_t> g_useHeldTick{0};     // ultimo useItem del jugador
static std::atomic<uint32_t> g_eatStartTick{0};    // empezo a comer una manzana
static std::atomic<bool> g_eatReleased{true};
static bool g_cpInsideUse = false;                 // nuestras llamadas no se cuentan
static bool g_cpInsideRelease = false;             // idem para releaseUsingItem
// AutoBowRelease: el jugador mantiene el arco (lo uso el juego y no lo solto) y
// si el juego lo volvio a usar despues de la ultima suelta propia.
static std::atomic<bool> g_abrHold{false}, g_abrGameUse{false};

static bool CpIsGapple(void* stack) {
	return AcStackIs(stack, Ac::NameGoldenApple) || AcStackIs(stack, Ac::NameEnchantedApple);
}

static bool (*old_GameMode_useItem)(GameMode*, void*);
static bool GameMode_useItem(GameMode* gm, void* stack) {
	if (!panic && !g_cpInsideUse && localPlayer && gm == localPlayer->getGameMode()) {
		g_useHeldTick = g_acTick;
		if (strcmp(AcItemName(stack), "bow") == 0) {
			g_abrHold = true;
			g_abrGameUse = true;
		}
		if (CpIsGapple(stack)) {
			// la misma ventana de comer de la suite de cristales
			g_acUseTick = g_acTick;
			if (g_eatReleased.load()) g_eatStartTick = g_acTick;
			g_eatReleased = false;
		}
	}
	return old_GameMode_useItem(gm, stack);
}

static void (*old_GameMode_releaseUsingItem)(GameMode*);
static void GameMode_releaseUsingItem(GameMode* gm) {
	if (localPlayer && gm == localPlayer->getGameMode()) {
		g_eatReleased = true;
		if (!g_cpInsideRelease) g_abrHold = false;  // el dedo se levanto
	}
	old_GameMode_releaseUsingItem(gm);
}

static void CpUseItem(GameMode* gm, void* stack) {
	g_cpInsideUse = true;
	OffhandFn<bool (*)(GameMode*, void*)>(Cp::GameModeUseItem)(gm, stack);
	g_cpInsideUse = false;
}

static void FastUseOnNormalTick(LocalPlayer* lp, GameMode* gm) {
	static int counter = 0;
	if (!fastUse || panic || !lp || !gm) {
		counter = 0;
		return;
	}
	// "el boton de usar sigue apretado": el juego repite useItem mientras se
	// mantiene, asi que vale haberlo visto hace muy poco
	if (AcTicksSince(g_useHeldTick.load()) > 5) return;
	void* held = AcHeldItem(lp);
	if (!CpStackValid(held)) return;
	if (fuOnlyXP && strcmp(AcItemName(held), "experience_bottle") != 0) return;
	if (counter < fuDelay) {
		counter++;
		return;
	}
	for (int i = 0; i < fuUsePerTick; i++) CpUseItem(gm, held);
	counter = 0;
}

// EatFix: el sonido de comer (LevelSoundEvent Eat) lo avisa netinject.
static std::atomic<int> g_efTicks{0};
static std::atomic<int> g_efLastSound{-1};

static void EatFixOnLevelSound(const char* packet) {
	if (!eatFix || !localPlayer) return;
	if (*(const uint32_t*)(packet + Cp::kSoundEvent) != Cp::kSoundEat) return;
	// el mordisco cerca del jugador (el sonido no trae a quien come)
	const float* p = (const float*)(packet + Cp::kSoundPos);
	GaxV3 me = GaxPos(localPlayer);
	if (AcDist3F(p[0], p[1], p[2], me.x, me.y, me.z) > 3.0f) return;
	g_efLastSound = g_efTicks.load();
}

static void EatFixOnNormalTick(LocalPlayer* lp, GameMode* gm) {
	static bool active = false, restart = false;
	static int last = -1;
	if (!eatFix || panic || !lp || !gm) {
		active = restart = false;
		last = -1;
		return;
	}
	int ticks = ++g_efTicks;
	int sound = g_efLastSound.exchange(-1);
	if (sound >= 0) last = sound;
	void* held = AcHeldItem(lp);
	if (!CpIsGapple(held)) {
		active = false;
		last = -1;
		return;
	}
	if (restart) {
		CpUseItem(gm, held);
		g_eatStartTick = g_acTick;
		g_eatReleased = false;
		last = ticks;
		restart = false;
		return;
	}
	bool eating = !g_eatReleased.load() && AcTicksSince(g_eatStartTick.load()) <= 40;
	if (!eating) {
		active = false;
		return;
	}
	if (!active) {
		last = ticks;
		active = true;
	}
	if (last >= 0 && (float)(ticks - last) > efTimeout) {
		g_cpInsideRelease = true;
		OffhandFn<void (*)(GameMode*)>(Cp::GameModeReleaseUsingItem)(gm);
		g_cpInsideRelease = false;
		g_eatReleased = true;
		active = false;
		restart = true;
		last = -1;
	}
}

// ---------------------------------------------------------------------------
// AutoBowRelease
// ---------------------------------------------------------------------------
enum AbrStatus { ABR_ST_IDLE, ABR_ST_WAIT, ABR_ST_DRAWING };
static std::atomic<int> g_abrStatus{ABR_ST_IDLE};

static std::string AutoBowReleaseStatusText() {
	switch (g_abrStatus.load()) {
		case ABR_ST_WAIT: return MsText("mantén el arco tensado|hold the bow drawn");
		case ABR_ST_DRAWING: return MsText("tensando y soltando|drawing and releasing");
	}
	return T(S_AcxStOff);
}

static void AutoBowReleaseOnNormalTick(LocalPlayer* lp, GameMode* gm) {
	static int tickDelay = 0;
	if (!autoBowRelease || panic || !lp) {
		g_abrStatus = ABR_ST_IDLE;
		return;
	}
	if (!inHudScreen) return;  // canUseMoveKeys: sin pantallas abiertas
	if (!g_abrHold) {          // isRightClickDown
		g_abrStatus = ABR_ST_WAIT;
		return;
	}
	if (!gm) return;
	void* carried = AcHeldItem(lp);
	if (!CpStackValid(carried)) {
		tickDelay = 0;
		return;
	}
	if (strcmp(AcItemName(carried), "bow") != 0) {
		tickDelay = 0;
		g_abrHold = false;  // otro item: el arco ya no se mantiene
		return;
	}
	g_abrStatus = ABR_ST_DRAWING;
	if (DxItemUseDuration(lp) == 0) {
		// despues de una suelta propia el juego lo vuelve a tensar solo si el
		// dedo sigue abajo; si no lo hizo, el dedo se levanto
		if (!g_abrGameUse) {
			g_abrHold = false;
			g_abrStatus = ABR_ST_WAIT;
			tickDelay = 0;
			return;
		}
		CpUseItem(gm, carried);  // GameMode::baseUseItem
		tickDelay = 0;
	} else if (tickDelay >= abrDelay) {
		g_abrGameUse = false;
		g_cpInsideRelease = true;
		OffhandFn<void (*)(GameMode*)>(Cp::GameModeReleaseUsingItem)(gm);
		g_cpInsideRelease = false;
		tickDelay = 0;
	} else {
		tickDelay++;
	}
}

// ---------------------------------------------------------------------------
// Switcher
// ---------------------------------------------------------------------------
static int g_swNext = 0;
static bool g_swToggle = false;

static void SwitcherStep(LocalPlayer* lp) {
	if (!lp) return;
	if (swDoubleSwitch) {
		g_swToggle = !g_swToggle;
		AcWriteClientSlot(lp, g_swToggle ? 0 : 1);
		return;
	}
	AcWriteClientSlot(lp, g_swNext);
	g_swNext = g_swNext < swSlots ? g_swNext + 1 : 0;
}

static void SwitcherOnAttack() {
	if (!switcher || panic || swAutoSwitch) return;
	SwitcherStep(localPlayer);
}

static void SwitcherOnNormalTick(LocalPlayer* lp) {
	static int counter = 0;
	static bool wasOn = false;
	if (!switcher || panic) {
		wasOn = false;
		return;
	}
	if (!wasOn) {  // onEnable
		g_swNext = 0;
		g_swToggle = false;
		counter = 0;
	}
	wasOn = true;
	if (!swAutoSwitch || !lp) return;
	if (++counter > swDelay) {
		counter = 0;
		SwitcherStep(lp);
	}
}

static void CpvpCombatOnNormalTick(LocalPlayer* lp, Level* level, GameMode* gm) {
	HitboxOnNormalTick(lp, level);
	FastUseOnNormalTick(lp, gm);
	EatFixOnNormalTick(lp, gm);
	AutoBowReleaseOnNormalTick(lp, gm);
	SwitcherOnNormalTick(lp);
}

static void CpvpCombatReset() {
	g_hbOriginal.clear();
	g_critState = 0;
	g_critDone = false;
}
#else
static bool CriticalsOnAttack(Actor*) { return false; }
static void CriticalsOnAuthInput(void*) {}
static void SwitcherOnAttack() {}
static void EatFixOnLevelSound(const char*) {}
static void CpvpCombatOnNormalTick(LocalPlayer*, Level*, GameMode*) {}
static void CpvpCombatReset() {}
static std::string AutoBowReleaseStatusText() { return ""; }
#endif

MS_REGISTER_TOGGLE(criticals);
MS_REGISTER(hitBox, kHitboxItems);
MS_REGISTER(blockReach, kBlockReachItems);
MS_REGISTER(fastUse, kFastUseItems);
MS_REGISTER(switcher, kSwitcherItems);
MS_REGISTER(eatFix, kEatFixItems);
MS_REGISTER(autoBowRelease, kAutoBowReleaseItems, AutoBowReleaseStatusText);
