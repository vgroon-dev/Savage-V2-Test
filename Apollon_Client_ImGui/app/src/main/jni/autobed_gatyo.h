#pragma once
// AutoBed: pone camas junto al rival y las hace explotar. Portado del BedAura
// de GatoClient con las rutas de la suite.
//
//   - Solo explotan en el Nether y el End (en el Overworld la cama fija el
//     spawn): la dimension sale de la vtable del Dimension del BlockSource.
//   - Una cama son dos celdas: el pie (donde se hace clic) y la cabeza, que va
//     hacia donde mira el jugador. Las dos tienen que ser de aire, con un
//     bloque macizo debajo y libres de entidades. El pie se apoya en un vecino
//     que no reaccione al clic (nada de cofres ni mesas).
//   - Orientacion (ExRunBed): el servidor usa el yaw del ultimo paquete de
//     movimiento que proceso, y el paquete de un tick sale DESPUES de la
//     colocacion de ese tick. Por eso, con Rotacion, el modulo primero apunta
//     el yaw (spoof del PlayerAuthInputPacket) y coloca al tick siguiente, ya
//     con el yaw entregado. Sin Rotacion coloca de inmediato y la cabeza queda
//     donde caiga.
//   - Dano de la explosion (potencia 5, radio 10) en el pie y en la cabeza: al
//     rival se le cuenta el menor de los dos y a ti el mayor, para no
//     equivocarse con el centro exacto.
//   - Colocar -> explotar en el mismo tick si el cliente ya ve la cama; si no,
//     se retoma al tick siguiente con la cama "viva". Las camas que ya estan
//     junto al rival tambien son candidatas: se explotan antes de poner otra.
//   - Render: la cama se dibuja plana y orientada, con la almohada en la
//     cabeza, desliza entre posiciones y muestra el dano; al explotar deja una
//     onda.

enum AutoBedStatus {
	AB_ST_IDLE, AB_ST_NO_TARGET, AB_ST_OVERWORLD, AB_ST_NO_BED, AB_ST_NO_SPOT, AB_ST_LOW_DAMAGE,
	AB_ST_SELF_DAMAGE, AB_ST_WORKING, AB_ST_AIMING, AB_ST_PAUSED, AB_ST_NO_SWITCH,
};
static std::atomic<int> g_abStatus{AB_ST_IDLE};
static std::atomic<int> g_abStatLow{0}, g_abStatSelf{0};

static std::string AutoBedStatusText() {
	switch (g_abStatus.load()) {
		case AB_ST_NO_TARGET: return T(S_AcxStNoTarget);
		case AB_ST_OVERWORLD: return T(S_AbStOverworld);
		case AB_ST_NO_BED: return T(S_AbStNoBed);
		case AB_ST_NO_SPOT: return T(S_AbStNoSpot);
		case AB_ST_LOW_DAMAGE: return TF(S_AcxStLowDamage, g_abStatLow.load(), abEnemyDamage);
		case AB_ST_SELF_DAMAGE: return TF(S_AaStSelfDamage, g_abStatSelf.load(), abSelfDamage);
		case AB_ST_WORKING: return T(S_AaStWorking);
		case AB_ST_AIMING: return T(S_AbStAiming);
		case AB_ST_PAUSED: return T(S_AcxStPaused);
		case AB_ST_NO_SWITCH: return T(S_AcxStNoSwitch);
	}
	return T(S_AcxStOff);
}

static ExOverlay g_abOverlay;

static bool AbShowExtrap() { return abExtrapolate; }
static bool AbShowTerrain() { return abTerrain; }
static bool AbShowSafety() { return abSafety; }
static bool AbShowRender() { return abRenderMode != 0; }
static bool AbShowFade() { return abRenderMode != 0 && abFade; }
static bool AbShowSlide() { return abRenderMode != 0 && abSlide; }

