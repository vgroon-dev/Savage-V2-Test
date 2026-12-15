#pragma once
// Pistones de la suite cpvp, portados por RE:
//
//   PistonAuraBlock empuja al rival con un piston activado: en una de las
//                   cuatro direcciones pone un bloque de netherite junto a sus
//                   pies (o a la altura de la cabeza con Face), el piston
//                   detras y un bloque de redstone para activarlo. El piston
//                   se orienta con el yaw (mirando hacia afuera del rival) que
//                   se entrega en el paquete de movimiento antes de colocarlo
//   PistonCrystal   aura de piston y cristal (el "PistonAura" del cliente de
//                   referencia, portado entero): busca un armado junto al
//                   rival (cristal sobre su surround a la altura de la cabeza,
//                   el piston detras, recto o corrido a un costado, y la
//                   redstone detras del piston), pone los apoyos de obsidiana
//                   que falten con una busqueda en anchura, espera a que el
//                   yaw del piston salga en el paquete, pone piston + cristal
//                   + redstone en el mismo tick y golpea el cristal (normal,
//                   por paquete o adelantando los IDs). Cuando el cristal ya
//                   exploto rompe la redstone para retraer el piston y repite.
//                   Con Chain suma un cristal extra pegado al rival si el dano
//                   propio estimado lo permite.

#include <unordered_set>

int paPlaceMode = 0;     // Normal, Packet
int paSpoofMode = 2;     // Held, HotbarSlot, InventorySlot
int paPlaceRange = 5, paDelay = 3, paBlockSlot = 1;
bool paBasePlace = true, paFace = false, paStopOnEat = true, paSilentRot = true, paStopOnClick = true;

// PistonCrystal (mismo orden y valores por defecto que el original)
int pcSpoofMode = 1;       // Mano, Hotbar, Inventario
int pcItemSwitch = 0;      // Visible, Silencioso, Spoof
float pcRange = 5.0f;      // separacion maxima entre las cajas (tuya y del rival)
int pcPlaceRange = 5, pcDelay = 2;
bool pcSilentRot = true, pcOnlyClear = false, pcHead = true, pcHeadClip = false, pcChain = true;
int pcMaxChainDamage = 40;
bool pcStopOnEat = true, pcStopOnClick = true, pcAutoSwitch = false;
int pcStillTicks = 10;
bool pcIdPredict = false;
int pcPackets = 10, pcSendDelay = 0, pcRotateDelay = 0;
bool pcPacketBreak = true, pcRender = true, pcChainRender = true;

static const MsItem kPistonAuraItems[] = {
	MsEnum("paPlaceMode", &paPlaceMode, "Normal;Paquete|Packet", "Colocación|PlaceMode", "Método de colocación.|Block placement method."),
	MsEnum("paSpoofMode", &paSpoofMode, "Mano|Held;Hotbar|HotbarSlot;Inventario|InventorySlot", "Buscar items en|SpoofMode", "Dónde buscar los items.|Where to find placement items."),
	MsInt("paPlaceRange", &paPlaceRange, 1, 10, "Alcance|PlaceRange", "Distancia máxima de colocación.|Maximum placement distance."),
	MsInt("paDelay", &paDelay, 1, 10, "Espera|Delay", "Ticks entre intentos.|Ticks between placement attempts."),
	MsInt("paBlockSlot", &paBlockSlot, 1, 9, "Slot preferido|BlockSlot", "Slot de la hotbar para traer items del inventario.|Preferred hotbar slot for inventory swaps."),
	MsBool("paBasePlace", &paBasePlace, "Base|BasePlace", "Pone obsidiana bajo el pistón.|Place obsidian support under the piston."),
	MsBool("paFace", &paFace, "A la cabeza|Face", "Empuja a la altura de la cabeza.|Push the block at head height."),
	MsBool("paStopOnEat", &paStopOnEat, "Pausa al comer|StopOnEat"),
	MsBool("paSilentRot", &paSilentRot, "Rotación silenciosa|SilentRotations", "Rota solo en el paquete, sin girar la cámara.|Rotate packets without turning the camera."),
	MsBool("paStopOnClick", &paStopOnClick, "Pausa al tocar|StopOnClick", "Espera mientras construyes o rompes a mano.|Pause during manual block actions."),
};
static bool PcShowChainDamage() { return pcChain; }
static bool PcShowStillTicks() { return pcAutoSwitch; }
static bool PcShowPackets() { return pcIdPredict; }
static const MsItem kPistonCrystalItems[] = {
	MsEnum("pcSpoofMode", &pcSpoofMode, "Mano|Off;Hotbar|HotbarSlot;Inventario|InventorySlot", "Buscar items en|SpoofMode", "Mano: solo el slot elegido; Hotbar: los 9 slots; Inventario: los 36 (lo trae a la hotbar).|Off checks the held slot; HotbarSlot searches 9 slots; InventorySlot searches 36."),
	MsEnum("pcItemSwitch", &pcItemSwitch, "Visible;Silencioso|Silent;Spoof", "Cambio de item|Item Switch", "Visible deja el slot elegido; Silencioso y Spoof vuelven al slot de antes.|Visible selects the slot; Silent and Spoof restore the slot afterwards."),
	MsFloat("pcRange", &pcRange, 0.1f, 10.0f, "%.1f", "Alcance al rival|Range", "Separación máxima entre tu caja y la del rival.|Maximum 3D gap between player hitboxes."),
	MsInt("pcPlaceRange", &pcPlaceRange, 1, 10, "Alcance|PlaceRange", "Alcance máximo para colocar y buscar apoyos.|Maximum click-face reach and support search radius."),
	MsInt("pcDelay", &pcDelay, 0, 10, "Espera|Delay", "Ticks antes de mandar el grupo de colocación.|Update counter before submitting the main placement group."),
	MsBool("pcSilentRot", &pcSilentRot, "Rotación silenciosa|SilentRotations", "Rota solo en el paquete, sin girar la cámara.|Request rotation on the input packet without turning the camera."),
	MsBool("pcOnlyClear", &pcOnlyClear, "Solo despejado|OnlyClear", "Exige que el lado opuesto del rival no tenga bloques a prueba de explosiones.|Require an unobstructed opposite-side candidate."),
	MsBool("pcHead", &pcHead, "A la cabeza|Head", "Pone el cristal a la altura de la cabeza.|Use head-height crystal placements."),
	MsBool("pcHeadClip", &pcHeadClip, "Revisar techo|HeadClipCheck", "Descarta el armado a la cabeza si un bloque lo tapa.|Reject a head-level layout blocked by a solid block."),
	MsBool("pcChain", &pcChain, "Cadena|Chain", "Coloca un cristal extra aparte del empuje.|Search and place an additional crystal independently of the main delay."),
	MsInt("pcMaxChainDamage", &pcMaxChainDamage, 0, 100, "Daño propio máx. (cadena)|MaxMyChainDamage", "Daño propio estimado; 100 = sin tope.|Raw estimated self damage; 100 bypasses this threshold.", PcShowChainDamage),
	MsBool("pcStopOnEat", &pcStopOnEat, "Pausa al comer|Eat Stop", "Pausa colocaciones y golpes mientras usas un item.|Pause placement and crystal attacks while using an item."),
	MsBool("pcStopOnClick", &pcStopOnClick, "Pausa al tocar|StopOnClick", "Espera mientras construyes o rompes a mano.|Pause while a manual action is held."),
	MsBool("pcAutoSwitch", &pcAutoSwitch, "Activación automática|AutoSwitch", "Se activa sola cuando el rival se queda quieto y hay un armado válido.|Enable after the target stays in one cell and a valid setup exists."),
	MsInt("pcStillTicks", &pcStillTicks, 0, 100, "Ticks quieto|AutoSwitchStillTicks", "Ticks seguidos con el rival en la misma celda antes de activarse.|Consecutive stationary target updates before automatic activation.", PcShowStillTicks),
	MsBool("pcIdPredict", &pcIdPredict, "ID Predict", "Golpea los próximos IDs: el golpe puede salir antes de que el cristal aparezca.|Observed-ID cursor; attacks can precede crystal spawn or movement."),
	MsInt("pcPackets", &pcPackets, 1, 30, "Paquetes|Packets", "Golpes por tanda; los cristales vistos en la caja se golpean igual.|Attack budget; all observed in-box crystals are still attacked.", PcShowPackets),
	MsInt("pcSendDelay", &pcSendDelay, 0, 20, "Espera de golpe|SendDelay", "Ticks entre tandas de golpes.|Attack update counter."),
	MsInt("pcRotateDelay", &pcRotateDelay, 0, 20, "Espera de mira|RotateDelay", "Ticks entre actualizaciones del punto de mira.|Attack aim-point update counter."),
	MsBool("pcPacketBreak", &pcPacketBreak, "Romper por paquete|PacketBreak", "Golpea los cristales por paquete, sin depender de la cámara.|Attack spawned crystals without relying on camera direction."),
	MsBool("pcRender", &pcRender, "Render", "Dibuja la base, el pistón y la redstone del armado.|Draw the intended piston, redstone and crystal foundation layout."),
	MsBool("pcChainRender", &pcChainRender, "Render de cadena|ChainRender", "Dibuja la base del cristal extra.|Draw intended extra crystal base."),
};

static ExOverlay g_pcOverlay;

// Estado de PistonCrystal (arriba de sus ajustes y en logcat con la etiqueta
// GatyoPiston): en que paso esta el armado y, si una colocacion fallo, por que.
enum PcStatus {
	PC_ST_IDLE, PC_ST_NO_TARGET, PC_ST_NO_SETUP, PC_ST_PAUSED, PC_ST_BASE, PC_ST_SUPPORT, PC_ST_NO_CRYSTAL, PC_ST_NO_PISTON,
	PC_ST_NO_REDSTONE, PC_ST_DELAY, PC_ST_ROT, PC_ST_ROT_REAL, PC_ST_ROT_FORCED, PC_ST_FAIL_PISTON, PC_ST_FAIL_CRYSTAL,
	PC_ST_FAIL_REDSTONE, PC_ST_PLACED, PC_ST_RETRACT, PC_ST_WAIT_BOOM,
};
enum PcWhy { PCW_NONE, PCW_CELL, PCW_REACH, PCW_OCCUPIED, PCW_ENTITY, PCW_CRYSTAL, PCW_BASE, PCW_COOLDOWN, PCW_NO_CLICK, PCW_NO_ITEM, PCW_SWAP, PCW_BUILD };
static std::atomic<int> g_pcStatus{PC_ST_IDLE};
static std::atomic<int> g_pcWhy{PCW_NONE};

static const char* PcWhyText(int why) {
	switch (why) {
		case PCW_CELL: return T(S_PcWhyCell);
		case PCW_REACH: return T(S_PcWhyReach);
		case PCW_OCCUPIED: return T(S_PcWhyOccupied);
		case PCW_ENTITY: return T(S_PcWhyEntity);
		case PCW_CRYSTAL: return T(S_PcWhyCrystal);
		case PCW_BASE: return T(S_PcWhyBase);
		case PCW_COOLDOWN: return T(S_PcWhyCooldown);
		case PCW_NO_CLICK: return T(S_PcWhyNoClick);
		case PCW_NO_ITEM: return T(S_PcWhyNoItem);
		case PCW_SWAP: return T(S_PcWhySwap);
		case PCW_BUILD: return T(S_PcWhyBuild);
	}
	return "?";
}

