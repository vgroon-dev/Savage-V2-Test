#pragma once
// Offhand, build 158: varios motores para comparar en el juego y un registro
// que explica cada tfail.
//
// Lo que se vio en IDA (1.21.111 arm64) y motiva esto:
//   - El cliente nunca cambia su inventario al mandar la transaccion: la
//     segunda mano local solo se actualiza cuando el servidor manda
//     InventoryContentPacket(119) (LegacyClientNetworkHandler 0x6DD620C,
//     setOffhandSlot por la vtable +640) o MobEquipmentPacket(119) para uno
//     mismo (0x6DD3CD0, setEquippedSlot +1368). Un InventorySlotPacket(119)
//     (0x6DD5488) lo descarta: solo aplica los contenedores 0 (inventario),
//     120 (armadura), 124 (UI) y 125, o el del menu abierto.
//   - LocalPlayer::sendInventoryTransaction (0x6BF3A80) arma el
//     ComplexInventoryTransaction y lo manda por sendComplexInventoryTransaction
//     (vtable +1848, 0x6BF3FE4), que le pide al ItemStackNetManager un "legacy
//     request id" (LocalPlayer+0x9D8). Fuera de una pantalla no hay ninguno:
//     sale con id 0 y sin "legacy item slots", asi que el servidor no manda
//     ItemStackResponse; la unica confirmacion son los paquetes de arriba.
//   - El motor original (b157) tenia un agujero con dos pops seguidos: si el
//     pop llegaba antes que la actualizacion del slot de origen del refill
//     anterior, el pop instantaneo no mandaba nada ("ya hay uno en camino") y
//     el tick esperaba hasta 2 s porque el slot ya se habia vaciado.
//
// Motores (ajuste "Motor"):
//   0 Original: el de la build 157 sin cambios (offhand_gatyo.h).
//   1 Modelo del servidor: sigue la segunda mano del servidor con los pops y
//     los paquetes de arriba; cada pop manda un totem sin mirar la vista
//     local, un pop con un refill en camino cuenta ese refill como gastado, y
//     un refill sin confirmar se reenvia segun la latencia medida.
//   2 Directo: como AutoTotem de Miu, sin esperar confirmacion: reenvia cada
//     "Reenvio" ms mientras el servidor no tenga el totem.
//   3 Doble: el 1, pero cada pop manda dos refills desde dos slots distintos
//     (si el primero se rechaza, el segundo entra; si no, el segundo lo
//     rechaza el servidor).
// Ademas, para cualquier motor: totem en la mano principal mientras el de la
// segunda no esta confirmado (o con vida baja), pausa del AutoHotbar con un
// totem en camino y, como opcion, aplicar los InventorySlot(119) que el
// cliente descarta.

#if defined(__aarch64__)
namespace OhNet {
	enum : uintptr_t {
		HandleInventoryContent = 0x6DD620C,  // LegacyClientNetworkHandler::handle(NetworkIdentifier const&, InventoryContentPacket const&) (slot 0x280)
		HandleInventorySlot = 0x6DD5488,     // LegacyClientNetworkHandler::handle(NetworkIdentifier const&, InventorySlotPacket const&) (slot 0x288)
		HandleMobEquipment = 0x6DD3CD0,      // LegacyClientNetworkHandler::handle(NetworkIdentifier const&, shared_ptr<MobEquipmentPacket> const&) (slot 0x1E0)
		ActorGetLevel = 0xC931FD8,           // Actor::getLevel()
		DescriptorGetItemStack = 0xD3E1DA8,  // NetworkItemStackDescriptor -> ItemStack (registro, isClientSide; resultado por x8)
		ItemStackDestroy = 0x50ACDB0,        // ItemStack::~ItemStack (vtable de ItemStack, slot 0)
		AddExpectedAction = 0xD454710,       // InventoryTransactionManager: push_back a las acciones esperadas
	};
	static const int kPacketContainer = 44;    // InventoryContent / InventorySlot: ContainerID (uint8)
	static const int kSlotPacketSlot = 144;    // InventorySlotPacket: slot
	static const int kSlotPacketItem = 152;    // InventorySlotPacket: NetworkItemStackDescriptor
	static const int kDescriptorImpl = 8;      // NetworkItemStackDescriptor: ItemDescriptor (nullptr = vacio)
	static const int kDescriptorCount = 16;    // NetworkItemStackDescriptor: cantidad (uint16)
	static const int kMobEqRuntimeId = 48;     // MobEquipmentPacket: ActorRuntimeID
	static const int kMobEqContainer = 144;    // MobEquipmentPacket: ContainerID (uint8)
	static const int kActorSetOffhand = 640;   // vtable de Actor: setOffhandSlot(ItemStack const&)
	static const int kLevelItemRegistry = 0x298;  // vtable de Level: lo que el handler le pasa al conversor
	static const int kLevelIsClientSide = 0x9A0;  // vtable de Level: isClientSide()
	static const int kTransactionManager = 0x990; // Player: InventoryTransactionManager
}

enum OhEngine { OH_ENGINE_ORIGINAL = 0, OH_ENGINE_MODEL = 1, OH_ENGINE_DIRECT = 2, OH_ENGINE_DOUBLE = 3 };
enum OhState { OH_EMPTY = 0, OH_TOTEM = 1, OH_SHIELD = 2, OH_OTHER = 3 };
static const char* const kOhStateNames[] = {"vacia", "totem", "escudo", "otro item"};
static const char* const kOhEngineNames[] = {"Original", "Modelo", "Directo", "Doble"};

using OhClock = std::chrono::steady_clock;
using OhTime = OhClock::time_point;

static double OhMsSince(OhTime t) {
	return std::chrono::duration<double, std::milli>(OhClock::now() - t).count();
}

