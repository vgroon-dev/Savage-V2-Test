#pragma once
// Utilidades de construccion de la suite cpvp, portadas por RE:
//
//   AutoAnvil    deja caer un yunque en tu propio hoyo: lo pone Height bloques
//                sobre tus pies (con la columna libre) y espera a que caiga;
//                con Hole Only solo si estas en un hoyo
//   AutoObsidian una plataforma de obsidiana de Width x Width bajo el rival
//                mas cercano (o bajo vos con Self); BedPvP la pone un bloque
//                mas arriba
//   BasePlace    aplana bajo el rival (Radius) con obsidiana o el bloque de la
//                mano; Support agrega vigas debajo para sostenerla
//   AutoArmor    se pone la mejor armadura del inventario (Item::getArmorValue),
//                una pieza cada Delay ticks; Elytra respeta una elytra puesta
//                y CPE la pone tras CPE Air Time segundos en el aire con
//                BypassFly (vuelve a la pechera al tocar el suelo). El
//                original movia los items con acciones sueltas; aca va una
//                transaccion de dos acciones por pieza (como el AutoTotem) y se
//                espera a que el servidor la confirme. Su Armor Fly (planear
//                con Espacio/Shift) no se porto.

int anvSwitch = 1;       // Normal, Silent
int anvHeight = 3, anvDelay = 4;
bool anvHoleOnly = true;

float aoRange = 7.0f;
bool aoSilent = false, aoSelf = false;
int aoMode = 0;          // Normal, BedPvP
int aoWidth = 3;

bool aarElytra = true, aarLava = true, aarCpe = false;
float aarCpeAirTime = 2.0f;
int aarDelay = 2;

bool bpSupport = false;
int bpProximity = 5, bpRadius = 1, bpDelay = 0;
bool bpSilent = false, bpSelf = false;

