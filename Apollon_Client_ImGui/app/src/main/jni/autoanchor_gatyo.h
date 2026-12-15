#pragma once
// AutoAnchor: el AnchorAura del cliente de referencia, portado por RE. Cada
// tick evalua todo de nuevo y hace UNA accion (sin maquina de estados):
// colocar un respawn anchor junto al rival, cargarlo con glowstone y
// detonarlo. Con ID Predict las tres cosas salen en el mismo tick.
//
//   - Solo fuera del Nether (alli el anchor fija el spawn).
//   - Hacen falta en la hotbar el anchor, el glowstone y un slot con que
//     detonar: el primero (salteando los del anchor y el glowstone) que este
//     vacio o tenga algo que no sea anchor ni glowstone.
//   - Candidatos: 13 celdas alrededor de la cabeza de cada rival (dentro de
//     Range). Sirven si ya hay un anchor, o si son reemplazables y no tocan al
//     rival ni a vos; ademas al alcance (Place Range, al centro de la celda) y
//     con dano al rival >= Min Damage y el tuyo <= Self Damage (y nunca si te
//     mataria).
//   - Dano del original: radio 10 desde el centro de la caja, exposicion del
//     juego, ((i^2 + i) / 2 * 80 + 1) y la armadura (4% por punto, minimo
//     20%). Sin encantamientos.
//   - Orden: los de hoyo primero (Hole Support con el rival encerrado por los
//     cuatro costados: la celda sobre su cabeza), despues mayor
//     dano - 0.75 * dano propio. Se prueba cada uno hasta que uno funciona.
//   - Todo se valida antes de mandar nada; si un paso no se puede, no sale
//     ninguno. El slot vuelve al de antes al terminar.
//   - Render: la caja del anchor desliza entre posiciones, muestra sus cargas
//     arriba y el dano; al explotar deja una onda.

enum AutoAnchorStatus {
	AA_ST_IDLE, AA_ST_NO_TARGET, AA_ST_NETHER, AA_ST_NO_ANCHOR, AA_ST_NO_GLOWSTONE, AA_ST_NO_SPOT,
	AA_ST_LOW_DAMAGE, AA_ST_SELF_DAMAGE, AA_ST_WORKING, AA_ST_PAUSED, AA_ST_NO_SWITCH, AA_ST_NO_DETONATOR,
	AA_ST_REJECTED,
};
static std::atomic<int> g_aaStatus{AA_ST_IDLE};
static std::atomic<int> g_aaStatLow{0}, g_aaStatSelf{0};

static std::string AutoAnchorStatusText() {
	if (aaEngine == 1) return AadStatusText();
	switch (g_aaStatus.load()) {
		case AA_ST_NO_TARGET: return T(S_AcxStNoTarget);
		case AA_ST_NETHER: return T(S_AaStNether);
		case AA_ST_NO_ANCHOR: return T(S_AaStNoAnchor);
		case AA_ST_NO_GLOWSTONE: return T(S_AaStNoGlowstone);
		case AA_ST_NO_SPOT: return T(S_AaStNoSpot);
		case AA_ST_LOW_DAMAGE: return TF(S_AcxStLowDamage, g_aaStatLow.load(), aaEnemyDamage);
		case AA_ST_SELF_DAMAGE: return TF(S_AaStSelfDamage, g_aaStatSelf.load(), aaSelfDamage);
		case AA_ST_WORKING: return T(S_AaStWorking);
		case AA_ST_PAUSED: return T(S_AcxStPaused);
		case AA_ST_NO_SWITCH: return T(S_AcxStNoSwitch);
		case AA_ST_NO_DETONATOR: return T(S_AaStNoDetonator);
		case AA_ST_REJECTED: return T(S_AaStRejected);
	}
	return T(S_AcxStOff);
}

static ExOverlay g_aaOverlay;

static bool AaShowSupport() { return aaEngine == 0 && aaHoleSupport != 0; }