static int OhClassify(void* stack) {
	if (!stack || OffhandFn<bool (*)(void*)>(GatyoInventory::ItemStackIsNull)(stack)) return OH_EMPTY;
	if (OffhandIs(stack, 0)) return OH_TOTEM;
	if (OffhandIs(stack, 1)) return OH_SHIELD;
	return OH_OTHER;
}

// Un refill mandado que el servidor todavia no confirmo.
struct OhFlight {
	int slot = -1;
	int item = 0;             // 0 totem, 1 escudo
	int count = 0;            // cantidad del slot de origen al mandarlo
	OhTime at;
	bool claimedEmpty = false;
	bool resync = false;      // llego un InventoryContent(0) mientras esperaba
};

struct OhModel {
	std::vector<OhFlight> flights;
	bool popSinceReport = false;  // hubo un pop despues del ultimo dato del servidor: alla esta vacia
	bool havePop = false;
	OhTime lastPop;
	int pendingEmpty = 0;         // el servidor la vacio y todavia no llego el pop que lo explica
	OhTime pendingEmptyAt;
	bool haveSend = false;
	OhTime lastSend;
	bool slotUsed[36] = {};
	OhTime slotUsedAt[36];
	int delayTicks = 0;
	bool shieldLatch = false;
	// totem en la mano principal
	bool holdActive = false;
	int holdSlot = -1, holdPrev = -1;
	bool holdConfirmed = false;
	OhTime holdConfirmedAt;
	// muerte
	bool dead = false;
	bool haveDeath = false;
	OhTime lastDeath;
	int aliveTicks = 0;  // ticks seguidos con vida (al entrar al mundo la vida puede leerse 0)
	bool wasEnabled = false;
};
static OhModel g_oh;

struct OhStats {
	int pops = 0, refills = 0, confirmed = 0, timeouts = 0, rejected = 0;
	int deaths = 0, tfails = 0, slot119 = 0, holds = 0;
	double ackAvg = 200.0, ackLast = 0.0;
};
static OhStats g_ohStats;

// Linea de tiempo para los reportes (solo el hilo del juego la toca).
struct OhEvent {
	OhTime at;
	char text[120];
};
static const int kOhRing = 160;
static OhEvent g_ohRing[kOhRing];
static int g_ohRingHead = 0, g_ohRingCount = 0;

static std::mutex g_ohReportMutex;
static std::string g_ohReport;       // ultimo tfail / muerte (lo lee el menu)
static std::string g_ohChatPending;  // aviso para el chat, se muestra en el siguiente tick
static std::atomic<bool> g_ohClearRequested{false};  // "Borrar registro" del menu (se hace en el hilo del juego)

// Foto del estado en cada tick y en cada pop. Al morir, el servidor puede
// vaciar el inventario antes de que llegue la muerte: el reporte usa la ultima
// foto que todavia tenia totems en el inventario.
struct OhSnap {
	OhTime at;
	int server = OH_EMPTY;  // segunda mano segun el modelo
	int invTotems = 0;      // totems en los 36 slots (sin la segunda mano)
	int flights = 0;
	OhTime flightAt;
	int flightSlot = -1;
};
static const int kOhSnaps = 48;
static OhSnap g_ohSnaps[kOhSnaps];
static int g_ohSnapHead = 0, g_ohSnapCount = 0;

std::string GatyoDir();  // gatyo_ui.h

static void OhLog(const char* fmt, ...) __attribute__((format(printf, 1, 2)));
static void OhLog(const char* fmt, ...) {
	OhEvent& e = g_ohRing[g_ohRingHead];
	e.at = OhClock::now();
	va_list ap;
	va_start(ap, fmt);
	vsnprintf(e.text, sizeof(e.text), fmt, ap);
	va_end(ap);
	g_ohRingHead = (g_ohRingHead + 1) % kOhRing;
	if (g_ohRingCount < kOhRing) g_ohRingCount++;
	if (offhandLog) __android_log_print(ANDROID_LOG_INFO, "SavageOffhand", "%s", e.text);
}

static double OhTimeoutMs() {
	return ImClamp(g_ohStats.ackAvg * 2.0 + 60.0, 150.0, 1200.0);
}

// La segunda mano segun el servidor: la vista local, salvo que haya habido un
// pop despues del ultimo paquete que la actualizo.
static int OhServerOffhand(LocalPlayer* lp) {
	return g_oh.popSinceReport ? OH_EMPTY : OhClassify(OffhandCurrent(lp));
}

static int OhCountTotems(void* container) {
	int n = 0;
	for (int i = 0; container && i < kOffhandSlots; i++) {
		if (OffhandIs(OffhandSlotItem(container, i), 0)) n++;
	}
	return n;
}

static void OhSnapshot(LocalPlayer* lp, void* container) {
	if (!offhandLog || !container) return;
	OhSnap& s = g_ohSnaps[g_ohSnapHead];
	s.at = OhClock::now();
	s.server = OhServerOffhand(lp);
	s.invTotems = OhCountTotems(container);
	s.flights = (int)g_oh.flights.size();
	if (s.flights) {
		s.flightAt = g_oh.flights.front().at;
		s.flightSlot = g_oh.flights.front().slot;
	} else {
		s.flightSlot = -1;
	}
	g_ohSnapHead = (g_ohSnapHead + 1) % kOhSnaps;
	if (g_ohSnapCount < kOhSnaps) g_ohSnapCount++;
}

static bool OhSlotInFlight(int slot) {
	for (const OhFlight& f : g_oh.flights) {
		if (f.slot == slot) return true;
	}
	return false;
}

