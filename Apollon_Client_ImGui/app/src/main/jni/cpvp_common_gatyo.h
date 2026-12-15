#pragma once
// Base de la suite cpvp (movimiento, combate auxiliar, trampas y explosivos).
// Reusa la capa de la suite de cristales (crystal_common_gatyo.h) y la de
// explosivos (explosives_gatyo.h) y le suma lo que estos modulos piden:
//
//   - teclas de movimiento desde el joystick (W/A/S/D relativas a la camara,
//     salto y sneak de las banderas del PlayerAuthInputPacket)
//   - AABB, velocidad y suelo del jugador: el AABB vive en getAABBDim() - 0x18
//     (el mismo que lee GatoAuraX) y la velocidad en el StateVector + 24
//   - colisiones por celdas: un bloque que no es aire, liquido ni planta
//     cuenta como cubo entero (las losas y escaleras se toman llenas)
//   - reloj de ticks de 50 ms (el de los timers de los modulos) y la ventana
//     de pausa de los modulos de movimiento cuando el servidor corrige la
//     posicion (CorrectPlayerMovePrediction / MovePlayer propio)
//   - colocacion con el orden de vecinos de la suite (arriba, abajo, z+1, z-1,
//     x+1, x-1) y cambio de slot None / Normal / Silent / Spoof sobre el
//     estado compartido de AcSlots
//   - inventario: buscar por nombre de item en la hotbar o en todo el
//     inventario, armadura por pieza y mover stacks entre slots

#if defined(__aarch64__)

// ---------------------------------------------------------------------------
// Reloj y pausas
// ---------------------------------------------------------------------------
// Ticks de 50 ms desde el arranque (los timers de los modulos comparan contra
// un "ultimo" propio, como el reloj de la suite original).
static float CpClockTicks() {
	static const auto start = std::chrono::steady_clock::now();
	long long ns = std::chrono::duration_cast<std::chrono::nanoseconds>(std::chrono::steady_clock::now() - start).count();
	return (float)(int)(ns / 50000000);
}

static bool CpTimerReady(float& last, float delayTicks) {
	float now = CpClockTicks();
	if (delayTicks > now - last) return false;
	last = now;
	return true;
}

// El servidor corrigio la posicion del jugador: Step y ReverseStep se apagan
// 20 ticks. Lo marcan los handles de red (netinject_gatyo.h).
static std::atomic<bool> g_cpServerCorrection{false};
static std::atomic<uint64_t> g_cpLocalRuntimeId{0};

static void CpOnCorrectPrediction() {
	g_cpServerCorrection = true;
}

static void CpOnMovePlayer(const char* packet) {
	uint64_t rid = *(const uint64_t*)(packet + 48);
	if (rid && rid == g_cpLocalRuntimeId.load()) g_cpServerCorrection = true;
}

// ---------------------------------------------------------------------------
// Teclas
// ---------------------------------------------------------------------------
struct CpKeys {
	bool w = false, a = false, s = false, d = false;
	bool jump = false, sneak = false;
	bool Moving() const { return w || a || s || d; }
	int Forward() const { return (w ? 1 : 0) - (s ? 1 : 0); }
	int Strafe() const { return (d ? 1 : 0) - (a ? 1 : 0); }
};

static CpKeys CpReadKeys(LocalPlayer* lp) {
	CpKeys k;
	GaxUpdateKeys(lp);
	k.w = g_gaxKeyW;
	k.a = g_gaxKeyA;
	k.s = g_gaxKeyS;
	k.d = g_gaxKeyD;
	k.jump = AuthInputLive() && (AuthInput(AUTH_JUMP_DOWN) || AuthInput(AUTH_JUMP_CURRENT_RAW) || AuthInput(AUTH_WANT_UP));
	k.sneak = AuthInputLive() && (AuthInput(AUTH_SNEAKING) || AuthInput(AUTH_SNEAK_DOWN));
	return k;
}