// Modo Propio: el yunque en tu hoyo (este port). Modo Rival: el motor de
// AutoSand con yunques sobre el rival (directauras_gatyo.h).
static const MsItem kAutoAnvilItems[] = {
	MsEnum("anvMode", &anvMode, "Propio|Self;Rival|Target", "Modo|Mode", "Propio deja caer un yunque en tu hoyo. Rival le tira yunques sobre la cabeza al rival más cercano.|Self drops an anvil into your own hole. Target drops anvils on the closest target's head."),
	MsEnum("anvSwitch", &anvSwitch, "Normal;Silencioso|Silent", "Cambio de slot|Switch Mode", "Normal deja el yunque en la mano; Silencioso vuelve al slot de antes.|Normal keeps the placement slot; Silent restores your held slot.", AnvSelfMode),
	MsInt("anvHeight", &anvHeight, 2, 4, "Altura|Height", "Altura del yunque sobre tus pies.|Anvil height above your feet.", AnvSelfMode),
	MsInt("anvDelay", &anvDelay, 1, 20, "Espera|Delay", "Ticks entre intentos.|Ticks between placement attempts.", AnvSelfMode),
	MsBool("anvHoleOnly", &anvHoleOnly, "Solo en hoyo|Hole Only", "Solo dentro de un hoyo seguro.|Only operate while inside a safe hole.", AnvSelfMode),
	GATYO_FB_ITEMS(anvt, "un yunque", "anvils", AnvTargetMode),
};
static const MsItem kAutoObsidianItems[] = {
	MsFloat("aoRange", &aoRange, 1.0f, 12.0f, "%.1f", "Alcance|Range"),
	MsBool("aoSilent", &aoSilent, "Silencioso|Silent", "Vuelve al slot de antes después de colocar.|Spoof the obsidian slot while placing."),
	MsBool("aoSelf", &aoSelf, "Propio|Self", "La plataforma va bajo vos en vez del rival.|Flatten around yourself instead of a target."),
	MsEnum("aoMode", &aoMode, "Normal;BedPvP", "Modo|Mode", "Altura de la plataforma.|Vertical placement mode."),
	MsInt("aoWidth", &aoWidth, 3, 10, "Ancho|Width", "Ancho de la plataforma.|Horizontal platform width."),
};
static const MsItem kAutoArmorItems[] = {
	MsBool("aarElytra", &aarElytra, "Elytra|Elytra", "Deja puesta una elytra en el pecho.|Allow an equipped elytra to stay in the chest slot."),
	MsBool("aarLava", &aarLava, "Lava|Lava", "No cambia a la elytra dentro de la lava.|Do not switch to an elytra while in lava."),
	MsBool("aarCpe", &aarCpe, "CPE|CPE", "Con BypassFly se pone la elytra tras un rato en el aire y vuelve a la pechera al tocar el suelo.|Equip elytra after the configured airborne time with BypassFly."),
	MsFloat("aarCpeAirTime", &aarCpeAirTime, 0.1f, 10.0f, "%.1f s", "Tiempo en el aire (CPE)|CPE Air Time", "Segundos en el aire antes de ponerse la elytra.|Seconds airborne before equipping the elytra.", []() { return aarCpe; }),
	MsInt("aarDelay", &aarDelay, 0, 20, "Espera|Delay", "Ticks entre piezas.|Delay in ticks."),
};
static const MsItem kBasePlaceItems[] = {
	MsBool("bpSupport", &bpSupport, "Soporte|Support", "Agrega vigas debajo para sostener la base.|Adds support beams for flatten."),
	MsInt("bpProximity", &bpProximity, 1, 6, "Proximidad|Proximity", "Distancia máxima al rival.|Maximum distance to the target."),
	MsInt("bpRadius", &bpRadius, 1, 5, "Radio|Radius", "Tamaño de la base.|How big the flatten will be."),
	MsInt("bpDelay", &bpDelay, 0, 20, "Espera|Delay"),
	MsBool("bpSilent", &bpSilent, "Silencioso|Silent", "Vuelve al slot de antes después de colocar.|Spoof the preferred block slot while placing."),
	MsBool("bpSelf", &bpSelf, "Propio|Self", "La base va bajo vos (para probar).|Test on self."),
};

#if defined(__aarch64__)
// ---------------------------------------------------------------------------
// AutoAnvil
// ---------------------------------------------------------------------------
struct AnvState {
	bool tracked = false, waiting = false, done = false;
	int delay = 0, waitTicks = 0;
	vec3_ti feet{0, 0, 0};
};
static AnvState g_anv;

static int AnvFindSlot(LocalPlayer* lp) {
	void* c = AcContainer(lp);
	for (int i = 0; i < kAcHotbarSlots; i++) {
		const char* n = AcItemName(AcItemInSlot(c, i));
		if (!strcmp(n, "anvil") || !strcmp(n, "chipped_anvil") || !strcmp(n, "damaged_anvil")) return i;
	}
	return -1;
}

static bool AnvColumnHasAnvil(BlockSource* region, const vec3_ti& feet, int height) {
	for (int k = 1; k <= height; k++) {
		if (strstr(ExBlockName(AcBlockAt(region, feet.x, feet.y + k, feet.z)), "anvil")) return true;
	}
	return false;
}

