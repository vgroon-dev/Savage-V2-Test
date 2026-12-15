#pragma once
// KillAura+ y CrystalAura: el KillAura y el AutoCrystal de la suite cpvp,
// portados desde la version de PC que ya tenia GatoClient.
//
//   KillAura+   Weapon Sword (pega con la espada de la mano; Switcher la
//               elige), Silent (espada solo del lado del servidor) o Spoof
//               (la mejor arma de la hotbar en cada golpe). Rotate Always /
//               OnHit / None, en el paquete (Silent Rotation) o con la camara.
//               Pausa mientras PacketMine mina y deja que Criticals retenga
//               el golpe; el jugador falso va ultimo en la lista
//   CrystalAura coloca y rompe cristales: lista de colocaciones por anillos
//               alrededor del rival (Proximity, 7 alturas), dano con la
//               formula del original (centro en los pies del rival), Waste
//               Amount colocaciones por tick, Terrain de obsidiana, ID Predict
//               (antes de colocar golpea con el arma los IDs que siguen al
//               mayor de los cristales rompibles: el puesto el tick anterior
//               se rompe sin esperar a que llegue) y la integracion con
//               KillAura+: con su objetivo, el slot final es el arma del KA
//
// Diferencias de plataforma: el ataque y la colocacion "por paquete" salen por
// GameMode::attack / buildBlock (arman la misma transaccion); los golpes del
// ID Predict van por la transaccion de AutoCrystalX (AcxSendIdAttack).

int kpWeapon = 2;        // Sword, Silent, Spoof
bool kpSwitcher = false;
int kpReturnSlot = 3;
bool kpPacket = true;
int kpRotate = 2;        // Always, OnHit, None
bool kpSilentRot = true, kpSwing = true, kpEatStop = true;
int kpSwingDelay = 0;
int kpTargetMode = 1;    // Original, Players Only
float kpRange = 10.0f, kpWallRange = 10.0f;
int kpAttack = 1;        // Single, Multi
int kpAttackDelay = 0, kpSwitchDelay = 0;

bool caPlace = true, caPacketPlace = true, caBreak = true, caPacketAttack = true;
bool caExtrapolate = false;
int caExtrapolateAmount = 3;
float caPlaceDelay = 1.0f, caBreakDelay = 1.0f;
bool caPlaceSwing = true, caBreakSwing = true;
int caSwitch = 2;        // None, Normal, Silent, Packet
bool caSmartSpeed = true;
float caTargetRange = 12.0f, caPlaceRange = 6.0f, caBreakRange = 6.0f, caProximity = 4.0f;
float caEnemyDamage = 0.0f, caSelfDamage = 20.0f;
int caWaste = 2;
bool caIdPredict = true;
int caPackets = 4;
float caIdDelay = 0.0f;
bool caTerrain = false, caPacketTerrain = false, caAirPlace = false;
float caMinDamage = 6.0f;
int caTerrainProx = 4, caTerrainDelay = 0;
int caPriority = 1;      // Distance, Damage
bool caEatStop = true;
int caEatStopMode = 1;   // Original, Safe Eat
bool caJava = false, caRotate = false, caPacketRot = false, caSelf = false;
bool caRender = false, caRenderDamage = false, caFade = true, caLerp = true, caFlat = false;
float caFadeDuration = 1.0f, caSpeed = 10.0f;
float caFillColor[4] = {1, 1, 1, 0.24f}, caLineColor[4] = {1, 1, 1, 0.24f}, caTextColor[4] = {1, 1, 1, 1};

static bool KpShowReturn() { return kpSwitcher; }
static bool KpShowSilentRot() { return kpRotate != 2; }
static bool KpShowSwingDelay() { return kpSwing; }
static bool CaShowExtrap() { return caExtrapolate; }
static bool CaShowId() { return caIdPredict; }
static bool CaShowTerrain() { return caTerrain; }
static bool CaShowEatMode() { return caEatStop; }
static bool CaShowRender() { return caRender; }