static std::string PcStatusLine(int st, int why) {
	switch (st) {
		case PC_ST_NO_TARGET: return T(S_AcxStNoTarget);
		case PC_ST_NO_SETUP: return T(S_PcStNoSetup);
		case PC_ST_PAUSED: return T(S_PcStPaused);
		case PC_ST_BASE: return T(S_PcStBase);
		case PC_ST_SUPPORT: return T(S_PcStSupport);
		case PC_ST_NO_CRYSTAL: return T(S_PcStNoCrystal);
		case PC_ST_NO_PISTON: return T(S_PcStNoPiston);
		case PC_ST_NO_REDSTONE: return T(S_PcStNoRedstone);
		case PC_ST_DELAY: return T(S_PcStDelay);
		case PC_ST_ROT: return T(S_PcStRot);
		case PC_ST_ROT_REAL: return T(S_PcStRotReal);
		case PC_ST_ROT_FORCED: return T(S_PcStRotForced);
		case PC_ST_FAIL_PISTON: return TF(S_PcStFailPiston, PcWhyText(why));
		case PC_ST_FAIL_CRYSTAL: return TF(S_PcStFailCrystal, PcWhyText(why));
		case PC_ST_FAIL_REDSTONE: return TF(S_PcStFailRedstone, PcWhyText(why));
		case PC_ST_PLACED: return T(S_PcStPlaced);
		case PC_ST_RETRACT: return T(S_PcStRetract);
		case PC_ST_WAIT_BOOM: return T(S_PcStWaitBoom);
	}
	return T(S_PmStWaiting);
}

static std::string PistonCrystalStatusText() { return TF(S_SurroundStatus, PcStatusLine(g_pcStatus.load(), g_pcWhy.load()).c_str()); }

#if defined(__aarch64__)
static void PcSetStatus(int st, int why = PCW_NONE) {
	if (g_pcStatus.load() == st && g_pcWhy.load() == why) return;
	g_pcStatus = st;
	g_pcWhy = why;
	__android_log_print(ANDROID_LOG_INFO, "SavagePiston", "%s", PcStatusLine(st, why).c_str());
}

// Slot de la hotbar para traer un item del inventario (PistonAuraBlock): uno
// vacio; si no hay, el preferido salvo que ya tenga otro item del armado. Antes
// iban todos al mismo slot y se pisaban tick a tick (el piston llegaba, el
// bloque de netherite lo sacaba y el piston no se colocaba nunca).
static bool PaIsSetupItem(void* stack) {
	if (!CpStackValid(stack)) return false;
	const char* n = AcItemName(stack);
	return !strcmp(n, "netherite_block") || !strcmp(n, "piston") || !strcmp(n, "sticky_piston") || !strcmp(n, "redstone_block") ||
		   !strcmp(n, "obsidian");
}
static int PaSwapTarget(void* c, int preferred) {
	for (int i = 0; i < kAcHotbarSlots; i++)
		if (!CpStackValid(AcItemInSlot(c, i))) return i;
	int pref = ImClamp(preferred - 1, 0, kAcHotbarSlots - 1);
	if (!PaIsSetupItem(AcItemInSlot(c, pref))) return pref;
	for (int i = 0; i < kAcHotbarSlots; i++)
		if (!PaIsSetupItem(AcItemInSlot(c, i))) return i;
	return pref;
}

// Item por nombre segun SpoofMode: en la mano, en la hotbar o (InventorySlot)
// traido del inventario al slot preferido. -1 si no hay.
static int PaItemSlot(LocalPlayer* lp, const char* name, int spoofMode, int preferred) {
	int held = AcClientSlot(lp);
	void* c = AcContainer(lp);
	if (spoofMode == 0) return (held >= 0 && held < kAcHotbarSlots && strcmp(AcItemName(AcItemInSlot(c, held)), name) == 0) ? held : -1;
	int slot = CpFindHotbarByName(lp, name);
	if (slot >= 0 || spoofMode == 1) return slot;
	int inv = CpFindInventoryByName(lp, name, 9, 36);
	if (inv < 0) return -1;
	// InventorySlot: el item viene a la hotbar (sin sacar otro item del armado)
	OffhandSwapSlots(lp, c, inv, PaSwapTarget(c, preferred));
	return -2;  // llega el tick siguiente
}

static bool PaPlaceWith(LocalPlayer* lp, GameMode* gm, BlockSource* region, const vec3_ti& cell, int slot) {
	if (slot < 0) return false;
	AcSlotsBegin(lp);
	ExSwitchTo(lp, (void*)CI, AC_SW_NORMAL, slot);
	bool ok = CpPlace(gm, region, cell, false);
	AcSlotsEnd(lp, (void*)CI);
	return ok;
}

static bool PaIsPiston(Block* b) {
	const char* n = ExBlockName(b);
	return !strcmp(n, "piston") || !strcmp(n, "sticky_piston");
}

static bool PaPauseByClick() {
	// toque manual de construir o romper en el ultimo tick
	return AcTicksSince(g_useHeldTick.load()) <= 1;
}

// Yaw para que el piston de `dir` mire al rival: el jugador mira hacia afuera.
static float PaYawFor(int dx, int dz) {
	return atan2f((float)-dx, (float)dz) * 180.0f / 3.1415927f;
}

// ---------------------------------------------------------------------------
// PistonAuraBlock
// ---------------------------------------------------------------------------
struct PaState {
	bool aiming = false;
	float yaw = 0.0f;
	uint32_t aimSince = 0;
	int counter = 0;
};
static PaState g_pa;

static void PistonAuraOnNormalTick(LocalPlayer* lp, Level* level, GameMode* gm, BlockSource* region) {
	if (!pistonAura || panic || !lp || !level || !gm || !region) {
		if (g_pa.aiming) AcAimPriorityClear(AC_AIM_PISTON_AURA);
		g_pa = PaState();
		return;
	}
	// sin esto el contador de la suite no avanzaba si no habia otro modulo de
	// cristales prendido: la pausa por toque quedaba fija y el yaw no vencia
	AcAdvanceTick();
	if ((paStopOnEat && CpUsingItem(lp)) || (paStopOnClick && PaPauseByClick())) return;
	std::vector<AcEntity> targets = AcCollectTargets(lp, level, (float)paPlaceRange + 2.0f, false);
	if (targets.empty()) {
		if (g_pa.aiming) AcAimPriorityClear(AC_AIM_PISTON_AURA);
		g_pa = PaState();
		return;
	}
	const AcEntity* t = &targets[0];
	for (const AcEntity& e : targets) {
		if (e.dist < t->dist) t = &e;
	}
	vec3_ti feet{(int)floorf((t->box.lower.x + t->box.upper.x) * 0.5f), (int)floorf(t->box.lower.y + 0.02f), (int)floorf((t->box.lower.z + t->box.upper.z) * 0.5f)};
	GaxV3 eye = GaxPos(lp);
	static const int kDirs[4][2] = {{1, 0}, {0, 1}, {-1, 0}, {0, -1}};
	int y = feet.y + (paFace ? 1 : 0);
	for (const auto& d : kDirs) {
		vec3_ti block{feet.x + d[0], y, feet.z + d[1]};
		vec3_ti piston{feet.x + 2 * d[0], y, feet.z + 2 * d[1]};
		vec3_ti power{feet.x + 3 * d[0], y, feet.z + 3 * d[1]};
		if (CpDistToCell(eye, block) > paPlaceRange || CpDistToCell(eye, piston) > paPlaceRange || CpDistToCell(eye, power) > paPlaceRange) continue;
		bool blockOk = !strcmp(ExBlockName(AcBlockAt(region, block)), "netherite_block") || CpCanPlaceCell(region, block);
		Block* pb = AcBlockAt(region, piston);
		bool pistonOk = PaIsPiston(pb) || CpCanPlaceCell(region, piston);
		bool powerOk = CpCanPlaceCell(region, power) || !strcmp(ExBlockName(AcBlockAt(region, power)), "redstone_block");
		if (!blockOk || !pistonOk || !powerOk) continue;
		int netherite = PaItemSlot(lp, "netherite_block", paSpoofMode, paBlockSlot);
		if (netherite == -1) return;
		float yaw = PaYawFor(d[0], d[1]);
		if (!g_pa.aiming || fabsf(AcWrap180(g_pa.yaw - yaw)) > 0.5f) {
			g_pa = PaState();
			g_pa.aiming = true;
			g_pa.yaw = yaw;
			g_pa.aimSince = g_acTick;
		}
		// el yaw que orienta el piston va con prioridad: ningun otro modulo lo pisa
		vec2_t* rot = lp->getRotation();
		AcAimPriority(AC_AIM_PISTON_AURA, rot ? rot->x : 0.0f, yaw);
		if (!paSilentRot) lp->setRotationY(yaw);
		// el yaw tiene que haber salido en un paquete antes de colocar
		if (AcTicksSince(g_pa.aimSince) < 1) return;
		if (++g_pa.counter < paDelay) return;
		g_pa.counter = 0;
		if (netherite < 0) return;
		if (paBasePlace) {
			vec3_ti base{piston.x, piston.y - 1, piston.z};
			if (CpCanPlaceCell(region, base)) PaPlaceWith(lp, gm, region, base, AcFindHotbarItem(lp, Ac::NameObsidian));
		}
		if (!strcmp(ExBlockName(AcBlockAt(region, block)), "netherite_block")) {
			if (!PaIsPiston(pb)) {
				int ps = PaItemSlot(lp, "piston", paSpoofMode, paBlockSlot);
				if (ps < 0) ps = PaItemSlot(lp, "sticky_piston", paSpoofMode, paBlockSlot);
				PaPlaceWith(lp, gm, region, piston, ps);
			}
			if (strcmp(ExBlockName(AcBlockAt(region, power)), "redstone_block") != 0) {
				PaPlaceWith(lp, gm, region, power, PaItemSlot(lp, "redstone_block", paSpoofMode, paBlockSlot));
			}
		} else {
			PaPlaceWith(lp, gm, region, block, netherite);
		}
		lp->swing();
		return;
	}
	if (g_pa.aiming) AcAimPriorityClear(AC_AIM_PISTON_AURA);
	g_pa = PaState();
}

// ---------------------------------------------------------------------------
// PistonCrystal
// ---------------------------------------------------------------------------
// Caras en el orden FacingID del juego (0 abajo, 1 arriba, 2 norte, 3 sur,
// 4 oeste, 5 este) y las cuatro direcciones del armado en el orden del original.
static const int kPcFaces[6][3] = {{0, -1, 0}, {0, 1, 0}, {0, 0, -1}, {0, 0, 1}, {-1, 0, 0}, {1, 0, 0}};
static const int kPcDirs[4][3] = {{1, 0, 0}, {-1, 0, 0}, {0, 0, 1}, {0, 0, -1}};

enum PcKind { PC_OBSIDIAN = 0, PC_PISTON = 1, PC_CRYSTAL = 2, PC_REDSTONE = 3 };

static vec3_ti PcAdd(const vec3_ti& a, int x, int y, int z) { return {a.x + x, a.y + y, a.z + z}; }
static vec3_ti PcFaceStep(const vec3_ti& a, int face, int sign) {
	return {a.x + sign * kPcFaces[face][0], a.y + sign * kPcFaces[face][1], a.z + sign * kPcFaces[face][2]};
}

// El armado: el cristal va junto al rival (dir apunta del rival al cristal), el
// piston detras del cristal (perp lo corre un bloque a un costado) y la
// redstone detras del piston. tcell es la celda de los pies del rival.
struct PcSetup {
	bool valid = false;
	bool clear = false;      // el lado opuesto no tiene bloques a prueba de explosiones
	bool needsBase = false;  // la base del cristal todavia no es obsidiana
	vec3_ti dir{0, 0, 0};
	vec3_ti piston{0, 0, 0}, crystal{0, 0, 0}, redstone{0, 0, 0}, tcell{0, 0, 0};
	uint64_t rid = 0;
};
static bool PcSameLayout(const PcSetup& a, const PcSetup& b) {
	return ExSameCell(a.piston, b.piston) && ExSameCell(a.crystal, b.crystal) && ExSameCell(a.redstone, b.redstone);
}

struct PcCand {
	PcSetup s;
	float dist = 0.0f;   // ojo -> centro del piston
	int rank = 0;        // 2 * altura | piston corrido
	int baseCost = 0;    // apoyos minimos (piston sin vecino + base por poner)
	int missing = 0;     // items que faltan (piston, redstone, cristal)
	int cost = 0;        // bloques de apoyo del plan completo
};

struct PcBlack {
	vec3_ti piston, crystal, redstone;
	double until;
};

// Actores del tick (sin items, orbes, flechas ni demas proyectiles).
struct PcEnt {
	Actor* actor;
	uint64_t rid;
	int type;
	GaxV3 pos;
	GaxBox box;
};

