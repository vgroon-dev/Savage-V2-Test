#pragma once
// Defensa de la suite cpvp, portada por RE con sus mismos ajustes:
//
//   FeetTrap     (reemplaza al Surround) rodea los pies con obsidiana: busca
//                desde la huella del jugador las celdas que faltan, se estira
//                si otra entidad ocupa un costado (Distance), golpea los
//                cristales que tapan un hueco y coloca de a tandas (Blocks
//                cada Delay ms). Double Wall agrega la fila de arriba
//   SelfTrap     encierro propio: Normal arma paredes de HeadSpace + 3 de
//                alto con piso y techo (sin las esquinas, estirandose si hay
//                alguien al lado); Minimal solo una pared y el techo. Button
//                pone botones en los pies y bajo el techo
//   AutoHoleFill tapa los hoyos (aire rodeado de bloques solidos) cerca tuyo;
//                con Smart solo los que estan a Proximity del rival y que el
//                rival puede ver (Raytrace)
//   CrystalHelper rompe el cristal mas cercano dentro de Range apenas aparece,
//                sin repetir el mismo antes de Retry Delay ticks
//
// Los modulos usan la capa cpvp_common_gatyo.h para colocar (orden de vecinos
// del original) y para cambiar de slot.

// ---------------------------------------------------------------------------
// Ajustes
// ---------------------------------------------------------------------------
int ftDistance = 1, ftDelay = 50, ftBlocks = 4;
bool ftDoubleWall = false, ftSwing = false, ftJumpDisable = true, ftPauseOnUse = false, ftRender = false;

int stMode = 0;          // Normal, Minimal
int stBpt = 1;
bool stAirPlace = false;
int stHeadSpace = 0;
int stSwitch = 0;        // None, Normal, Silent, Spoof
bool stPacketPlace = false;
bool stButton = false;

int hfPlaceRange = 1, hfWallRange = 1, hfProximity = 6;
bool hfPacketPlace = true, hfEatStop = true;
int hfDelay = 1, hfBpt = 4;
bool hfSmart = true, hfRaytrace = false, hfAbsRaytrace = false;
int hfMaxHoles = 0;
bool hfPredict = false, hfSafe = false;
int hfBlockType = 0;     // Obsidian, E-Chest
bool hfMobEq = false, hfRender = false;

float chRange = 6.0f;
int chRetryDelay = 1;
bool chPacketAttack = true, chSwing = true;

static bool HfShowSmart() { return hfSmart; }
static bool HfShowRay() { return hfSmart && hfRaytrace; }