static const MsItem kKillAuraPlusItems[] = {
	MsLabel("General|General"),
	MsBool("kpEatStop", &kpEatStop, "Pausa al comer|Eat Stop", "No pega mientras usas un item.|Pause attacks while using an item."),
	MsEnum("kpWeapon", &kpWeapon, "Espada|Sword;Silencioso|Silent;Spoof", "Arma|Weapon", "Espada: la de la mano. Silencioso: espada solo del lado del servidor. Spoof: la mejor arma en cada golpe.|Sword: held sword. Silent: server-side sword. Spoof: strongest hotbar weapon for each attack."),
	MsBool("kpSwitcher", &kpSwitcher, "Switcher|Switcher", "Elige una espada al prender y el slot de vuelta al apagar.|Select a sword while enabled and the return slot when disabled."),
	MsInt("kpReturnSlot", &kpReturnSlot, 1, 9, "Slot de vuelta|Return Slot", nullptr, KpShowReturn),
	MsBool("kpPacket", &kpPacket, "Paquete|Packet", "Ataca con una transacción en vez del GameMode.|Attack with an inventory packet instead of GameMode."),
	MsEnum("kpRotate", &kpRotate, "Siempre|Always;Al pegar|OnHit;Nunca|None", "Rotar|Rotate"),
	MsBool("kpSilentRot", &kpSilentRot, "Rotación silenciosa|Silent Rotation", "Solo en el paquete, sin mover la cámara.|Rotate sent packets without moving the visible camera.", KpShowSilentRot),
	MsBool("kpSwing", &kpSwing, "Animación|Swing"),
	MsInt("kpSwingDelay", &kpSwingDelay, 0, 20, "Espera de animación|Swing Delay", nullptr, KpShowSwingDelay),
	MsLabel("Objetivos|Targeting"),
	MsEnum("kpTargetMode", &kpTargetMode, "Original;Solo jugadores|Players Only", "Objetivos|Target Mode"),
	MsFloat("kpRange", &kpRange, 1.0f, 10.0f, "%.1f", "Alcance|Range"),
	MsFloat("kpWallRange", &kpWallRange, 0.0f, 10.0f, "%.1f", "Alcance tras pared|Wall Range", "0 desactiva los golpes a través de bloques.|0 disables wall attacks."),
	MsEnum("kpAttack", &kpAttack, "Uno|Single;Varios|Multi", "Ataque|Attack"),
	MsLabel("Tiempos|Timing"),
	MsInt("kpAttackDelay", &kpAttackDelay, 0, 20, "Espera entre golpes|Attack Delay"),
	MsInt("kpSwitchDelay", &kpSwitchDelay, 0, 20, "Espera de cambio|Switch Delay", "Ticks antes de que Silencioso cambie a la espada.|Ticks before Silent can switch to a sword."),
};
static const MsItem kCrystalAuraItems[] = {
	MsLabel("Colocación|Placement"),
	MsBool("caPlace", &caPlace, "Colocar|Place"),
	MsBool("caPacketPlace", &caPacketPlace, "Colocar por paquete|Packet Place"),
	MsBool("caBreak", &caBreak, "Romper|Break"),
	MsBool("caPacketAttack", &caPacketAttack, "Romper por paquete|Packet Attack"),
	MsBool("caExtrapolate", &caExtrapolate, "Extrapolar|Extrapolate"),
	MsInt("caExtrapolateAmount", &caExtrapolateAmount, 1, 5, "Cantidad|Extrapolate Amount", nullptr, CaShowExtrap),
	MsFloat("caPlaceDelay", &caPlaceDelay, 0.0f, 20.0f, "%.1f", "Espera al colocar|Place Delay"),
	MsFloat("caBreakDelay", &caBreakDelay, 0.0f, 20.0f, "%.1f", "Espera al romper|Break Delay"),
	MsBool("caPlaceSwing", &caPlaceSwing, "Animación al colocar|Place Swing"),
	MsBool("caBreakSwing", &caBreakSwing, "Animación al romper|Break Swing"),
	MsEnum("caSwitch", &caSwitch, "Ninguno|None;Normal;Silencioso|Silent;Paquete|Packet", "Cambio de slot|Switch Mode"),
	MsBool("caSmartSpeed", &caSmartSpeed, "Velocidad inteligente|Smart Speed", "Sin KillAura+ baja la espera de colocar.|Without KillAura+ it lowers the place delay."),
	MsFloat("caTargetRange", &caTargetRange, 1.0f, 20.0f, "%.1f", "Alcance al rival|Target Range"),
	MsFloat("caPlaceRange", &caPlaceRange, 1.0f, 12.0f, "%.1f", "Alcance de colocación|Place Range"),
	MsFloat("caBreakRange", &caBreakRange, 1.0f, 12.0f, "%.1f", "Alcance de rotura|Break Range"),
	MsFloat("caProximity", &caProximity, 1.0f, 12.0f, "%.0f", "Proximidad|Proximity"),
	MsFloat("caEnemyDamage", &caEnemyDamage, 0.0f, 20.0f, "%.1f", "Daño al rival|Enemy Damage"),
	MsFloat("caSelfDamage", &caSelfDamage, 0.0f, 20.0f, "%.1f", "Daño propio|Self Damage"),
	MsInt("caWaste", &caWaste, 1, 5, "Colocaciones por tick|Waste Amount"),
	MsBool("caIdPredict", &caIdPredict, "ID Predict|IDPredict", "Predice y golpea los runtime IDs de los próximos cristales.|Predict and attack upcoming crystal runtime IDs."),
	MsInt("caPackets", &caPackets, 1, 30, "Paquetes|Packets", "Cantidad de paquetes del ID Predict.|Number of IDPredict packets.", CaShowId),
	MsFloat("caIdDelay", &caIdDelay, 0.0f, 20.0f, "%.1f", "Espera de ID|ID Delay", "Espera en ticks.|Delay in ticks.", CaShowId),
	MsLabel("Terreno|BasePlace"),
	MsBool("caTerrain", &caTerrain, "Terreno|Terrain", "Pone obsidiana donde un cristal haría daño.|Places obsidian where a crystal would deal damage."),
	MsBool("caPacketTerrain", &caPacketTerrain, "Terreno por paquete|Packet Terrain", nullptr, CaShowTerrain),
	MsBool("caAirPlace", &caAirPlace, "Colocar en el aire|AirPlace", nullptr, CaShowTerrain),
	MsFloat("caMinDamage", &caMinDamage, 0.0f, 20.0f, "%.1f", "Daño mínimo|Min Damage", nullptr, CaShowTerrain),
	MsInt("caTerrainProx", &caTerrainProx, 1, 10, "Proximidad del terreno|Terrain Proximity", nullptr, CaShowTerrain),
	MsInt("caTerrainDelay", &caTerrainDelay, 0, 20, "Espera del terreno|Terrain Delay", nullptr, CaShowTerrain),
	MsLabel("Otros|Other"),
	MsEnum("caPriority", &caPriority, "Distancia|Distance;Daño|Damage", "Prioridad|Priority"),
	MsBool("caEatStop", &caEatStop, "Pausa al comer|EatStop"),
	MsEnum("caEatStopMode", &caEatStopMode, "Original;Comer seguro|Safe Eat", "Modo de pausa|EatStop Mode", nullptr, CaShowEatMode),
	MsBool("caJava", &caJava, "Java|Java", "Un bloque de aire encima basta (Java).|One air block above is enough (Java)."),
	MsBool("caRotate", &caRotate, "Rotar|Rotate"),
	MsBool("caPacketRot", &caPacketRot, "Rotación por paquete|PacketRot"),
	MsBool("caSelf", &caSelf, "Propio|Self", "Tú también eres objetivo (pruebas).|You are a target too (testing)."),
	MsLabel("Render|Render"),
	MsBool("caRender", &caRender, "Mostrar|Render"),
	MsBool("caRenderDamage", &caRenderDamage, "Mostrar daño|Render Damage", nullptr, CaShowRender),
	MsBool("caFade", &caFade, "Desvanecer|Fade", nullptr, CaShowRender),
	MsFloat("caFadeDuration", &caFadeDuration, 0.1f, 3.0f, "%.1f s", "Duración|Fade Duration", nullptr, CaShowRender),
	MsBool("caLerp", &caLerp, "Deslizar|Lerp", nullptr, CaShowRender),
	MsFloat("caSpeed", &caSpeed, 1.0f, 20.0f, "%.0f", "Velocidad|Speed", nullptr, CaShowRender),
	MsBool("caFlat", &caFlat, "Plano|Flat", nullptr, CaShowRender),
	MsColor("caFillColor", caFillColor, "Relleno|Fill Color", CaShowRender),
	MsColor("caLineColor", caLineColor, "Borde|Line Color", CaShowRender),
	MsColor("caTextColor", caTextColor, "Texto|Text Color", CaShowRender),
};