// BedAura: los ajustes de la suite (el motor de apuntar, colocar y explotar
// la cama es el de explosives_gatyo.h).
static const MsItem kBedAuraItems[] = {
	MsFloat("abPlaceRange", &abPlaceRange, 1.0f, 12.0f, "%.1f", "Distancia de colocación|Place Dist"),
	MsInt("abProximity", &abProximity, 1, 5, "Proximidad|Proximity"),
	MsInt("abDelay", &abDelay, 0, 20, "Espera al colocar|Place Delay"),
	MsFloat("abBreakDist", &abBreakDist, 0.0f, 5.0f, "%.1f", "Distancia de rotura|Break Dist"),
	MsInt("abBreakDelay", &abBreakDelay, 0, 20, "Espera al romper|Break Delay"),
	MsEnum("abPriority", &abPriority, "Distancia|Distance;Daño|Damage", "Prioridad|Priority", "Cómo se elige la cama.|Targetting priority."),
	MsBool("abExtrapolate", &abExtrapolate, "Extrapolar|Extrapolate", "Predice el movimiento del rival.|Predicts enemy movement."),
	MsInt("abExtrapolateTicks", &abExtrapolateTicks, 1, 5, "Ticks de extrapolación|Extrapolate Ticks", nullptr, AbShowExtrap),
	MsFloat("abTargetRange", &abTargetRange, 1.0f, 20.0f, "%.1f", "Distancia al rival|Target Dist"),
	MsFloat("abEnemyDamage", &abEnemyDamage, 0.0f, 36.0f, "%.1f", "Daño al rival|Enemy Dmg", "Daño mínimo al rival.|Minimum damage that the bedaura should deal to enemy."),
	MsFloat("abSelfDamage", &abSelfDamage, 0.0f, 36.0f, "%.1f", "Daño propio|Self Dmg", "Daño máximo a vos.|Maximum damage that the bedaura should deal to you."),
	MsBool("abEatStop", &abEatStop, "Pausa al comer|EatStop"),
	MsBool("abPhasePlace", &abPhasePlace, "Phase Place|Phase Place", "Con el rival metido en un bloque, la explosión lo alcanza igual: permite colocar donde normalmente no haría daño.|With the target phased into a block the blast still reaches him: allows spots that would normally deal zero damage."),
	MsBool("abContainerCheck", &abContainerCheck, "Revisar contenedores|Container Check", "No coloca sobre un contenedor.|Won't place when there's a container below."),
	MsBool("abSwap", &abSwap, "Cambiar a la cama|Swap"),
	MsBool("abSwapBack", &abSwapBack, "Volver al slot|SwapBack"),
	MsBool("abSelfTest", &abSelfTest, "Probar en vos|Self Test"),
	MsBool("abTerrain", &abTerrain, "Terreno|Terrain", "Pone bloques de apoyo.|Places support blocks."),
	MsBool("abTerrainPacket", &abTerrainPacket, "Terreno por paquete|Packet Place", nullptr, AbShowTerrain),
	MsFloat("abTerrainDamage", &abTerrainDamage, 0.0f, 36.0f, "%.1f", "Daño del terreno|Damage", nullptr, AbShowTerrain),
	MsInt("abTerrainDelay", &abTerrainDelay, 0, 20, "Espera del terreno|Delay", nullptr, AbShowTerrain),
	MsInt("abTerrainProximity", &abTerrainProximity, 1, 6, "Proximidad del terreno|Terrain Proximity", nullptr, AbShowTerrain),
	MsBool("abSafety", &abSafety, "Seguridad|Safety", "Prefiere la cama más segura si casi no pierde daño.|Prefers the safest bed when it barely loses damage."),
	MsFloat("abRatio", &abRatio, 0.0f, 20.0f, "%.1f", "Relación|Ratio", "Si la mejor cama supera a la segura por menos de esto, va la segura.|If the best placement beats the safe one by less than this, the safe one is used.", AbShowSafety),
	MsFloat("abDangerDamage", &abDangerDamage, 0.0f, 36.0f, "%.1f", "Daño peligroso|Danger Damage", "Con más daño propio que esto se fuerza la cama segura.|With more self damage than this the safe placement is forced.", AbShowSafety),
	MsEnum("abRenderMode", &abRenderMode, "Apagado|Off;Caja|Box;Plano|Flat", "Mostrar|Render"),
	MsBool("abRenderDamage", &abRenderDamage, "Mostrar daño|Render Damage", nullptr, AbShowRender),
	MsBool("abFade", &abFade, "Desvanecer|Fade", nullptr, AbShowRender),
	MsFloat("abFadeDuration", &abFadeDuration, 0.1f, 3.0f, "%.1f s", "Duración|Fade Duration", nullptr, AbShowFade),
	MsBool("abSlide", &abSlide, "Deslizar|Slide", nullptr, AbShowRender),
	MsFloat("abSlideSpeed", &abSlideSpeed, 0.0f, 20.0f, "%.1f", "Velocidad|Slide Speed", nullptr, AbShowSlide),
	MsColor("abFillColor", abFillColor, "Relleno|Fill Color", AbShowRender),
	MsColor("abLineColor", abLineColor, "Borde|Line Color", AbShowRender),
	MsColor("abTextColor", abTextColor, "Texto|Text Color", AbShowRender),
};
MS_REGISTER(autoBed, kBedAuraItems, AutoBedStatusText);

#if defined(__aarch64__)

static const int kAbRetryTicks = 4;
static const int kAbLiveTicks = 60;
static bool g_abWas = false;
static uint32_t g_abLastAct = 0;
static uint32_t g_abLastBreak = 0;  // Break Delay