static const MsItem kFeetTrapItems[] = {
	MsInt("ftDistance", &ftDistance, 1, 7, "Distancia|Distance", "Hasta dónde se estira el hoyo si hay alguien al lado.|Hole search distance."),
	MsInt("ftDelay", &ftDelay, 0, 500, "Espera (ms)|Delay (ms)", "Milisegundos entre tandas de bloques.|Milliseconds between placement batches."),
	MsInt("ftBlocks", &ftBlocks, 1, 10, "Bloques|Blocks", "Bloques por tanda.|Maximum placements per batch."),
	MsBool("ftDoubleWall", &ftDoubleWall, "Pared doble|Double Wall", "Agrega una fila arriba de la pared.|Place a second row above the outer wall."),
	MsBool("ftSwing", &ftSwing, "Animación|Swing"),
	MsBool("ftJumpDisable", &ftJumpDisable, "Apagar al saltar|Jump Disable", "Se apaga solo al saltar.|Disable while jumping."),
	MsBool("ftPauseOnUse", &ftPauseOnUse, "Pausa al usar|Pause On Use", "Espera mientras comes o usas un item.|Pause while eating or using an item."),
	MsBool("ftRender", &ftRender, "Mostrar|Render", "Marca los bloques que faltan.|Show pending blocks."),
};
static const MsItem kSelfTrapItems[] = {
	MsEnum("stMode", &stMode, "Normal;Minimal", "Modo|Mode", "Normal: paredes, piso y techo. Minimal: una pared y el techo.|Normal: walls, floor and roof. Minimal: one wall and the roof."),
	MsInt("stBpt", &stBpt, 1, 10, "Bloques por tick|BPT", "Bloques por tick.|Blocks place per tick."),
	MsBool("stAirPlace", &stAirPlace, "Colocar en el aire|AirPlace"),
	MsInt("stHeadSpace", &stHeadSpace, 0, 3, "Espacio de cabeza|Head Space", "Bloques libres sobre la cabeza.|Amount of head allowance."),
	MsEnum("stSwitch", &stSwitch, "Ninguno|None;Normal;Silencioso|Silent;Spoof", "Cambio de slot|Switch Mode"),
	MsBool("stPacketPlace", &stPacketPlace, "Colocar por paquete|Packet Place"),
	MsBool("stButton", &stButton, "Botones|Button", "Pone botones arriba y abajo tuyo.|Places button above and below you."),
};
static const MsItem kHoleFillItems[] = {
	MsInt("hfPlaceRange", &hfPlaceRange, 1, 12, "Alcance|Place Range"),
	MsInt("hfWallRange", &hfWallRange, 1, 12, "Alcance tras pared|Wall Range"),
	MsInt("hfProximity", &hfProximity, 1, 12, "Proximidad|Proximity", "Distancia máxima del hoyo al rival (Smart).|Maximum hole distance to the target (Smart).", HfShowSmart),
	MsBool("hfPacketPlace", &hfPacketPlace, "Colocar por paquete|Packet Place", "Coloca por paquetes para evitar bloques fantasma.|Place using packets preventing ghost blocks."),
	MsBool("hfEatStop", &hfEatStop, "Pausa al comer|EatStop"),
	MsInt("hfDelay", &hfDelay, 0, 20, "Espera|Delay"),
	MsInt("hfBpt", &hfBpt, 1, 10, "Bloques por tick|BPT"),
	MsBool("hfSmart", &hfSmart, "Smart|Smart", "Solo tapa los hoyos cerca del rival.|Fills holes smartly."),
	MsBool("hfRaytrace", &hfRaytrace, "Raytrace|Raytrace", "No tapa los hoyos que el rival no ve.|Won't fill the holes that can't be seen by the target.", HfShowSmart),
	MsBool("hfAbsRaytrace", &hfAbsRaytrace, "Raytrace absoluto|Absolute Raytrace", "Exige ver el hoyo desde los ojos y desde los pies.|Requires seeing the hole from the eyes and the feet.", HfShowRay),
	MsInt("hfMaxHoles", &hfMaxHoles, 0, 20, "Máx. hoyos|Max Holes", "Hoyos por vez, 0 = sin límite.|Maximum amount of holes, 0 for no limit."),
	MsBool("hfPredict", &hfPredict, "Predecir|Predict", "Usa la próxima posición del rival.|Predict targets next position.", HfShowSmart),
	MsBool("hfSafe", &hfSafe, "Seguro|Safe", "Solo si tú estás en un hoyo.|Only fills holes when you are in hole."),
	MsEnum("hfBlockType", &hfBlockType, "Obsidiana|Obsidian;Cofre de ender|E-Chest", "Bloque|Block Type"),
	MsBool("hfMobEq", &hfMobEq, "MobEquipment|MobEq", "Avisa el cambio de slot al servidor.|Send mobEq packet."),
	MsBool("hfRender", &hfRender, "Mostrar|Render"),
};
static const MsItem kCrystalHelperItems[] = {
	MsFloat("chRange", &chRange, 1.0f, 12.0f, "%.1f", "Alcance|Range", "Alcance máximo para romper cristales.|Maximum crystal attack range."),
	MsInt("chRetryDelay", &chRetryDelay, 0, 20, "Reintento|Retry Delay", "Ticks antes de volver a golpear el mismo cristal.|Minimum ticks before retrying the same crystal."),
	MsBool("chPacketAttack", &chPacketAttack, "Golpe por paquete|Packet Attack"),
	MsBool("chSwing", &chSwing, "Animación|Swing"),
};

static ExOverlay g_ftOverlay, g_hfOverlay;