static ExOverlay g_caOverlay;

#if defined(__aarch64__)
// ---------------------------------------------------------------------------
// Comun
// ---------------------------------------------------------------------------
static int g_cpServerSlot = -1;  // ultimo slot anunciado por estas auras

static void CpSendSlot(LocalPlayer* lp, int slot) {
	if (slot < 0 || slot > 8) return;
	AcSendMobEquipment(lp, (void*)CI, slot);
	g_cpServerSlot = slot;
}
static int CpServerSlot(LocalPlayer* lp) {
	return g_cpServerSlot >= 0 ? g_cpServerSlot : AcClientSlot(lp);
}

static bool CpIsSword(void* stack) {
	return CpStackValid(stack) && strstr(AcItemName(stack), "_sword") != nullptr;
}

static int CpBestSword(LocalPlayer* lp) {
	void* c = AcContainer(lp);
	int best = -1;
	float score = -1.0f;
	for (int i = 0; i < kAcHotbarSlots; i++) {
		void* s = AcItemInSlot(c, i);
		if (!CpIsSword(s)) continue;
		float sc = P9WeaponScore(AcItemName(s));
		if (sc > score) {
			score = sc;
			best = i;
		}
	}
	return best;
}

static void CpAimAngles(const GaxV3& from, const GaxV3& to, float& yaw, float& pitch) {
	float dx = to.x - from.x, dy = to.y - from.y, dz = to.z - from.z;
	yaw = atan2f(dz, dx) * 180.0f / 3.1415927f - 90.0f;
	pitch = -atan2f(dy, sqrtf(dx * dx + dz * dz)) * 180.0f / 3.1415927f;
}

// ---------------------------------------------------------------------------
// KillAura+
// ---------------------------------------------------------------------------
struct KpState {
	Actor* target = nullptr;
	std::vector<Actor*> targets;
	int weaponSlot = -1;
	int attackCounter = 0, swingCounter = 0, switchCounter = 0, mineWait = 0, rotateTicks = 0;
	bool silentSwitched = false, pendingRestore = false, pendingReturn = false;
	bool rotating = false;
	float yaw = 0.0f, pitch = 0.0f;
};
static KpState g_kp;

static void KpRestoreSilent(LocalPlayer* lp) {
	if (!g_kp.silentSwitched) return;
	int s = AcClientSlot(lp);
	if (s >= 0 && s < 9 && CpServerSlot(lp) != s) CpSendSlot(lp, s);
	g_kp.silentSwitched = false;
}

static bool KpCanSee(LocalPlayer* lp, BlockSource* region, Actor* a) {
	GaxV3 eye = GaxPos(lp);
	const GaxBox& b = GaxAABB(a);
	return ExSeenPercent(region, b, glm::vec3(eye.x, eye.y, eye.z), nullptr) > 0.0f;
}

static bool KpValid(LocalPlayer* lp, BlockSource* region, Actor* a, float& dist) {
	if (!a || a == (Actor*)lp || !GaxValid(a)) return false;
	bool fake = GaxIsFake(a) || FakePlayerIsNpc(a);
	int type = fake ? kGaxPlayerType : a->getEntityTypeId();
	if (kpTargetMode == 1 && type != kGaxPlayerType) return false;
	dist = AcDistTo(GaxPos(lp), GaxPos(a));
	float maxRange = ImMax(kpWallRange, kpRange);
	if (dist > maxRange) return false;
	if (type == kGaxPlayerType && !fake) {
		AcEntity e;
		if (!AcCheckPlayer((Player*)a, lp, e)) return false;
		if (((Player*)a)->getNameTag().empty()) return false;
	} else if (!fake) {
		if (!MobDetected(type) || ((Mob*)a)->getHealth() <= 0) return false;
	} else if (FakePlayerHealth() <= 0) {
		return false;
	}
	return (KpCanSee(lp, region, a) ? kpRange : kpWallRange) >= dist;
}