// Lo que el armado necesita saber de cada celda.
struct PcInfo {
	bool replaceable = false;  // aire, liquido o planta: se puede colocar ahi
	bool solid = false;        // sirve para hacerle clic
	bool base = false;         // obsidiana o bedrock
	bool piston = false;
	bool redstone = false;
	bool head = false;         // cabeza del piston extendida o bloque en movimiento
};

struct PcState {
	LocalPlayer* lp = nullptr;
	bool was = false;
	bool autoEnabled = false;     // lo prendio AutoSwitch: se apaga solo
	PcSetup setup;
	bool markBad = false;         // el armado actual se trabo: a la lista negra
	bool supportPlaced = false;
	bool placedAny = false;       // ya se coloco piston, cristal o redstone de este armado
	bool redstonePlaced = false;
	bool retracting = false;
	double retractNext = 0.0;
	double lastPlace = 0.0;
	int fails = 0;
	int stuckCount = 0;
	double stuckSince = 0.0;
	int stuckSig = 0;
	bool cleaning = false;
	vec3_ti cleanPos{0, 0, 0};
	double cleanNext = 0.0;
	std::vector<vec3_ti> supports;          // apoyos de obsidiana puestos para este armado
	std::vector<PcBlack> black;             // armados trabados (1 s)
	std::unordered_map<uint64_t, double> cooldown;  // obsidiana recien mandada (250 ms)
	bool active = false;          // hay armado en este tick (habilita el golpe)
	bool chainActive = false;
	bool rotIdle = true;          // este tick no llego a armar la rotacion
	bool chainPending = false;
	bool rotWanted = false;       // el ultimo paquete llevaba el yaw del piston
	bool rotConfirmed = false;    // y salio con ese yaw
	bool rotActive = false;
	bool rotRequest = false;      // mirar al punto del cristal
	bool stillValid = false;
	bool firstPlace = true;       // primer grupo del armado: sin espera
	bool attackNow = true;        // el primer golpe no espera a SendDelay
	bool pistonExists = false;
	bool crystalsSeen = false;
	glm::vec3 crystalAim{0.0f};
	vec3_ti rotPiston{0, 0, 0};
	vec3_ti base{0, 0, 0};
	vec3_ti chainBase{0, 0, 0};
	vec3_ti stillCell{0, 0, 0};
	glm::vec3 aimPoint{0.0f};
	float rotPitch = 0.0f, rotYaw = 0.0f;
	float sentPitch = 0.0f, sentYaw = 0.0f;
	uint32_t sentSeq = 0;
	uint64_t stillRid = 0;
	int delayCount = 0;
	int rotWaitTicks = 0;         // ticks esperando ver salir el yaw del piston
	int sendCount = 0;
	int rotateCount = 0;
	int stillTicks = 0;
	int64_t lastId = -1;          // mayor runtime ID visto (cursor de ID Predict)
	int prevSpoof = -1;
	int prevIdPredict = -1;
	uint32_t swapTick[4] = {0, 0, 0, 0};
};
static PcState g_pc;

// Contexto del tick.
static LocalPlayer* g_pcLp = nullptr;
static GameMode* g_pcGm = nullptr;
static BlockSource* g_pcRegion = nullptr;
static GaxV3 g_pcEye = {0, 0, 0};
static GaxBox g_pcMe = {{0, 0, 0}, {0, 0, 0}};
static std::vector<PcEnt> g_pcEnts;
static std::vector<vec3_ti> g_pcPlaced;  // colocado en este tick (el cliente todavia no lo ve)
static std::unordered_map<uint64_t, PcInfo> g_pcInfoCache;

static uint64_t PcKey(const vec3_ti& c) { return AcPackCell(c.x, c.y, c.z); }

// Nombre del bloque en minusculas y sin guiones bajos: el nombre del BlockType
// puede venir como "sticky_piston" o "pistonArmCollision".
static std::string PcNorm(Block* b) {
	const char* n = ExBlockName(b);
	std::string out;
	for (; *n; n++) {
		if (*n == '_') continue;
		out.push_back((char)tolower((unsigned char)*n));
	}
	return out;
}

static PcInfo PcInfoAt(const vec3_ti& c) {
	uint64_t key = PcKey(c);
	auto it = g_pcInfoCache.find(key);
	if (it != g_pcInfoCache.end()) return it->second;
	PcInfo in;
	Block* b = AcBlockAt(g_pcRegion, c);
	std::string n = PcNorm(b);
	in.base = n == "obsidian" || n == "bedrock";
	in.head = n.find("armcollision") != std::string::npos || n == "movingblock";
	in.piston = !in.head && n.find("piston") != std::string::npos;
	in.redstone = n == "redstoneblock";
	bool special = in.base || in.head || in.piston || in.redstone;
	if (special) {
		in.solid = true;
	} else {
		in.replaceable = CpCanPlaceCell(g_pcRegion, c);
		// los bloques con interfaz (cofres, mesas...) no sirven de apoyo: el clic los abriria
		in.solid = !in.replaceable && !AcIsAir(b) && !ExIsInteractive(b);
	}
	g_pcInfoCache[key] = in;
	return in;
}
static PcInfo PcInfoAt(int x, int y, int z) { return PcInfoAt(vec3_ti{x, y, z}); }

// Bloques que una explosion no rompe (la lista del original, por nombre).
static bool PcBlastProof(Block* b) {
	std::string n = PcNorm(b);
	if (n.empty()) return false;
	static const char* const kNames[] = {
		"bedrock", "obsidian", "invisiblebedrock", "enchantingtable", "endportal", "endportalframe", "enderchest",
		"commandblock", "endgateway", "allow", "deny", "structurevoid", "glowingobsidian", "structureblock", "barrier",
		"jigsaw", "netheriteblock", "ancientdebris", "respawnanchor", "cryingobsidian", "reinforceddeepslate",
	};
	for (const char* k : kNames)
		if (n == k) return true;
	return n.find("anvil") != std::string::npos;
}

static bool PcPlacedHas(const vec3_ti& c) {
	for (const vec3_ti& p : g_pcPlaced)
		if (ExSameCell(p, c)) return true;
	return false;
}

static bool PcListHas(const std::vector<vec3_ti>& v, const vec3_ti& c) {
	for (const vec3_ti& p : v)
		if (ExSameCell(p, c)) return true;
	return false;
}

// Algun actor (sin items, y sin cristales si skipCrystal) toca la caja.
static bool PcEntIn(float x0, float y0, float z0, float x1, float y1, float z1, bool skipCrystal) {
	for (const PcEnt& e : g_pcEnts) {
		if (skipCrystal && e.type == kAcCrystalType) continue;
		if (e.box.upper.x > x0 && x1 > e.box.lower.x && e.box.upper.y > y0 && y1 > e.box.lower.y && e.box.upper.z > z0 &&
			z1 > e.box.lower.z)
			return true;
	}
	return false;
}
static bool PcEntInCell(const vec3_ti& c, float h, bool skipCrystal) {
	return PcEntIn((float)c.x, (float)c.y, (float)c.z, c.x + 1.0f, c.y + h, c.z + 1.0f, skipCrystal);
}

static const PcEnt* PcCrystalIn(float x0, float y0, float z0, float x1, float y1, float z1) {
	for (const PcEnt& e : g_pcEnts) {
		if (e.type != kAcCrystalType) continue;
		if (e.box.upper.x > x0 && x1 > e.box.lower.x && e.box.upper.y > y0 && y1 > e.box.lower.y && e.box.upper.z > z0 &&
			z1 > e.box.lower.z)
			return &e;
	}
	return nullptr;
}

// Alcance: al punto mas cercano del bloque, y al centro de una cara.
static int PcRange() { return ImClamp(pcPlaceRange, 1, 10); }
static bool PcReachBlock(const vec3_ti& c) { return ExDistToBlock(g_pcEye, c) <= (float)PcRange(); }
static bool PcReachFace(const vec3_ti& c, int face) {
	float x = c.x + 0.5f + kPcFaces[face][0] * 0.5f;
	float y = c.y + 0.5f + kPcFaces[face][1] * 0.5f;
	float z = c.z + 0.5f + kPcFaces[face][2] * 0.5f;
	return AcDist3F(g_pcEye.x, g_pcEye.y, g_pcEye.z, x, y, z) <= (float)PcRange();
}

static vec3_ti PcTargetCell(const GaxBox& b) {
	return {(int)floorf((b.lower.x + b.upper.x) * 0.5f), (int)floorf(b.lower.y + 0.01f), (int)floorf((b.lower.z + b.upper.z) * 0.5f)};
}

// --- items ------------------------------------------------------------------
static bool PcItemIs(void* stack, int kind) {
	if (!CpStackValid(stack)) return false;
	const char* n = AcItemName(stack);
	switch (kind) {
		case PC_OBSIDIAN: return strcmp(n, "obsidian") == 0;
		case PC_PISTON: return strcmp(n, "piston") == 0 || strcmp(n, "sticky_piston") == 0;
		case PC_CRYSTAL: return AcIsEndCrystalItem(stack);
		case PC_REDSTONE: return strcmp(n, "redstone_block") == 0;
	}
	return false;
}

// Slot con el item segun SpoofMode (Mano: solo el elegido; Hotbar: 9; Inventario: 36).
static int PcFindSlot(int kind) {
	void* c = AcContainer(g_pcLp);
	if (!c) return -1;
	if (pcSpoofMode == 0) {
		int held = AcClientSlot(g_pcLp);
		return (held >= 0 && held < kAcHotbarSlots && PcItemIs(AcItemInSlot(c, held), kind)) ? held : -1;
	}
	int n = pcSpoofMode == 2 ? 36 : kAcHotbarSlots;
	for (int i = 0; i < n; i++)
		if (PcItemIs(AcItemInSlot(c, i), kind)) return i;
	return -1;
}
static bool PcHas(int kind) { return PcFindSlot(kind) >= 0; }

// Slot de la hotbar para colocar. En Android no se puede elegir un slot del
// inventario como el original: se lo cambia a la hotbar (a un slot vacio o al
// ultimo) y queda listo el tick siguiente.
static int PcTakeSlot(int kind) {
	int s = PcFindSlot(kind);
	if (s < kAcHotbarSlots) return s;
	if (g_pc.swapTick[kind] == g_acTick) return -1;
	void* c = AcContainer(g_pcLp);
	int held = AcClientSlot(g_pcLp);
	int target = -1;
	for (int i = 0; i < kAcHotbarSlots; i++)
		if (!CpStackValid(AcItemInSlot(c, i))) { target = i; break; }
	if (target < 0) target = held == kAcHotbarSlots - 1 ? kAcHotbarSlots - 2 : kAcHotbarSlots - 1;
	OffhandSwapSlots(g_pcLp, c, s, target);
	g_pc.swapTick[kind] = g_acTick;
	return -1;
}

// --- reglas del armado --------------------------------------------------------
// El cristal entra en `c` (con aire encima, sin actores en la celda ni en la
// base). requireBase: la base ya es obsidiana; si no, la base se puede poner.
static bool PcCrystalSpot(const vec3_ti& c, bool requireBase) {
	if (!PcInfoAt(c).replaceable || !PcInfoAt(c.x, c.y + 1, c.z).replaceable) return false;
	if (PcEntInCell(c, 2.0f, true)) return false;
	if (PcEntIn((float)c.x, c.y - 1.0f, (float)c.z, c.x + 1.0f, (float)c.y, c.z + 1.0f, true)) return false;
	PcInfo b = PcInfoAt(c.x, c.y - 1, c.z);
	return requireBase ? b.base : b.replaceable;
}

// OnlyClear: la pared del otro lado del rival (3 de ancho, 2 de alto) no tiene
// bloques a prueba de explosiones.
static bool PcClearSide(const vec3_ti& o, const vec3_ti& dir) {
	static const int kAlongZ[6][3] = {{0, 0, 0}, {0, 0, 1}, {0, 0, -1}, {0, 1, 0}, {0, 1, 1}, {0, 1, -1}};
	static const int kAlongX[6][3] = {{0, 0, 0}, {1, 0, 0}, {-1, 0, 0}, {0, 1, 0}, {1, 1, 0}, {-1, 1, 0}};
	const int (*offs)[3] = dir.x != 0 ? kAlongZ : kAlongX;
	for (int i = 0; i < 6; i++) {
		if (PcBlastProof(AcBlockAt(g_pcRegion, o.x + offs[i][0], o.y + offs[i][1], o.z + offs[i][2]))) return false;
	}
	return true;
}