// Yaw de la camara mas el giro de las teclas (W 90, W+A 45, A 0, S+A -45...):
// el angulo del movimiento en grados, como el helper de movimiento original.
static float CpMoveYaw(LocalPlayer* lp, const CpKeys& k) {
	vec2_t* rot = lp->getRotation();
	float yaw = rot ? rot->y : 0.0f;
	if (k.w) {
		if (k.a) yaw += 45.0f;
		else if (k.d) yaw += 135.0f;
		else yaw += 90.0f;
	} else if (k.s) {
		if (k.a) yaw -= 45.0f;
		else if (k.d) yaw -= 135.0f;
		else yaw -= 90.0f;
	} else if (!k.a && k.d) {
		yaw += 180.0f;
	}
	return yaw;
}

// ---------------------------------------------------------------------------
// Estado fisico del jugador
// ---------------------------------------------------------------------------
static GaxBox* CpAABB(Actor* a) {
	vec2_t* dim = a ? a->getAABBDim() : nullptr;
	return dim ? (GaxBox*)((char*)dim - 0x18) : nullptr;
}

static vec3_t* CpVel(Actor* a) {
	vec3_t* p = a ? a->getPosition() : nullptr;
	return p ? (vec3_t*)((char*)p + 24) : nullptr;
}

static void CpSetHorizontal(LocalPlayer* lp, const CpKeys& k, float speed) {
	vec3_t* v = CpVel(lp);
	if (!v) return;
	if (!k.Moving()) {
		v->x = 0.0f;
		v->z = 0.0f;
		return;
	}
	float a = CpMoveYaw(lp, k) * 0.017453292f;
	v->x = cosf(a) * speed;
	v->z = sinf(a) * speed;
}

// Plantas, flores, antorchas y demas cosas que no frenan al jugador.
static bool CpPassable(Block* b) {
	const char* n = ExBlockName(b);
	if (!*n) return true;
	if (strcmp(n, "grass") == 0 || strstr(n, "grass_block")) return false;
	static const char* const kParts[] = {
		"grass", "fern", "flower", "tulip", "dandelion", "poppy", "orchid", "allium", "bluet", "daisy", "cornflower",
		"lily_of", "wither_rose", "torch", "sapling", "mushroom", "dead_bush", "seagrass", "kelp", "vine", "sugar_cane",
		"wheat", "carrots", "potatoes", "beetroot", "snow_layer", "rail", "redstone_wire", "button", "lever",
		"tripwire", "pressure_plate", "carpet", "sign", "banner", "fire", "web", "sweet_berry", "nether_sprouts",
		"roots", "fungus", "azalea_leaves_flowered", "pink_petals", "glow_lichen", "sculk_vein", "light_block",
		"structure_void", "moss_carpet", "hanging_roots", "spore_blossom", "cave_vines", "bubble_column", "scaffolding",
	};
	for (const char* part : kParts) {
		if (strstr(n, part)) return true;
	}
	return false;
}

static bool CpSolid(Block* b) {
	return !AcIsAir(b) && !ExIsLiquid(b) && !CpPassable(b);
}

static bool CpSolidAt(BlockSource* region, int x, int y, int z) {
	return CpSolid(AcBlockAt(region, x, y, z));
}

// Ninguna celda solida toca la caja (como el chequeo de espacio libre).
static bool CpBoxFree(BlockSource* region, const GaxBox& b) {
	int x0 = (int)floorf(b.lower.x), x1 = (int)floorf(b.upper.x - 0.001f);
	int y0 = (int)floorf(b.lower.y), y1 = (int)floorf(b.upper.y - 0.001f);
	int z0 = (int)floorf(b.lower.z), z1 = (int)floorf(b.upper.z - 0.001f);
	if (x1 - x0 > 4 || y1 - y0 > 8 || z1 - z0 > 4) return false;
	for (int x = x0; x <= x1; x++)
		for (int y = y0; y <= y1; y++)
			for (int z = z0; z <= z1; z++)
				if (CpSolidAt(region, x, y, z)) return false;
	return true;
}