#if defined(__aarch64__)
static double CpNowMs() {
	return AcNow() * 1000.0;
}

// La celda pide bloque: reemplazable y sin entidades (los cristales se rompen).
static bool CpNeedsBlock(BlockSource* region, const std::vector<GaxBox>& boxes, const vec3_ti& c) {
	return CpCanPlaceCell(region, c) && !CpCellHasEntity(boxes, c);
}

// Cajas de todas las entidades salvo cristales (+ el jugador falso virtual).
static std::vector<GaxBox> CpCollectBoxes(Level* level, LocalPlayer* lp) {
	std::vector<GaxBox> boxes = AcCollectBoxes(level, lp);
	if (Actor* fake = FakePlayerActor()) boxes.push_back(GaxAABB(fake));
	return boxes;
}

// Rompe los cristales que ocupan alguna de las celdas.
static void CpBreakCrystalsIn(LocalPlayer* lp, Level* level, GameMode* gm, const std::vector<vec3_ti>& cells) {
	for (Mob* mob : level->getRuntimeActorList()) {
		if (!AcIsCrystal(mob)) continue;
		const GaxBox& b = GaxAABB(mob);
		for (const vec3_ti& c : cells) {
			if (b.lower.x >= c.x + 1.0f || b.upper.x <= (float)c.x) continue;
			if (b.lower.y >= c.y + 1.0f || b.upper.y <= (float)c.y) continue;
			if (b.lower.z >= c.z + 1.0f || b.upper.z <= (float)c.z) continue;
			AcAttack(gm, mob);
			lp->swing();
			break;
		}
	}
}

static void CpSortByDistance(std::vector<vec3_ti>& cells, const GaxV3& from) {
	std::sort(cells.begin(), cells.end(), [&](const vec3_ti& a, const vec3_ti& b) {
		return CpDistToCell(from, a) < CpDistToCell(from, b);
	});
}

static void CpPublishCells(ExOverlay& ov, bool on, const std::vector<vec3_ti>& cells) {
	std::vector<ExMark> marks;
	if (on) {
		for (const vec3_ti& c : cells) marks.push_back(ExMarkCell(c, EXM_TRAP));
	}
	ExPublish(ov, marks);
}

// ---------------------------------------------------------------------------
// FeetTrap
// ---------------------------------------------------------------------------
static std::vector<vec3_ti> g_ftCells;
static double g_ftLastBatch = 0.0;

static bool FtContains(const std::vector<vec3_ti>& v, const vec3_ti& c) {
	for (const vec3_ti& o : v) {
		if (ExSameCell(o, c)) return true;
	}
	return false;
}

// Celdas que faltan: el piso bajo la huella y la pared alrededor. Si un
// costado lo ocupa otra entidad, el hoyo se estira hasta Distance celdas.
static void FtComputeCells(LocalPlayer* lp, BlockSource* region, const std::vector<GaxBox>& boxes) {
	g_ftCells.clear();
	GaxBox* box = CpAABB(lp);
	if (!box) return;
	ExFootprint f = ExFootprintOf(*box);
	if (f.x1 - f.x0 > 2 || f.z1 - f.z0 > 2) return;
	int y = (int)floorf(box->lower.y);
	struct Node { int x, z, depth; };
	std::vector<Node> queue;
	std::vector<vec3_ti> area;
	for (int x = f.x0; x <= f.x1; x++)
		for (int z = f.z0; z <= f.z1; z++) {
			queue.push_back({x, z, 0});
			area.push_back({x, y, z});
		}
	static const int kSides[4][2] = {{1, 0}, {-1, 0}, {0, 1}, {0, -1}};
	for (size_t i = 0; i < queue.size(); i++) {
		Node n = queue[i];
		vec3_ti floorCell{n.x, y - 1, n.z};
		if (CpNeedsBlock(region, boxes, floorCell) && !FtContains(g_ftCells, floorCell)) g_ftCells.push_back(floorCell);
		for (const auto& s : kSides) {
			vec3_ti side{n.x + s[0], y, n.z + s[1]};
			if (FtContains(area, side)) continue;
			// alguien parado al costado: el hoyo crece hasta Distance
			if (CpCellHasEntity(boxes, side) && n.depth + 1 < ftDistance && CpCanPlaceCell(region, side)) {
				area.push_back(side);
				queue.push_back({side.x, side.z, n.depth + 1});
				continue;
			}
			if (CpNeedsBlock(region, boxes, side) && !FtContains(g_ftCells, side)) g_ftCells.push_back(side);
			if (ftDoubleWall) {
				vec3_ti up{side.x, y + 1, side.z};
				if (CpNeedsBlock(region, boxes, up) && !FtContains(g_ftCells, up)) g_ftCells.push_back(up);
			}
		}
	}
}