// Geometria: el cristal mira a la columna del rival, esa columna (a la altura
// del cristal y una mas) esta libre y la cabeza del piston tiene lugar.
static bool PcGeom(const PcSetup& s, const vec3_ti& tc) {
	vec3_ti into{s.crystal.x - s.dir.x, s.crystal.y, s.crystal.z - s.dir.z};
	if (into.x != tc.x || into.z != tc.z) return false;
	if (!PcInfoAt(into).replaceable || !PcInfoAt(into.x, into.y + 1, into.z).replaceable) return false;
	vec3_ti head{s.piston.x - s.dir.x, s.piston.y, s.piston.z - s.dir.z};
	if (ExSameCell(head, s.crystal)) return true;
	PcInfo h = PcInfoAt(head);
	return h.replaceable || h.head;
}

// El piston queda horizontal: si estas a menos de 2 bloques en x y z, el juego
// lo orienta arriba o abajo segun la altura de los ojos.
static bool PcPistonFacing(const vec3_ti& p) {
	if (PcInfoAt(p).piston) return true;
	int cx = (int)floorf((g_pcMe.lower.x + g_pcMe.upper.x) * 0.5f);
	int cz = (int)floorf((g_pcMe.lower.z + g_pcMe.upper.z) * 0.5f);
	if (abs(p.x - cx) >= 2 || abs(p.z - cz) >= 2) return true;
	float eye = g_pcMe.lower.y + 1.62f;
	return eye - (float)p.y <= 2.0f && eye >= (float)p.y;
}

// La redstone se puede poner: ya esta, tiene un vecino solido a mano, o se le
// hace clic a la cara del piston que la mira.
static bool PcRedstoneOk(const PcSetup& s) {
	if (PcInfoAt(s.redstone).redstone) return true;
	for (int k = 0; k < 6; k++) {
		vec3_ti n = PcFaceStep(s.redstone, k, -1);
		if (PcReachFace(n, k) && PcInfoAt(n).solid) return true;
	}
	for (int k = 0; k < 6; k++) {
		if (kPcFaces[k][0] == s.redstone.x - s.piston.x && kPcFaces[k][1] == s.redstone.y - s.piston.y &&
			kPcFaces[k][2] == s.redstone.z - s.piston.z)
			return PcReachFace(s.piston, k);
	}
	return false;
}

static bool PcBlacklisted(const PcSetup& s) {
	double now = AcNow();
	for (const PcBlack& b : g_pc.black) {
		if (b.until > now && ExSameCell(b.piston, s.piston) && ExSameCell(b.crystal, s.crystal) && ExSameCell(b.redstone, s.redstone))
			return true;
	}
	return false;
}

// Alturas del cristal respecto de los pies: con Head, a la altura de la cabeza
// (alto del rival en bloques) y las dos de arriba; sin Head, 0, 1 y 2.
static std::vector<int> PcHeights(const AcEntity& t) {
	std::vector<int> out;
	int h = ImClamp((int)floorf(t.box.upper.y - 0.01f) - (int)floorf(t.box.lower.y + 0.01f), 0, 3);
	if (pcHead && pcHeadClip) {
		vec3_ti c{(int)floorf(t.pos.x), (int)floorf(t.pos.y) + h + 1, (int)floorf(t.pos.z)};
		if (!PcInfoAt(c).replaceable) return out;
	}
	int b = pcHead ? h : 0;
	out.push_back(b);
	out.push_back(b + 1);
	out.push_back(b + 2);
	return out;
}
static bool PcHasHeight(const std::vector<int>& hs, int v) { return std::find(hs.begin(), hs.end(), v) != hs.end(); }

// --- apoyos de obsidiana ------------------------------------------------------
// Busqueda en anchura desde `start` por celdas libres a mano (sin pisar el
// cristal, el piston ni la redstone) hasta una celda con vecino solido. El
// camino va del extremo apoyado hacia `start` (incluido si includeStart).
static bool PcPath(const vec3_ti& start, bool includeStart, const PcSetup& s, const std::vector<vec3_ti>* plan,
				   std::vector<vec3_ti>& out) {
	out.clear();
	if (!PcReachBlock(start) || !PcInfoAt(start).replaceable) return false;
	int R = PcRange();
	size_t maxNodes = (size_t)((2 * R + 1) * (2 * R + 1) * (2 * R + 1));
	const vec3_ti& c = s.crystal;
	float zx0 = c.x - 0.5f, zx1 = c.x + 1.5f, zy0 = (float)c.y, zy1 = c.y + 2.0f, zz0 = c.z - 0.5f, zz1 = c.z + 1.5f;
	struct Node {
		vec3_ti p;
		int parent;
	};
	std::vector<Node> nodes;
	nodes.push_back({start, -1});
	std::unordered_set<uint64_t> seen;
	seen.insert(PcKey(start));
	for (size_t i = 0; i < nodes.size() && i < maxNodes; i++) {
		vec3_ti p = nodes[i].p;
		bool found = false;
		for (int k = 0; k < 6 && !found; k++) {
			vec3_ti n = PcFaceStep(p, k, -1);
			if (PcReachFace(n, k) && (PcInfoAt(n).solid || PcPlacedHas(n))) found = true;
		}
		if (!found && plan) {
			for (int k = 0; k < 6 && !found; k++) {
				vec3_ti n = PcFaceStep(p, k, -1);
				if (PcReachFace(n, k) && PcListHas(*plan, n)) found = true;
			}
		}
		if (found) {
			for (int at = (int)i; at >= 0; at = nodes[at].parent) {
				if (includeStart || at != 0) out.push_back(nodes[at].p);
			}
			return true;
		}
		for (int k = 0; k < 6; k++) {
			vec3_ti m = PcFaceStep(p, k, 1);
			if (!PcReachFace(m, k ^ 1)) continue;
			if (abs(m.x - c.x) > R || abs(m.y - c.y) > R || abs(m.z - c.z) > R) continue;
			if (ExSameCell(m, c) || (m.x == c.x && m.y == c.y + 1 && m.z == c.z)) continue;
			if (ExSameCell(m, s.piston) || ExSameCell(m, s.redstone)) continue;
			if (!PcReachBlock(m) || !PcInfoAt(m).replaceable) continue;
			bool apart = m.x + 1.0f <= zx0 || zx1 <= (float)m.x || m.y + 1.0f <= zy0 || zy1 <= (float)m.y || m.z + 1.0f <= zz0 ||
						 zz1 <= (float)m.z;
			if (!apart) continue;
			if (PcEntInCell(m, 1.0f, false)) continue;
			if (nodes.size() >= maxNodes) continue;
			if (!seen.insert(PcKey(m)).second) continue;
			nodes.push_back({m, (int)i});
		}
	}
	return false;
}

// Suma al plan el camino de apoyos hasta `start` (hace falta obsidiana).
static bool PcPlanAdd(const vec3_ti& start, bool includeStart, const PcSetup& s, std::vector<vec3_ti>& plan) {
	if (!PcHas(PC_OBSIDIAN)) return false;
	std::vector<vec3_ti> path;
	PcPath(start, includeStart, s, &plan, path);
	if (path.empty()) return false;
	for (const vec3_ti& p : path)
		if (!PcListHas(plan, p)) plan.push_back(p);
	return true;
}

// El armado se puede completar; `cost` = bloques de apoyo que pide.
static bool PcSupportCost(const PcSetup& s, int* cost) {
	if (cost) *cost = 0;
	vec3_ti base{s.crystal.x, s.crystal.y - 1, s.crystal.z};
	if (!PcReachFace(base, 1) || !PcRedstoneOk(s)) return false;
	std::vector<vec3_ti> plan;
	if (s.needsBase && !PcPlanAdd(base, true, s, plan)) return false;
	if (!PcInfoAt(s.piston).piston) {
		bool ok = false;
		for (int k = 0; k < 6 && !ok; k++) {
			vec3_ti n = PcFaceStep(s.piston, k, -1);
			if (PcReachFace(n, k) && PcInfoAt(n).solid) ok = true;
		}
		for (int k = 0; k < 6 && !ok; k++) {
			vec3_ti n = PcFaceStep(s.piston, k, -1);
			if (PcReachFace(n, k) && PcListHas(plan, n)) ok = true;
		}
		if (!ok && !PcPlanAdd(s.piston, false, s, plan)) return false;
	}
	if (cost) *cost = (int)plan.size();
	return true;
}

// --- busqueda del armado ------------------------------------------------------
static bool PcCandLess(const PcCand& a, const PcCand& b) {
	if (a.missing != b.missing) return a.missing < b.missing;
	if (a.rank != b.rank) return a.rank < b.rank;
	if (a.baseCost != b.baseCost) return a.baseCost < b.baseCost;
	if (a.s.needsBase != b.s.needsBase) return !a.s.needsBase;
	if (a.dist != b.dist) return a.dist < b.dist;
	return a.s.clear && !b.s.clear;
}

static bool PcFindSetup(const AcEntity& t, PcSetup& out) {
	out = PcSetup();
	vec3_ti tc = PcTargetCell(t.box);
	bool havePiston = PcHas(PC_PISTON), haveRedstone = PcHas(PC_REDSTONE), haveCrystal = PcHas(PC_CRYSTAL);
	std::vector<int> heights = PcHeights(t);
	std::vector<PcCand> cands;
	for (size_t yi = 0; yi < heights.size(); yi++) {
		for (const auto& d : kPcDirs) {
			PcSetup s;
			s.tcell = tc;
			s.rid = t.rid;
			s.dir = {d[0], d[1], d[2]};
			s.crystal = {tc.x + d[0], tc.y + heights[yi] + d[1], tc.z + d[2]};
			if (!PcCrystalSpot(s.crystal, true)) {
				if (!PcCrystalSpot(s.crystal, false)) continue;
				s.needsBase = true;
			}
			vec3_ti opp{s.crystal.x - 2 * d[0], s.crystal.y - 2 * d[1], s.crystal.z - 2 * d[2]};
			s.clear = PcClearSide(opp, s.dir);
			if (pcOnlyClear && !s.clear) continue;
			const int perps[3][3] = {{0, 0, 0}, {-d[2], 0, d[0]}, {d[2], 0, -d[0]}};
			for (int pi = 0; pi < 3; pi++) {
				s.piston = {s.crystal.x + d[0] + perps[pi][0], s.crystal.y + perps[pi][1], s.crystal.z + d[2] + perps[pi][2]};
				s.redstone = {s.piston.x + d[0], s.piston.y, s.piston.z + d[2]};
				if (!PcGeom(s, tc)) continue;
				PcInfo pin = PcInfoAt(s.piston);
				if (!pin.replaceable && !pin.piston) continue;
				if (PcEntInCell(s.piston, 1.0f, true)) continue;
				if (!PcPistonFacing(s.piston)) continue;
				int needSupport = 0;
				if (!pin.piston) {
					needSupport = 1;
					for (int k = 0; k < 6; k++) {
						vec3_ti n = PcFaceStep(s.piston, k, -1);
						if (PcReachFace(n, k) && PcInfoAt(n).solid) {
							needSupport = 0;
							break;
						}
					}
				}
				if (g_pc.markBad && g_pc.setup.valid && PcSameLayout(s, g_pc.setup)) continue;
				if (PcBlacklisted(s)) continue;
				PcInfo rin = PcInfoAt(s.redstone);
				if (!rin.replaceable && !rin.redstone) continue;
				if (PcEntInCell(s.redstone, 1.0f, false)) continue;
				if (!PcReachBlock(s.piston) || !PcReachBlock(s.redstone)) continue;
				if (!PcReachFace(vec3_ti{s.crystal.x, s.crystal.y - 1, s.crystal.z}, 1)) continue;
				if (!PcRedstoneOk(s)) continue;
				bool crystalThere = !haveCrystal && PcCrystalIn((float)s.crystal.x, (float)s.crystal.y, (float)s.crystal.z,
																s.crystal.x + 1.0f, s.crystal.y + 2.0f, s.crystal.z + 1.0f);
				PcCand c;
				c.s = s;
				c.s.valid = true;
				c.missing = (!havePiston && !pin.piston) + (!haveRedstone && !rin.redstone) + (!(haveCrystal || crystalThere));
				c.rank = (int)(2 * yi) | (pi != 0 ? 1 : 0);
				c.baseCost = needSupport + (s.needsBase ? 1 : 0);
				c.dist = AcDist3F(g_pcEye.x, g_pcEye.y, g_pcEye.z, s.piston.x + 0.5f, s.piston.y + 0.5f, s.piston.z + 0.5f);
				cands.push_back(c);
			}
		}
	}
	std::stable_sort(cands.begin(), cands.end(), PcCandLess);
	bool have = false;
	PcCand best;
	for (PcCand& c : cands) {
		if (have) {
			if (c.missing > best.missing || (c.missing == best.missing && c.rank > best.rank)) break;
			if (c.baseCost > best.cost) continue;
		}
		int cost = 0;
		if (!PcSupportCost(c.s, &cost)) continue;
		c.cost = cost;
		bool better = !have;
		if (have) {
			if (c.missing != best.missing) better = c.missing < best.missing;
			else if (c.rank != best.rank) better = c.rank < best.rank;
			else if (c.cost != best.cost) better = c.cost < best.cost;
			else if (c.s.needsBase != best.s.needsBase) better = !c.s.needsBase;
			else if (c.dist != best.dist) better = c.dist < best.dist;
			else better = c.s.clear && !best.s.clear;
		}
		if (better) {
			best = c;
			have = true;
		}
		if (best.cost == 0) break;
	}
	if (have) out = best.s;
	return have;
}