static bool OhSlotRecent(int slot) {
	return slot >= 0 && slot < 36 && g_oh.slotUsed[slot] && OhMsSince(g_oh.slotUsedAt[slot]) < 1200.0;
}

// Slot de origen: primero el inventario (la hotbar queda para la mano y el
// AutoHotbar no se pelea por el mismo totem), evitando los slots con un
// refill en camino o usados hace poco (el servidor puede tenerlos vacios).
static int OhPickSlot(void* container, int item, int avoid) {
	int order[kOffhandSlots];
	int n = 0;
	if (offhandPreferInv) {
		for (int i = 9; i < kOffhandSlots; i++) order[n++] = i;
		for (int i = 0; i < 9; i++) order[n++] = i;
	} else {
		for (int i = 0; i < kOffhandSlots; i++) order[n++] = i;
	}
	int fallback = -1, lastResort = -1;
	for (int k = 0; k < n; k++) {
		int i = order[k];
		if (i == avoid || !OffhandIs(OffhandSlotItem(container, i), item)) continue;
		bool busy = OhSlotInFlight(i) || (g_oh.holdActive && i == g_oh.holdSlot);
		if (!busy && !OhSlotRecent(i)) return i;
		if (!busy && fallback < 0) fallback = i;
		if (lastResort < 0) lastResort = i;
	}
	return fallback >= 0 ? fallback : lastResort;
}

static void OhRecordFlight(void* container, int slot, int item, bool claimedEmpty) {
	OhFlight f;
	f.slot = slot;
	f.item = item;
	f.count = OffhandCount(OffhandSlotItem(container, slot));
	f.at = OhClock::now();
	f.claimedEmpty = claimedEmpty;
	if (g_oh.flights.size() >= 6) g_oh.flights.erase(g_oh.flights.begin());
	g_oh.flights.push_back(f);
	g_oh.slotUsed[slot] = true;
	g_oh.slotUsedAt[slot] = f.at;
	g_oh.lastSend = f.at;
	g_oh.haveSend = true;
	g_ohStats.refills++;
}

// Manda un refill. `why` va al registro.
static bool OhSend(LocalPlayer* lp, void* container, int item, const char* why, int avoid = -1) {
	int slot = OhPickSlot(container, item, avoid);
	if (slot < 0) {
		OhLog("no hay %s para mandar (%s)", item == 1 ? "escudo" : "totem", why);
		return false;
	}
	// tras un pop el servidor ya la tiene vacia aunque aca se vea el totem roto
	bool claimEmpty = g_oh.popSinceReport;
	int declared = claimEmpty ? OH_EMPTY : OhClassify(OffhandCurrent(lp));
	OffhandSwap(lp, container, slot, claimEmpty);
	OhRecordFlight(container, slot, item, claimEmpty);
	if (g_oh.havePop && OhMsSince(g_oh.lastPop) < 5000.0)
		OhLog("refill %s <- slot %d (%s, mano2 declarada %s, %.0f ms tras el pop)", item == 1 ? "escudo" : "totem",
			slot + 1, why, kOhStateNames[declared], OhMsSince(g_oh.lastPop));
	else
		OhLog("refill %s <- slot %d (%s, mano2 declarada %s)", item == 1 ? "escudo" : "totem", slot + 1, why, kOhStateNames[declared]);
	return true;
}

// El motor original manda por su cuenta: se anota para el registro.
static void OhNoteLegacySend(LocalPlayer* lp, int slot, int item, bool claimedEmpty, const char* why) {
	void* container = OffhandContainer(lp);
	if (!container || slot < 0) return;
	OhRecordFlight(container, slot, item, claimedEmpty);
	OhLog("refill %s <- slot %d (original, %s, mano2 declarada %s)", item == 1 ? "escudo" : "totem", slot + 1, why,
		claimedEmpty ? "vacia" : kOhStateNames[OhClassify(OffhandCurrent(lp))]);
}

// Confirmaciones y vencimientos de los refills en camino.
static void OhModelTick(LocalPlayer* lp, void* container) {
	if (g_oh.pendingEmpty > 0 && OhMsSince(g_oh.pendingEmptyAt) > 300.0) g_oh.pendingEmpty = 0;
	for (size_t i = 0; i < g_oh.flights.size();) {
		OhFlight& f = g_oh.flights[i];
		void* src = OffhandSlotItem(container, f.slot);
		bool moved = !OffhandIs(src, f.item) || OffhandCount(src) < f.count;
		double age = OhMsSince(f.at);
		if (moved) {
			// el servidor aplico el cambio: la segunda mano tiene lo que se mando
			g_ohStats.confirmed++;
			g_ohStats.ackLast = age;
			g_ohStats.ackAvg = ImClamp(g_ohStats.ackAvg * 0.7 + age * 0.3, 30.0, 1500.0);
			g_oh.popSinceReport = false;
			OhLog("confirmado slot %d en %.0f ms", f.slot + 1, age);
			g_oh.flights.erase(g_oh.flights.begin() + i);
			continue;
		}
		if (age > OhTimeoutMs()) {
			if (f.resync) g_ohStats.rejected++;
			else g_ohStats.timeouts++;
			OhLog("%s: slot %d sigue con el item tras %.0f ms", f.resync ? "rechazado (hubo resync)" : "sin respuesta", f.slot + 1, age);
			g_oh.flights.erase(g_oh.flights.begin() + i);
			continue;
		}
		i++;
	}
}