// Los ajustes del original, en su orden, con sus rangos y valores por defecto.
// Motor: Calculado (este port) o Directo (directauras_gatyo.h).
static const MsItem kAnchorAuraItems[] = {
	MsEnum("aaEngine", &aaEngine, "Calculado|Calculated;Directo|Direct", "Motor|Engine", "Calculado elige la celda por daño y valida todo antes de actuar. Directo usa 6 celdas fijas junto a la cabeza del rival más cercano y manda colocar, cargar y detonar por paquetes en el mismo tick.|Calculated picks the cell by damage and validates everything first. Direct uses 6 fixed cells next to the closest target's head and sends place, charge and detonate as packets in the same tick."),
	MsFloat("aaTargetRange", &aaTargetRange, 2.0f, 12.0f, "%.1f", "Alcance|Range", "Alcance para elegir rival.|Enemy selection range.", AaCalcEngine),
	MsFloat("aaPlaceRange", &aaPlaceRange, 2.0f, 6.0f, "%.1f", "Alcance de colocación|Place Range", "Distancia máxima para colocar.|Maximum placement range.", AaCalcEngine),
	MsFloat("aaEnemyDamage", &aaEnemyDamage, 0.0f, 20.0f, "%.1f", "Daño mínimo|Min Damage", "Daño estimado mínimo al rival.|Minimum estimated enemy damage.", AaCalcEngine),
	MsFloat("aaSelfDamage", &aaSelfDamage, 0.0f, 20.0f, "%.1f", "Daño propio|Self Damage", "Daño estimado máximo a vos.|Maximum estimated self damage.", AaCalcEngine),
	MsBool("aaIdPredict", &aaIdPredict, "ID Predict|ID Predict", "Coloca, carga y detona en una sola ráfaga.|Use the predicted block runtime ID to finish in one burst.", AaCalcEngine),
	MsInt("aaActionDelay", &aaActionDelay, 0, 100, "Espera (ms)|Action Delay", "Milisegundos mínimos entre acciones.|Minimum time between anchor actions in milliseconds.", AaCalcEngine),
	MsBool("aaAirPlace", &aaAirPlace, "Colocar en el aire|Air Place", "Permite colocar sin bloque vecino.|Allow a placement without a neighbouring block.", AaCalcEngine),
	MsEnum("aaHoleSupport", &aaHoleSupport, "Apagado|Off;Horizontal;Vertical", "Soporte de hoyo|Hole Support", "Pone obsidiana para apoyar un anchor sobre un rival en un hoyo.|Build obsidian to support an anchor above a player in a hole.", AaCalcEngine),
	MsInt("aaSupportBlocks", &aaSupportBlocks, 1, 4, "Bloques de soporte|Support Blocks", "Bloques de obsidiana máximos del soporte.|Maximum obsidian blocks for a support.", AaShowSupport),
	MsBool("aaEatStop", &aaEatStop, "Pausa al comer|EatStop", "Espera mientras usas un item.|Pause while using an item.", AaCalcEngine),
	GATYO_AAD_ITEMS,
};
MS_REGISTER(autoAnchor, kAnchorAuraItems, AutoAnchorStatusText);

#if defined(__aarch64__)

static bool g_aaWas = false;
static double g_aaLastActMs = 0.0;
static vec3_ti g_aaBlastCell{0, 0, 0};  // ultimo anchor detonado (para la onda)
static uint32_t g_aaBlastTick = 0;

static void AaReset() {
	g_aaWas = false;
	g_aaLastActMs = 0.0;
	g_aaBlastTick = 0;
	ExPublish(g_aaOverlay, {});
}

struct AaCand {
	vec3_ti cell{0, 0, 0};
	GaxBox box{};  // caja del rival (los apoyos no pueden tocarla)
	float enemy = 0.0f, self = 0.0f;
	bool existing = false;
	bool hole = false;
};

// Orden del original: los de hoyo primero, despues dano - 0.75 * dano propio.
static bool AaBefore(const AaCand& a, const AaCand& b) {
	if (a.hole != b.hole) return a.hole;
	return (a.enemy - a.self * 0.75f) > (b.enemy - b.self * 0.75f);
}

// Dano del original: distancia al centro de la caja / 10 (desde 1 no hay
// dano), exposicion del juego (0..1), ((i^2 + i) / 2 * 80 + 1) y la armadura
// (4% por punto, minimo 20%). Sin proteccion ni redondeo.
static float AaDamage(const AcEntity& who, BlockSource* region, const glm::vec3& c) {
	const GaxBox& b = who.box;
	float d = AcDist3F((b.lower.x + b.upper.x) * 0.5f, (b.lower.y + b.upper.y) * 0.5f, (b.lower.z + b.upper.z) * 0.5f, c.x, c.y, c.z) / 10.0f;
	if (!std::isfinite(d) || d >= 1.0f) return 0.0f;
	float exposure = ImClamp(ExSeenPercentCached(who.rid, region, who.box, c, nullptr), 0.0f, 1.0f);
	float impact = (1.0f - d) * exposure;
	float armor = ImMax(1.0f - (float)who.armor * 0.04f, 0.2f);
	return ImMax(armor * ((impact * impact + impact) * 0.5f * 80.0f + 1.0f), 0.0f);
}