static void KpHit(LocalPlayer* lp, GameMode* gm, Actor* a) {
	if (GaxIsFake(a)) {
		FakePlayerAuraHit(lp);
	} else {
		bool needSwitch = kpWeapon == 1 && g_kp.weaponSlot != AcClientSlot(lp);
		int saved = AcClientSlot(lp);
		// Silent: el servidor ya tiene la espada; la mano local se presta un instante
		if (needSwitch) AcWriteClientSlot(lp, g_kp.weaponSlot);
		AcAttack(gm, a);
		if (needSwitch) AcWriteClientSlot(lp, saved);
	}
	g_kp.attackCounter = 0;
	g_kp.rotateTicks = 1;
}

static void KillAuraPlusOnNormalTick(LocalPlayer* lp, Level* level, GameMode* gm, BlockSource* region) {
	static bool wasOn = false;
	if (lp && g_kp.pendingReturn) {
		KpRestoreSilent(lp);
		int slot = ImClamp(kpReturnSlot, 1, 9) - 1;
		if (slot != AcClientSlot(lp)) {
			AcWriteClientSlot(lp, slot);
			CpSendSlot(lp, slot);
		}
		g_kp.pendingReturn = false;
	}
	if (lp && g_kp.pendingRestore) {
		KpRestoreSilent(lp);
		g_kp.pendingRestore = false;
	}
	if (!kaPlus || panic || !lp || !level || !gm || !region) {
		if (wasOn) {  // onDisable
			if (g_kp.silentSwitched) g_kp.pendingRestore = true;
			if (kpSwitcher) g_kp.pendingReturn = true;
		}
		g_kp.target = nullptr;
		g_kp.targets.clear();
		g_kp.rotating = false;
		wasOn = false;
		return;
	}
	if (!wasOn) {  // onEnable
		g_kp.attackCounter = kpAttackDelay;
		g_kp.swingCounter = g_kp.switchCounter = g_kp.mineWait = g_kp.rotateTicks = 0;
	}
	wasOn = true;
	g_kp.target = nullptr;
	g_kp.targets.clear();
	g_kp.weaponSlot = -1;
	g_kp.rotating = false;
	if (lp->getHealth() <= 0) {
		KpRestoreSilent(lp);
		return;
	}
	if (kpEatStop && CpUsingItem(lp)) return;

	if (kpSwitcher && kpWeapon == 0) {
		int best = CpBestSword(lp);
		if (best >= 0 && best != AcClientSlot(lp)) {
			AcWriteClientSlot(lp, best);
			CpSendSlot(lp, best);
		}
	}
	if (kpWeapon != 1) KpRestoreSilent(lp);

	// PacketMine minando: pausa y un tick extra al terminar
	if (PmActive()) {
		g_kp.mineWait = 2;
		KpRestoreSilent(lp);
		return;
	}
	if (g_kp.mineWait > 0) {
		g_kp.mineWait--;
		KpRestoreSilent(lp);
		return;
	}

	// candidatos por distancia; el jugador falso al final
	std::vector<std::pair<float, Actor*>> cand;
	auto consider = [&](Actor* a) {
		float d;
		if (KpValid(lp, region, a, d)) cand.emplace_back(d, a);
	};
	for (Mob* m : level->getRuntimeActorList()) consider(m);
	std::vector<Player*> players;
	level->getGameplayUserManager()->forEachActivePlayer([&](Player& p) {
		players.push_back(&p);
		return true;
	}, true);
	for (Player* p : players) {
		bool dup = false;
		for (auto& c : cand) dup = dup || c.second == (Actor*)p;
		if (!dup) consider(p);
	}
	if (Actor* fake = FakePlayerActor()) consider(fake);
	std::sort(cand.begin(), cand.end(), [](const std::pair<float, Actor*>& x, const std::pair<float, Actor*>& y) {
		bool fx = GaxIsFake(x.second) || FakePlayerIsNpc(x.second), fy = GaxIsFake(y.second) || FakePlayerIsNpc(y.second);
		if (fx != fy) return !fx;
		return x.first < y.first;
	});
	for (auto& c : cand) g_kp.targets.push_back(c.second);
	if (g_kp.targets.empty()) {
		KpRestoreSilent(lp);
		g_kp.attackCounter = kpAttackDelay;
		g_kp.rotateTicks = 0;
		return;
	}
	g_kp.target = g_kp.targets[0];
	if (g_kp.rotateTicks > 0) g_kp.rotateTicks--;
	if (kpSwing && g_kp.swingCounter < kpSwingDelay) g_kp.swingCounter++;

	// rotacion de ojos a ojos (el aplicado va en el hook y en el paquete)
	CpAimAngles(GaxPos(lp), GaxPos(g_kp.target), g_kp.yaw, g_kp.pitch);
	g_kp.rotating = kpRotate == 0 || (kpRotate == 1 && g_kp.rotateTicks > 0);

	int curSlot = AcClientSlot(lp);
	void* c = AcContainer(lp);
	bool holdingSword = CpIsSword(AcItemInSlot(c, curSlot));
	int slot = curSlot;
	if (kpWeapon == 2) {
		slot = AuraBestWeaponSlot(lp);
		if (slot < 0) slot = curSlot;
	} else if (!holdingSword) {
		if (kpWeapon != 1) {
			KpRestoreSilent(lp);
			return;
		}
		if (g_kp.switchCounter < kpSwitchDelay) {
			g_kp.switchCounter++;
			KpRestoreSilent(lp);
			return;
		}
		slot = CpBestSword(lp);
		if (slot < 0) {
			KpRestoreSilent(lp);
			return;
		}
	}
	g_kp.switchCounter = 0;
	g_kp.weaponSlot = slot;
	if (slot == curSlot) {
		if (kpWeapon == 1) KpRestoreSilent(lp);
	} else if (kpWeapon == 1) {
		if (CpServerSlot(lp) != slot) CpSendSlot(lp, slot);
		g_kp.silentSwitched = true;
	}
	if (g_kp.attackCounter < kpAttackDelay) {
		g_kp.attackCounter++;
		return;
	}
	if (kpWeapon == 2) {
		if (slot != curSlot) AcWriteClientSlot(lp, slot);
		if (CpServerSlot(lp) != slot) CpSendSlot(lp, slot);
	} else if (slot == curSlot && CpServerSlot(lp) != slot) {
		CpSendSlot(lp, slot);
	}
	if (kpAttack == 1) {
		std::vector<Actor*> all = g_kp.targets;
		for (Actor* a : all) KpHit(lp, gm, a);
	} else {
		KpHit(lp, gm, g_kp.target);
	}
	if (kpWeapon == 2 && slot != curSlot) AcWriteClientSlot(lp, curSlot);
	if (kpSwing && g_kp.swingCounter >= kpSwingDelay) {
		lp->swing();
		g_kp.swingCounter = 0;
	}
}