// Container Check: un contenedor justo debajo de la celda.
static bool AbContainerBelow(BlockSource* region, const vec3_ti& c) {
	const char* n = ExBlockName(AcBlockAt(region, c.x, c.y - 1, c.z));
	return strstr(n, "chest") || strstr(n, "barrel") || strstr(n, "shulker") || strstr(n, "hopper") || strstr(n, "furnace");
}
static AcRetryRing g_abRetry;
static ExBedJob g_abJob;
static ExBedAim g_abAim;
// Ultimo plan elegido (para no saltar entre direcciones de un tick a otro).
static vec3_ti g_abPlanFoot{0, 0, 0};
static float g_abPlanYaw = 0.0f;
static uint32_t g_abPlanTick = 0;
// Sin plan, el escaneo de celdas se repite cada kAbIdleScanTicks y no cada tick.
static uint32_t g_abNextScan = 0;
static const int kAbIdleScanTicks = 2;

static void AbReset() {
	g_abWas = false;
	g_abLastAct = 0;
	g_abRetry.Clear();
	g_abJob = ExBedJob();
	g_abAim = ExBedAim();
	g_abPlanTick = 0;
	g_abNextScan = 0;
	ExPublish(g_abOverlay, {});
}

// Las cuatro direcciones de la cabeza y el yaw que la produce (el mismo mapa del
// original: +x -> -90, -x -> 90, +z -> 0, -z -> 180).
struct AbDir {
	int dx, dz;
	float yaw;
};
static const AbDir kAbDirs[4] = {{1, 0, -90.0f}, {-1, 0, 90.0f}, {0, 1, 0.0f}, {0, -1, 180.0f}};

// Marca de una cama (pie + cabeza) para el render.
static ExMark AbBedMark(const vec3_ti& foot, const vec3_ti& head, float enemy, float self) {
	ExMark m = ExMarkCell(foot, EXM_BED, 1);
	m.hx = (int8_t)ImClamp(head.x - foot.x, -1, 1);
	m.hz = (int8_t)ImClamp(head.z - foot.z, -1, 1);
	m.enemy = enemy;
	m.self = self;
	snprintf(m.label, sizeof(m.label), "BED");
	return m;
}

// ---------------------------------------------------------------------------
// Seleccion de camas portada del BedAura del cliente de referencia (por RE):
//   onTick 0x18009D930, candidatos 0x18009CDC0, plan 0x18009D140,
//   celda valida 0x18009BBD0, cabeza 0x18009C4E0, exposicion 0x18009B690,
//   dano 0x1800A12E0, rotura 0x18009D650.
//
//   - Por rival (de mas cerca a mas lejos), celdas en el cubo +-Proximity en
//     x/z y de -5 a +3 en y alrededor de sus pies. Una celda sirve si esta al
//     alcance (Place Dist, medido a la esquina de la celda), es aire o ya hay
//     una cama, tiene un piso macizo que no sea cama/cable/antorcha/boton/
//     telarana/portal (ni contenedor con Container Check), y no esta por
//     encima de los pies del rival (mas abajo solo si bajo sus pies no hay
//     nada).
//   - La cabeza es la primera de +x, -x, +z, -z que tambien sirva y no quede en
//     la columna del rival. Sin cabeza la celda no vale.
//   - Dano: radio 12, distancia desde el centro x/z del rival y desde la base de
//     su caja en y, armadura y proteccion estimada (5 por pieza). Phase Place:
//     con el rival hundido en el piso la explosion lo alcanza de lleno. Una
//     esquina en diagonal con los dos costados macizos no hace dano. (El original usa la
//     exposicion del rival tambien para tu dano; aca se usa la tuya.)
//   - Se guardan las que dan >= Enemy Dmg y dejan tu dano < Self Dmg (y nunca
//     si te mataria); orden por dano al rival. Se agrega la celda de los pies del rival aunque no llegue
//     al minimo. Safety: si la mejor te pega >= Danger Damage se cambia por
//     otra que te pega menos y pierde a lo sumo Ratio de dano.
//   - Priority Distance actua sobre el rival mas cercano con plan; Damage sobre
//     el que mas dano recibe.
//   - Tras explotar, Break Dist rompe (clic) todas las camas dentro del cubo
//     alrededor de tu posicion.
// ---------------------------------------------------------------------------
struct AbCand {
	vec3_ti cell{0, 0, 0}, head{0, 0, 0};
	float yaw = 0.0f, enemy = 0.0f, self = 0.0f;
};

// Bloques sobre los que una cama no se apoya (cama, cable, antorcha, boton,
// telarana, portal).
static bool AbBadFloor(Block* b) {
	const char* n = ExBlockName(b);
	if (!*n) return false;
	return strcmp(n, "bed") == 0 || strstr(n, "redstone_wire") || strstr(n, "torch") || strstr(n, "button") ||
		strstr(n, "web") || strstr(n, "portal");
}