// El armado actual sigue sirviendo para este rival.
static bool PcStillValid(const AcEntity& t) {
	PcSetup& s = g_pc.setup;
	if (!s.valid || g_pc.markBad || t.rid != s.rid) return false;
	vec3_ti tc = PcTargetCell(t.box);
	if (abs(tc.x - s.tcell.x) > 1 || abs(tc.z - s.tcell.z) > 1 || abs(tc.y - s.tcell.y) > 1) return false;
	if (!PcReachBlock(s.piston) || !PcReachBlock(s.redstone)) return false;
	vec3_ti base{s.crystal.x, s.crystal.y - 1, s.crystal.z};
	if (!PcReachFace(base, 1) || !PcRedstoneOk(s)) return false;
	PcInfo pin = PcInfoAt(s.piston), rin = PcInfoAt(s.redstone), bin = PcInfoAt(base);
	if (!(pin.replaceable || pin.piston) || !(rin.replaceable || rin.redstone) || !(bin.replaceable || bin.base)) return false;
	vec3_ti head{s.piston.x - s.dir.x, s.piston.y, s.piston.z - s.dir.z};
	PcInfo hin = PcInfoAt(head);
	if (!(hin.replaceable || (pin.piston && hin.head))) return false;
	for (int dy = 0; dy < 2; dy++) {
		vec3_ti cell{s.crystal.x, s.crystal.y + dy, s.crystal.z};
		PcInfo ci = PcInfoAt(cell);
		if (!ci.replaceable && !(pin.piston && ExSameCell(cell, head) && ci.head)) return false;
	}
	if (!PcHasHeight(PcHeights(t), s.crystal.y - tc.y)) return false;
	if (!PcGeom(s, tc) || !PcPistonFacing(s.piston)) return false;
	if (pcOnlyClear && !PcClearSide({s.crystal.x - 2 * s.dir.x, s.crystal.y, s.crystal.z - 2 * s.dir.z}, s.dir)) return false;
	s.needsBase = !bin.base;
	if (bin.base && pin.piston) return true;
	return PcSupportCost(s, nullptr);
}

// --- colocacion -----------------------------------------------------------------
static bool PcBuild(const vec3_ti& clicked, int face) {
	return OffhandFn<bool (*)(void*, const void*, unsigned char, bool)>(Ac::GameModeBuildBlock)((void*)g_pcGm, &clicked,
																								  (unsigned char)face, false);
}

static void PcStartDestroy(const vec3_ti& pos) {
	// por la funcion del juego: con PacketMine prendido, su gancho termina el minado
	bool destroyed = false;
	OffhandFn<bool (*)(void*, const vec3_ti*, unsigned char, bool*)>(Ex::GameModeStartDestroy)((void*)g_pcGm, &pos, 1, &destroyed);
}

// Coloca `kind`. Cristal: `pos` es la base (clic arriba). Bloques: el destino es
// pos + cara, y el clic va al primer vecino solido a mano (o colocado en este
// tick). El piston se coloca con la rotacion del armado. Si falla, el motivo
// queda en g_pcPlaceWhy (para el estado).
static int g_pcPlaceWhy = PCW_NONE;
static bool PcPlaceFail(int why) {
	g_pcPlaceWhy = why;
	return false;
}

static bool PcPlace(int kind, const vec3_ti& pos, int face) {
	g_pcPlaceWhy = PCW_NONE;
	vec3_ti target;
	if (kind == PC_CRYSTAL) {
		target = {pos.x, pos.y + 1, pos.z};
		if (!PcReachFace(pos, 1)) return PcPlaceFail(PCW_REACH);
	} else {
		target = PcFaceStep(pos, face, 1);
		if (kind == PC_PISTON && !ExSameCell(target, g_pc.setup.piston)) return PcPlaceFail(PCW_CELL);
		if (kind == PC_REDSTONE && !ExSameCell(target, g_pc.setup.redstone)) return PcPlaceFail(PCW_CELL);
		if (!PcReachBlock(target)) return PcPlaceFail(PCW_REACH);
		if (!PcInfoAt(target).replaceable || PcPlacedHas(target)) return PcPlaceFail(PCW_OCCUPIED);
	}
	if (PcEntInCell(target, kind == PC_CRYSTAL ? 2.0f : 1.0f, kind == PC_CRYSTAL)) return PcPlaceFail(PCW_ENTITY);
	double now = AcNow();
	if (kind == PC_OBSIDIAN) {
		auto it = g_pc.cooldown.find(PcKey(target));
		if (it != g_pc.cooldown.end() && now < it->second) return PcPlaceFail(PCW_COOLDOWN);
	}
	vec3_ti clicked = pos;
	int clickFace = 1;
	if (kind == PC_CRYSTAL) {
		if (PcCrystalIn((float)target.x, (float)target.y, (float)target.z, target.x + 1.0f, target.y + 2.0f, target.z + 1.0f))
			return PcPlaceFail(PCW_CRYSTAL);
		if (!PcInfoAt(pos).base && !PcPlacedHas(pos)) return PcPlaceFail(PCW_BASE);
		if (!PcInfoAt(target).replaceable || !PcInfoAt(target.x, target.y + 1, target.z).replaceable) return PcPlaceFail(PCW_OCCUPIED);
	} else {
		bool found = false;
		for (int k = 0; k < 6; k++) {
			vec3_ti n = PcFaceStep(target, k, -1);
			if (PcReachFace(n, k) && (PcInfoAt(n).solid || PcPlacedHas(n))) {
				clicked = n;
				clickFace = k;
				found = true;
				break;
			}
		}
		if (!found) return PcPlaceFail(PCW_NO_CLICK);
	}
	int slot = PcTakeSlot(kind);
	if (slot < 0) return PcPlaceFail(PcFindSlot(kind) >= 0 ? PCW_SWAP : PCW_NO_ITEM);
	void* ci = (void*)CI;
	AcSlotsBegin(g_pcLp);
	ExSwitchTo(g_pcLp, ci, pcItemSwitch == 2 ? AC_SW_PACKET : AC_SW_NORMAL, slot);
	vec2_t* rot = g_pcLp->getRotation();
	float savedPitch = 0.0f, savedYaw = 0.0f;
	bool swapRot = kind == PC_PISTON && pcSilentRot && rot;
	if (swapRot) {
		savedPitch = rot->x;
		savedYaw = rot->y;
		rot->x = g_pc.rotPitch;
		rot->y = g_pc.rotYaw;
	}
	bool ok = PcBuild(clicked, clickFace);
	if (swapRot) {
		rot->x = savedPitch;
		rot->y = savedYaw;
	}
	if (pcItemSwitch == 0) CpSlotsEnd(g_pcLp, CP_SW_NORMAL);  // Visible: queda el slot nuevo
	else AcSlotsEnd(g_pcLp, ci);
	if (!ok) g_pcPlaceWhy = PCW_BUILD;
	if (ok) {
		g_pcPlaced.push_back(target);
		if (kind != PC_OBSIDIAN) {
			g_pc.placedAny = true;
			g_pc.lastPlace = now;
			if (kind == PC_REDSTONE) g_pc.redstonePlaced = true;
		} else {
			g_pc.cooldown[PcKey(target)] = now + 0.25;
		}
	}
	return ok;
}

// Lista negra del armado actual por 1 s (32 entradas como mucho).
static void PcBlacklist() {
	if (!g_pc.setup.valid) return;
	double until = AcNow() + 1.0;
	bool found = false;
	for (PcBlack& b : g_pc.black) {
		if (ExSameCell(b.piston, g_pc.setup.piston) && ExSameCell(b.crystal, g_pc.setup.crystal) &&
			ExSameCell(b.redstone, g_pc.setup.redstone)) {
			b.until = until;
			found = true;
			break;
		}
	}
	if (!found) {
		if (g_pc.black.size() >= 32) g_pc.black.erase(g_pc.black.begin());
		g_pc.black.push_back({g_pc.setup.piston, g_pc.setup.crystal, g_pc.setup.redstone, until});
	}
	g_pc.fails = 0;
	g_pc.stuckCount = 0;
	g_pc.markBad = true;
}

static void PcFail() {
	if (!g_pc.markBad && ++g_pc.fails >= 4) PcBlacklist();
}

// Pone los apoyos de obsidiana hasta `start`, en orden desde el extremo apoyado.
static void PcPlacePath(const vec3_ti& start, bool includeStart) {
	std::vector<vec3_ti> path;
	PcPath(start, includeStart, g_pc.setup, nullptr, path);
	bool attempted = false, lastOk = true;
	double now = AcNow();
	for (const vec3_ti& cell : path) {
		auto it = g_pc.cooldown.find(PcKey(cell));
		if (it != g_pc.cooldown.end() && it->second > now) continue;
		int face = -1;
		vec3_ti n{0, 0, 0};
		for (int k = 0; k < 6; k++) {
			vec3_ti m = PcFaceStep(cell, k, -1);
			if (PcReachFace(m, k) && (PcInfoAt(m).solid || PcPlacedHas(m))) {
				n = m;
				face = k;
				break;
			}
		}
		if (face < 0) continue;
		attempted = true;
		lastOk = PcPlace(PC_OBSIDIAN, n, face);
		if (lastOk) {
			g_pc.supportPlaced = true;
			if (!PcListHas(g_pc.supports, cell)) g_pc.supports.push_back(cell);
		}
	}
	if (attempted && !lastOk && PcHas(PC_OBSIDIAN)) PcFail();
}

// --- ciclo: retraer, limpiar y trabas ----------------------------------------
// Con la cabeza del piston afuera: si queda un cristal se espera; si no, se
// rompe la redstone para retraer el piston y recien entonces se repite.
static bool PcRetract(const AcEntity& t) {
	const PcSetup& s = g_pc.setup;
	const vec3_ti& c = s.crystal;
	bool head = PcInfoAt(c).head || PcInfoAt(c.x, c.y + 1, c.z).head;
	if (!head && !g_pc.retracting) return true;
	if (PcCrystalIn(c.x - 0.5f, (float)c.y, c.z - 0.5f, c.x + 1.5f, c.y + 2.0f, c.z + 1.5f) ||
		PcCrystalIn(t.box.lower.x - 1.0f, t.box.lower.y, t.box.lower.z - 1.0f, t.box.upper.x + 1.0f, t.box.upper.y + 2.0f,
					t.box.upper.z + 1.0f))
		return false;
	if (!g_pc.redstonePlaced) return false;
	g_pc.retracting = true;
	bool rs = PcInfoAt(s.redstone).redstone;
	double now = AcNow();
	if (rs && now >= g_pc.retractNext && PcReachBlock(s.redstone)) {
		PcStartDestroy(s.redstone);
		g_pc.retractNext = now + 0.25;
	}
	if (!rs && !head) {
		g_pc.retracting = false;
		g_pc.retractNext = 0.0;
		return true;
	}
	return false;
}