static bool KillAuraPlusActive(Actor** target = nullptr) {
	if (!kaPlus || !g_kp.target) return false;
	if (target) *target = g_kp.target;
	return true;
}

// ---------------------------------------------------------------------------
// CrystalAura
// ---------------------------------------------------------------------------
struct CaPlace {
	float selfDmg, enemyDmg;
	vec3_ti pos;
};
struct CaBreak {
	float selfDmg, enemyDmg, dist;
	Actor* crystal;
	uint64_t rid;
};
struct CaTerrain {
	float dmg;
	vec3_ti pos;
};
static std::vector<CaPlace> g_caPlaces;
static float g_caPlaceLast = 0, g_caBreakLast = 0, g_caIdLast = 0, g_caTerrainLast = 0;
// ID Predict: el mayor runtime ID entre los cristales que pasaron el filtro de
// rotura (el servidor los da en orden: los proximos cristales toman los
// siguientes). Solo sube; 0 = ninguno visto todavia.
static uint64_t g_caLastId = 0;

// El dano del original: centro horizontal del rival, altura de sus pies,
// potencia 6 y la armadura con Proteccion IV estimada por pieza.
static float CaDamage(const glm::vec3& pos, const AcEntity& e, float expo) {
	const GaxBox& a = e.box;
	float dy = a.lower.y - pos.y;
	float dx = (a.upper.x + a.lower.x) * 0.5f - pos.x;
	float dz = (a.upper.z + a.lower.z) * 0.5f - pos.z;
	float impact = sqrtf(dx * dx + dy * dy + dz * dz) / 12.0f;
	if (impact > 1.0f) return 0.0f;
	float v = (1.0f - impact) * expo;
	int raw = (int)((((v * v + v) * 0.5f) * 8.0f) * 12.0f + 1.0f);
	if (raw < 0) raw = 0;
	float rawF = (float)(uint16_t)raw;
	int armor = ImClamp(e.armor, 0, 255);
	int epf = ImMin(25, e.armorPieces * 5);
	float afterArmor = rawF - ((float)armor * rawF) * 0.039999999f;
	return ImMax(afterArmor - (ImMin(20.0f, ceilf((float)epf * 0.5f)) * afterArmor) * 0.039999999f, 0.0f);
}

static float CaExposure(BlockSource* region, const AcEntity& e, const glm::vec3& pos) {
	float s = AcSeenPercentCached(e.rid, region, e.box, pos);
	return std::isfinite(s) ? ImClamp(s, 0.0f, 1.0f) : 0.0f;
}

static bool CaCanPlace(LocalPlayer* lp, BlockSource* region, const std::vector<AcEntity>& ents, const vec3_ti& bp) {
	GaxV3 me = GaxPos(lp);
	if (AcDist3F((float)bp.x, (float)bp.y, (float)bp.z, me.x, me.y, me.z) > caPlaceRange) return false;
	if (!AcIsBase(AcBlockAt(region, bp))) return false;
	if (!AcIsAir(AcBlockAt(region, bp.x, bp.y + 1, bp.z))) return false;
	if (!caJava && !AcIsAir(AcBlockAt(region, bp.x, bp.y + 2, bp.z))) return false;
	float x = (float)bp.x, y1 = (float)(bp.y + 1), z = (float)bp.z;
	for (const AcEntity& e : ents) {
		GaxBox b = e.box;
		if (!caJava) {
			b.lower.x -= 0.1f; b.lower.z -= 0.1f;
			b.upper.x += 0.1f; b.upper.z += 0.1f;
		}
		if (x + 1.0f > b.lower.x && b.upper.x > x && y1 + 1.0f > b.lower.y && b.upper.y > y1 && z + 1.0f > b.lower.z && b.upper.z > z) return false;
	}
	return true;
}