// Bloque macizo: no reemplazable y sin interaccion (un cofre o una mesa
// abririan su pantalla con el clic). Sirve de costado de hoyo, de apoyo y de
// cara para colocar.
static bool AaSolidSupport(BlockSource* region, const vec3_ti& c) {
	Block* b = AcBlockAt(region, c);
	return !AcIsAir(b) && !ExIsLiquid(b) && !CpPassable(b) && !ExIsInteractive(b);
}

// Cuatro costados macizos alrededor de la caja del rival (a la altura de sus pies).
static bool AaInHole(BlockSource* region, const GaxBox& box) {
	int cx = (int)floorf((box.lower.x + box.upper.x) * 0.5f);
	int cy = (int)floorf(box.lower.y);
	int cz = (int)floorf((box.lower.z + box.upper.z) * 0.5f);
	static const int kSides[4][2] = {{1, 0}, {-1, 0}, {0, 1}, {0, -1}};
	for (const auto& s : kSides) {
		if (!AaSolidSupport(region, vec3_ti{cx + s[0], cy, cz + s[1]})) return false;
	}
	return true;
}

// Hole Support, paso k de una direccion. Horizontal: si el bloque k+1 celdas
// hacia afuera (a la altura del anchor) es macizo, se rellenan las k de en
// medio, de la mas lejana a la mas cercana. Vertical: si el bloque k celdas
// por debajo del costado es macizo, se levanta la columna hasta la altura del
// anchor. Si un paso no se puede, se prueba el siguiente (como el original).
static bool AaSupportPath(BlockSource* region, const vec3_ti& cell, int dirIdx, int k, std::vector<vec3_ti>& out) {
	static const int kDirs[4][2] = {{1, 0}, {-1, 0}, {0, 1}, {0, -1}};
	const int dx = kDirs[dirIdx][0], dz = kDirs[dirIdx][1];
	out.clear();
	if (aaHoleSupport == 1) {
		if (!AaSolidSupport(region, vec3_ti{cell.x + dx * (k + 1), cell.y, cell.z + dz * (k + 1)})) return false;
		for (int i = k; i >= 1; i--) out.push_back(vec3_ti{cell.x + dx * i, cell.y, cell.z + dz * i});
		return true;
	}
	if (aaHoleSupport == 2) {
		if (!AaSolidSupport(region, vec3_ti{cell.x + dx, cell.y - k, cell.z + dz})) return false;
		for (int j = k - 1; j >= 0; j--) out.push_back(vec3_ti{cell.x + dx, cell.y - j, cell.z + dz});
		return true;
	}
	return false;
}

// Cara para colocar en `cell`, en el orden del original (FacingID: el de
// arriba con la cara de abajo, el de abajo, z+1, z-1, x+1, x-1): un vecino que
// se pone antes en esta misma accion o uno macizo. Con airPlace, si no hay, la
// celda misma desde abajo.
static bool AaClickFor(BlockSource* region, const vec3_ti& cell, const std::vector<vec3_ti>& planned, bool airPlace,
					   vec3_ti& clicked, unsigned char& face) {
	static const int kDirs[6][4] = {{0, 1, 0, 0}, {0, -1, 0, 1}, {0, 0, 1, 2}, {0, 0, -1, 3}, {1, 0, 0, 4}, {-1, 0, 0, 5}};
	for (const auto& d : kDirs) {
		vec3_ti n{cell.x + d[0], cell.y + d[1], cell.z + d[2]};
		bool queued = false;
		for (const vec3_ti& p : planned) {
			if (ExSameCell(p, n)) {
				queued = true;
				break;
			}
		}
		if (!queued && !AaSolidSupport(region, n)) continue;
		clicked = n;
		face = (unsigned char)d[3];
		return true;
	}
	if (!airPlace) return false;
	clicked = cell;
	face = 1;
	return true;
}