static bool AbValid(BlockSource* region, const GaxV3& eye, const AcEntity& t, const vec3_ti& c) {
	if (c.x == 0 && c.y == 0 && c.z == 0) return false;
	if (AcDist3F(eye.x, eye.y, eye.z, (float)c.x, (float)c.y, (float)c.z) > (float)abPlaceRange) return false;
	if (!CpCanPlaceCell(region, c) && !ExIsBedBlock(AcBlockAt(region, c))) return false;
	vec3_ti below{c.x, c.y - 1, c.z};
	if (CpCanPlaceCell(region, below)) return false;
	if (abContainerCheck && AbContainerBelow(region, c)) return false;
	if (AbBadFloor(AcBlockAt(region, below))) return false;
	const int fx = (int)floorf(t.pos.x), fy = (int)floorf(t.pos.y) - 1, fz = (int)floorf(t.pos.z);
	if (c.y > fy) return false;
	if (c.y == fy) return true;
	return CpCanPlaceCell(region, vec3_ti{fx, fy - 1, fz});
}

// La cabeza: la primera direccion que sirve; devuelve false si ninguna.
static bool AbHeadFor(BlockSource* region, const GaxV3& eye, const AcEntity& t, const vec3_ti& cell, vec3_ti& head, float& yaw) {
	const int fx = (int)floorf(t.pos.x), fz = (int)floorf(t.pos.z);
	for (const AbDir& d : kAbDirs) {
		vec3_ti h{cell.x + d.dx, cell.y, cell.z + d.dz};
		if (!AbValid(region, eye, t, h)) continue;
		if (h.x == fx && h.z == fz) continue;
		head = h;
		yaw = d.yaw;
		return true;
	}
	return false;
}

static float AbBlastDamageAt(const GaxBox& box, const glm::vec3& p, float exposure, int armor, int pieces) {
	float dx = (box.lower.x + box.upper.x) * 0.5f - p.x;
	float dy = box.lower.y - p.y;
	float dz = (box.lower.z + box.upper.z) * 0.5f - p.z;
	float d = sqrtf(dx * dx + dy * dy + dz * dz) / 12.0f;
	if (d > 1.0f) return 0.0f;
	float impact = (1.0f - d) * exposure;
	int raw = (int)((((impact * impact + impact) * 0.5f) * 8.0f) * 12.0f + 1.0f);
	if (raw < 0) raw = 0;
	float a = (float)raw - ((float)armor * (float)raw) * 0.04f;
	float prot = ImMin(20.0f, ceilf((float)ImMin(25, pieces * 5) * 0.5f));
	return ImMax(a - (prot * a) * 0.04f, 0.0f);
}

// La cama explota en la esquina de su celda (como el original).
static float AbBlastDamage(const GaxBox& box, const vec3_ti& cell, float exposure, int armor, int pieces) {
	return AbBlastDamageAt(box, glm::vec3((float)cell.x, (float)cell.y, (float)cell.z), exposure, armor, pieces);
}

// Exposicion del rival a una explosion de cama en "cell".
static float AbExposure(BlockSource* region, const AcEntity& t, const vec3_ti& cell, bool phase) {
	const int fx = (int)floorf(t.pos.x), fy = (int)floorf(t.pos.y) - 1, fz = (int)floorf(t.pos.z);
	// Phase Place: hundido en el piso, la explosion lo alcanza de lleno
	if (phase && StOverlaps(t.box, fx, fy - 1, fz)) return 1.0f;
	// esquina en diagonal con los dos costados macizos: sin dano
	float ox = t.pos.x - (float)fx, oz = t.pos.z - (float)fz;
	if (ox - 0.5f >= 0.21f && oz - 0.5f >= 0.21f && cell.x == fx + 1 && cell.y == fy && cell.z == fz + 1 &&
		CpSolidAt(region, fx + 1, fy, fz) && CpSolidAt(region, fx, fy, fz + 1)) return 0.0f;
	if (ExIsBedBlock(AcBlockAt(region, cell))) return 0.0f;
	return ExSeenPercentCached(t.rid, region, t.box, ExCenterOf(cell), nullptr);
}

static bool AbMakeCand(BlockSource* region, const GaxV3& eye, const AcEntity& t, const AcEntity& me, bool selfImmune,
					   const vec3_ti& cell, AbCand& out) {
	if (!AbValid(region, eye, t, cell)) return false;
	vec3_ti head;
	float yaw = 0.0f;
	if (!AbHeadFor(region, eye, t, cell, head, yaw)) return false;
	out.cell = cell;
	out.head = head;
	out.yaw = yaw;
	out.enemy = AbBlastDamage(t.box, cell, AbExposure(region, t, cell, abPhasePlace), t.armor, t.armorPieces);
	out.self = selfImmune ? 0.0f
		: AbBlastDamage(me.box, cell, ExSeenPercentCached(me.rid, region, me.box, ExCenterOf(cell), nullptr), me.armor, me.armorPieces);
	return true;
}