static void CaCalcPlace(LocalPlayer* lp, BlockSource* region, const std::vector<AcEntity>& ents, const AcEntity& t, const AcEntity& me) {
	GaxV3 vel = t.actor ? GaxVel(t.actor) : GaxV3{0, 0, 0};
	int dy = 0;
	float px = t.pos.x, pz = t.pos.z;
	if (caExtrapolate) {
		dy = (int)((float)caExtrapolateAmount * vel.y);
		px = t.pos.x + vel.x * (float)caExtrapolateAmount;
		pz = vel.z * 0.0f + t.pos.z;  // como el original: Z no se predice
	}
	int tz = (int)floorf(pz), tx = (int)floorf(px);
	int baseY = dy + (int)ceilf(t.box.lower.y);
	int r = (int)caProximity;
	float best = (caWaste == 1 && !g_caPlaces.empty()) ? g_caPlaces[0].enemyDmg : caEnemyDamage;
	static const int kYOffsets[7] = {0, -1, 1, -2, 2, -3, 3};
	for (int ring = 0; ring <= r; ring++) {
		for (int ox = -ring; ox <= ring; ox++) {
			for (int oz = -ring; oz <= ring; oz++) {
				if (ImMax(abs(ox), abs(oz)) != ring) continue;
				for (int yo : kYOffsets) {
					vec3_ti bp{tx + ox, baseY + yo, tz + oz};
					bool dup = false;
					for (const CaPlace& e : g_caPlaces) dup = dup || ExSameCell(e.pos, bp);
					if (dup || !CaCanPlace(lp, region, ents, bp)) continue;
					glm::vec3 cp(bp.x + 0.5f, bp.y + 1.0f, bp.z + 0.5f);
					float pre = CaDamage(cp, t, 1.0f);
					if (!(caEnemyDamage < pre && (caWaste != 1 || best < pre))) continue;
					float expo = CaExposure(region, t, cp);
					CaPlace e;
					e.pos = bp;
					e.enemyDmg = CaDamage(cp, t, expo);
					e.selfDmg = CaDamage(cp, me, expo);  // como el original: con la exposicion del rival
					if (!(e.enemyDmg > caEnemyDamage && caSelfDamage >= e.selfDmg)) continue;
					if (caWaste == 1) {
						if (e.enemyDmg > best) {
							if (g_caPlaces.empty()) g_caPlaces.push_back(e);
							else g_caPlaces[0] = e;
							best = e.enemyDmg;
						}
					} else {
						g_caPlaces.push_back(e);
					}
				}
			}
		}
	}
	if (caWaste > 1) std::sort(g_caPlaces.begin(), g_caPlaces.end(), [](const CaPlace& a, const CaPlace& b) { return a.enemyDmg > b.enemyDmg; });
}

static void CaCalcBreak(LocalPlayer* lp, Level* level, BlockSource* region, const AcEntity& t, const AcEntity& me, std::vector<CaBreak>& list) {
	for (const AcEntity& c : AcCollectCrystals(lp, level, caBreakRange)) {
		glm::vec3 cp(c.pos.x, c.pos.y, c.pos.z);
		float expo = CaExposure(region, t, cp);
		CaBreak e;
		e.crystal = c.actor;
		e.rid = c.rid;
		e.dist = c.dist;
		e.enemyDmg = CaDamage(cp, t, expo);
		e.selfDmg = CaDamage(cp, me, expo);
		if (!(e.enemyDmg > caEnemyDamage && caSelfDamage >= e.selfDmg)) continue;
		if (e.rid > g_caLastId) g_caLastId = e.rid;
		list.push_back(e);
	}
	std::sort(list.begin(), list.end(), [](const CaBreak& a, const CaBreak& b) { return a.dist < b.dist; });
}

static void CaTerrainStep(LocalPlayer* lp, GameMode* gm, BlockSource* region, const std::vector<AcEntity>& ents, const AcEntity& t, const AcEntity& me) {
	if (!g_caPlaces.empty()) return;
	std::vector<CaTerrain> list;
	int r = caTerrainProx;
	int tx = (int)t.pos.x, tz = (int)t.pos.z, ty = (int)ceilf(t.box.lower.y);
	if (AcDistTo(GaxPos(lp), t.pos) > caPlaceRange) return;
	for (int ox = -r; ox <= r; ox++)
		for (int oy = -5; oy < 0; oy++)
			for (int oz = -r; oz <= r; oz++) {
				vec3_ti bp{tx + ox, ty + oy, tz + oz};
				if (!AcIsAir(AcBlockAt(region, bp)) || !AcIsAir(AcBlockAt(region, bp.x, bp.y + 1, bp.z))) continue;
				if (!caJava && !AcIsAir(AcBlockAt(region, bp.x, bp.y + 2, bp.z))) continue;
				bool blocked = false;
				for (const AcEntity& e : ents) {
					if (StOverlaps(e.box, bp.x, bp.y, bp.z) || StOverlaps(e.box, bp.x, bp.y + 1, bp.z)) blocked = true;
				}
				if (blocked) continue;
				glm::vec3 cp(bp.x + 0.5f, bp.y + 1.0f, bp.z + 0.5f);
				float dmg = CaDamage(cp, t, CaExposure(region, t, cp));
				if (dmg < caMinDamage) continue;
				list.push_back({dmg, bp});
			}
	if (list.empty() || !CpTimerReady(g_caTerrainLast, (float)caTerrainDelay)) return;
	std::sort(list.begin(), list.end(), [](const CaTerrain& a, const CaTerrain& b) { return a.dmg > b.dmg; });
	int obsidian = AcFindHotbarItem(lp, Ac::NameObsidian);
	if (obsidian < 0) return;
	AcSlotsBegin(lp);
	ExSwitchTo(lp, (void*)CI, caSwitch == 3 ? AC_SW_PACKET : AC_SW_NORMAL, obsidian);
	if (!CpPlace(gm, region, list[0].pos, caAirPlace)) {
		// sin apoyo: la columna de abajo primero
		vec3_ti below{list[0].pos.x, list[0].pos.y - 1, list[0].pos.z};
		if (CpPlace(gm, region, below, false)) lp->swing();
	}
	AcSlotsEnd(lp, (void*)CI);
}