// Barrer toda la trayectoria, incluidos techo, suelo y diagonales. Reutiliza
// las cajas/bloques de movimiento de la suite; no escribe posiciones ni flags
// de colision del paquete. El juego conserva la resolucion final del choque.
static void BypassFlyClipVelocity(LocalPlayer* lp, float& x, float& y, float& z) {
	BlockSource* region = lp->getDimensionBlockSource();
	GaxBox* current = CpAABB(lp);
	if (!region || !current) { x = y = z = 0.0f; return; }
	GaxBox box = *current;
	box.lower.x += 0.001f; box.upper.x -= 0.001f;
	box.lower.y += 0.001f; box.upper.y -= 0.001f;
	box.lower.z += 0.001f; box.upper.z -= 0.001f;
	if (!CpBoxFree(region, box)) { x = y = z = 0.0f; return; }
	auto clip = [&](float& amount, int axis) {
		if (!std::isfinite(amount)) { amount = 0.0f; return; }
		amount = ImClamp(amount, -8.0f, 8.0f);
		if (amount == 0.0f) return;
		// Mirar un poco mas alla del movimiento solicitado permite frenar
		// al acercarse al impacto sin penalizar todos los bloques cercanos.
		float requested = fabsf(amount), lookAhead = requested + 0.25f;
		int steps = (int)ceilf(lookAhead / 0.1f);
		float step = copysignf(lookAhead / steps, amount), clearance = 0.0f;
		GaxBox probe = box;
		bool blocked = false;
		auto translate = [&](GaxBox& b, float delta) {
			if (axis == 0) { b.lower.x += delta; b.upper.x += delta; }
			if (axis == 1) { b.lower.y += delta; b.upper.y += delta; }
			if (axis == 2) { b.lower.z += delta; b.upper.z += delta; }
		};
		for (int i = 0; i < steps; ++i) {
			GaxBox next = probe;
			translate(next, step);
			if (!CpBoxFree(region, next)) { blocked = true; break; }
			probe = next;
			clearance += fabsf(step);
		}
		if (blocked) amount *= ImClamp(clearance / lookAhead, 0.0f, 1.0f);
		translate(box, amount);
	};
	clip(y, 1);
	clip(x, 0);
	clip(z, 2);
}

// La cara de arriba mas alta entre (lowY, highY] de las celdas solidas que
// tocan la huella de la caja: el borde al que se puede subir o bajar.
static bool CpLedgeTop(BlockSource* region, const GaxBox& b, float lowY, float highY, float& top) {
	if (highY - lowY > 8.0f) return false;
	if (b.upper.x - b.lower.x > 4.0f || b.upper.z - b.lower.z > 4.0f) return false;
	bool found = false;
	top = lowY;
	int x0 = (int)floorf(b.lower.x), x1 = (int)floorf(b.upper.x - 0.001f);
	int z0 = (int)floorf(b.lower.z), z1 = (int)floorf(b.upper.z - 0.001f);
	int y0 = (int)floorf(lowY) - 1, y1 = (int)floorf(highY);
	for (int x = x0; x <= x1; x++)
		for (int y = y0; y <= y1; y++)
			for (int z = z0; z <= z1; z++) {
				if (!CpSolidAt(region, x, y, z)) continue;
				float cellTop = (float)y + 1.0f;
				if (lowY < cellTop && cellTop <= highY && (!found || top < cellTop)) {
					top = cellTop;
					found = true;
				}
			}
	return found;
}

static bool CpOnGround(LocalPlayer* lp, BlockSource* region) {
	GaxBox* b = CpAABB(lp);
	vec3_t* v = CpVel(lp);
	if (!b || !region) return false;
	if (v && v->y > 0.05f) return false;
	GaxBox probe = *b;
	probe.lower.y -= 0.05f;
	probe.upper.y = b->lower.y + 0.01f;
	probe.lower.x += 0.001f; probe.upper.x -= 0.001f;
	probe.lower.z += 0.001f; probe.upper.z -= 0.001f;
	return !CpBoxFree(region, probe);
}