// Sin rival (o con el armado roto): rompe la redstone y despues el piston que
// puso este armado. true cuando no queda nada por limpiar.
static bool PcCleanup() {
	if (!g_pc.setup.valid || !g_pc.placedAny) return true;
	double now = AcNow();
	const vec3_ti cells[2] = {g_pc.setup.redstone, g_pc.setup.piston};
	for (int i = 0; i < 2; i++) {
		PcInfo in = PcInfoAt(cells[i]);
		if (!(i == 0 ? in.redstone : in.piston)) continue;
		if (PcReachBlock(cells[i]) && (!g_pc.cleaning || !ExSameCell(g_pc.cleanPos, cells[i]) || now >= g_pc.cleanNext)) {
			PcStartDestroy(cells[i]);
			g_pc.cleanPos = cells[i];
			g_pc.cleanNext = now + 0.15;
			g_pc.cleaning = true;
		}
		return false;
	}
	if (now - g_pc.lastPlace >= 1.0) {
		g_pc.cleaning = false;
		g_pc.placedAny = false;
		return true;
	}
	return false;
}

// El armado no avanza: si el estado no cambia en 8 pasos y 1 s, a la lista negra.
static void PcStuck() {
	const PcSetup& s = g_pc.setup;
	if (!s.valid || g_pc.markBad) return;
	const vec3_ti& c = s.crystal;
	bool pistonOk = PcInfoAt(s.piston).piston;
	bool redOk = PcInfoAt(s.redstone).redstone;
	bool headOk = PcInfoAt(c).head || PcInfoAt(c.x, c.y + 1, c.z).head;
	bool crystalAt = PcCrystalIn(c.x - 0.5f, (float)c.y, c.z - 0.5f, c.x + 1.5f, c.y + 2.0f, c.z + 1.5f) != nullptr;
	int solidSupports = 0;
	for (const vec3_ti& p : g_pc.supports)
		if (PcInfoAt(p).solid) solidSupports++;
	bool baseObs = PcInfoAt(c.x, c.y - 1, c.z).base;
	int sig = (32 * solidSupports) | (crystalAt ? 16 : 0) | (headOk ? 8 : 0) | (redOk ? 4 : 0) | (pistonOk ? 2 : 0) | (baseObs ? 1 : 0);
	double now = AcNow();
	if (g_pc.stuckSince <= 0.0 || sig != g_pc.stuckSig) {
		g_pc.stuckSince = now;
		g_pc.fails = 0;
		g_pc.stuckCount = 0;
		g_pc.stuckSig = sig;
	}
	bool missing = (!pistonOk && !PcHas(PC_PISTON)) || (!redOk && !PcHas(PC_REDSTONE)) || (!crystalAt && !PcHas(PC_CRYSTAL));
	if (!missing && !g_pc.supports.empty() && !PcHas(PC_OBSIDIAN)) {
		for (const vec3_ti& p : g_pc.supports)
			if (!PcInfoAt(p).solid) {
				missing = true;
				break;
			}
	}
	if ((!g_pc.placedAny && !g_pc.supportPlaced) || crystalAt || missing || (pistonOk && redOk && headOk)) {
		g_pc.stuckSince = now;
		g_pc.stuckCount = 0;
		return;
	}
	if (!g_pc.firstPlace && g_pc.delayCount < ImClamp(pcDelay, 0, 10)) return;
	if (!g_pc.placedAny || pistonOk || g_pc.rotConfirmed) {
		if (g_pc.stuckCount < 8) g_pc.stuckCount++;
		if (g_pc.stuckCount >= 8 && now - g_pc.stuckSince >= 1.0) PcBlacklist();
	}
}

// --- rotacion -----------------------------------------------------------------
// Con el piston puesto se mira al cristal; antes, el yaw del piston (pitch 0).
static void PcRotFor(float& pitch, float& yaw) {
	pitch = g_pc.rotPitch;
	yaw = g_pc.rotYaw;
	if (!g_pc.pistonExists || !(g_pc.crystalsSeen || g_pc.rotRequest)) return;
	glm::vec3 p = g_pc.crystalsSeen ? g_pc.crystalAim : g_pc.aimPoint;
	float dx = p.x - g_pcEye.x, dy = p.y - g_pcEye.y, dz = p.z - g_pcEye.z;
	float d = sqrtf(dx * dx + dy * dy + dz * dz);
	if (d < 1e-4f) return;
	pitch = asinf(dy / d) * -57.295776f;
	yaw = -atan2f(dx, dz) * 57.295776f;
}

// Rotacion visible (SilentRotations apagado).
static void PcRealRot() {
	if (pcSilentRot || !g_pc.setup.valid) return;
	vec2_t* rot = g_pcLp->getRotation();
	if (!rot) return;
	float pitch, yaw;
	PcRotFor(pitch, yaw);
	rot->x = AcWrap90(pitch);
	rot->y = AcWrap180(yaw);
}

// Rotacion del paquete de este tick (la escribe CrystalApplySpoof). El yaw del
// piston va con prioridad: en el slot comun lo pisaban los modulos que corren
// despues en el tick y la confirmacion no llegaba nunca (el piston no se ponia).
static void PcPacketRot() {
	g_pc.rotWanted = false;
	if (!g_pc.setup.valid || !g_pc.rotActive || (g_pc.pistonExists && !g_pc.crystalsSeen && !g_pc.rotRequest)) {
		AcAimPriorityClear(AC_AIM_PISTON_CRYSTAL);
		return;
	}
	float pitch, yaw;
	PcRotFor(pitch, yaw);
	if (!g_pc.pistonExists) {
		AcAimPriority(AC_AIM_PISTON_CRYSTAL, pitch, yaw);
		g_pc.rotWanted = true;
		return;
	}
	AcAimPriorityClear(AC_AIM_PISTON_CRYSTAL);
	g_crystalPitch = AcWrap90(pitch);
	g_crystalYaw = AcWrap180(yaw);
	g_crystalAimTick = g_acTick;
	g_crystalAimOn = true;
}

// El paquete que salio llevaba el yaw del piston: ya se puede colocar.
static void PcCheckSent() {
	uint32_t seq = g_authSentSeq.load();
	if (seq == g_pc.sentSeq) return;
	g_pc.sentSeq = seq;
	if (!g_pc.rotWanted || !g_pc.setup.valid) return;
	float pitch = g_authSentPitch.load(), yaw = g_authSentYaw.load(), head = g_authSentHeadYaw.load();
	if (fabsf(remainderf(yaw - g_pc.rotYaw, 360.0f)) > 0.01f || fabsf(pitch - g_pc.rotPitch) > 0.01f ||
		fabsf(remainderf(head - g_pc.rotYaw, 360.0f)) > 0.01f)
		return;
	g_pc.sentPitch = pitch;
	g_pc.sentYaw = yaw;
	g_pc.rotConfirmed = true;
}

// --- cadena ---------------------------------------------------------------------
static bool PcChainCellOk(const vec3_ti& pos, bool& exists) {
	exists = false;
	const PcSetup& s = g_pc.setup;
	const vec3_ti& c = s.crystal;
	int dx = pos.x - c.x, dy = pos.y - c.y, dz = pos.z - c.z;
	if (abs(dx) > 3 || abs(dy) > 3 || abs(dz) > 3 || dx * dx + dy * dy + dz * dz >= 16) return false;
	if (ExSameCell(pos, c)) return false;
	if (!PcReachFace(vec3_ti{pos.x, pos.y - 1, pos.z}, 1)) return false;
	// la celda no toca la zona del cristal principal
	bool apart = c.x + 1.5f <= (float)pos.x || pos.x + 1.0f <= c.x - 0.5f || c.y + 2.0f <= (float)pos.y || pos.y + 2.0f <= (float)c.y ||
				 c.z + 1.5f <= (float)pos.z || pos.z + 1.0f <= c.z - 0.5f;
	if (!apart) return false;
	float zx0 = pos.x - 0.5f, zx1 = pos.x + 1.5f, zy0 = (float)pos.y, zy1 = pos.y + 2.0f, zz0 = pos.z - 0.5f, zz1 = pos.z + 1.5f;
	auto touches = [&](const vec3_ti& b) {
		return b.x + 1.0f > zx0 && zx1 > (float)b.x && b.y + 1.0f > zy0 && zy1 > (float)b.y && b.z + 1.0f > zz0 && zz1 > (float)b.z;
	};
	if (touches(s.piston) || touches(s.redstone)) return false;
	for (const vec3_ti& p : g_pcPlaced)
		if (touches(p)) return false;
	if (!PcCrystalSpot(pos, true)) return false;
	for (const PcEnt& e : g_pcEnts) {
		if (e.type != kAcCrystalType) continue;
		if (!(e.box.upper.x > (float)pos.x && pos.x + 1.0f > e.box.lower.x && e.box.upper.y > (float)pos.y && pos.y + 2.0f > e.box.lower.y &&
			  e.box.upper.z > (float)pos.z && pos.z + 1.0f > e.box.lower.z))
			continue;
		if ((int)floorf(e.pos.x) != pos.x || (int)floorf(e.pos.y) != pos.y || (int)floorf(e.pos.z) != pos.z) return false;
		exists = true;
	}
	return true;
}

static bool PcChainValid(const vec3_ti& pos, const vec3_ti& tc, const std::vector<int>& heights, bool& exists) {
	if (abs(pos.x - tc.x) + abs(pos.z - tc.z) != 1) return false;
	if (!PcHasHeight(heights, pos.y - tc.y)) return false;
	if (!PcInfoAt(tc.x, pos.y, tc.z).replaceable || !PcInfoAt(tc.x, pos.y + 1, tc.z).replaceable) return false;
	if (!PcChainCellOk(pos, exists)) return false;
	glm::vec3 eye(g_pcEye.x, g_pcEye.y, g_pcEye.z);
	GaxBox cb{{pos.x - 0.4f, (float)pos.y, pos.z - 0.4f}, {pos.x + 1.4f, pos.y + 2.0f, pos.z + 1.4f}};
	if (ImClamp(ExSeenPercent(g_pcRegion, cb, eye, nullptr), 0.0f, 1.0f) <= 0.0f) return false;
	if (pcMaxChainDamage >= 100) return true;
	glm::vec3 center(pos.x + 0.5f, (float)pos.y, pos.z + 0.5f);
	float exposure = ImClamp(ExSeenPercent(g_pcRegion, g_pcMe, center, nullptr), 0.0f, 1.0f);
	float dist = AcDist3F(g_pcEye.x, g_pcEye.y, g_pcEye.z, center.x, center.y, center.z);
	float impact = ImMax(1.0f - dist / 12.0f, 0.0f) * exposure;
	float damage = floorf(ImMax((impact * impact + impact) * 48.0f + 1.0f, 0.0f));
	return (float)pcMaxChainDamage > damage;
}

static void PcChainPlace(const vec3_ti& pos, bool exists) {
	vec3_ti base{pos.x, pos.y - 1, pos.z};
	if (!exists && !PcPlace(PC_CRYSTAL, base, 1)) return;
	g_pc.chainBase = base;
	g_pc.chainPending = true;
	g_pc.chainActive = true;
}