static bool CaEating(LocalPlayer* lp) {
	return AcHoldingFood(lp) && (CpUsingItem(lp) || AcTicksSince(g_useHeldTick.load()) <= 2);
}

static bool g_caRotating = false;
static float g_caYaw = 0.0f, g_caPitch = 0.0f;

static void CrystalAuraOnNormalTick(LocalPlayer* lp, Level* level, GameMode* gm, BlockSource* region) {
	static bool wasOn = false;
	g_caRotating = false;
	if (!crystalAura || panic || !lp || !level || !gm || !region) {
		if (wasOn) {
			g_caPlaces.clear();
			ExPublish(g_caOverlay, {});
		}
		wasOn = false;
		return;
	}
	wasOn = true;
	g_caPlaces.clear();
	if (caEatStop) {
		if (caEatStopMode == 1 && CaEating(lp)) {
			int cur = AcClientSlot(lp);
			if (CpServerSlot(lp) != cur) CpSendSlot(lp, cur);
			ExPublish(g_caOverlay, {});
			return;
		}
		if (CpUsingItem(lp)) return;
	}
	// PacketMine con un bloque a medio romper: nada este tick
	if (PmActive() && PmProgress() > 0.0f) return;

	std::vector<AcEntity> targets = AcCollectTargets(lp, level, caTargetRange, caSelf);
	if (targets.empty()) {
		ExPublish(g_caOverlay, {});
		return;
	}
	std::vector<AcEntity> ents;
	for (Mob* m : level->getRuntimeActorList()) {
		if (!GaxValid(m) || AcIsCrystal(m)) continue;
		AcEntity e;
		e.actor = m;
		e.box = GaxAABB(m);
		ents.push_back(e);
	}
	if (Actor* fake = FakePlayerActor()) {
		AcEntity e;
		e.actor = fake;
		e.box = GaxAABB(fake);
		ents.push_back(e);
	}
	AcEntity me = AcSelfEntity(lp);
	int origSlot = AcClientSlot(lp);

	// integracion con KillAura+
	Actor* kaTarget = nullptr;
	bool ka = KillAuraPlusActive(&kaTarget);
	int retSlot = -1;
	if (ka) {
		retSlot = g_kp.weaponSlot;
		if (retSlot < 0 || retSlot > 8) {
			int sel = AcClientSlot(lp);
			if (sel >= 0 && sel <= 8 && CpIsSword(AcItemInSlot(AcContainer(lp), sel))) retSlot = sel;
			else if (kpWeapon == 1) retSlot = CpBestSword(lp);
			else if (kpWeapon == 2) retSlot = AuraBestWeaponSlot(lp);
		}
	}
	int afterSlot = retSlot >= 0 ? retSlot : origSlot;
	float placeDelayUse = (!caSmartSpeed || ka) ? caPlaceDelay : fminf(0.1f, caPlaceDelay);

	std::sort(targets.begin(), targets.end(), [](const AcEntity& a, const AcEntity& b) {
		if (a.fake != b.fake) return !a.fake;
		return a.dist < b.dist;
	});
	std::vector<CaBreak> breaks;
	for (const AcEntity& t : targets) {
		if (caPlace) CaCalcPlace(lp, region, ents, t, me);
		if (caBreak) CaCalcBreak(lp, level, region, t, me, breaks);
		if (caTerrain) CaTerrainStep(lp, gm, region, ents, t, me);
		if (caPriority != 1) break;  // Distance: solo el mas cercano
	}

	if (caBreak && !breaks.empty() && afterSlot >= 0 && CpTimerReady(g_caBreakLast, caBreakDelay)) {
		const CaBreak& b = breaks[0];
		if (CpServerSlot(lp) != afterSlot) CpSendSlot(lp, afterSlot);
		int saved = AcClientSlot(lp);
		if (saved != afterSlot) AcWriteClientSlot(lp, afterSlot);
		AcAttack(gm, b.crystal);
		if (saved != afterSlot) AcWriteClientSlot(lp, saved);
		if (caBreakSwing) lp->swing();
	}

	// ID Predict: antes de colocar, con el arma, los IDs que siguen al mayor
	// cristal rompible; el de la colocacion del tick anterior toma uno de ellos
	// y se rompe sin esperar a que llegue al cliente
	if (caIdPredict && !g_caPlaces.empty() && g_caLastId && afterSlot >= 0 && afterSlot <= 8 && CpTimerReady(g_caIdLast, caIdDelay)) {
		if (CpServerSlot(lp) != afterSlot) CpSendSlot(lp, afterSlot);
		int saved = AcClientSlot(lp);
		if (saved != afterSlot) AcWriteClientSlot(lp, afterSlot);  // la transaccion lleva el slot y el item del arma
		for (int i = 1; i <= caPackets; i++)
			if (AcxSendIdAttack(lp, g_caLastId + (uint64_t)i, 0.5f) && caBreakSwing) lp->swing();
		if (saved != afterSlot) AcWriteClientSlot(lp, saved);
		static double idLogAt = 0.0;
		if (AcNow() - idLogAt >= 2.0) {  // GATYO_PROBE: tandas del ID Predict
			idLogAt = AcNow();
			__android_log_print(ANDROID_LOG_INFO, "Savage", "ca: id predict %llu..%llu",
				(unsigned long long)(g_caLastId + 1), (unsigned long long)(g_caLastId + caPackets));
		}
	}

	int crystalSlot = AcFindHotbarItem(lp, Ac::NameEndCrystal);
	if (caPlace && !g_caPlaces.empty() && crystalSlot >= 0 && (caSwitch != 0 || origSlot == crystalSlot || ka)) {
		if (CpServerSlot(lp) != crystalSlot) CpSendSlot(lp, crystalSlot);
		if (AcClientSlot(lp) != crystalSlot) AcWriteClientSlot(lp, crystalSlot);
		if (CpTimerReady(g_caPlaceLast, placeDelayUse)) {
			int n = 0;
			for (const CaPlace& e : g_caPlaces) {
				ExBuildAt(gm, e.pos, 1);
				if (caPlaceSwing) lp->swing();
				if (++n >= caWaste) break;
			}
		}
	}

	// vuelta: Normal sin KA se queda en el cristal; el servidor termina en el
	// arma del KA o en el slot local
	bool keepSwitched = false;
	if (AcClientSlot(lp) != origSlot) {
		if (caSwitch == 1 && !ka) keepSwitched = true;
		else AcWriteClientSlot(lp, origSlot);
	}
	int finalSlot = (!keepSwitched && ka && retSlot >= 0) ? retSlot : AcClientSlot(lp);
	if (finalSlot >= 0 && finalSlot <= 8 && CpServerSlot(lp) != finalSlot) CpSendSlot(lp, finalSlot);

	// rotacion a la esquina de la primera colocacion, dos bloques arriba
	if (caRotate && !ka && !g_caPlaces.empty() && (!caEatStop || caEatStopMode != 1 || !CaEating(lp))) {
		const vec3_ti& e = g_caPlaces[0].pos;
		GaxV3 p = GaxPos(lp);
		float dx = (float)e.x - p.x, dy = (float)e.y + 2.0f - p.y, dz = (float)e.z - p.z;
		float dist = sqrtf(dx * dx + dy * dy + dz * dz);
		if (dist > 0.001f) {
			g_caYaw = -atan2f(dx, dz) * 57.295776f;
			g_caPitch = asinf(dy / dist) * -57.295776f;
			g_caRotating = true;
		}
	}

	if (caRender) {
		std::vector<ExMark> marks;
		for (int i = 0; i < (int)g_caPlaces.size() && i < caWaste; i++) {
			ExMark m = ExMarkCell(g_caPlaces[i].pos, EXM_BOX, caLerp ? (uint8_t)(i + 1) : 0);
			if (caFlat) m.y0 = m.y1 - 0.02f;
			if (caRenderDamage) {
				m.enemy = g_caPlaces[i].enemyDmg;
				m.self = g_caPlaces[i].selfDmg;
			}
			marks.push_back(m);
		}
		ExPublish(g_caOverlay, marks);
	} else {
		ExPublish(g_caOverlay, {});
	}
}