// Rompe (clic) todas las camas dentro del cubo de Break Dist alrededor de vos.
static void AbBreakNearby(LocalPlayer* lp, GameMode* gm, BlockSource* region, const GaxV3& pos) {
	const int bd = ImClamp((int)abBreakDist, 0, 5);
	if (bd <= 0) return;
	void* ci = (void*)CI;
	AcSlotsBegin(lp);
	int count = 0;
	for (int x = (int)pos.x - bd; (float)x < pos.x + (float)bd; x++)
		for (int z = (int)pos.z - bd; (float)z < pos.z + (float)bd; z++)
			for (int y = (int)pos.y - bd; (float)y < pos.y + (float)bd && count < 12; y++) {
				if (!ExIsBedBlock(AcBlockAt(region, x, y, z))) continue;
				ExBedClick(lp, gm, ci, AC_SW_NORMAL, vec3_ti{x, y, z});
				count++;
			}
	AcSlotsEnd(lp, ci);
	if (count) lp->swing();
}

// ---------------------------------------------------------------------------
// Terrain (original 0x18009CBC0 / 0x18009C6C0 / 0x18009C0F0 / 0x18023AF20): si un
// rival no tiene ninguna cama posible, pone obsidiana donde hace falta un piso.
//   - Celdas en el cubo +-Terrain Proximity (y de -R a R-1) alrededor del rival
//     (x/z truncados, y desde el techo de la base de su caja). Una celda sirve
//     de piso si es aire, el rival esta a tu Place Dist y no hay ninguna
//     entidad en esa celda ni en la de abajo (los jugadores con la caja
//     agrandada 0.1 a los costados y 1.0 arriba y abajo).
//   - Hace falta un vecino (+x, -x, +z, -z) que tambien sirva de piso o que ya
//     sea una celda valida para cama, fuera de la columna del rival: ahi va el
//     piso de la cabeza.
//   - Dano de la cama que quedaria encima (centro de la celda, a ras del piso);
//     se guarda si llega a Terrain Damage. Va la de mas dano.
//   - Se coloca el piso (si no hay donde apoyarlo, se tiende un bloque desde el
//     macizo mas cercano dentro de Terrain Proximity) y el de la cabeza, con la
//     espera de Delay entre colocaciones.
// ---------------------------------------------------------------------------
static uint32_t g_abTerrainLast = 0;

struct AbTerrain {
	vec3_ti pos{0, 0, 0}, adj{0, 0, 0};
	float dmg = 0.0f;
};

static bool AbTerrainCell(BlockSource* region, const std::vector<GaxBox>& boxes, const vec3_ti& c) {
	if (!CpCanPlaceCell(region, c)) return false;
	const float x0 = (float)c.x, x1 = (float)c.x + 1.0f;
	const float y0 = (float)c.y - 1.0f, y1 = (float)c.y;
	const float z0 = (float)c.z, z1 = (float)c.z + 1.0f;
	for (const GaxBox& b : boxes) {
		if (x1 > b.lower.x && b.upper.x > x0 && y1 > b.lower.y && b.upper.y > y0 && z1 > b.lower.z && b.upper.z > z0) return false;
	}
	return true;
}

// La mejor celda de piso para un rival (la de mas dano). Se evalua en orden de
// cota (dano con exposicion total) y se corta cuando la cota ya no puede
// superar a la mejor: el resultado es el mismo que ordenar todo, sin tirar los
// rayos de cada celda.
static bool AbBestTerrain(BlockSource* region, const GaxV3& eye, const AcEntity& t, const std::vector<GaxBox>& boxes, AbTerrain& out) {
	if (AcDist3F(t.pos.x, t.pos.y, t.pos.z, eye.x, eye.y, eye.z) > (float)abPlaceRange) return false;
	const int R = ImClamp(abTerrainProximity, 1, 6);
	const int bx = (int)t.pos.x, by = (int)ceilf(t.box.lower.y), bz = (int)t.pos.z;
	const int fx = (int)floorf(t.pos.x), fz = (int)floorf(t.pos.z);
	struct Pending {
		AbTerrain e;
		float bound;
	};
	std::vector<Pending> pend;
	for (int x = -R; x <= R; x++) {
		for (int y = -R; y < R; y++) {
			for (int z = -R; z <= R; z++) {
				vec3_ti p{bx + x, by + y, bz + z};
				glm::vec3 at((float)p.x + 0.5f, (float)p.y + 1.0f, (float)p.z + 0.5f);
				float bound = AbBlastDamageAt(t.box, at, 1.0f, t.armor, t.armorPieces);
				if (bound < abTerrainDamage) continue;
				if (!AbTerrainCell(region, boxes, p)) continue;
				bool found = false;
				vec3_ti adj = p;
				for (const AbDir& d : kAbDirs) {
					vec3_ti n{p.x + d.dx, p.y, p.z + d.dz};
					if (n.x == fx && n.z == fz) continue;
					if (AbTerrainCell(region, boxes, n) || AbValid(region, eye, t, n)) {
						adj = n;
						found = true;
						break;
					}
				}
				if (!found) continue;
				Pending pe;
				pe.e.pos = p;
				pe.e.adj = adj;
				pe.bound = bound;
				pend.push_back(pe);
			}
		}
	}
	std::stable_sort(pend.begin(), pend.end(), [](const Pending& a, const Pending& b) { return a.bound > b.bound; });
	bool have = false;
	for (Pending& pe : pend) {
		if (have && pe.bound <= out.dmg) break;
		const vec3_ti& p = pe.e.pos;
		glm::vec3 at((float)p.x + 0.5f, (float)p.y + 1.0f, (float)p.z + 0.5f);
		float expo = AbExposure(region, t, vec3_ti{p.x, p.y + 1, p.z}, abPhasePlace);
		float dmg = AbBlastDamageAt(t.box, at, expo, t.armor, t.armorPieces);
		if (dmg < abTerrainDamage) continue;
		if (!have || dmg > out.dmg) {
			out = pe.e;
			out.dmg = dmg;
			have = true;
		}
	}
	return have;
}