static void FeetTrapOnNormalTick(LocalPlayer* lp, Level* level, GameMode* gm, BlockSource* region) {
	static bool wasOn = false;
	if (!surround || panic || !lp || !level || !gm || !region) {
		g_ftCells.clear();
		if (wasOn) CpPublishCells(g_ftOverlay, false, g_ftCells);
		wasOn = false;
		return;
	}
	if (!wasOn) g_ftLastBatch = CpNowMs() - (ftDelay + 1000);  // onEnable: la primera tanda sale ya
	wasOn = true;
	vec3_t* vel = CpVel(lp);
	if (ftJumpDisable && vel && vel->y >= 0.2f) {
		surround = false;  // se apaga solo, como el original
		g_ftCells.clear();
		CpPublishCells(g_ftOverlay, false, g_ftCells);
		return;
	}
	int slot = AcFindHotbarItem(lp, Ac::NameObsidian);
	if (slot < 0) slot = CpFindHotbarByName(lp, "bedrock");
	if ((ftPauseOnUse && CpUsingItem(lp)) || slot < 0) {
		g_ftCells.clear();
		CpPublishCells(g_ftOverlay, ftRender, g_ftCells);
		return;
	}
	std::vector<GaxBox> boxes = CpCollectBoxes(level, lp);
	FtComputeCells(lp, region, boxes);
	CpPublishCells(g_ftOverlay, ftRender, g_ftCells);
	double now = CpNowMs();
	if (g_ftCells.empty() || now - g_ftLastBatch < (double)ftDelay) return;
	CpBreakCrystalsIn(lp, level, gm, g_ftCells);
	AcSlotsBegin(lp);
	ExSwitchTo(lp, (void*)CI, AC_SW_NORMAL, slot);
	int placed = 0;
	for (const vec3_ti& c : g_ftCells) {
		if (!CpNeedsBlock(region, boxes, c)) continue;
		if (!CpPlace(gm, region, c, false)) continue;
		if (ftSwing) lp->swing();
		if (++placed >= ftBlocks) break;
	}
	AcSlotsEnd(lp, (void*)CI);
	if (placed) g_ftLastBatch = now;
}

// ---------------------------------------------------------------------------
// SelfTrap
// ---------------------------------------------------------------------------
static std::vector<vec3_ti> g_stCells, g_stButtons;