enum AaAct { AA_ACT_FAIL, AA_ACT_PLACED, AA_ACT_DONE, AA_ACT_NO_SWITCH };

struct AaClick {
	vec3_ti clicked{0, 0, 0};
	unsigned char face = 0;
};

// Una accion sobre un candidato: apoyos (obsidiana), colocar, cargar,
// detonar. Primero se valida todo (como la cola de paquetes del original) y
// solo despues se manda; el cambio de slot se deshace al final.
static AaAct AaExecute(LocalPlayer* lp, GameMode* gm, BlockSource* region, const GaxV3& eye, const AaCand& c,
					   const std::vector<vec3_ti>& support, int anchorSlot, int glowSlot, int obsidianSlot, int detonSlot) {
	void* ci = (void*)CI;

	// --- validacion -----------------------------------------------------------
	// Apoyos: el que ya es macizo se saltea; el resto no puede tocarte ni al
	// rival, tiene que estar al alcance, ser reemplazable y tener donde hacer
	// clic (sin colocar en el aire), y tiene que alcanzar la obsidiana.
	std::vector<AaClick> supportClicks;
	std::vector<vec3_ti> planned;
	if (!support.empty()) {
		if (obsidianSlot < 0 || obsidianSlot >= kAcHotbarSlots) return AA_ACT_FAIL;
		GaxBox* selfBox = CpAABB(lp);
		for (const vec3_ti& s : support) {
			if (AaSolidSupport(region, s)) continue;
			if (selfBox && StOverlaps(*selfBox, s.x, s.y, s.z)) return AA_ACT_FAIL;
			if (StOverlaps(c.box, s.x, s.y, s.z)) return AA_ACT_FAIL;
			if (CpDistToCell(eye, s) > aaPlaceRange) return AA_ACT_FAIL;
			if (!CpCanPlaceCell(region, s)) return AA_ACT_FAIL;
			AaClick k;
			if (!AaClickFor(region, s, planned, false, k.clicked, k.face)) return AA_ACT_FAIL;
			supportClicks.push_back(k);
			planned.push_back(s);
		}
		if ((int)supportClicks.size() > AcStackCount(AcItemInSlot(AcContainer(lp), obsidianSlot))) return AA_ACT_FAIL;
	}
	AaClick anchorClick;
	if (!c.existing && !AaClickFor(region, c.cell, planned, aaAirPlace, anchorClick.clicked, anchorClick.face))
		return AA_ACT_FAIL;

	// --- envio ------------------------------------------------------------------
	AcSlotsBegin(lp);
	if (!supportClicks.empty()) {
		if (ExSwitchTo(lp, ci, AC_SW_NORMAL, obsidianSlot) < 0) {
			AcSlotsEnd(lp, ci);
			return AA_ACT_NO_SWITCH;
		}
		for (const AaClick& k : supportClicks) ExBuildAt(gm, k.clicked, k.face);
	}
	if (!c.existing) {
		if (ExSwitchTo(lp, ci, AC_SW_NORMAL, anchorSlot) < 0) {
			AcSlotsEnd(lp, ci);
			return AA_ACT_NO_SWITCH;
		}
		ExBuildAt(gm, anchorClick.clicked, anchorClick.face);
		if (!aaIdPredict) {
			// sin ID Predict el tick termina al colocar; el anchor ya puesto se
			// carga y detona en la proxima accion
			AcSlotsEnd(lp, ci);
			lp->swing();
			return AA_ACT_PLACED;
		}
	}
	// glowstone sobre la cara de arriba, despues el clic que lo detona
	if (ExSwitchTo(lp, ci, AC_SW_NORMAL, glowSlot) < 0) {
		AcSlotsEnd(lp, ci);
		return AA_ACT_NO_SWITCH;
	}
	ExBuildAt(gm, c.cell, 1);
	if (ExSwitchTo(lp, ci, AC_SW_NORMAL, detonSlot) < 0) {
		AcSlotsEnd(lp, ci);
		return AA_ACT_NO_SWITCH;
	}
	ExBuildAt(gm, c.cell, 1);
	AcSlotsEnd(lp, ci);
	lp->swing();
	return AA_ACT_DONE;
}