// Item que va en la segunda mano (0 totem, 1 escudo).
static int OhWant(LocalPlayer* lp, void* container, int serverOff) {
	if (!offhandSmart) return offhandItem;
	// despues de un pop siempre totem: la vida quedo en 1
	if (g_oh.havePop && OhMsSince(g_oh.lastPop) < 3000.0) {
		g_oh.shieldLatch = false;
		return 0;
	}
	float health = (float)lp->getHealth();
	if (health >= offhandSwapShield) g_oh.shieldLatch = true;
	if (health <= offhandSwapTotem) g_oh.shieldLatch = false;
	if (g_oh.shieldLatch && (!offhandSurroundOnly || OffhandSurrounded(lp)) &&
		(serverOff == OH_SHIELD || OffhandFindSlot(container, 1) >= 0))
		return 1;
	return 0;
}

// ---------------------------------------------------------------------------
// Totem en la mano principal: el servidor tambien salva con un totem en la
// mano, y el cambio de slot (MobEquipment) no pasa por la validacion de
// inventario. Mientras el refill de la segunda no esta confirmado, el segundo
// golpe letal se lo come la mano.
// ---------------------------------------------------------------------------
static int OhHotbarTotem(void* container) {
	int fallback = -1;
	for (int i = 0; i < kAcHotbarSlots; i++) {
		if (!OffhandIs(OffhandSlotItem(container, i), 0)) continue;
		if (!OhSlotInFlight(i)) return i;
		if (fallback < 0) fallback = i;
	}
	return fallback;
}

static void OhHoldStart(LocalPlayer* lp, void* container, const char* why) {
	if (g_oh.holdActive) {
		g_oh.holdConfirmed = false;  // otro pop: espera de nuevo la confirmacion
		return;
	}
	int slot = OhHotbarTotem(container);
	if (slot < 0) {
		OhLog("mano: no hay totem en la hotbar (%s)", why);
		return;
	}
	int prev = AcClientSlot(lp);
	if (prev != slot) {
		AcWriteClientSlot(lp, slot);
		AcSendMobEquipment(lp, (void*)CI, slot);
		g_acSlots.server = slot;
	}
	g_oh.holdActive = true;
	g_oh.holdSlot = slot;
	g_oh.holdPrev = prev;
	g_oh.holdConfirmed = false;
	g_ohStats.holds++;
	OhLog("mano: totem del slot %d (%s, antes slot %d)", slot + 1, why, prev + 1);
}

static void OhHoldEnd(LocalPlayer* lp, const char* why) {
	if (!g_oh.holdActive) return;
	g_oh.holdActive = false;
	int prev = g_oh.holdPrev;
	if (lp && AcClientSlot(lp) == g_oh.holdSlot && prev >= 0 && prev < kAcHotbarSlots && prev != g_oh.holdSlot) {
		AcWriteClientSlot(lp, prev);
		AcSendMobEquipment(lp, (void*)CI, prev);
		g_acSlots.server = prev;
	}
	OhLog("mano: vuelve al slot %d (%s)", prev + 1, why);
}

static bool OhLowHealth(LocalPlayer* lp, float margin) {
	if (offhandMainhand != 2) return false;
	int hp = lp->getHealth();
	return hp > 0 && hp <= offhandMainhandHp + margin;
}

static void OhMainhandTick(LocalPlayer* lp, void* container) {
	if (offhandMainhand == 0) {
		OhHoldEnd(lp, "apagado");
		return;
	}
	if (!g_oh.holdActive) {
		if (OhLowHealth(lp, 0.0f)) OhHoldStart(lp, container, "vida baja");
		return;
	}
	// el jugador (o un aura con cambio fijo) eligio otro slot: no se pelea
	if (AcClientSlot(lp) != g_oh.holdSlot) {
		g_oh.holdActive = false;
		OhLog("mano: se cambio de slot, se suelta");
		return;
	}
	// el de la mano se gasto (pop con la segunda vacia): otro si queda
	if (!OffhandIs(OffhandSlotItem(container, g_oh.holdSlot), 0)) {
		int prev = g_oh.holdPrev;
		g_oh.holdActive = false;
		OhHoldStart(lp, container, "se gasto el de la mano");
		if (g_oh.holdActive) g_oh.holdPrev = prev;
		return;
	}
	bool ready = OhServerOffhand(lp) == OH_TOTEM && g_oh.flights.empty();
	if (!ready) {
		g_oh.holdConfirmed = false;
		return;
	}
	if (!g_oh.holdConfirmed) {
		g_oh.holdConfirmed = true;
		g_oh.holdConfirmedAt = OhClock::now();
	}
	if (OhLowHealth(lp, 2.0f)) return;  // sigue con vida baja (con margen para no ir y volver)
	if (OhMsSince(g_oh.holdConfirmedAt) >= offhandMainhandHold) OhHoldEnd(lp, "segunda mano lista");
}

// ---------------------------------------------------------------------------
// Datos del servidor sobre la segunda mano
// ---------------------------------------------------------------------------
static void OhOnOffhandReport(LocalPlayer* lp, int before, const char* source) {
	int now = OhClassify(OffhandCurrent(lp));
	bool afterPop = g_oh.popSinceReport;
	g_oh.popSinceReport = false;
	OhLog("srv mano2 %s -> %s (%s)", kOhStateNames[before], kOhStateNames[now], source);
	if (now != OH_EMPTY || before == OH_EMPTY) return;
	// se vacio: si no lo explica un pop recien llegado ni hay un refill en
	// camino, es un pop cuyo ActorEvent todavia no llego (o que no llega)
	bool explainedByPop = afterPop && g_oh.havePop && OhMsSince(g_oh.lastPop) <= 300.0;
	if (explainedByPop || !g_oh.flights.empty()) return;
	g_oh.pendingEmpty++;
	g_oh.pendingEmptyAt = OhClock::now();
	if (offhandEngine == OH_ENGINE_ORIGINAL) return;
	if (void* container = OffhandContainer(lp)) OhSend(lp, container, 0, "se vacio");
}