static void SelfTrapOnNormalTick(LocalPlayer* lp, Level* level, GameMode* gm, BlockSource* region) {
	g_stCells.clear();
	g_stButtons.clear();
	if (!selfTrap || panic || !lp || !level || !gm || !region || CpUsingItem(lp)) return;
	GaxBox* box = CpAABB(lp);
	if (!box) return;
	int obsidian = AcFindHotbarItem(lp, Ac::NameObsidian);
	int button = CpFindHotbarByName(lp, "wooden_button");
	if (button < 0) {
		void* c = AcContainer(lp);
		for (int i = 0; i < kAcHotbarSlots && button < 0; i++) {
			if (CpNameHas(AcItemInSlot(c, i), "button")) button = i;
		}
	}
	int x = (int)floorf((box->lower.x + box->upper.x) * 0.5f);
	int y = (int)floorf(box->lower.y + 0.5f);
	int z = (int)floorf((box->lower.z + box->upper.z) * 0.5f);
	std::vector<GaxBox> boxes = CpCollectBoxes(level, lp);
	boxes.push_back(*box);
	auto add = [&](std::vector<vec3_ti>& list, int cx, int cy, int cz) {
		vec3_ti c{cx, cy, cz};
		if (!CpCanPlaceCell(region, c)) return;
		for (const vec3_ti& o : list) {
			if (ExSameCell(o, c)) return;
		}
		list.push_back(c);
	};
	// boton en los pies (el original lo pone donde estas parado)
	add(g_stButtons, x, y, z);
	int hs = stHeadSpace;
	if (stMode == 1) {
		add(g_stCells, x + 1, y, z);
		add(g_stCells, x + 1, y + 1, z);
		add(g_stCells, x + 1, y + 2, z);
		add(g_stCells, x, y + 2, z);
	} else {
		int minX = -1, maxX = 1, minZ = -1, maxZ = 1;
		for (const GaxBox& b : boxes) {
			if (StOverlaps(b, x + minX, y, z)) minX--;
			if (StOverlaps(b, x, y, z + minZ)) minZ--;
			if (StOverlaps(b, x + maxX, y, z)) maxX++;
			if (StOverlaps(b, x, y, z + maxZ)) maxZ++;
		}
		for (int dx = minX; dx <= maxX; dx++) {
			for (int dz = minZ; dz <= maxZ; dz++) {
				bool corner = (dx == minX || dx == maxX) && (dz == minZ || dz == maxZ);
				if (corner) continue;
				bool border = dx == minX || dx == maxX || dz == minZ || dz == maxZ;
				if (border) {
					for (int k = -1; k < hs + 3; k++) {
						vec3_ti c{x + dx, y + k, z + dz};
						if (!CpCellHasEntity(boxes, c)) add(g_stCells, c.x, c.y, c.z);
					}
				} else {
					add(g_stCells, x + dx, y - 1, z + dz);
					add(g_stCells, x + dx, y + 2 + hs, z + dz);
					add(g_stButtons, x + dx, y + 1 + hs, z + dz);
				}
			}
		}
	}
	if (g_stCells.empty() && (!stButton || g_stButtons.empty())) return;
	CpSortByDistance(g_stCells, GaxPos(lp));
	AcSlotsBegin(lp);
	int placed = 0;
	if (!g_stCells.empty() && obsidian >= 0 && (stSwitch != CP_SW_NONE || AcClientSlot(lp) == obsidian)) {
		CpSwitchTo(lp, stSwitch, obsidian);
		for (const vec3_ti& c : g_stCells) {
			if (CpPlace(gm, region, c, stAirPlace) && ++placed >= stBpt) break;
		}
	}
	if (stButton && button >= 0 && !g_stButtons.empty() && (stSwitch != CP_SW_NONE || AcClientSlot(lp) == button)) {
		CpSwitchTo(lp, stSwitch, button);
		for (const vec3_ti& c : g_stButtons) CpPlace(gm, region, c, stAirPlace);
	}
	CpSlotsEnd(lp, stSwitch);
}

// ---------------------------------------------------------------------------
// AutoHoleFill
// ---------------------------------------------------------------------------
static std::vector<vec3_ti> g_hfHoles, g_hfFill;

// Hoyo seguro: la celda y la de arriba libres, piso y los cuatro lados solidos.
static bool HfIsHole(BlockSource* region, const vec3_ti& c) {
	if (!AcIsAir(AcBlockAt(region, c)) || !AcIsAir(AcBlockAt(region, c.x, c.y + 1, c.z))) return false;
	if (!CpSolidAt(region, c.x, c.y - 1, c.z)) return false;
	static const int kSides[4][2] = {{1, 0}, {-1, 0}, {0, 1}, {0, -1}};
	for (const auto& s : kSides) {
		if (!CpSolidAt(region, c.x + s[0], c.y, c.z + s[1])) return false;
	}
	return true;
}