// Sin apoyo para el piso: un bloque pegado al macizo mas cercano, del lado mas
// cercano al piso (un paso por vez, como el original).
static bool AbScaffold(GameMode* gm, BlockSource* region, const vec3_ti& pos, int R) {
	auto d2 = [&](const vec3_ti& c) {
		int dx = c.x - pos.x, dy = c.y - pos.y, dz = c.z - pos.z;
		return dx * dx + dy * dy + dz * dz;
	};
	bool have = false;
	vec3_ti solid{0, 0, 0};
	for (int x = -R; x <= R; x++)
		for (int y = -R; y <= R; y++)
			for (int z = -R; z <= R; z++) {
				vec3_ti c{pos.x + x, pos.y + y, pos.z + z};
				if (CpCanPlaceCell(region, c)) continue;
				if (!have || d2(c) < d2(solid)) {
					solid = c;
					have = true;
				}
			}
	if (!have) return false;
	std::vector<vec3_ti> around;
	for (int x = -1; x <= 1; x++)
		for (int y = -1; y <= 1; y++)
			for (int z = -1; z <= 1; z++) around.push_back(vec3_ti{solid.x + x, solid.y + y, solid.z + z});
	std::stable_sort(around.begin(), around.end(), [&](const vec3_ti& a, const vec3_ti& b) { return d2(a) < d2(b); });
	for (const vec3_ti& c : around) {
		if (!CpCanPlaceCell(region, c)) continue;
		if (CpPlace(gm, region, c, false)) return true;
	}
	return false;
}

// Devuelve true si coloco algo.
static bool AbRunTerrain(LocalPlayer* lp, Level* level, GameMode* gm, BlockSource* region, const GaxV3& eye,
						 const std::vector<AcEntity>& targets, const AcEntity& me) {
	if (g_abTerrainLast && AcTicksSince(g_abTerrainLast) < ImMax(abTerrainDelay, 0)) return false;
	const int obsidian = AcFindHotbarItem(lp, Ac::NameObsidian);
	if (obsidian < 0 || targets.empty()) return false;
	const int R = ImClamp(abTerrainProximity, 1, 6);

	AbTerrain best;
	bool have = false;
	for (const AcEntity& t : targets) {
		// entidades en la zona; los jugadores con la caja agrandada
		StCollectBlockers(level, t.box.lower.x - R - 2, t.box.lower.y - R - 2, t.box.lower.z - R - 2,
						  t.box.upper.x + R + 2, t.box.upper.y + R + 2, t.box.upper.z + R + 2);
		std::vector<GaxBox> boxes = g_stBlockers;
		auto addPlayer = [&](const GaxBox& b) {
			GaxBox e = b;
			e.lower = {b.lower.x - 0.1f, b.lower.y - 1.0f, b.lower.z - 0.1f};
			e.upper = {b.upper.x + 0.1f, b.upper.y + 1.0f, b.upper.z + 0.1f};
			boxes.push_back(e);
		};
		for (const AcEntity& o : targets) addPlayer(o.box);
		addPlayer(me.box);
		AbTerrain e;
		if (AbBestTerrain(region, eye, t, boxes, e) && (!have || e.dmg > best.dmg)) {
			best = e;
			have = true;
		}
		if (abPriority != 1) break;  // Distance: solo el rival mas cercano
	}
	if (!have) return false;

	void* ci = (void*)CI;
	AcSlotsBegin(lp);
	if (ExSwitchTo(lp, ci, AC_SW_NORMAL, obsidian) < 0) {
		AcSlotsEnd(lp, ci);
		return false;
	}
	bool placed = CpPlace(gm, region, best.pos, false);
	if (!placed && CpCanPlaceCell(region, best.pos)) placed = AbScaffold(gm, region, best.pos, R);
	bool adjPlaced = CpPlace(gm, region, best.adj, false);
	AcSlotsEnd(lp, ci);
	if (!placed && !adjPlaced) return false;
	lp->swing();
	g_abTerrainLast = g_acTick;
	if (abRenderMode != 0) {
		ExMark m = ExMarkCell(best.pos, EXM_BOX, 1);
		m.enemy = abRenderDamage ? best.dmg : -1.0f;
		m.self = -1.0f;
		snprintf(m.label, sizeof(m.label), "TERRAIN");
		ExPublish(g_abOverlay, {m});
	}
	return true;
}