// Sin vecino donde apoyar el yunque: una columna de obsidiana al costado.
static bool AnvSupport(LocalPlayer* lp, GameMode* gm, BlockSource* region, const vec3_ti& target, bool silent) {
	vec3_ti clicked;
	unsigned char face;
	if (CpPlaceAnchor(region, target, false, clicked, face)) return true;
	int obsidian = AcFindHotbarItem(lp, Ac::NameObsidian);
	if (obsidian < 0) return false;
	static const int kSides[4][2] = {{1, 0}, {-1, 0}, {0, 1}, {0, -1}};
	for (const auto& s : kSides) {
		int x = target.x + s[0], z = target.z + s[1];
		std::vector<vec3_ti> column;
		for (int y = g_anv.feet.y; y <= target.y; y++) {
			if (CpCanPlaceCell(region, {x, y, z})) column.push_back({x, y, z});
		}
		if (column.empty()) return true;
		AcSlotsBegin(lp);
		ExSwitchTo(lp, (void*)CI, silent ? AC_SW_NORMAL : AC_SW_NORMAL, obsidian);
		bool any = false;
		for (const vec3_ti& c : column) any = CpPlace(gm, region, c, false) || any;
		if (silent) AcSlotsEnd(lp, (void*)CI);
		else CpSlotsEnd(lp, CP_SW_NORMAL);
		if (any) return false;  // la columna sale este tick; el yunque, el siguiente
	}
	return false;
}

static void AutoAnvilOnNormalTick(LocalPlayer* lp, GameMode* gm, BlockSource* region) {
	static bool wasOn = false;
	// el modo Rival corre en DirectAurasOnNormalTick
	if (!autoAnvil || anvMode != 0 || panic || !lp || !gm || !region) {
		wasOn = false;
		return;
	}
	if (!wasOn) g_anv = AnvState();  // onEnable
	wasOn = true;
	GaxBox* box = CpAABB(lp);
	if (!box) return;
	vec3_ti feet{(int)floorf((box->lower.x + box->upper.x) * 0.5f), (int)floorf(box->lower.y + 0.1f), (int)floorf((box->lower.z + box->upper.z) * 0.5f)};
	if (!g_anv.tracked || !ExSameCell(feet, g_anv.feet)) {
		g_anv = AnvState();
		g_anv.tracked = true;
		g_anv.feet = feet;
	}
	if (g_anv.done) return;
	if (g_anv.waiting) {
		if (AnvColumnHasAnvil(region, feet, anvHeight)) {
			g_anv.done = true;  // ya esta encima
			return;
		}
		if (++g_anv.waitTicks < 40) return;
		g_anv.waiting = false;
	}
	if (g_anv.delay > 0) {
		g_anv.delay--;
		return;
	}
	if (anvHoleOnly && !CpInHole(region, feet)) return;
	int slot = AnvFindSlot(lp);
	if (slot < 0) return;
	for (int k = 1; k <= anvHeight; k++) {
		vec3_ti c{feet.x, feet.y + k, feet.z};
		if (!CpCanPlaceCell(region, c)) return;  // la columna tiene que estar libre
	}
	g_anv.delay = anvDelay;
	vec3_ti target{feet.x, feet.y + anvHeight, feet.z};
	bool silent = anvSwitch == 1;
	if (!AnvSupport(lp, gm, region, target, silent)) return;
	AcSlotsBegin(lp);
	ExSwitchTo(lp, (void*)CI, AC_SW_NORMAL, slot);
	bool placed = CpPlace(gm, region, target, false);
	if (silent) AcSlotsEnd(lp, (void*)CI);
	else CpSlotsEnd(lp, CP_SW_NORMAL);
	g_anv.waiting = placed;
	g_anv.waitTicks = 0;
	if (placed) lp->swing();
}