// Aplica un InventorySlotPacket(119) como lo haria InventoryContent: accion
// esperada en el InventoryTransactionManager y setOffhandSlot.
struct OhItemBuf {
	alignas(16) uint8_t b[0xC0];  // ItemStack = 0x98
};

static void OhApplyOffhandDescriptor(LocalPlayer* lp, char* descriptor) {
	void* level = OffhandFn<void* (*)(void*)>(OhNet::ActorGetLevel)(lp);
	if (!level) return;
	void** lvt = *(void***)level;
	void* registry = ((void* (*)(void*))lvt[OhNet::kLevelItemRegistry / 8])(level);
	bool clientSide = ((bool (*)(void*))lvt[OhNet::kLevelIsClientSide / 8])(level);
	OhItemBuf item = OffhandFn<OhItemBuf (*)(void*, void*, bool)>(OhNet::DescriptorGetItemStack)(descriptor, registry, clientSide);
	void* current = OffhandCurrent(lp);
	if (!current || OffhandFn<bool (*)(void*)>(GatyoInventory::ItemStackIsNull)(current))
		current = (void*)(OffhandBase() + GatyoInventory::ItemStackEmpty);
	alignas(16) uint8_t action[GatyoInventory::kActionSize];
	OffhandBuildAction(action, GatyoInventory::kContainerOffhand, 0, current, item.b);
	OffhandFn<void (*)(void*, void*)>(OhNet::AddExpectedAction)((char*)lp + OhNet::kTransactionManager, action);
	OffhandFn<void (*)(void*)>(GatyoInventory::InventoryActionDestroy)(action);
	((void (*)(void*, void*))(*(void***)lp)[OhNet::kActorSetOffhand / 8])(lp, item.b);
	OffhandFn<void (*)(void*)>(OhNet::ItemStackDestroy)(item.b);
}

static bool OhTracking() {
	return !panic && offhand && localPlayer;
}

void (*old_OhHandleInventoryContent)(void* handler, void* source, void* packet);
void OhHandleInventoryContent(void* handler, void* source, void* packet) {
	bool track = packet && OhTracking();
	uint8_t container = track ? *(uint8_t*)((char*)packet + OhNet::kPacketContainer) : 0;
	int before = track && container == GatyoInventory::kContainerOffhand ? OhClassify(OffhandCurrent(localPlayer)) : OH_EMPTY;
	old_OhHandleInventoryContent(handler, source, packet);
	if (!track || !localPlayer) return;
	if (container == GatyoInventory::kContainerOffhand) {
		OhOnOffhandReport(localPlayer, before, "InventoryContent");
	} else if (container == GatyoInventory::kContainerInventory) {
		for (OhFlight& f : g_oh.flights) f.resync = true;
		OhLog("srv inventario completo (resync)");
	}
}

void (*old_OhHandleInventorySlot)(void* handler, void* source, void* packet);
void OhHandleInventorySlot(void* handler, void* source, void* packet) {
	bool track = packet && OhTracking();
	uint8_t container = track ? *(uint8_t*)((char*)packet + OhNet::kPacketContainer) : 0;
	uint32_t slot = track ? *(uint32_t*)((char*)packet + OhNet::kSlotPacketSlot) : 0;
	int before = track && container == GatyoInventory::kContainerOffhand ? OhClassify(OffhandCurrent(localPlayer)) : OH_EMPTY;
	old_OhHandleInventorySlot(handler, source, packet);
	if (!track || !localPlayer) return;
	if (container == GatyoInventory::kContainerOffhand) {
		char* descriptor = (char*)packet + OhNet::kSlotPacketItem;
		bool hasItem = *(void**)(descriptor + OhNet::kDescriptorImpl) && *(uint16_t*)(descriptor + OhNet::kDescriptorCount) > 0;
		g_ohStats.slot119++;
		OhLog("srv InventorySlot(119) %s: el cliente lo descarta%s", hasItem ? "con item" : "vacio",
			offhandFixSlot119 ? ", Savage lo aplica" : "");
		if (offhandFixSlot119) {
			OhApplyOffhandDescriptor(localPlayer, descriptor);
			OhOnOffhandReport(localPlayer, before, "InventorySlot 119");
		}
		return;
	}
	if (container == GatyoInventory::kContainerInventory && slot < (uint32_t)kOffhandSlots && OhSlotInFlight((int)slot)) {
		void* container0 = OffhandContainer(localPlayer);
		void* stack = container0 ? OffhandSlotItem(container0, (int)slot) : nullptr;
		OhLog("srv slot %u -> %s", slot + 1, kOhStateNames[OhClassify(stack)]);
	}
}

void (*old_OhHandleMobEquipment)(void* handler, void* source, void** packetRef);
void OhHandleMobEquipment(void* handler, void* source, void** packetRef) {
	char* packet = packetRef && OhTracking() ? (char*)packetRef[0] : nullptr;
	bool mine = packet && *(uint8_t*)(packet + OhNet::kMobEqContainer) == GatyoInventory::kContainerOffhand &&
		*(uint64_t*)(packet + OhNet::kMobEqRuntimeId) == AcRuntimeId((Actor*)localPlayer);
	int before = mine ? OhClassify(OffhandCurrent(localPlayer)) : OH_EMPTY;
	old_OhHandleMobEquipment(handler, source, packetRef);
	if (mine && localPlayer) OhOnOffhandReport(localPlayer, before, "MobEquipment");
}

void OffhandInstallHooks() {
	A64HookFunction((void*)getAbsoluteAddress(MineLib, OhNet::HandleInventoryContent), (void*)OhHandleInventoryContent, (void**)&old_OhHandleInventoryContent);
	A64HookFunction((void*)getAbsoluteAddress(MineLib, OhNet::HandleInventorySlot), (void*)OhHandleInventorySlot, (void**)&old_OhHandleInventorySlot);
	A64HookFunction((void*)getAbsoluteAddress(MineLib, OhNet::HandleMobEquipment), (void*)OhHandleMobEquipment, (void**)&old_OhHandleMobEquipment);
}