// Slot con que detonar, como el original: el primero de la hotbar (salteando
// los del anchor y el glowstone) que este vacio o tenga algo que no sea
// anchor ni glowstone. -1 si no hay.
static int AaDetonatorSlot(LocalPlayer* lp, int anchorSlot, int glowSlot) {
	void* container = AcContainer(lp);
	if (!container) return -1;
	for (int i = 0; i < kAcHotbarSlots; i++) {
		if (i == anchorSlot || i == glowSlot) continue;
		void* st = AcItemInSlot(container, i);
		if (!st || OffhandFn<bool (*)(void*)>(GatyoInventory::ItemStackIsNull)(st)) return i;
		if (!AcStackIs(st, Ex::NameRespawnAnchor) && !AcStackIs(st, Ex::NameGlowstone)) return i;
	}
	return -1;
}

static void AutoAnchorOnNormalTick(LocalPlayer* lp, Level* level, GameMode* gm) {
	AadEngineTick(lp, level, gm);  // motor Directo: su propio onEnable/onDisable y tick
	if (!autoAnchor || aaEngine != 0) {
		if (g_aaWas) AaReset();
		g_aaWas = false;
		g_aaStatus = AA_ST_IDLE;
		return;
	}
	g_aaWas = true;
	AcAdvanceTick();
	if (panic || inMenu || !lp || !level || !gm || !GaxValid(lp) || lp->getHealth() <= 0) return;
	BlockSource* region = lp->getDimensionBlockSource();
	if (!region) return;

	if (!ExAnchorExplodes(ExDimensionOf(region))) {
		g_aaStatus = AA_ST_NETHER;
		ExPublish(g_aaOverlay, {});
		return;
	}

	// la onda de la ultima detonacion: el anchor ya no esta
	if (g_aaBlastTick && AcTicksSince(g_aaBlastTick) > 1) {
		if (!ExIsAnchorBlock(AcBlockAt(region, g_aaBlastCell))) ExBurstAtCell(g_aaBlastCell, blastLineColor, 1.0f);
		g_aaBlastTick = 0;
	}

	if (aaEatStop && AcEatingActive(lp)) {
		g_aaStatus = AA_ST_PAUSED;
		return;
	}
	// Action Delay: milisegundos desde la ultima accion
	if (g_aaLastActMs > 0.0 && AcNow() * 1000.0 - g_aaLastActMs < (double)ImClamp(aaActionDelay, 0, 100)) return;

	// --- slots (hacen falta los tres) -------------------------------------------
	const int anchorSlot = AcFindHotbarItem(lp, Ex::NameRespawnAnchor);
	const int glowSlot = AcFindHotbarItem(lp, Ex::NameGlowstone);
	if (anchorSlot < 0 || glowSlot < 0) {
		g_aaStatus = anchorSlot < 0 ? AA_ST_NO_ANCHOR : AA_ST_NO_GLOWSTONE;
		ExPublish(g_aaOverlay, {});
		return;
	}
	const int detonSlot = AaDetonatorSlot(lp, anchorSlot, glowSlot);
	if (detonSlot < 0) {
		g_aaStatus = AA_ST_NO_DETONATOR;
		ExPublish(g_aaOverlay, {});
		return;
	}
	const int obsidianSlot = aaHoleSupport != 0 ? AcFindHotbarItem(lp, Ac::NameObsidian) : -1;

	AcEntity me = AcSelfEntity(lp);
	const GaxV3 eye = GaxPos(lp);
	std::vector<AcEntity> targets = AcCollectTargets(lp, level, aaTargetRange, false);
	if (targets.empty()) {
		g_aaStatus = AA_ST_NO_TARGET;
		ExPublish(g_aaOverlay, {});
		return;
	}

	// --- candidatos --------------------------------------------------------------
	static const int kOffsets[13][3] = {
		{0, 1, 0}, {0, 0, 0}, {1, 1, 0}, {-1, 1, 0}, {0, 1, 1}, {0, 1, -1}, {1, 0, 0},
		{-1, 0, 0}, {0, 0, 1}, {0, 0, -1}, {1, 1, 1}, {-1, 1, -1}, {1, 1, -1},
	};
	GaxBox* selfBox = CpAABB(lp);
	std::vector<AaCand> cands;
	int statLow = 0, statSelf = 0;
	for (const AcEntity& t : targets) {
		const vec3_ti head{(int)floorf(t.pos.x), (int)floorf(t.pos.y), (int)floorf(t.pos.z)};
		const bool inHole = aaHoleSupport != 0 && AaInHole(region, t.box);
		for (const auto& o : kOffsets) {
			vec3_ti cell{head.x + o[0], head.y + o[1], head.z + o[2]};
			const bool existing = ExIsAnchorBlock(AcBlockAt(region, cell));
			if (!existing) {
				// celda nueva: reemplazable y sin tocar al rival ni a vos (un
				// anchor ya puesto no pasa por estas revisiones)
				if (!CpCanPlaceCell(region, cell)) continue;
				if (StOverlaps(t.box, cell.x, cell.y, cell.z)) continue;
				if (selfBox && StOverlaps(*selfBox, cell.x, cell.y, cell.z)) continue;
			}
			if (CpDistToCell(eye, cell) > aaPlaceRange) continue;
			const glm::vec3 centre = ExCenterOf(cell);
			float enemy = AaDamage(t, region, centre);
			if (enemy < aaEnemyDamage) {
				statLow++;
				continue;
			}
			float self = AaDamage(me, region, centre);
			if (self > aaSelfDamage || self >= (float)lp->getHealth()) {
				statSelf++;
				continue;
			}
			AaCand c;
			c.cell = cell;
			c.box = t.box;
			c.enemy = enemy;
			c.self = self;
			c.existing = existing;
			c.hole = inHole && o[0] == 0 && o[1] == 1 && o[2] == 0;
			cands.push_back(c);
		}
	}
	g_aaStatLow = statLow;
	g_aaStatSelf = statSelf;
	if (cands.empty()) {
		g_aaStatus = statSelf > 0 && statLow == 0 ? AA_ST_SELF_DAMAGE : (statLow > 0 ? AA_ST_LOW_DAMAGE : AA_ST_NO_SPOT);
		ExPublish(g_aaOverlay, {});
		return;
	}
	std::stable_sort(cands.begin(), cands.end(), AaBefore);

	// --- accion ---------------------------------------------------------------------
	const AaCand* done = nullptr;
	AaAct result = AA_ACT_FAIL;
	std::vector<vec3_ti> support;
	const int maxBlocks = ImClamp(aaSupportBlocks, 1, 4);
	for (const AaCand& c : cands) {
		support.clear();
		result = AaExecute(lp, gm, region, eye, c, support, anchorSlot, glowSlot, obsidianSlot, detonSlot);
		if (result == AA_ACT_FAIL && !c.existing && c.hole && obsidianSlot >= 0) {
			for (int d = 0; d < 4 && result == AA_ACT_FAIL; d++) {
				for (int k = 1; k <= maxBlocks && result == AA_ACT_FAIL; k++) {
					if (!AaSupportPath(region, c.cell, d, k, support)) continue;
					result = AaExecute(lp, gm, region, eye, c, support, anchorSlot, glowSlot, obsidianSlot, detonSlot);
				}
			}
		}
		if (result != AA_ACT_FAIL) {
			done = &c;
			break;
		}
	}

	if (!done) {
		g_aaStatus = AA_ST_NO_SPOT;
		ExPublish(g_aaOverlay, {});
		return;
	}
	if (result == AA_ACT_NO_SWITCH) {
		g_aaStatus = AA_ST_NO_SWITCH;
		return;
	}
	g_aaStatus = AA_ST_WORKING;
	g_aaLastActMs = AcNow() * 1000.0;
	if (result == AA_ACT_DONE) {
		g_aaBlastCell = done->cell;
		g_aaBlastTick = g_acTick;
	}

	if (aaRender) {
		ExMark m = ExMarkCell(done->cell, EXM_ANCHOR, 1);
		m.enemy = done->enemy;
		m.self = done->self;
		m.charge = (int8_t)ExAnchorCharge(AcBlockAt(region, done->cell));
		snprintf(m.label, sizeof(m.label), m.charge >= 0 ? "ANCHOR %d/4" : "ANCHOR", (int)m.charge);
		ExPublish(g_aaOverlay, {m});
	} else {
		ExPublish(g_aaOverlay, {});
	}
}

#else
// Otros ABIs: no-op con la misma firma.
static void AutoAnchorOnNormalTick(LocalPlayer*, Level*, GameMode*) {}
#endif

static void RenderAutoAnchor(ImDrawList* dl) {
	ExRenderOverlay(dl, g_aaOverlay, autoAnchor && aaEngine == 0 && aaRender, aaFade, blastFillColor, blastLineColor);
	AadRender(dl);
}