// ---------------------------------------------------------------------------
// Rotacion: camara (hook Intersects) y paquete
// ---------------------------------------------------------------------------
static void CpvpAurasApplyLocalRotation(LocalPlayer* lp) {
	if (panic) return;
	if (kaPlus && g_kp.rotating && !kpSilentRot && g_kp.target) {
		lp->setRotationX(g_kp.pitch);
		lp->setRotationY(g_kp.yaw);
		lp->setYHeadRot(g_kp.yaw);
		return;
	}
	if (crystalAura && g_caRotating && !caPacketRot) {
		lp->setRotationX(g_caPitch);
		lp->setYHeadRot(g_caYaw);
		lp->setYBodyRotation(g_caYaw);
	}
}

static void CpvpAurasSpoofPacket(void* packet) {
	if (panic || !packet) return;
	float* p = (float*)packet;
	if (kaPlus && g_kp.rotating && kpSilentRot && g_kp.target) {
		*(float*)((char*)p + 0x2C) = g_kp.pitch;
		*(float*)((char*)p + 0x30) = g_kp.yaw;
		*(float*)((char*)p + 0x40) = g_kp.yaw;
		return;
	}
	if (crystalAura && g_caRotating && caPacketRot) {
		*(float*)((char*)p + 0x2C) = g_caPitch;
		*(float*)((char*)p + 0x30) = g_caYaw;
		*(float*)((char*)p + 0x40) = g_caYaw;
	}
}

static void CpvpAurasOnNormalTick(LocalPlayer* lp, Level* level, GameMode* gm, BlockSource* region) {
	KillAuraPlusOnNormalTick(lp, level, gm, region);
	CrystalAuraOnNormalTick(lp, level, gm, region);
}

static void CpvpAurasReset() {
	g_kp = KpState();
	g_caPlaces.clear();
	g_caLastId = 0;
	g_cpServerSlot = -1;
	ExPublish(g_caOverlay, {});
}
#else
static void CpvpAurasOnNormalTick(LocalPlayer*, Level*, GameMode*, BlockSource*) {}
static void CpvpAurasApplyLocalRotation(LocalPlayer*) {}
static void CpvpAurasSpoofPacket(void*) {}
static void CpvpAurasReset() {}
#endif

static void RenderCpvpAuras(ImDrawList* dl) {
	ExRenderOverlay(dl, g_caOverlay, crystalAura && caRender, caFade, caFillColor, caLineColor);
}

MS_REGISTER(kaPlus, kKillAuraPlusItems);
MS_REGISTER(crystalAura, kCrystalAuraItems);