// ---------------------------------------------------------------------------
// Pops, muertes y el tick
// ---------------------------------------------------------------------------
static void OhResetModel() {
	OhModel fresh;
	fresh.wasEnabled = g_oh.wasEnabled;
	fresh.haveDeath = g_oh.haveDeath;
	fresh.lastDeath = g_oh.lastDeath;
	fresh.dead = g_oh.dead;
	g_oh = fresh;
}

static void OffhandReset() {
	OhLegacyReset();
	OhResetModel();
}

// Desde el hook de ActorEvent (popcounter_gatyo.h), despues del handler del
// juego, con TALISMAN_ACTIVATE de uno mismo.
void OffhandOnSelfPop(LocalPlayer* lp) {
	if (!offhand || panic || !lp) return;
	g_ohStats.pops++;
	double sincePrev = g_oh.havePop ? OhMsSince(g_oh.lastPop) : -1.0;
	bool explained = g_oh.pendingEmpty > 0 && OhMsSince(g_oh.pendingEmptyAt) <= 300.0;
	if (explained) g_oh.pendingEmpty--;
	size_t spent = 0;
	if (!explained) {
		// hubo un totem que gastar: los refills mandados antes ya habian entrado
		spent = g_oh.flights.size();
		g_oh.flights.clear();
	}
	g_oh.popSinceReport = true;
	g_oh.lastPop = OhClock::now();
	g_oh.havePop = true;
	char extra[64] = "";
	if (sincePrev >= 0.0 && sincePrev < 5000.0) snprintf(extra, sizeof(extra), ", %.0f ms despues del anterior", sincePrev);
	OhLog("POP #%d%s%s%s", g_ohStats.pops, explained ? " (ya se habia visto vacia)" : "",
		spent ? " (gasto el refill en camino)" : "", extra);
	void* container = OffhandContainer(lp);
	if (offhandEngine == OH_ENGINE_ORIGINAL) {
		OhLegacyOnSelfPop(lp);
	} else if (container && g_oh.flights.empty()) {
		bool sent = OhSend(lp, container, 0, "pop");
		if (sent && offhandEngine == OH_ENGINE_DOUBLE) OhSend(lp, container, 0, "pop, segundo", g_oh.flights.back().slot);
	}
	if (container && offhandMainhand > 0) OhHoldStart(lp, container, "pop");
	OhSnapshot(lp, container);
}

// Muerte propia (ActorEvent DEATH o la vida en 0): si habia totems, es un
// tfail y se arma el reporte con la linea de tiempo de los ultimos segundos.
void OffhandOnSelfDeath(LocalPlayer* lp, const char* how) {
	if (!offhand || panic || !lp) return;
	if (g_oh.aliveTicks < 20) return;  // recien entrado al mundo o reapareciendo
	if (g_oh.haveDeath && OhMsSince(g_oh.lastDeath) < 3000.0) return;
	OhTime now = OhClock::now();
	g_oh.haveDeath = true;
	g_oh.lastDeath = now;
	g_ohStats.deaths++;
	void* container = OffhandContainer(lp);
	int local = OhClassify(OffhandCurrent(lp));
	// estado justo antes: el de ahora si el inventario sigue ahi; si no, la
	// ultima foto (de hasta 1.5 s) que todavia tenia totems
	OhSnap state;
	state.at = now;
	state.server = OhServerOffhand(lp);
	state.invTotems = OhCountTotems(container);
	state.flights = (int)g_oh.flights.size();
	if (state.flights) {
		state.flightAt = g_oh.flights.front().at;
		state.flightSlot = g_oh.flights.front().slot;
	}
	bool fromSnap = false;
	if (state.invTotems == 0) {
		for (int k = 1; k <= g_ohSnapCount; k++) {
			const OhSnap& sn = g_ohSnaps[(g_ohSnapHead - k + kOhSnaps) % kOhSnaps];
			if (std::chrono::duration<double, std::milli>(now - sn.at).count() > 1500.0) break;
			if (sn.invTotems > 0) {
				state = sn;
				fromSnap = true;
				break;
			}
		}
	}
	int invTotems = state.invTotems;
	int server = state.server;
	bool hadTotems = invTotems > 0;

	char cause[200];
	if (!hadTotems) {
		snprintf(cause, sizeof(cause), "sin totems de repuesto en el inventario");
	} else if (state.flights > 0) {
		snprintf(cause, sizeof(cause), "EN CAMINO: el refill del slot %d salio %.0f ms antes de morir y el servidor tarda ~%.0f ms en confirmar",
			state.flightSlot + 1, std::chrono::duration<double, std::milli>(now - state.flightAt).count(), g_ohStats.ackAvg);
	} else if (server == OH_EMPTY) {
		snprintf(cause, sizeof(cause), "NO ENVIADO: la segunda mano estaba vacia y no habia ningun refill en camino");
	} else if (server != OH_TOTEM) {
		snprintf(cause, sizeof(cause), "OTRO ITEM: en la segunda mano habia %s", kOhStateNames[server]);
	} else {
		snprintf(cause, sizeof(cause), "DESINCRONIZADO: el cliente veia un totem en la segunda mano");
	}
	if (hadTotems) g_ohStats.tfails++;

	std::string report;
	char line[240];
	time_t wall = time(nullptr);
	struct tm tmv;
	localtime_r(&wall, &tmv);
	snprintf(line, sizeof(line), "[%04d-%02d-%02d %02d:%02d:%02d] %s #%d (motor %s, %s)\n", tmv.tm_year + 1900, tmv.tm_mon + 1,
		tmv.tm_mday, tmv.tm_hour, tmv.tm_min, tmv.tm_sec, hadTotems ? "TFAIL" : "Muerte", hadTotems ? g_ohStats.tfails : g_ohStats.deaths,
		kOhEngineNames[ImClamp(offhandEngine, 0, 3)], how);
	report += line;
	report += cause;
	report += "\n";
	snprintf(line, sizeof(line), "totems en inventario %d, mano2 local %s, mano2 servidor %s, confirma en ~%.0f ms (ultimo %.0f)%s\n",
		invTotems, kOhStateNames[local], kOhStateNames[server], g_ohStats.ackAvg, g_ohStats.ackLast,
		fromSnap ? std::string(", estado de hace " + std::to_string((int)std::chrono::duration<double, std::milli>(now - state.at).count()) + " ms (el inventario ya estaba vacio)").c_str() : "");
	report += line;
	if (g_oh.havePop) {
		snprintf(line, sizeof(line), "ultimo pop hace %.0f ms\n", std::chrono::duration<double, std::milli>(now - g_oh.lastPop).count());
		report += line;
	}
	for (int k = g_ohRingCount; k > 0; k--) {
		const OhEvent& e = g_ohRing[(g_ohRingHead - k + kOhRing) % kOhRing];
		double ago = std::chrono::duration<double, std::milli>(now - e.at).count();
		if (ago > 4000.0) continue;
		snprintf(line, sizeof(line), "  -%5.0f ms  %s\n", ago, e.text);
		report += line;
	}
	OhLog("MUERTE (%s): %s", how, cause);
	{
		std::lock_guard<std::mutex> lock(g_ohReportMutex);
		g_ohReport = report;
	}
	if (offhandLog) {
		__android_log_print(ANDROID_LOG_WARN, "SavageOffhand", "%s", report.c_str());
		std::string path = GatyoDir() + "/offhand_tfails.txt";
		if (FILE* f = fopen(path.c_str(), "a")) {
			fputs(report.c_str(), f);
			fputs("\n", f);
			fclose(f);
		}
		if (offhandLogChat && hadTotems) g_ohChatPending = std::string("§c[Offhand] tfail: §f") + cause;
	}
	// lo que estaba en camino ya no sirve: al reaparecer se empieza de cero
	OhHoldEnd(nullptr, "muerte");
	bool wasEnabled = g_oh.wasEnabled;
	OhResetModel();
	g_oh.wasEnabled = wasEnabled;
}