// ---------------------------------------------------------------------------
// AutoObsidian
// ---------------------------------------------------------------------------
static void AutoObsidianOnNormalTick(LocalPlayer* lp, Level* level, GameMode* gm, BlockSource* region) {
	if (!autoObsidian || panic || !lp || !level || !gm || !region) return;
	int obsidian = AcFindHotbarItem(lp, Ac::NameObsidian);
	if (obsidian < 0) return;
	GaxV3 center;
	if (aoSelf) {
		center = GaxPos(lp);
	} else {
		std::vector<AcEntity> targets = AcCollectTargets(lp, level, 30.0f, false);
		if (targets.empty()) return;
		const AcEntity* best = &targets[0];
		for (const AcEntity& t : targets) {
			if (t.dist < best->dist) best = &t;
		}
		center = best->pos;
	}
	int x = (int)floorf(center.x), z = (int)floorf(center.z);
	int y = (int)floorf(center.y) - (aoMode == 0 ? 2 : 1);
	int half = aoWidth / -2;
	GaxV3 eye = GaxPos(lp);
	AcSlotsBegin(lp);
	ExSwitchTo(lp, (void*)CI, AC_SW_NORMAL, obsidian);
	for (int cx = x + half; cx <= x + half + aoWidth - 1; cx++) {
		for (int cz = z + half; cz <= z + half + aoWidth - 1; cz++) {
			vec3_ti c{cx, y, cz};
			if (AcDist3F(eye.x, eye.y, eye.z, (float)cx, (float)y, (float)cz) > aoRange) continue;
			if (!AcIsAir(AcBlockAt(region, c))) continue;
			if (CpPlace(gm, region, c, false)) continue;
			// sin vecino: el bloque de abajo primero (soporte)
			vec3_ti below{cx, y - 1, cz};
			if (CpPlace(gm, region, below, false)) CpPlace(gm, region, c, false);
		}
	}
	if (aoSilent) AcSlotsEnd(lp, (void*)CI);
	else CpSlotsEnd(lp, CP_SW_NORMAL);
}

// ---------------------------------------------------------------------------
// BasePlace
// ---------------------------------------------------------------------------
static int BpBlockSlot(LocalPlayer* lp) {
	int slot = AcFindHotbarItem(lp, Ac::NameObsidian);
	if (slot >= 0) return slot;
	int held = AcClientSlot(lp);
	void* c = AcContainer(lp);
	if (held >= 0 && held < kAcHotbarSlots && CpIsBlockItem(AcItemInSlot(c, held))) return held;
	for (int i = 0; i < kAcHotbarSlots; i++) {
		if (CpIsBlockItem(AcItemInSlot(c, i))) return i;
	}
	return -1;
}

static void BasePlaceOnNormalTick(LocalPlayer* lp, Level* level, GameMode* gm, BlockSource* region) {
	static int delay = 0;
	if (!basePlace || panic || !lp || !level || !gm || !region) return;
	GaxV3 base;
	if (bpSelf) {
		base = GaxPos(lp);
	} else {
		std::vector<AcEntity> targets = AcCollectTargets(lp, level, (float)bpProximity, false);
		if (targets.empty()) return;
		base = targets[0].pos;
	}
	int slot = BpBlockSlot(lp);
	if (slot < 0) return;
	if (delay < bpDelay) {
		delay++;
		return;
	}
	delay = 0;
	int x = (int)floorf(base.x), z = (int)floorf(base.z);
	int y = (int)floorf(base.y) - 2;  // bajo los pies (la posicion es la de los ojos)
	AcSlotsBegin(lp);
	ExSwitchTo(lp, (void*)CI, AC_SW_NORMAL, slot);
	if (bpSupport) {
		// vigas: la columna de abajo hasta tocar algo solido
		for (int k = 1; k <= 3; k++) {
			vec3_ti c{x, y - k, z};
			if (CpSolidAt(region, c.x, c.y, c.z)) break;
			CpPlace(gm, region, c, false);
		}
	}
	bool centerAir = AcIsAir(AcBlockAt(region, x, y, z));
	for (int i = -bpRadius; i <= bpRadius; i++) {
		for (int j = -bpRadius; j <= bpRadius; j++) {
			vec3_ti c{x + i, centerAir ? y - 1 : y, z + j};
			if (CpCanPlaceCell(region, c)) CpPlace(gm, region, c, false);
		}
	}
	if (bpSilent) AcSlotsEnd(lp, (void*)CI);
	else CpSlotsEnd(lp, CP_SW_NORMAL);
}

// ---------------------------------------------------------------------------
// AutoArmor
// ---------------------------------------------------------------------------
static const uint8_t kAarContainerArmor = 120;  // ContainerID::Armor (0 casco, 1 pecho, 2 piernas, 3 botas)
static const int kAarPendingTicks = 6;          // sin confirmacion del servidor, se reintenta