// Rayo de bloques entre dos puntos (los extremos no cuentan).
static bool HfRayClear(BlockSource* region, const glm::vec3& from, const glm::vec3& to, const vec3_ti& goal) {
	glm::vec3 d = to - from;
	float len = glm::length(d);
	if (len < 0.1f) return true;
	int steps = (int)(len / 0.25f);
	for (int i = 1; i < steps; i++) {
		glm::vec3 p = from + d * ((float)i / (float)steps);
		vec3_ti c{(int)floorf(p.x), (int)floorf(p.y), (int)floorf(p.z)};
		if (ExSameCell(c, goal)) continue;
		if (CpSolidAt(region, c.x, c.y, c.z)) return false;
	}
	return true;
}

static void AutoHoleFillOnNormalTick(LocalPlayer* lp, Level* level, GameMode* gm, BlockSource* region) {
	static int delay = 0;
	g_hfHoles.clear();
	g_hfFill.clear();
	if (!autoHoleFill || panic || !lp || !level || !gm || !region) {
		ExPublish(g_hfOverlay, {});
		return;
	}
	if (hfEatStop && CpUsingItem(lp)) return;
	GaxV3 eye = GaxPos(lp);
	vec3_ti me = CpFeetOf(lp);
	int range = ImMax(hfPlaceRange, hfWallRange);
	for (int dx = -range; dx <= range; dx++)
		for (int dy = -range; dy <= range; dy++)
			for (int dz = -range; dz <= range; dz++) {
				vec3_ti c{me.x + dx, me.y + dy, me.z + dz};
				float d = CpDistToCell(eye, c);
				if (d > (float)range) continue;
				if (!HfIsHole(region, c)) continue;
				// fuera de Place Range solo si se ve; tras una pared, Wall Range
				bool visible = HfRayClear(region, glm::vec3(eye.x, eye.y, eye.z), glm::vec3(c.x + 0.5f, c.y + 0.5f, c.z + 0.5f), c);
				if (!visible && d > (float)hfWallRange) continue;
				if (visible && d > (float)hfPlaceRange) continue;
				g_hfHoles.push_back(c);
			}
	if (g_hfHoles.empty()) {
		ExPublish(g_hfOverlay, {});
		return;
	}
	if (hfSafe && !HfIsHole(region, me) && !CpInHole(region, me)) return;
	if (!hfSmart) {
		g_hfFill = g_hfHoles;
	} else {
		std::vector<AcEntity> targets = AcCollectTargets(lp, level, 12.0f, false);
		std::sort(targets.begin(), targets.end(), [](const AcEntity& a, const AcEntity& b) { return a.dist < b.dist; });
		const AcEntity* target = nullptr;
		for (const AcEntity& t : targets) {
			vec3_ti feet{(int)floorf((t.box.lower.x + t.box.upper.x) * 0.5f), (int)floorf(t.box.lower.y + 0.01f), (int)floorf((t.box.lower.z + t.box.upper.z) * 0.5f)};
			if (!CpInHole(region, feet)) {
				target = &t;
				break;
			}
		}
		if (!target) {
			ExPublish(g_hfOverlay, {});
			return;
		}
		GaxV3 tp = target->pos;
		if (hfPredict && target->actor) {
			GaxV3 v = GaxVel(target->actor);
			tp = {tp.x + v.x, tp.y + v.y, tp.z + v.z};
		}
		float feetY = target->box.lower.y;
		for (const vec3_ti& h : g_hfHoles) {
			if ((float)h.y > feetY) continue;  // solo hoyos a la altura de sus pies o mas abajo
			float d = AcDist3F(tp.x, feetY, tp.z, h.x + 0.5f, h.y + 0.5f, h.z + 0.5f);
			if (d > (float)hfProximity) continue;
			if (hfRaytrace) {
				glm::vec3 center(h.x + 0.5f, h.y + 0.5f, h.z + 0.5f);
				bool fromEyes = HfRayClear(region, glm::vec3(tp.x, tp.y, tp.z), center, h);
				bool fromFeet = HfRayClear(region, glm::vec3(tp.x, feetY + 0.2f, tp.z), center, h);
				if (hfAbsRaytrace ? !(fromEyes && fromFeet) : !(fromEyes || fromFeet)) continue;
			}
			g_hfFill.push_back(h);
		}
		CpSortByDistance(g_hfFill, {tp.x, feetY, tp.z});
	}
	if (hfMaxHoles > 0 && (int)g_hfFill.size() > hfMaxHoles) g_hfFill.resize(hfMaxHoles);
	CpPublishCells(g_hfOverlay, hfRender, g_hfFill);
	if (g_hfFill.empty()) return;
	if (delay < hfDelay) {
		delay++;
		return;
	}
	delay = 0;
	int slot = hfBlockType == 1 ? CpFindHotbarByName(lp, "ender_chest") : AcFindHotbarItem(lp, Ac::NameObsidian);
	if (slot < 0) return;
	AcSlotsBegin(lp);
	ExSwitchTo(lp, (void*)CI, hfMobEq ? AC_SW_NORMAL : AC_SW_SILENT, slot);
	int placed = 0;
	for (const vec3_ti& h : g_hfFill) {
		if (CpPlace(gm, region, h, false) && ++placed >= hfBpt) break;
	}
	AcSlotsEnd(lp, (void*)CI);
	if (placed) lp->swing();
}