// Motores 1-3, desde el tick.
static void OhEngineTick(LocalPlayer* lp, void* container) {
	int server = OhServerOffhand(lp);
	int want = OhWant(lp, container, server);
	if (server == (want == 1 ? OH_SHIELD : OH_TOTEM)) {
		g_oh.delayTicks = 0;
		return;
	}
	if (offhandEngine == OH_ENGINE_DIRECT) {
		if (g_oh.haveSend && OhMsSince(g_oh.lastSend) < offhandRetryMs) return;
		OhSend(lp, container, want, g_oh.flights.empty() ? "tick" : "reenvio");
		return;
	}
	if (!g_oh.flights.empty()) return;  // esperando la confirmacion o el vencimiento
	// la demora es para los cambios normales; tras un pop no se espera
	if (!g_oh.popSinceReport && g_oh.delayTicks < offhandDelay) {
		g_oh.delayTicks++;
		return;
	}
	g_oh.delayTicks = 0;
	OhSend(lp, container, want, g_oh.haveSend && OhMsSince(g_oh.lastSend) < 2000.0 ? "reintento" : "tick");
}

static void OffhandOnNormalTick(LocalPlayer* lp) {
	if (!offhand || panic) {
		if (g_oh.holdActive) OhHoldEnd(lp, "apagado");
		if (g_oh.wasEnabled) OffhandReset();
		g_oh.wasEnabled = false;
		return;
	}
	if (!g_oh.wasEnabled) {
		OffhandReset();
		g_oh.wasEnabled = true;
	}
	if (g_ohClearRequested.exchange(false)) {
		g_ohStats = OhStats();
		g_ohRingCount = g_ohRingHead = 0;
		g_ohSnapCount = g_ohSnapHead = 0;
		std::lock_guard<std::mutex> lock(g_ohReportMutex);
		g_ohReport.clear();
	}
	if (!g_ohChatPending.empty()) {
		lp->displayClientMessage(g_ohChatPending, "");
		g_ohChatPending.clear();
	}
	if (lp->getHealth() <= 0) {
		if (!g_oh.dead) OffhandOnSelfDeath(lp, "vida en 0");
		g_oh.dead = true;
		g_oh.aliveTicks = 0;
		return;
	}
	g_oh.dead = false;
	if (g_oh.aliveTicks < 1000) g_oh.aliveTicks++;
	void* container = OffhandContainer(lp);
	if (!container) return;
	OhModelTick(lp, container);
	if (offhandEngine == OH_ENGINE_ORIGINAL) OhLegacyOnNormalTick(lp);
	else OhEngineTick(lp, container);
	OhMainhandTick(lp, container);
	OhSnapshot(lp, container);
}

static bool OffhandInventoryBusy() {
	if (!offhand || !offhandLockOthers || panic) return false;
	if (!g_oh.flights.empty() || g_oh.popSinceReport) return true;
	return g_oh.havePop && OhMsSince(g_oh.lastPop) < 600.0;
}

// Lo llama el menu: se borra en el siguiente tick, desde el hilo del juego.
static void OffhandClearStats() {
	g_ohClearRequested = true;
	std::lock_guard<std::mutex> lock(g_ohReportMutex);
	g_ohReport.clear();
}