// Un cristal extra junto al rival, si la explosion del principal no te alcanza.
static void PcChain(const AcEntity& t) {
	g_pc.chainActive = false;
	if (!g_pc.setup.valid) {
		g_pc.chainPending = false;
		return;
	}
	const vec3_ti& c = g_pc.setup.crystal;
	glm::vec3 eye(g_pcEye.x, g_pcEye.y, g_pcEye.z);
	float d = AcDist3F(eye.x, eye.y, eye.z, c.x + 0.5f, (float)c.y, c.z + 0.5f);
	if (d <= 4.0f) {
		GaxBox mz{{c.x - 0.5f, (float)c.y, c.z - 0.5f}, {c.x + 1.5f, c.y + 2.0f, c.z + 1.5f}};
		if (ImClamp(ExSeenPercent(g_pcRegion, mz, eye, nullptr), 0.0f, 1.0f) > 0.0f) {
			g_pc.chainPending = false;
			return;
		}
	}
	vec3_ti tc = PcTargetCell(t.box);
	std::vector<int> heights = PcHeights(t);
	if (g_pc.chainPending) {
		vec3_ti pos{g_pc.chainBase.x, g_pc.chainBase.y + 1, g_pc.chainBase.z};
		bool exists = false;
		if (PcChainValid(pos, tc, heights, exists)) {
			g_pc.chainPending = false;
			PcChainPlace(pos, exists);
			return;
		}
	}
	g_pc.chainPending = false;
	if (!PcHas(PC_CRYSTAL)) return;
	struct Spot {
		vec3_ti pos;
		int rank;
	};
	std::vector<Spot> spots;
	int eyeY = (int)floorf(g_pcEye.y);
	for (int dx = -3; dx <= 3; dx++)
		for (int dy = -3; dy <= 3; dy++)
			for (int dz = -3; dz <= 3; dz++) {
				int d2 = dx * dx + dy * dy + dz * dz;
				if (d2 == 0 || d2 >= 16) continue;
				vec3_ti pos{c.x + dx, c.y + dy, c.z + dz};
				bool exists = false;
				if (!PcChainCellOk(pos, exists)) continue;
				spots.push_back({pos, pos.y > eyeY + 1 ? 100 : d2});
			}
	std::stable_sort(spots.begin(), spots.end(), [](const Spot& a, const Spot& b) { return a.rank < b.rank; });
	for (const Spot& sp : spots) {
		bool exists = false;
		if (!PcChainValid(sp.pos, tc, heights, exists)) continue;
		PcChainPlace(sp.pos, exists);
		break;
	}
}

// --- golpe ----------------------------------------------------------------------
static bool PcAttackPacket(uint64_t rid, const glm::vec3& hit) { return AcxSendIdAttackAt(g_pcLp, rid, hit.x, hit.y, hit.z); }

static void PcAttack(const AcEntity& t) {
	if (!g_pc.active) {
		g_pc.crystalsSeen = false;
		g_pc.rotRequest = false;
		return;
	}
	vec3_ti aim = (pcChain && g_pc.chainActive) ? g_pc.chainBase : g_pc.base;
	const vec3_ti& mb = g_pc.base;
	bool now = g_pc.attackNow;
	if (now || g_pc.rotateCount >= ImClamp(pcRotateDelay, 0, 20)) {
		g_pc.rotateCount = 0;
		g_pc.aimPoint = glm::vec3(mb.x + 0.5f, mb.y + 1.0f, mb.z + 0.5f);
		g_pc.rotRequest = true;
	} else {
		g_pc.rotateCount++;
	}
	if (!now && g_pc.sendCount < ImClamp(pcSendDelay, 0, 20)) {
		g_pc.sendCount++;
		return;
	}
	auto inBox = [](const PcEnt& e, float x0, float y0, float z0, float x1, float y1, float z1) {
		return e.box.upper.x > x0 && x1 > e.box.lower.x && e.box.upper.y > y0 && y1 > e.box.lower.y && e.box.upper.z > z0 &&
			   z1 > e.box.lower.z;
	};
	// cristal sobre la base que se apunta, sobre la base principal o pegado al rival
	std::vector<const PcEnt*> found;
	for (const PcEnt& e : g_pcEnts) {
		if (e.type != kAcCrystalType) continue;
		if (inBox(e, aim.x - 0.5f, aim.y + 1.0f, aim.z - 0.5f, aim.x + 1.5f, aim.y + 3.0f, aim.z + 1.5f) ||
			inBox(e, mb.x - 0.5f, mb.y + 1.0f, mb.z - 0.5f, mb.x + 1.5f, mb.y + 3.0f, mb.z + 1.5f) ||
			inBox(e, t.box.lower.x - 1.0f, t.box.lower.y, t.box.lower.z - 1.0f, t.box.upper.x + 1.0f, t.box.upper.y + 2.0f,
				  t.box.upper.z + 1.0f))
			found.push_back(&e);
	}
	if (found.empty() && !pcIdPredict) {
		g_pc.rotRequest = false;
		g_pc.crystalsSeen = false;
		return;
	}
	g_pc.crystalsSeen = !found.empty();
	if (!found.empty()) {
		const PcEnt* pick = nullptr;
		for (const PcEnt* e : found)
			if (inBox(*e, mb.x - 0.5f, mb.y + 1.0f, mb.z - 0.5f, mb.x + 1.5f, mb.y + 3.0f, mb.z + 1.5f)) { pick = e; break; }
		if (!pick) {
			for (const PcEnt* e : found)
				if (inBox(*e, t.box.lower.x - 1.0f, t.box.lower.y, t.box.lower.z - 1.0f, t.box.upper.x + 1.0f, t.box.upper.y + 2.0f,
						  t.box.upper.z + 1.0f)) { pick = e; break; }
		}
		if (!pick) pick = found[0];
		g_pc.crystalAim = glm::vec3((pick->box.lower.x + pick->box.upper.x) * 0.5f, (pick->box.lower.y + pick->box.upper.y) * 0.5f,
									(pick->box.lower.z + pick->box.upper.z) * 0.5f);
	}
	if (!pcIdPredict) {
		for (const PcEnt* e : found) {
			if (!pcPacketBreak || !PcAttackPacket(e->rid, glm::vec3(e->pos.x, e->pos.y, e->pos.z))) AcAttack(g_pcGm, e->actor);
			g_pc.attackNow = false;
			g_pcLp->swing();
		}
		return;
	}
	// ID Predict: los cristales vistos y despues los IDs que siguen al mayor visto
	int budget = ImClamp(pcPackets, 1, 30);
	int64_t id = g_pc.lastId;
	uint64_t self = AcRuntimeId(g_pcLp);
	for (const PcEnt* e : found) {
		PcAttackPacket(e->rid, glm::vec3(e->pos.x, e->pos.y, e->pos.z));
		if ((int64_t)e->rid == id) id++;
		budget--;
	}
	int sent = 0;
	if (id >= 0) {
		for (; sent < budget; sent++, id++) {
			if ((uint64_t)id != self) PcAttackPacket((uint64_t)id, g_pc.aimPoint);
		}
	}
	g_pc.lastId = id - sent;
	g_pc.sendCount = 0;
	g_pc.attackNow = false;
}

// --- tick -------------------------------------------------------------------------
static void PcReset() {
	LocalPlayer* lp = g_pc.lp;
	bool was = g_pc.was;
	uint32_t seq = g_pc.sentSeq;
	g_pc = PcState();
	g_pc.lp = lp;
	g_pc.was = was;
	g_pc.sentSeq = seq;
	g_pc.prevSpoof = pcSpoofMode;
	g_pc.prevIdPredict = pcIdPredict ? 1 : 0;
	AcAimPriorityClear(AC_AIM_PISTON_CRYSTAL);
	ExPublish(g_pcOverlay, {});
}

// Actores del tick, mayor runtime ID y vencimientos.
static void PcRefresh(Level* level) {
	g_pcInfoCache.clear();
	g_pcPlaced.clear();
	g_pcEnts.clear();
	for (Mob* mob : level->getRuntimeActorList()) {
		if (!GaxValid(mob)) continue;
		uint64_t rid = AcRuntimeId(mob);
		if (rid < (1ull << 48) && (int64_t)rid > g_pc.lastId) g_pc.lastId = (int64_t)rid;
		int type = mob->getEntityTypeId();
		// items, bloques que caen, orbes, cohetes, anzuelos, nubes y proyectiles
		if ((type & 0x400000) || type == 64 || type == 66 || type == 69 || type == 72 || type == 77 || type == 95) continue;
		g_pcEnts.push_back({mob, rid, type, GaxPos(mob), GaxAABB(mob)});
	}
	double now = AcNow();
	for (auto it = g_pc.cooldown.begin(); it != g_pc.cooldown.end();) {
		if (it->second <= now) it = g_pc.cooldown.erase(it);
		else ++it;
	}
	g_pc.black.erase(std::remove_if(g_pc.black.begin(), g_pc.black.end(), [&](const PcBlack& b) { return b.until <= now; }),
					 g_pc.black.end());
}

static float PcGap2(const GaxBox& a, const GaxBox& b) {
	float gx = ImMax(0.0f, ImMax(b.lower.x - a.upper.x, a.lower.x - b.upper.x));
	float gy = ImMax(0.0f, ImMax(b.lower.y - a.upper.y, a.lower.y - b.upper.y));
	float gz = ImMax(0.0f, ImMax(b.lower.z - a.upper.z, a.lower.z - b.upper.z));
	return gx * gx + gy * gy + gz * gz;
}

// El rival del armado actual si sigue sirviendo; si no, el mas cercano (por
// separacion de cajas) que tenga un armado.
static const AcEntity* PcSelectTarget(const std::vector<AcEntity>& targets, PcSetup& pre) {
	pre = PcSetup();
	float lim = pcRange * pcRange;
	if (g_pc.setup.valid && g_pc.setup.rid) {
		for (const AcEntity& t : targets)
			if (t.rid == g_pc.setup.rid && PcGap2(g_pcMe, t.box) <= lim && PcStillValid(t)) return &t;
	}
	std::vector<std::pair<float, const AcEntity*>> list;
	for (const AcEntity& t : targets) {
		float g = PcGap2(g_pcMe, t.box);
		if (g <= lim) list.push_back({g, &t});
	}
	std::stable_sort(list.begin(), list.end(), [](const std::pair<float, const AcEntity*>& a, const std::pair<float, const AcEntity*>& b) {
		return a.first < b.first;
	});
	for (const auto& e : list)
		if (PcFindSetup(*e.second, pre)) return e.second;
	pre = PcSetup();
	PcSetStatus(list.empty() ? PC_ST_NO_TARGET : PC_ST_NO_SETUP);
	return nullptr;
}