// Algun bloque solido justo al costado de la caja.
static bool CpHorizontalCollision(LocalPlayer* lp, BlockSource* region) {
	GaxBox* b = CpAABB(lp);
	if (!b || !region) return false;
	GaxBox probe = *b;
	probe.lower.x -= 0.05f; probe.upper.x += 0.05f;
	probe.lower.z -= 0.05f; probe.upper.z += 0.05f;
	probe.lower.y += 0.05f;
	return !CpBoxFree(region, probe);
}

static bool CpInLiquid(LocalPlayer* lp, BlockSource* region, const char* which) {
	GaxBox* b = CpAABB(lp);
	if (!b || !region) return false;
	int x = (int)floorf((b->lower.x + b->upper.x) * 0.5f), z = (int)floorf((b->lower.z + b->upper.z) * 0.5f);
	for (int y = (int)floorf(b->lower.y + 0.1f); y <= (int)floorf(b->lower.y + 0.9f); y++) {
		if (strstr(ExBlockName(AcBlockAt(region, x, y, z)), which)) return true;
	}
	return false;
}
static bool CpInWater(LocalPlayer* lp, BlockSource* region) { return CpInLiquid(lp, region, "water"); }
static bool CpInLava(LocalPlayer* lp, BlockSource* region) { return CpInLiquid(lp, region, "lava"); }

// Comiendo o tomando: la ventana de la suite de cristales (manzanas en la mano
// y un uso reciente).
static bool CpUsingItem(LocalPlayer* lp) {
	return AcEatingActive(lp);
}

// ---------------------------------------------------------------------------
// Inventario
// ---------------------------------------------------------------------------
static bool CpStackValid(void* stack) {
	return stack && !OffhandFn<bool (*)(void*)>(GatyoInventory::ItemStackIsNull)(stack);
}

// Primer slot de la hotbar cuyo item se llama exactamente `name` (sin
// "minecraft:"); -1 si no hay.
static int CpFindHotbarByName(LocalPlayer* lp, const char* name) {
	void* c = AcContainer(lp);
	for (int i = 0; i < kAcHotbarSlots; i++) {
		if (strcmp(AcItemName(AcItemInSlot(c, i)), name) == 0) return i;
	}
	return -1;
}

static int CpFindInventoryByName(LocalPlayer* lp, const char* name, int from = 0, int to = 36) {
	void* c = AcContainer(lp);
	for (int i = from; i < to; i++) {
		if (strcmp(AcItemName(AcItemInSlot(c, i)), name) == 0) return i;
	}
	return -1;
}

static bool CpNameHas(void* stack, const char* part) {
	return CpStackValid(stack) && strstr(AcItemName(stack), part) != nullptr;
}

// Item de bloque (ItemStackBase + 0x18 es su Block*).
static bool CpIsBlockItem(void* stack) {
	return CpStackValid(stack) && *(void**)((char*)stack + kAcStackBlock) != nullptr;
}

// Cambia los items de dos slots del inventario (transaccion normal, como el
// Offhand pero los dos lados en el contenedor del inventario).
static void OffhandSwapSlots(LocalPlayer* lp, void* container, int a, int b) {
	if (!lp || !container || a == b) return;
	void* empty = (void*)(OffhandBase() + GatyoInventory::ItemStackEmpty);
	void* sa = OffhandSlotItem(container, a);
	void* sb = OffhandSlotItem(container, b);
	if (!CpStackValid(sa)) sa = empty;
	if (!CpStackValid(sb)) sb = empty;
	alignas(16) uint8_t fromA[GatyoInventory::kActionSize];
	alignas(16) uint8_t toB[GatyoInventory::kActionSize];
	alignas(16) uint8_t transaction[GatyoInventory::kTransactionSize];
	OffhandBuildAction(fromA, GatyoInventory::kContainerInventory, a, sa, sb);
	OffhandBuildAction(toB, GatyoInventory::kContainerInventory, b, sb, sa);
	memset(transaction, 0, sizeof(transaction));
	*(float*)(transaction + 32) = 1.0f;
	auto addAction = OffhandFn<void (*)(void*, void*)>(GatyoInventory::InventoryTransactionAddAction);
	addAction(transaction, fromA);
	addAction(transaction, toB);
	OffhandFn<void (*)(void*, void*)>(GatyoInventory::LocalPlayerSendInventoryTransaction)(lp, transaction);
	auto destroyAction = OffhandFn<void (*)(void*)>(GatyoInventory::InventoryActionDestroy);
	destroyAction(fromA);
	destroyAction(toB);
	OffhandFn<void (*)(void*)>(GatyoInventory::InventoryTransactionDestroy)(transaction);
}