static std::string OffhandLastReport() {
	std::lock_guard<std::mutex> lock(g_ohReportMutex);
	return g_ohReport;
}

static std::string OffhandStatus() {
	char buf[256];
	snprintf(buf, sizeof(buf),
		MsText("Pops %d · refills %d · confirmados %d · sin respuesta %d · rechazados %d · confirma en ~%.0f ms · tfails %d/%d muertes"
		       "|Pops %d · refills %d · confirmed %d · no answer %d · rejected %d · confirms in ~%.0f ms · tfails %d/%d deaths"),
		g_ohStats.pops, g_ohStats.refills, g_ohStats.confirmed, g_ohStats.timeouts, g_ohStats.rejected, g_ohStats.ackAvg,
		g_ohStats.tfails, g_ohStats.deaths);
	std::string s = buf;
	if (g_ohStats.slot119 > 0) {
		snprintf(buf, sizeof(buf), MsText("\nInventorySlot(119) descartados por el cliente: %d|\nInventorySlot(119) dropped by the client: %d"),
			g_ohStats.slot119);
		s += buf;
	}
	return s;
}
#else
static void OffhandReset() {}
static void OffhandOnNormalTick(LocalPlayer*) {}
void OffhandOnSelfPop(LocalPlayer*) {}
void OffhandOnSelfDeath(LocalPlayer*, const char*) {}
void OffhandInstallHooks() {}
static bool OffhandInventoryBusy() { return false; }
static void OffhandClearStats() {}
static std::string OffhandLastReport() { return ""; }
static std::string OffhandStatus() { return ""; }
#endif

// Ajustes nuevos del modulo (se dibujan debajo de los de siempre, ver
// DrawOffhandSettings y el ClickGUI) y se guardan solos con la config.
static bool OhShowDirect() { return offhandEngine == 2; }
static bool OhShowMainhand() { return offhandMainhand > 0; }
static bool OhShowMainhandHp() { return offhandMainhand == 2; }
static bool OhShowLog() { return offhandLog; }

static const MsItem kOffhandItems[] = {
	MsLabel("Motor|Engine"),
	MsEnum("offhandEngine", &offhandEngine,
		"Original (b157)|Original (b157);Modelo del servidor|Server model;Directo|Direct;Doble|Double", "Motor|Engine",
		"Original: el de la build 157. Modelo: sigue la segunda mano del servidor y manda un tótem en cada pop aunque la vista local no lo vea. "
		"Directo: reenvía sin esperar confirmación. Doble: como Modelo, pero cada pop manda dos desde slots distintos."
		"|Original: the build 157 one. Model: tracks the server's offhand and sends a totem on every pop even if the local view doesn't show it. "
		"Direct: resends without waiting for confirmation. Double: like Model, but every pop sends two from different slots."),
	MsInt("offhandRetryMs", &offhandRetryMs, 50, 500, "Reenvío|Resend",
		"Cada cuánto vuelve a mandar el tótem mientras el servidor no lo confirma.|How often it sends the totem again while the server hasn't confirmed it.",
		OhShowDirect, "%d ms"),
	MsBool("offhandPreferInv", &offhandPreferInv, "Sacar del inventario primero|Take from inventory first",
		"Usa los tótems del inventario antes que los de la hotbar; los de la hotbar quedan para la mano.|Uses inventory totems before hotbar ones; hotbar totems stay for the main hand."),
	MsBool("offhandLockOthers", &offhandLockOthers, "Pausar AutoHotbar|Pause AutoHotbar",
		"AutoHotbar no mueve nada mientras va un tótem en camino.|AutoHotbar moves nothing while a totem is on its way."),
	MsLabel("Tótem en la mano|Main hand totem"),
	MsEnum("offhandMainhand", &offhandMainhand, "Apagado|Off;Al popear|On pop;Al popear y con vida baja|On pop and low health",
		"Tótem en la mano|Main hand totem",
		"Pone un tótem de la hotbar en la mano mientras el de la segunda no está confirmado, para aguantar el segundo golpe.|Holds a hotbar totem while the offhand one isn't confirmed, to survive the second hit."),
	MsFloat("offhandMainhandHp", &offhandMainhandHp, 1.0f, 20.0f, "%.0f", "Vida baja|Low health",
		"Con esta vida o menos lo tiene en la mano todo el tiempo.|At or below this health it keeps it in hand all the time.", OhShowMainhandHp),
	MsInt("offhandMainhandHold", &offhandMainhandHold, 0, 2000, "Mantener|Keep",
		"Cuánto sigue en la mano después de que el servidor confirma el de la segunda.|How long it stays in hand after the server confirms the offhand one.",
		OhShowMainhand, "%d ms"),
	MsLabel("Diagnóstico|Diagnostics"),
	MsBool("offhandLog", &offhandLog, "Registro de tfails|Tfail log",
		"Al morir con tótems guarda qué pasó en Savage/offhand_tfails.txt y en logcat (SavageOffhand).|When you die with totems it saves what happened to Savage/offhand_tfails.txt and logcat (SavageOffhand)."),
	MsBool("offhandLogChat", &offhandLogChat, "Avisar en el chat|Notify in chat", nullptr, OhShowLog),
	MsBool("offhandFixSlot119", &offhandFixSlot119, "Aplicar InventorySlot 119|Apply InventorySlot 119",
		"El cliente descarta los InventorySlot de la segunda mano. Si el estado de arriba cuenta alguno, prendelo: Savage los aplica.|The client drops offhand InventorySlot packets. If the status above counts any, turn this on: Savage applies them."),
};
MS_REGISTER(offhand, kOffhandItems, OffhandStatus);