struct AarState {
	int tick = 0;          // contador del Delay
	int cooldown = 0;      // la elytra/pechera del CPE
	int airTicks = 0;      // ticks en el aire con BypassFly
	int pending = 0;       // ticks esperando la confirmacion
	int pendingSlot = -1;  // pieza (0..3) en vuelo
};
static AarState g_aar;

static void* AarArmorContainer(LocalPlayer* lp) {
	char* equip = OffhandFn<char* (*)(void*)>(Ac::ActorEquipment)((char*)lp + 8);
	return equip ? *(void**)(equip + Ac::kEquipmentArmor) : nullptr;
}

// Pieza segun el nombre, como el original: 0 casco, 1 pecho (pechera o
// elytra), 2 pantalones, 3 botas; -1 si no es armadura.
static int AarPieceOf(void* stack) {
	if (!CpStackValid(stack)) return -1;
	const char* n = AcItemName(stack);
	if (strstr(n, "helmet")) return 0;
	if (strstr(n, "chestplate") || strstr(n, "elytra")) return 1;
	if (strstr(n, "leggings")) return 2;
	if (strstr(n, "boots")) return 3;
	return -1;
}

static bool AarIsElytra(void* stack) { return CpNameHas(stack, "elytra"); }

static int AarValue(void* stack) {
	if (!CpStackValid(stack)) return 0;
	void** weak = *(void***)((char*)stack + 8);
	void* item = weak ? *weak : nullptr;
	if (!item) return 0;
	return ((int (*)(void*))(*(void***)item)[Ac::kItemArmorValue])(item);
}

// Cambia la pieza puesta en `piece` por la del slot `slot` del inventario (si
// el slot de armadura esta vacio, la accion inversa deja el slot vacio).
static void AarSwap(LocalPlayer* lp, void* armor, void* inv, int piece, int slot) {
	void* empty = (void*)(OffhandBase() + GatyoInventory::ItemStackEmpty);
	void* worn = OffhandSlotItem(armor, piece);
	void* next = OffhandSlotItem(inv, slot);
	if (!CpStackValid(worn)) worn = empty;
	if (!CpStackValid(next)) return;
	alignas(16) uint8_t toArmor[GatyoInventory::kActionSize];
	alignas(16) uint8_t toInventory[GatyoInventory::kActionSize];
	alignas(16) uint8_t transaction[GatyoInventory::kTransactionSize];
	OffhandBuildAction(toArmor, kAarContainerArmor, piece, worn, next);
	OffhandBuildAction(toInventory, GatyoInventory::kContainerInventory, slot, next, worn);
	memset(transaction, 0, sizeof(transaction));
	*(float*)(transaction + 32) = 1.0f;
	auto addAction = OffhandFn<void (*)(void*, void*)>(GatyoInventory::InventoryTransactionAddAction);
	addAction(transaction, toArmor);
	addAction(transaction, toInventory);
	OffhandFn<void (*)(void*, void*)>(GatyoInventory::LocalPlayerSendInventoryTransaction)(lp, transaction);
	auto destroyAction = OffhandFn<void (*)(void*)>(GatyoInventory::InventoryActionDestroy);
	destroyAction(toArmor);
	destroyAction(toInventory);
	OffhandFn<void (*)(void*)>(GatyoInventory::InventoryTransactionDestroy)(transaction);
	g_aar.pending = kAarPendingTicks;
	g_aar.pendingSlot = piece;
}