// ---------------------------------------------------------------------------
// Cambio de slot (None / Normal / Silent / Spoof)
// ---------------------------------------------------------------------------
// Los modulos de la suite usan los cuatro modos del original. Se traducen al
// estado compartido de AcSlots: Spoof es el MobEquipment sin tocar la mano
// (AC_SW_PACKET), Silent solo la mano del cliente y Normal las dos.
enum CpSwitch { CP_SW_NONE = 0, CP_SW_NORMAL = 1, CP_SW_SILENT = 2, CP_SW_SPOOF = 3 };

static int CpAcMode(int mode) {
	switch (mode) {
		case CP_SW_NORMAL: return AC_SW_NORMAL;
		case CP_SW_SILENT: return AC_SW_SILENT;
		case CP_SW_SPOOF: return AC_SW_PACKET;
	}
	return AC_SW_NONE;
}

// Cambia a `slot` con el modo; Normal deja la mano ahi (no se restaura).
static bool CpSwitchTo(LocalPlayer* lp, int mode, int slot) {
	if (slot < 0 || slot >= kAcHotbarSlots) return false;
	return ExSwitchTo(lp, (void*)CI, CpAcMode(mode), slot) >= 0;
}

// Abre el gesto (antes de cambiar) y lo cierra (Silent y Spoof vuelven al
// slot de antes; Normal se queda en el nuevo).
static void CpSlotsBegin(LocalPlayer* lp) { AcSlotsBegin(lp); }
static void CpSlotsEnd(LocalPlayer* lp, int mode) {
	if (mode == CP_SW_NORMAL) {
		// Normal: el slot nuevo pasa a ser el del jugador
		int now = AcClientSlot(lp);
		g_acSlots.original = now;
		if (g_acSlots.server != now && now >= 0) {
			AcSendMobEquipment(lp, (void*)CI, now);
			g_acSlots.server = now;
		}
		g_acSlots.switched = -1;
		g_acSlots.wroteClient = false;
		return;
	}
	AcSlotsEnd(lp, (void*)CI);
}

// ---------------------------------------------------------------------------
// Colocacion
// ---------------------------------------------------------------------------
// Vecinos en el orden de la suite original: el de arriba, el de abajo, z+1,
// z-1, x+1 y x-1, con la cara que mira a la celda. Sin liquidos ni bloques con
// interaccion (cofres, anchors...). `airPlace`: si no hay vecino, se hace clic
// a la celda misma desde abajo.
static bool CpPlaceAnchor(BlockSource* region, const vec3_ti& cell, bool airPlace, vec3_ti& clicked, unsigned char& face) {
	static const int kDirs[6][4] = {{0, 1, 0, 0}, {0, -1, 0, 1}, {0, 0, 1, 2}, {0, 0, -1, 3}, {1, 0, 0, 4}, {-1, 0, 0, 5}};
	for (const auto& d : kDirs) {
		vec3_ti n{cell.x + d[0], cell.y + d[1], cell.z + d[2]};
		Block* b = AcBlockAt(region, n);
		if (AcIsAir(b) || ExIsLiquid(b) || ExIsInteractive(b)) continue;
		clicked = n;
		face = (unsigned char)d[3];
		return true;
	}
	if (!airPlace) return false;
	clicked = cell;
	face = 1;
	return true;
}