// Un paso del armado: elegir o mantener el armado, poner apoyos, rotar y
// mandar piston + cristal + redstone.
static void PcMain(const AcEntity& t, const PcSetup& pre) {
	g_pc.active = false;
	g_pc.chainActive = false;
	if (!PcStillValid(t)) {
		PcCleanup();
		if (g_pc.markBad) PcBlacklist();
		PcSetup s;
		vec3_ti tc = PcTargetCell(t.box);
		if (pre.valid && pre.rid == t.rid && ExSameCell(pre.tcell, tc) && PcCrystalSpot(pre.crystal, !pre.needsBase) &&
			PcPistonFacing(pre.piston) && PcSupportCost(pre, nullptr)) {
			s = pre;
		} else if (!PcFindSetup(t, s)) {
			g_pc.setup = PcSetup();
			g_pc.chainPending = false;
			g_pc.markBad = false;
			PcSetStatus(PC_ST_NO_SETUP);
			return;
		}
		g_pc.setup = s;
		g_pc.cleaning = false;
		g_pc.placedAny = false;
		g_pc.chainPending = false;
		g_pc.markBad = false;
		g_pc.supportPlaced = false;
		g_pc.supports.clear();
		g_pc.fails = 0;
		g_pc.stuckCount = 0;
		g_pc.stuckSince = AcNow();
		g_pc.stuckSig = 0;
		g_pc.firstPlace = true;
		g_pc.delayCount = 0;
		g_pc.redstonePlaced = false;
		g_pc.retracting = false;
		g_pc.retractNext = 0.0;
		g_pc.crystalsSeen = false;
		g_pc.rotRequest = false;
		g_pc.rotWanted = false;
		g_pc.rotConfirmed = false;
		g_pc.rotWaitTicks = 0;
	}
	const PcSetup& s = g_pc.setup;
	g_pc.base = {s.crystal.x, s.crystal.y - 1, s.crystal.z};
	g_pc.active = true;
	g_pc.pistonExists = PcInfoAt(s.piston).piston;
	if (!PcRetract(t)) {
		PcSetStatus(g_pc.retracting ? PC_ST_RETRACT : PC_ST_WAIT_BOOM);
		PcRealRot();
		return;
	}
	// la base del cristal (con su camino de apoyos)
	if (s.needsBase && !PcInfoAt(g_pc.base).base) {
		PcSetStatus(PC_ST_BASE);
		PcPlacePath(g_pc.base, true);
		if (!PcPlacedHas(g_pc.base)) return;
	}
	if (!g_pc.rotActive || !ExSameCell(s.piston, g_pc.rotPiston)) g_pc.delayCount = 0;
	g_pc.rotPiston = s.piston;
	g_pc.rotActive = true;
	g_pc.rotIdle = false;
	g_pc.rotPitch = 0.0f;
	g_pc.rotYaw = atan2f((float)-s.dir.x, (float)s.dir.z) * 57.295776f;
	bool pistonExists = PcInfoAt(s.piston).piston;
	g_pc.pistonExists = pistonExists;
	PcRealRot();
	// item que falta: los fallos no cuentan para la lista negra
	int missing = 0;
	if (!PcHas(PC_CRYSTAL)) missing = 8;
	else if (!pistonExists && !PcHas(PC_PISTON)) missing = 9;
	else if (!PcInfoAt(s.redstone).redstone && !PcHas(PC_REDSTONE)) missing = 10;
	vec3_ti clicked{0, 0, 0};
	int face = -1;
	if (!pistonExists) {
		for (int k = 0; k < 6; k++) {
			vec3_ti n = PcFaceStep(s.piston, k, -1);
			if (PcReachFace(n, k) && (PcInfoAt(n).solid || PcPlacedHas(n))) {
				clicked = n;
				face = k;
				break;
			}
		}
		if (face < 0) {
			PcSetStatus(PC_ST_SUPPORT);
			PcPlacePath(s.piston, false);
			if (pcChain) PcChain(t);
			else g_pc.chainPending = false;
			return;
		}
	}
	bool wait = false;
	if (!g_pc.firstPlace && g_pc.delayCount < ImClamp(pcDelay, 0, 10)) {
		g_pc.delayCount++;
		wait = true;
		PcSetStatus(PC_ST_DELAY);
	}
	// El piston solo despues de ver salir su yaw en el paquete (el servidor lo
	// orienta con esa rotacion). Respaldo si el paquete no lo confirma: unos
	// ticks mas girando la camara de verdad (el paquete normal ya lo lleva) y
	// despues se coloca igual, para no quedar trabado sin poner el piston.
	static const int kPcRotSilentTicks = 3, kPcRotRealTicks = 6;
	bool rotOk = pistonExists || (g_pc.rotConfirmed && fabsf(remainderf(g_pc.sentYaw - g_pc.rotYaw, 360.0f)) < 0.01f &&
								  fabsf(g_pc.sentPitch - g_pc.rotPitch) < 0.01f);
	if (rotOk) {
		g_pc.rotWaitTicks = 0;
	} else if (!wait) {
		g_pc.rotWaitTicks++;
		if (g_pc.rotWaitTicks <= kPcRotSilentTicks) {
			wait = true;
			PcSetStatus(PC_ST_ROT);
		} else if (g_pc.rotWaitTicks <= kPcRotRealTicks) {
			wait = true;
			PcSetStatus(PC_ST_ROT_REAL);
			if (vec2_t* rot = g_pcLp->getRotation()) {
				rot->x = AcWrap90(g_pc.rotPitch);
				rot->y = AcWrap180(g_pc.rotYaw);
			}
		} else {
			PcSetStatus(PC_ST_ROT_FORCED);
			__android_log_print(ANDROID_LOG_INFO, "SavagePiston", "yaw sin confirmar: pedido %.2f/%.2f, salio %.2f/%.2f (seq %u, confirmado %d)",
								g_pc.rotPitch, g_pc.rotYaw, g_authSentPitch.load(), g_authSentYaw.load(), g_authSentSeq.load(),
								g_pc.rotConfirmed ? 1 : 0);
		}
	}
	if (!wait) {
		if (!pistonExists && !PcPlace(PC_PISTON, clicked, face)) {
			PcSetStatus(missing == 9 ? PC_ST_NO_PISTON : PC_ST_FAIL_PISTON, missing == 9 ? PCW_NONE : g_pcPlaceWhy);
			if (!missing) PcFail();
			return;
		}
		g_pc.rotWaitTicks = 0;
		const vec3_ti& c = s.crystal;
		if (!PcCrystalIn((float)c.x, (float)c.y, (float)c.z, c.x + 1.0f, c.y + 2.0f, c.z + 1.0f) && !PcPlace(PC_CRYSTAL, g_pc.base, 1)) {
			PcSetStatus(missing == 8 ? PC_ST_NO_CRYSTAL : PC_ST_FAIL_CRYSTAL, missing == 8 ? PCW_NONE : g_pcPlaceWhy);
			if (!missing) PcFail();
			return;
		}
		bool done = PcInfoAt(s.redstone).redstone;
		if (!done) {
			int k = -1;
			for (int i = 0; i < 6; i++)
				if (kPcFaces[i][0] == s.dir.x && kPcFaces[i][1] == s.dir.y && kPcFaces[i][2] == s.dir.z) k = i;
			done = k >= 0 && PcPlace(PC_REDSTONE, s.piston, k);
		}
		if (!done) {
			PcSetStatus(missing == 10 ? PC_ST_NO_REDSTONE : PC_ST_FAIL_REDSTONE, missing == 10 ? PCW_NONE : g_pcPlaceWhy);
			if (!missing) PcFail();
			return;
		}
		g_pc.fails = 0;
		g_pc.firstPlace = false;
		g_pc.delayCount = 0;
		PcSetStatus(PC_ST_PLACED);
	}
	g_pc.base = {s.crystal.x, s.crystal.y - 1, s.crystal.z};
	g_pc.active = true;
	if (pcChain) PcChain(t);
	else g_pc.chainPending = false;
}

static void PcPublishMarks() {
	std::vector<ExMark> marks;
	const PcSetup& s = g_pc.setup;
	if (s.valid && pcRender) {
		ExMark b = ExMarkCell(g_pc.base, EXM_BOX);
		snprintf(b.label, sizeof(b.label), "BASE");
		ExMark p = ExMarkCell(s.piston, EXM_BOX);
		snprintf(p.label, sizeof(p.label), "PISTON");
		ExMark r = ExMarkCell(s.redstone, EXM_BOX);
		snprintf(r.label, sizeof(r.label), "REDSTONE");
		marks.push_back(b);
		marks.push_back(p);
		marks.push_back(r);
	}
	if (s.valid && pcChainRender && pcChain && g_pc.chainActive) {
		ExMark c = ExMarkCell(g_pc.chainBase, EXM_BOX);
		snprintf(c.label, sizeof(c.label), "CHAIN");
		marks.push_back(c);
	}
	ExPublish(g_pcOverlay, marks);
}

static void PistonCrystalOnNormalTick(LocalPlayer* lp, Level* level, GameMode* gm, BlockSource* region) {
	if (!lp || !level || !gm || !region) return;
	if (lp != g_pc.lp) {
		g_pc.lp = lp;
		PcReset();
	}
	if (g_pc.was != pistonCrystal) {
		g_pc.was = pistonCrystal;
		PcReset();
		PcSetStatus(PC_ST_IDLE);
	}
	if ((!pistonCrystal && !pcAutoSwitch) || panic) {
		if (g_pc.setup.valid) PcReset();
		AcAimPriorityClear(AC_AIM_PISTON_CRYSTAL);
		return;
	}
	// sin esto el contador de la suite no avanzaba si no habia otro modulo de
	// cristales prendido: la pausa por toque quedaba fija y los cambios de slot
	// desde el inventario no se repetian
	AcAdvanceTick();
	g_pcLp = lp;
	g_pcGm = gm;
	g_pcRegion = region;
	g_pcEye = GaxPos(lp);
	g_pcMe = GaxAABB(lp);
	// un cambio de modo de busqueda o de ID Predict reinicia el cursor y la rotacion
	if (g_pc.prevSpoof != pcSpoofMode || g_pc.prevIdPredict != (pcIdPredict ? 1 : 0)) {
		g_pc.prevSpoof = pcSpoofMode;
		g_pc.prevIdPredict = pcIdPredict ? 1 : 0;
		g_pc.rotIdle = false;
		g_pc.rotWanted = false;
		g_pc.rotConfirmed = false;
		g_pc.delayCount = 0;
		g_pc.sendCount = 0;
		g_pc.lastId = -1;
	}
	PcCheckSent();
	if ((pcStopOnEat && CpUsingItem(lp)) || (pcStopOnClick && PaPauseByClick())) {
		g_pc.stuckSince = AcNow();
		g_pc.fails = 0;
		g_pc.stuckCount = 0;
		g_pc.rotConfirmed = false;
		AcAimPriorityClear(AC_AIM_PISTON_CRYSTAL);
		PcSetStatus(PC_ST_PAUSED);
		return;
	}
	PcRefresh(level);
	PcStuck();
	std::vector<AcEntity> targets = AcCollectTargets(lp, level, pcRange + 8.0f, false);
	PcSetup pre;
	const AcEntity* t = PcSelectTarget(targets, pre);
	if (t) {
		vec3_ti cell{(int)floorf(t->pos.x), (int)floorf(t->pos.y), (int)floorf(t->pos.z)};
		if (g_pc.stillValid && t->rid == g_pc.stillRid && ExSameCell(cell, g_pc.stillCell)) {
			if (g_pc.stillTicks < INT32_MAX) g_pc.stillTicks++;
		} else {
			g_pc.stillTicks = 0;
			g_pc.stillCell = cell;
			g_pc.stillRid = t->rid;
			g_pc.stillValid = true;
		}
		if (!pistonCrystal) {
			// AutoSwitch: se prende solo con el rival quieto y un armado valido
			PcSetup probe;
			if (g_pc.stillTicks >= ImClamp(pcStillTicks, 0, 100) && PcFindSetup(*t, probe)) {
				pistonCrystal = true;
				g_pc.was = true;
				PcReset();
				g_pc.autoEnabled = true;
				PistonCrystalOnNormalTick(lp, level, gm, region);
			}
			return;
		}
		if (g_pc.rotIdle) {
			g_pc.delayCount = 0;
			g_pc.rotActive = false;
		}
		g_pc.rotIdle = true;
		bool attackedFirst = false;
		if (g_pc.active && !g_pc.chainActive) {
			attackedFirst = true;
			PcAttack(*t);
		}
		PcMain(*t, pre);
		if (!attackedFirst) PcAttack(*t);
		if (pcAutoSwitch && g_pc.autoEnabled && !g_pc.placedAny && !PcStillValid(*t)) {
			PcSetup probe;
			if (!PcFindSetup(*t, probe)) {
				pistonCrystal = false;
				g_pc.was = false;
				PcReset();
				return;
			}
		}
	} else if (!pistonCrystal || PcCleanup()) {
		bool autoOff = pcAutoSwitch && g_pc.autoEnabled && pistonCrystal;
		PcReset();
		if (autoOff) {
			pistonCrystal = false;
			g_pc.was = false;
		}
		return;
	} else {
		g_pc.active = false;
		g_pc.chainActive = false;
	}
	PcPacketRot();
	PcPublishMarks();
}

static void CpvpPistonOnNormalTick(LocalPlayer* lp, Level* level, GameMode* gm, BlockSource* region) {
	PistonAuraOnNormalTick(lp, level, gm, region);
	PistonCrystalOnNormalTick(lp, level, gm, region);
}
#else
static void CpvpPistonOnNormalTick(LocalPlayer*, Level*, GameMode*, BlockSource*) {}
#endif

static void RenderPistonCrystal(ImDrawList* dl) {
	ExRenderOverlay(dl, g_pcOverlay, pistonCrystal && (pcRender || pcChainRender), true, blastFillColor, blastLineColor);
}

MS_REGISTER(pistonAura, kPistonAuraItems);
MS_REGISTER(pistonCrystal, kPistonCrystalItems, PistonCrystalStatusText);