static void AutoBedOnNormalTick(LocalPlayer* lp, Level* level, GameMode* gm) {
	if (!autoBed) {
		if (g_abWas) AbReset();
		g_abWas = false;
		g_abTerrainLast = 0;
		g_abStatus = AB_ST_IDLE;
		return;
	}
	g_abWas = true;
	AcAdvanceTick();
	if (panic || inMenu || !lp || !level || !gm || !GaxValid(lp) || lp->getHealth() <= 0) return;
	BlockSource* region = lp->getDimensionBlockSource();
	if (!region) return;

	if (!ExBedExplodes(ExDimensionOf(region))) {
		g_abStatus = AB_ST_OVERWORLD;
		ExPublish(g_abOverlay, {});
		return;
	}

	// la cama viva que ya no existe: si se le hizo clic, exploto
	if (g_abJob.valid) {
		bool expired = AcTicksSince(g_abJob.tick) > kAbLiveTicks;
		bool gone = AcTicksSince(g_abJob.tick) > 2 && !ExIsBedBlock(AcBlockAt(region, g_abJob.foot)) && !ExIsBedBlock(AcBlockAt(region, g_abJob.head));
		if (gone && g_abJob.detonatedAt) {
			glm::vec3 c = (ExCenterOf(g_abJob.foot) + ExCenterOf(g_abJob.head)) * 0.5f;
			ExPushBurst(c.x, c.y, c.z, blastLineColor, 1.0f);
		}
		if (expired || gone) g_abJob = ExBedJob();
	}

	if (abEatStop && AcEatingActive(lp)) {
		g_abStatus = AB_ST_PAUSED;
		return;
	}
	if (g_abLastAct && AcTicksSince(g_abLastAct) < abDelay) return;
	if (!g_abJob.valid && (int32_t)(g_abNextScan - g_acTick) > 0) return;

	// como el original: sin cama en la hotbar no se hace nada
	if (!AcHasItem(lp, Ex::NameBed)) {
		g_abStatus = AB_ST_NO_BED;
		ExPublish(g_abOverlay, {});
		return;
	}

	AcEntity me = AcSelfEntity(lp);
	const bool selfImmune = !lp->isAttackableGamemode();
	const GaxV3 eye = GaxPos(lp);
	std::vector<AcEntity> targets = AcCollectTargets(lp, level, abTargetRange, abSelfTest);
	std::sort(targets.begin(), targets.end(), [](const AcEntity& a, const AcEntity& b) { return a.dist < b.dist; });
	if (abExtrapolate) {
		// donde va a estar dentro de Extrapolate Ticks
		for (AcEntity& t : targets) {
			if (!t.actor) continue;
			GaxV3 v = GaxVel(t.actor);
			float k = (float)ImClamp(abExtrapolateTicks, 1, 5);
			t.pos = {t.pos.x + v.x * k, t.pos.y + v.y * k, t.pos.z + v.z * k};
			t.box.lower = {t.box.lower.x + v.x * k, t.box.lower.y + v.y * k, t.box.lower.z + v.z * k};
			t.box.upper = {t.box.upper.x + v.x * k, t.box.upper.y + v.y * k, t.box.upper.z + v.z * k};
		}
	}
	if (targets.empty()) {
		g_abStatus = AB_ST_NO_TARGET;
		ExPublish(g_abOverlay, {});
		return;
	}

	// ---- un plan por rival ------------------------------------------------------
	int statLow = 0, statSelf = 0;
	AbCand plan;
	bool havePlan = false;
	const int span = ImClamp(abProximity, 1, 5);
	for (const AcEntity& t : targets) {
		const int fx = (int)floorf(t.pos.x), fy = (int)floorf(t.pos.y) - 1, fz = (int)floorf(t.pos.z);
		std::vector<AbCand> cands;
		for (int x = -span; x <= span; x++) {
			for (int y = -5; y <= 3; y++) {
				for (int z = -span; z <= span; z++) {
					AbCand c;
					if (!AbMakeCand(region, eye, t, me, selfImmune, vec3_ti{fx + x, fy + y, fz + z}, c)) continue;
					if (c.enemy < abEnemyDamage) { statLow++; continue; }
					if (!(c.self < abSelfDamage) || (!selfImmune && c.self >= (float)lp->getHealth())) { statSelf++; continue; }
					cands.push_back(c);
				}
			}
		}
		std::stable_sort(cands.begin(), cands.end(), [](const AbCand& a, const AbCand& b) { return a.enemy > b.enemy; });
		// la celda de los pies del rival entra aunque no llegue al minimo
		{
			AbCand c;
			if (AbMakeCand(region, eye, t, me, selfImmune, vec3_ti{fx, fy, fz}, c)) cands.push_back(c);
		}
		if (cands.empty()) continue;
		// Safety: la mejor casi sin perder dano si te pega demasiado
		if (abSafety) {
			AbCand& best = cands[0];
			for (const AbCand& c : cands) {
				if (ExSameCell(c.cell, best.cell)) continue;
				if (best.self >= abDangerDamage && (c.enemy >= best.enemy || abRatio >= best.enemy - c.enemy) && best.self >= c.self) {
					best = c;
				}
			}
		}
		if (!havePlan || (abPriority == 1 && cands[0].enemy > plan.enemy)) {
			plan = cands[0];
			havePlan = true;
		}
		if (abPriority != 1) break;  // Distance: solo el rival mas cercano con plan
	}
	g_abStatLow = statLow;
	g_abStatSelf = statSelf;

	if (!havePlan) {
		// Terrain: sin ninguna cama posible, obsidiana para armar el piso
		if (abTerrain && AbRunTerrain(lp, level, gm, region, eye, targets, me)) {
			g_abStatus = AB_ST_WORKING;
			return;
		}
		g_abNextScan = g_acTick + kAbIdleScanTicks;
		g_abStatus = statSelf > 0 && statLow == 0 ? AB_ST_SELF_DAMAGE : (statLow > 0 ? AB_ST_LOW_DAMAGE : AB_ST_NO_SPOT);
		g_abAim = ExBedAim();
		ExPublish(g_abOverlay, {});
		return;
	}
	g_abPlanFoot = plan.cell;
	g_abPlanYaw = plan.yaw;
	g_abPlanTick = g_acTick;

	abRender = abRenderMode != 0;
	if (abRender) {
		ExMark m = AbBedMark(plan.cell, plan.head, abRenderDamage ? plan.enemy : -1.0f, abRenderDamage && !selfImmune ? plan.self : -1.0f);
		if (abRenderMode == 1) m.style = EXM_BOX;
		ExPublish(g_abOverlay, {m});
	} else {
		ExPublish(g_abOverlay, {});
	}

	// Break Delay: una cama ya puesta se rompe cada tantos ticks
	const bool wasBed = ExIsBedBlock(AcBlockAt(region, plan.cell)) || ExIsBedBlock(AcBlockAt(region, plan.head));
	if (wasBed && g_abLastBreak && AcTicksSince(g_abLastBreak) < abBreakDelay) return;

	// El clic de colocar es sobre la cara de arriba del piso (celda - 1 en y).
	const vec3_ti clicked{plan.cell.x, plan.cell.y - 1, plan.cell.z};
	int switchMode = abSwap ? AC_SW_NORMAL : AC_SW_NONE;
	int run = ExRunBed(lp, gm, region, plan.cell, plan.head, clicked, 1, plan.yaw, abRotate, switchMode, g_abJob, g_abAim, g_abRetry);
	if (wasBed || run == EXR_DONE) g_abLastBreak = g_acTick;
	if (run == EXR_DONE) AbBreakNearby(lp, gm, region, eye);
	// sin SwapBack la mano se queda en la cama
	if (abSwap && !abSwapBack && run != EXR_AIMING) {
		int bed = AcFindHotbarItem(lp, Ex::NameBed);
		if (bed >= 0 && AcClientSlot(lp) != bed) {
			AcWriteClientSlot(lp, bed);
			AcSendMobEquipment(lp, (void*)CI, bed);
		}
	}
	switch (run) {
		case EXR_NO_ITEM: g_abStatus = AB_ST_NO_BED; break;
		case EXR_NO_SWITCH: g_abStatus = AB_ST_NO_SWITCH; break;
		case EXR_AIMING: g_abStatus = AB_ST_AIMING; return;  // el yaw se refresca cada tick, sin espera
		default: g_abStatus = AB_ST_WORKING; break;
	}
	g_abLastAct = g_acTick;
}

#else
// Otros ABIs: no-op con la misma firma.
static void AutoBedOnNormalTick(LocalPlayer*, Level*, GameMode*) {}
#endif

static void RenderAutoBed(ImDrawList* dl) {
	ExRenderOverlay(dl, g_abOverlay, autoBed && abRenderMode != 0, abFade, abFillColor, abLineColor);
}