static bool CpCanPlaceCell(BlockSource* region, const vec3_ti& cell) {
	Block* b = AcBlockAt(region, cell);
	return AcIsAir(b) || ExIsLiquid(b) || CpPassable(b);
}

// Coloca lo que haya en la mano en `cell`. Devuelve si se mando el clic.
static bool CpPlace(GameMode* gm, BlockSource* region, const vec3_ti& cell, bool airPlace) {
	if (!gm || !CpCanPlaceCell(region, cell)) return false;
	vec3_ti clicked;
	unsigned char face;
	if (!CpPlaceAnchor(region, cell, airPlace, clicked, face)) return false;
	ExBuildAt(gm, clicked, face);
	return true;
}

// Alguna entidad (sin contar cristales ni al jugador falso virtual) ocupa la celda.
static bool CpCellHasEntity(const std::vector<GaxBox>& boxes, const vec3_ti& c) {
	for (const GaxBox& b : boxes) {
		if (b.lower.x >= c.x + 1.0f || b.upper.x <= (float)c.x) continue;
		if (b.lower.y >= c.y + 1.0f || b.upper.y <= (float)c.y) continue;
		if (b.lower.z >= c.z + 1.0f || b.upper.z <= (float)c.z) continue;
		return true;
	}
	return false;
}

// Celdas (redondeadas) de los pies de un objetivo: la huella del AABB.
static std::vector<vec3_ti> CpFeetCells(const GaxBox& b) {
	std::vector<vec3_ti> cells;
	ExFootprint f = ExFootprintOf(b);
	for (int x = f.x0; x <= f.x1; x++)
		for (int z = f.z0; z <= f.z1; z++) cells.push_back({x, f.feetY, z});
	return cells;
}

static vec3_ti CpFloorCell(const GaxV3& p) {
	return {(int)floorf(p.x), (int)floorf(p.y), (int)floorf(p.z)};
}

// Pies del jugador (la posicion es la de los ojos).
static vec3_ti CpFeetOf(Actor* a) {
	GaxBox* b = CpAABB(a);
	if (GaxIsFake(a) || FakePlayerIsNpc(a)) {
		const GaxBox& fb = GaxAABB(a);
		return {(int)floorf((fb.lower.x + fb.upper.x) * 0.5f), (int)floorf(fb.lower.y + 0.01f), (int)floorf((fb.lower.z + fb.upper.z) * 0.5f)};
	}
	if (!b) return CpFloorCell(GaxPos(a));
	return {(int)floorf((b->lower.x + b->upper.x) * 0.5f), (int)floorf(b->lower.y + 0.01f), (int)floorf((b->lower.z + b->upper.z) * 0.5f)};
}

// El jugador esta en un hoyo: los cuatro lados de los pies son solidos.
static bool CpInHole(BlockSource* region, const vec3_ti& feet) {
	static const int kSides[4][2] = {{1, 0}, {-1, 0}, {0, 1}, {0, -1}};
	for (const auto& s : kSides) {
		if (!CpSolidAt(region, feet.x + s[0], feet.y, feet.z + s[1])) return false;
	}
	return true;
}

// La caja toca la celda.
static bool StOverlaps(const GaxBox& b, int x, int y, int z) {
	return (float)x + 1.0f > b.lower.x && b.upper.x > (float)x && (float)y + 1.0f > b.lower.y && b.upper.y > (float)y &&
	       (float)z + 1.0f > b.lower.z && b.upper.z > (float)z;
}

static float CpDistToCell(const GaxV3& eye, const vec3_ti& c) {
	return AcDist3F(eye.x, eye.y, eye.z, (float)c.x + 0.5f, (float)c.y + 0.5f, (float)c.z + 0.5f);
}

#else
static void BypassFlyClipVelocity(LocalPlayer*, float&, float&, float&) {}
static void CpOnCorrectPrediction() {}
static void CpOnMovePlayer(const char*) {}
#endif