// ---------------------------------------------------------------------------
// CrystalHelper
// ---------------------------------------------------------------------------
static std::unordered_map<uint64_t, double> g_chLastHit;

static void CrystalHelperSuiteOnNormalTick(LocalPlayer* lp, Level* level, GameMode* gm) {
	if (!crystalHelper || panic || !lp || !level || !gm) {
		g_chLastHit.clear();
		return;
	}
	double now = CpNowMs();
	double retryMs = 50.0 * chRetryDelay;
	GaxV3 me = GaxPos(lp);
	Mob* best = nullptr;
	uint64_t bestId = 0;
	float bestDist = 3.4e38f;
	for (Mob* mob : level->getRuntimeActorList()) {
		if (!AcIsCrystal(mob)) continue;
		GaxV3 p = GaxPos(mob);
		float d = AcDistTo(me, p);
		if (d > chRange) continue;
		uint64_t id = AcRuntimeId(mob);
		auto it = g_chLastHit.find(id);
		if (it != g_chLastHit.end() && now - it->second < retryMs) continue;
		if (d < bestDist) {
			bestDist = d;
			best = mob;
			bestId = id;
		}
	}
	if (!best) return;
	// Packet Attack: la transaccion de ataque es la misma que arma GameMode::attack
	AcAttack(gm, best);
	if (chSwing) lp->swing();
	g_chLastHit[bestId] = now;
	if (g_chLastHit.size() > 128) g_chLastHit.clear();
}

static void CpvpDefenseOnNormalTick(LocalPlayer* lp, Level* level, GameMode* gm, BlockSource* region) {
	FeetTrapOnNormalTick(lp, level, gm, region);
	SelfTrapOnNormalTick(lp, level, gm, region);
	AutoHoleFillOnNormalTick(lp, level, gm, region);
	CrystalHelperSuiteOnNormalTick(lp, level, gm);
}

static void CpvpDefenseReset() {
	g_ftCells.clear();
	g_hfHoles.clear();
	g_hfFill.clear();
	g_chLastHit.clear();
}
#else
static void CpvpDefenseOnNormalTick(LocalPlayer*, Level*, GameMode*, BlockSource*) {}
static void CpvpDefenseReset() {}
#endif

// Overlay (hilo de ImGui)
static void RenderCpvpDefense(ImDrawList* dl) {
	static const float kFill[4] = {0.55f, 0.35f, 0.95f, 0.22f}, kLine[4] = {0.7f, 0.5f, 1.0f, 0.9f};
	ExRenderOverlay(dl, g_ftOverlay, surround && ftRender, true, kFill, kLine);
	ExRenderOverlay(dl, g_hfOverlay, autoHoleFill && hfRender, true, kFill, kLine);
}

MS_REGISTER(surround, kFeetTrapItems);
MS_REGISTER(selfTrap, kSelfTrapItems);
MS_REGISTER(autoHoleFill, kHoleFillItems);
MS_REGISTER(crystalHelper, kCrystalHelperItems);