// CPE: elytra (wantElytra) o la mejor pechera en el pecho. true si ya esta o
// si mando el cambio.
static bool AarEquipChest(LocalPlayer* lp, void* armor, void* inv, bool wantElytra) {
	void* worn = OffhandSlotItem(armor, 1);
	if (CpStackValid(worn) && AarIsElytra(worn) == wantElytra) return true;
	int best = -1, bestValue = -1;
	for (int i = 0; i < 36; i++) {
		void* st = OffhandSlotItem(inv, i);
		if (!CpStackValid(st) || AarIsElytra(st) != wantElytra) continue;
		if (wantElytra) {
			best = i;
			break;
		}
		if (AarPieceOf(st) != 1) continue;
		int v = AarValue(st);
		if (best < 0 || v > bestValue) {
			best = i;
			bestValue = v;
		}
	}
	if (best < 0) return false;
	AarSwap(lp, armor, inv, 1, best);
	return true;
}

static void AutoArmorOnNormalTick(LocalPlayer* lp, BlockSource* region) {
	if (!autoArmor || !lp || !region) {
		g_aar = AarState();
		return;
	}
	void* armor = AarArmorContainer(lp);
	void* inv = AcContainer(lp);
	if (!armor || !inv) return;
	if (g_aar.pending > 0) {
		g_aar.pending--;
		return;
	}

	// CPE: el pecho lo maneja el tiempo en el aire con BypassFly
	if (aarCpe) {
		bool inWater = CpInWater(lp, region);
		bool airborne = bypassFly && !inWater && !CpOnGround(lp, region) && !(aarLava && CpInLava(lp, region));
		g_aar.airTicks = airborne ? g_aar.airTicks + 1 : 0;
		if (g_aar.cooldown > 0) g_aar.cooldown--;
		bool wantElytra = airborne && g_aar.airTicks >= ImMax(1, (int)roundf(aarCpeAirTime * 20.0f));
		if (g_aar.cooldown == 0) {
			void* worn = OffhandSlotItem(armor, 1);
			bool already = CpStackValid(worn) && AarIsElytra(worn) == wantElytra;
			if (!already && AarEquipChest(lp, armor, inv, wantElytra)) {
				g_aar.cooldown = ImMax(2, aarDelay);
				if (g_aar.pending > 0) return;
			}
		}
	} else {
		g_aar.airTicks = 0;
		g_aar.cooldown = 0;
	}

	// una pieza cada Delay ticks
	if (g_aar.tick++ < aarDelay) return;
	g_aar.tick = 0;
	for (int piece = 0; piece < 4; piece++) {
		void* worn = OffhandSlotItem(armor, piece);
		if (piece == 1) {
			if (aarCpe) continue;
			if (aarElytra && CpStackValid(worn) && AarIsElytra(worn)) continue;
		}
		int current = CpStackValid(worn) ? AarValue(worn) : 0;
		int best = -1, bestValue = current;
		for (int i = 0; i < 36; i++) {
			void* st = OffhandSlotItem(inv, i);
			if (AarPieceOf(st) != piece) continue;
			int v = AarValue(st);
			if (v > bestValue) {
				best = i;
				bestValue = v;
			}
		}
		if (best < 0) continue;
		AarSwap(lp, armor, inv, piece, best);
		return;
	}
}

static void CpvpUtilityOnNormalTick(LocalPlayer* lp, Level* level, GameMode* gm, BlockSource* region) {
	AutoArmorOnNormalTick(lp, region);
	AutoAnvilOnNormalTick(lp, gm, region);
	AutoObsidianOnNormalTick(lp, level, gm, region);
	BasePlaceOnNormalTick(lp, level, gm, region);
}
#else
static void CpvpUtilityOnNormalTick(LocalPlayer*, Level*, GameMode*, BlockSource*) {}
#endif

static std::string AutoAnvilStatusText() { return anvMode == 1 ? AutoAnvilTargetStatusText() : std::string(); }
MS_REGISTER(autoAnvil, kAutoAnvilItems, AutoAnvilStatusText);
MS_REGISTER(autoObsidian, kAutoObsidianItems);
MS_REGISTER(basePlace, kBasePlaceItems);
MS_REGISTER(autoArmor, kAutoArmorItems);
