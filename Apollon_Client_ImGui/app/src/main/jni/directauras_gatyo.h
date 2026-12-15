#pragma once
// Motores "directos", portados con fidelidad del cliente de referencia:
//
//   AnchorAura (Motor Directo)  sin calculo de dano: el rival mas cercano
//       dentro de Place Range (o vos con Self Test), la primera de 6 celdas
//       fijas alrededor de su cabeza que se pueda construir, y en el MISMO
//       tick tres paquetes ItemUseTransaction: el anchor contra un vecino,
//       un clic con glowstone (cara 0) y un clic con el anchor (cara 0). El
//       servidor los procesa en orden: coloca, carga y explota. El cliente no
//       predice nada (por eso se arman a mano y no por buildBlock). Despues
//       espera Place Delay ticks.
//   AutoSand / AutoAnvil (Modo Rival)  arena o yunques sobre la cabeza del
//       rival mas cercano (cabeza, arriba de la cabeza y los cuatro costados de
//       la cabeza), por GameMode::buildBlock como cualquier bloque. Pause no
//       gasta si ya tiene uno encima; Support completa un pilar de obsidiana al
//       costado (x+1) cuando el pilar ya tiene algun bloque, igual que el
//       original; Bed pone un segundo bloque en x+1; Once apaga el modulo.
//
// Todos se pausan mientras usas un item (getItemUseDuration > 0) y 2 ticks
// mientras PacketMine esta rompiendo un bloque. El cambio de slot es el del
// original: escribir el slot elegido del cliente (sin MobEquipment); Silent
// vuelve al slot de antes al terminar.
//
// Offsets (1.21.111 arm64, IDA):
//   ItemUseInventoryTransaction: 224 bytes, vtable 0x103EDDE8, armada como en
//     GameMode::buildBlock (0xCCC22A4) y GameMode::useItem (0xCCC40C8):
//     +8 tipo 2, +48 1.0f, +80 accion (0 clic a bloque, 1 clic al aire),
//     +84 trigger (1 PlayerInput), +88 BlockPos, +100 runtime ID del bloque
//     (Block + 0x12C, 0xD52CEF4), +104 cara, +108 slot, +112 descriptor del
//     item (0xCCD0F5C lo llena desde un ItemStack), +192 posicion del
//     jugador, +204 punto del clic relativo al bloque. Se envia con
//     LocalPlayer::sendInventoryTransaction (vtable +1848), con el mismo
//     chequeo previo 0xC93BAE8.
//   Player::getItemUseDuration: 0xCE0AF1C (vtable de LocalPlayer, slot 151):
//     el componente de duracion de uso (0 sin item en uso).
//   BlockType::canBeBuiltOver(Block const&, BlockSource&, BlockPos const&):
//     vtable slot 98 (TopSnowBlock y LightBlock la sobreescriben).

// ---------------------------------------------------------------------------
// Ajustes
// ---------------------------------------------------------------------------
int aaEngine = 0;                     // AnchorAura: 0 Calculado, 1 Directo
float aadPlaceRange = 5.0f;
int aadPlaceDelay = 10;
bool aadSelfTest = false;
int aadSwitch = 2;                    // None, Switch, Silent
bool aadRender = false;
float aadLineOpacity = 150.0f, aadFillOpacity = 64.0f;
float aadColor[4] = {1.0f, 0.0f, 1.0f, 1.0f};

int anvMode = 0;                      // AutoAnvil: 0 Propio (hoyo), 1 Rival

int sndRange = 6, sndSwitch = 1, sndDelay = 0;
bool sndPause = true, sndSupport = false, sndBed = false, sndOnce = false;
int anvtRange = 6, anvtSwitch = 1, anvtDelay = 0;
bool anvtPause = true, anvtSupport = false, anvtBed = false, anvtOnce = false;

static bool AaCalcEngine() { return aaEngine == 0; }
static bool AaDirectEngine() { return aaEngine == 1; }
static bool AadShowRender() { return aaEngine == 1 && aadRender; }
static bool AnvSelfMode() { return anvMode == 0; }
static bool AnvTargetMode() { return anvMode == 1; }

// Las tablas de AnchorAura y AutoAnvil (autoanchor_gatyo.h, cpvp_utility_gatyo.h)
// suman estos ajustes con su visibilidad.
#define GATYO_AAD_ITEMS \
	MsLabel("Colocación|Place", AaDirectEngine), \
	MsFloat("aadPlaceRange", &aadPlaceRange, 1.0f, 10.0f, "%.1f", "Alcance de colocación|Place Range", "Alcance máximo de colocación.|Maximum placement range.", AaDirectEngine), \
	MsInt("aadPlaceDelay", &aadPlaceDelay, 0, 40, "Espera|Place Delay", "Ticks entre colocaciones.|Ticks between placements.", AaDirectEngine), \
	MsBool("aadSelfTest", &aadSelfTest, "Probar en vos|Self Test", "Lo hace sobre vos para probar.|Test on yourself.", AaDirectEngine), \
	MsLabel("Cambio|Switch", AaDirectEngine), \
	MsEnum("aadSwitch", &aadSwitch, "Ninguno|None;Cambiar|Switch;Silencioso|Silent", "Cambio de slot|Switch", "Silencioso vuelve a tu slot de antes.|Inventory switch mode. Silent switches back to your original slot.", AaDirectEngine), \
	MsLabel("Render|Render", AaDirectEngine), \
	MsBool("aadRender", &aadRender, "Render|Render", "Dibuja los anchors colocados.|Render placed anchors.", AaDirectEngine), \
	MsFloat("aadLineOpacity", &aadLineOpacity, 0.0f, 255.0f, "%.0f", "Opacidad del borde|Line Opacity", "Opacidad del borde.|Opacity of the outline.", AadShowRender), \
	MsFloat("aadFillOpacity", &aadFillOpacity, 0.0f, 255.0f, "%.0f", "Opacidad del relleno|Fill Opacity", "Opacidad del relleno.|Opacity of the fill.", AadShowRender), \
	MsColor("aadColor", aadColor, "Color|Color", AadShowRender)

#define GATYO_FB_ITEMS(p, what, whatEn, show) \
	MsLabel("General|General", show), \
	MsInt(#p "Range", &p##Range, 1, 12, "Alcance|Range", "Alcance de colocación.|Placement range.", show), \
	MsEnum(#p "Switch", &p##Switch, "Ninguno|None;Normal|Normal;Silencioso|Silent", "Cambio de slot|Switch", "Modo de cambio de slot.|Inventory switch mode.", show), \
	MsInt(#p "Delay", &p##Delay, 0, 20, "Espera|Delay", "Ticks entre colocaciones.|Delay between placements.", show), \
	MsBool(#p "Pause", &p##Pause, "Pausa|Pause", "No pone más si el rival ya tiene " what " encima.|Pause when the target is already covered with " whatEn ".", show), \
	MsBool(#p "Support", &p##Support, "Soporte|Support", "Pilar de obsidiana al costado para " what ".|Build an obsidian pillar for the " whatEn ".", show), \
	MsBool(#p "Bed", &p##Bed, "Cama|Bed", "Pone " what " en un patrón de 2x1.|Place " whatEn " in a 2x1 pattern.", show), \
	MsBool(#p "Once", &p##Once, "Una vez|Once", "Se apaga después de colocar.|Disable after placing.", show)

static const MsItem kAutoSandItems[] = {
	GATYO_FB_ITEMS(snd, "arena", "sand", nullptr),
};

#if defined(__aarch64__)

namespace Dx {
	enum : uintptr_t {
		UseTxVtable = 0x103EDDE8,     // ItemUseInventoryTransaction (punto de la vtable)
		ItemInit = 0xD3DAA80,         // base del NetworkItemStackDescriptor (+112)
		ItemVtable = 0xFF2A9F0,       // NetworkItemStackDescriptor
		UseTxSetItem = 0xCCD0F5C,     // copia un ItemStack al descriptor de la transaccion
		CanSend = 0xC93BAE8,          // Player: buildBlock lo mira antes de enviar
		ItemUseDuration = 0xCE0AF1C,  // Player::getItemUseDuration
	};
	static const int kTxSize = 224;
	static const int kTxType = 8, kTxLoad = 48;
	static const int kTxAction = 80, kTxTrigger = 84, kTxPos = 88, kTxBlockId = 100, kTxFace = 104, kTxSlot = 108;
	static const int kTxItem = 112, kTxPlayerPos = 192, kTxClickPos = 204;
	static const uint32_t kTypeItemUse = 2, kActionPlace = 0;
	static const uint8_t kTriggerPlayerInput = 1;
	static const int kSendTx = 1848;           // vtable de LocalPlayer: sendInventoryTransaction
	static const int kBlockRuntimeId = 0x12C;  // Block: runtime ID (el que manda buildBlock)
	static const int kCanBeBuiltOver = 98;     // vtable de BlockType
}

static int DxItemUseDuration(LocalPlayer* lp) {
	return lp ? OffhandFn<int (*)(void*)>(Dx::ItemUseDuration)(lp) : 0;
}

// Mientras PacketMine rompe un bloque, y 2 ticks despues.
static bool DxPacketMinePause(int& pauseTicks) {
	if (!packetMine) return false;
	if (g_pm.active) pauseTicks = 2;
	if (pauseTicks > 0) {
		pauseTicks--;
		return true;
	}
	return false;
}

// BlockType::canBeBuiltOver: aire, liquidos, pasto alto, nieve fina...
static bool DxCanBeBuiltOver(BlockSource* region, const vec3_ti& pos) {
	Block* b = AcBlockAt(region, pos);
	BlockType* t = b ? b->getBlockTypeClassCustom() : nullptr;
	if (!t) return false;
	typedef bool (*Fn)(BlockType*, Block*, BlockSource*, const vec3_ti*);
	Fn fn = (*(Fn**)t)[Dx::kCanBeBuiltOver];
	return fn(t, b, region, &pos);
}

// Los "contenedores" del original: cofre, ender chest, cofre trampa y yunque.
static bool DxIsContainer(Block* b) {
	return AcBlockIs(b, "chest") || AcBlockIs(b, "ender_chest") || AcBlockIs(b, "trapped_chest") || AcBlockIs(b, "anvil");
}

// Vecinos en el orden del original (pos - checklist[i]) con la cara i.
static const int kDxNeighbors[6][3] = {{0, 1, 0}, {0, -1, 0}, {0, 0, 1}, {0, 0, -1}, {1, 0, 0}, {-1, 0, 0}};

static bool DxCanPlaceBlock(BlockSource* region, const vec3_ti& pos, bool airPlace) {
	if (!DxCanBeBuiltOver(region, pos)) return false;
	if (airPlace) return true;
	for (const auto& d : kDxNeighbors) {
		vec3_ti n{pos.x + d[0], pos.y + d[1], pos.z + d[2]};
		if (!DxCanBeBuiltOver(region, n) && !DxIsContainer(AcBlockAt(region, n))) return true;
	}
	return false;
}

// ItemUseTransaction (clic a un bloque) armada como GameMode::buildBlock, con
// el slot y el item que uno quiera, y enviada sin que el cliente la prediga.
static bool DxSendUseOn(LocalPlayer* lp, BlockSource* region, const vec3_ti& pos, int face, int slot, void* stack) {
	uintptr_t base = OffhandBase();
	if ((((uint64_t (*)(void*))(base + Dx::CanSend))(lp) & 1) == 0) return false;
	Block* target = AcBlockAt(region, pos);
	if (!target || !target->getBlockTypeClassCustom()) return false;
	vec3_t* me = lp->getPosition();
	if (!me) return false;
	if (!stack) stack = (void*)(base + GatyoInventory::ItemStackEmpty);
	char* tx = (char*)::operator new(Dx::kTxSize);
	memset(tx, 0, Dx::kTxSize);
	*(uintptr_t*)tx = base + Dx::UseTxVtable;
	*(uint32_t*)(tx + Dx::kTxType) = Dx::kTypeItemUse;
	*(uint32_t*)(tx + Dx::kTxLoad) = 0x3F800000;  // 1.0f del mapa interno
	((void (*)(void*))(base + Dx::ItemInit))(tx + Dx::kTxItem);
	*(uintptr_t*)(tx + Dx::kTxItem) = base + Dx::ItemVtable;
	((void* (*)(void*, void*))(base + Dx::UseTxSetItem))(tx, stack);
	*(uint32_t*)(tx + Dx::kTxAction) = Dx::kActionPlace;
	*(uint8_t*)(tx + Dx::kTxTrigger) = Dx::kTriggerPlayerInput;
	int* p = (int*)(tx + Dx::kTxPos);
	p[0] = pos.x;
	p[1] = pos.y;
	p[2] = pos.z;
	*(uint32_t*)(tx + Dx::kTxBlockId) = *(uint32_t*)((char*)target + Dx::kBlockRuntimeId);
	*(uint8_t*)(tx + Dx::kTxFace) = (uint8_t)face;
	*(int32_t*)(tx + Dx::kTxSlot) = slot;
	float* pp = (float*)(tx + Dx::kTxPlayerPos);
	pp[0] = me->x;
	pp[1] = me->y;
	pp[2] = me->z;
	float* cp = (float*)(tx + Dx::kTxClickPos);
	cp[0] = cp[1] = cp[2] = 0.5f;
	void* owned = tx;  // unique_ptr<InventoryTransaction>: el juego se lo lleva
	typedef void (*SendFn)(void*, void**);
	(*(SendFn*)(*(uintptr_t*)lp + Dx::kSendTx))(lp, &owned);
	if (owned) (*(void (**)(void*))(*(uintptr_t*)owned + 8))(owned);
	return true;
}

// PlayerUtil::tryPlaceBlock del original: el primer vecino construido (que no
// sea contenedor ni boton de madera) y clic a su cara. Por buildBlock o, con
// packetPlace, por paquete con el slot elegido del cliente.
static bool DxTryPlaceBlock(LocalPlayer* lp, GameMode* gm, BlockSource* region, const vec3_ti& pos, bool airPlace, bool packetPlace) {
	if (!DxCanBeBuiltOver(region, pos)) return false;
	vec3_ti clicked = pos;
	int face = 0;
	bool found = false;
	for (int i = 0; i < 6; i++) {
		vec3_ti n{pos.x + kDxNeighbors[i][0], pos.y + kDxNeighbors[i][1], pos.z + kDxNeighbors[i][2]};
		Block* b = AcBlockAt(region, n);
		if (!DxCanBeBuiltOver(region, n) && !DxIsContainer(b) && !AcBlockIs(b, "wooden_button")) {
			found = true;
			clicked = n;
			face = i;
			break;
		}
	}
	if (airPlace && !found) {
		found = true;
		clicked = pos;
		face = 0;
	}
	if (!found) return false;
	if (!packetPlace) {
		ExBuildAt(gm, clicked, (unsigned char)face);
	} else {
		int slot = AcClientSlot(lp);
		DxSendUseOn(lp, region, clicked, face, slot, AcItemInSlot(AcContainer(lp), slot));
	}
	return true;
}

// InventoryUtil::switchSlot: solo el slot elegido del cliente, siempre 0..8.
static void DxSwitchSlot(LocalPlayer* lp, int slot) {
	if (slot < 0 || slot > 8) return;
	AcWriteClientSlot(lp, slot);
}

static int DxHotbarSlot(LocalPlayer* lp, const char* item) {
	return CpFindHotbarByName(lp, item);
}

// El rival valido mas cercano (jugadores y NPC con nombre, sin amigos).
static bool DxNearestTarget(LocalPlayer* lp, Level* level, float range, AcEntity& out) {
	std::vector<AcEntity> targets = AcCollectTargets(lp, level, range, false);
	const AcEntity* best = nullptr;
	for (const AcEntity& t : targets) {
		if (!best || t.dist < best->dist) best = &t;
	}
	if (!best) return false;
	out = *best;
	return true;
}

// ---------------------------------------------------------------------------
// AnchorAura, motor Directo
// ---------------------------------------------------------------------------
enum AadStatus { AAD_ST_IDLE, AAD_ST_NO_TARGET, AAD_ST_NO_ANCHOR, AAD_ST_NO_GLOWSTONE, AAD_ST_NO_SPOT, AAD_ST_PAUSED, AAD_ST_WORKING };
static std::atomic<int> g_aadStatus{AAD_ST_IDLE};

static std::string AadStatusText() {
	switch (g_aadStatus.load()) {
		case AAD_ST_NO_TARGET: return T(S_AcxStNoTarget);
		case AAD_ST_NO_ANCHOR: return T(S_AaStNoAnchor);
		case AAD_ST_NO_GLOWSTONE: return T(S_AaStNoGlowstone);
		case AAD_ST_NO_SPOT: return T(S_AaStNoSpot);
		case AAD_ST_PAUSED: return T(S_AcxStPaused);
		case AAD_ST_WORKING: return T(S_AaStWorking);
	}
	return T(S_AcxStOff);
}

struct AadPlaced {
	vec3_ti pos;
	float age;
};
static std::mutex g_aadMutex;
static std::vector<AadPlaced> g_aadPlaced;  // el tick agrega, el render envejece y borra

static bool g_aadWas = false;
static int g_aadPlaceCounter = 0, g_aadPauseTicks = 0;

static void AadOnEnable() {
	g_aadPlaceCounter = 0;
	g_aadPauseTicks = 0;
	std::lock_guard<std::mutex> lock(g_aadMutex);
	g_aadPlaced.clear();
}

static void AadOnDisable() {
	g_aadPlaceCounter = 0;
	g_aadStatus = AAD_ST_IDLE;
}

static void AadTick(LocalPlayer* lp, Level* level, GameMode* gm) {
	if (!lp || !GaxValid(lp) || lp->getHealth() <= 0 || !gm) return;
	if (!level) return;
	BlockSource* region = lp->getDimensionBlockSource();
	if (!region) return;
	if (DxItemUseDuration(lp) > 0) {
		g_aadStatus = AAD_ST_PAUSED;
		return;
	}
	if (DxPacketMinePause(g_aadPauseTicks)) {
		g_aadStatus = AAD_ST_PAUSED;
		return;
	}
	if (g_aadPlaceCounter > 0) {
		g_aadPlaceCounter--;
		return;
	}

	const int oldSlot = AcClientSlot(lp);
	const int anchorSlot = DxHotbarSlot(lp, "respawn_anchor");
	const int glowstoneSlot = DxHotbarSlot(lp, "glowstone");
	if (anchorSlot == -1 || glowstoneSlot == -1) {
		g_aadStatus = anchorSlot == -1 ? AAD_ST_NO_ANCHOR : AAD_ST_NO_GLOWSTONE;
		return;
	}

	GaxV3 tpos;
	if (aadSelfTest) {
		tpos = GaxPos(lp);
	} else {
		AcEntity t;
		if (!DxNearestTarget(lp, level, aadPlaceRange, t)) {
			g_aadStatus = AAD_ST_NO_TARGET;
			return;
		}
		tpos = t.pos;
	}

	// La posicion es la de los ojos: base es la celda de la cabeza.
	const vec3_ti base = CpFloorCell(tpos);
	const vec3_ti candidates[6] = {
		{base.x, base.y + 1, base.z},
		{base.x + 1, base.y - 1, base.z},
		{base.x - 1, base.y - 1, base.z},
		{base.x, base.y - 1, base.z + 1},
		{base.x, base.y - 1, base.z - 1},
		{base.x, base.y - 2, base.z},
	};
	vec3_ti spot{0, 0, 0};
	bool found = false;
	for (const vec3_ti& c : candidates) {
		if (!DxCanPlaceBlock(region, c, false)) continue;
		spot = c;
		found = true;
		break;
	}
	if (!found) {
		g_aadStatus = AAD_ST_NO_SPOT;
		return;
	}

	void* container = AcContainer(lp);
	if (aadSwitch != 0) DxSwitchSlot(lp, anchorSlot);
	DxTryPlaceBlock(lp, gm, region, spot, false, true);

	if (aadSwitch != 0) DxSwitchSlot(lp, glowstoneSlot);
	DxSendUseOn(lp, region, spot, 0, glowstoneSlot, AcItemInSlot(container, glowstoneSlot));

	if (aadSwitch != 0) DxSwitchSlot(lp, anchorSlot);
	DxSendUseOn(lp, region, spot, 0, anchorSlot, AcItemInSlot(container, anchorSlot));

	if (aadSwitch == 2) DxSwitchSlot(lp, oldSlot);
	g_aadStatus = AAD_ST_WORKING;

	if (aadRender) {
		std::lock_guard<std::mutex> lock(g_aadMutex);
		bool tracked = false;
		for (AadPlaced& placed : g_aadPlaced) {
			if (ExSameCell(placed.pos, spot)) {
				placed.age = 0.0f;
				tracked = true;
				break;
			}
		}
		if (!tracked) g_aadPlaced.push_back({spot, 0.0f});
	}

	g_aadPlaceCounter = aadPlaceDelay;
}

// Desde AutoAnchorOnNormalTick: onEnable/onDisable del motor y su tick.
static void AadEngineTick(LocalPlayer* lp, Level* level, GameMode* gm) {
	bool on = autoAnchor && aaEngine == 1 && !panic;
	if (on != g_aadWas) {
		if (on) AadOnEnable();
		else AadOnDisable();
		g_aadWas = on;
	}
	if (!on || inMenu) return;
	AcAdvanceTick();
	AadTick(lp, level, gm);
}

static float AadEaseOutBack(float x) {
	const float c1 = 1.4f;
	const float c3 = c1 + 1.0f;
	const float p = x - 1.0f;
	return 1.0f + c3 * p * p * p + c1 * p * p;
}

static float AadEaseSmooth(float x) {
	return x * x * (3.0f - 2.0f * x);
}

// Caja que crece (0.18 s) y se achica (0.22 s) en cada anchor; sigue aunque el
// modulo se apague (renderWhenDisabled del original).
static void AadRender(ImDrawList* dl) {
	if (!aadRender) return;
	std::lock_guard<std::mutex> lock(g_aadMutex);
	if (g_aadPlaced.empty()) return;
	ImVec4 fill(aadColor[0], aadColor[1], aadColor[2], (float)(uint8_t)aadFillOpacity / 255.0f);
	ImVec4 line(aadColor[0], aadColor[1], aadColor[2], (float)(uint8_t)aadLineOpacity / 255.0f);
	float dt = ImGui::GetIO().DeltaTime;
	if (dt <= 0.0f) dt = 0.016f;
	const float growDuration = 0.18f;
	const float shrinkDuration = 0.22f;
	const float totalDuration = growDuration + shrinkDuration;
	for (auto it = g_aadPlaced.begin(); it != g_aadPlaced.end();) {
		it->age += dt;
		if (it->age >= totalDuration) {
			it = g_aadPlaced.erase(it);
			continue;
		}
		const bool appearing = it->age < growDuration;
		const float t = appearing ? (it->age / growDuration) : (1.0f - (it->age - growDuration) / shrinkDuration);
		const float scale = ImClamp(appearing ? AadEaseOutBack(t) : AadEaseSmooth(t), 0.0f, 1.15f);
		if (scale > 0.001f && g_viewValid) {
			const float half = 0.5f * scale;
			glm::vec3 center((float)it->pos.x + 0.5f, (float)it->pos.y + 0.5f, (float)it->pos.z + 0.5f);
			glm::vec3 c[8];
			GatyoBoxCorners(center - glm::vec3(half), center + glm::vec3(half), c);
			if (fill.w > 0.0f) {
				ImU32 col = GatyoU32(fill);
				for (const auto& f : kGatyoBoxFaces) {
					glm::vec3 face[4] = {c[f[0]], c[f[1]], c[f[2]], c[f[3]]};
					GatyoFillPolygon3D(dl, g_view, face, 4, col);
				}
			}
			if (line.w > 0.0f) {
				ImU32 col = GatyoU32(line);
				for (const auto& e : kGatyoBoxEdges) GatyoLine3D(dl, g_view, c[e[0]], c[e[1]], col, 1.5f);
			}
		}
		++it;
	}
}

// ---------------------------------------------------------------------------
// AutoSand y AutoAnvil (Modo Rival): el mismo motor con otro bloque
// ---------------------------------------------------------------------------
struct FbConf {
	const char* block;  // nombre del bloque y del item
	int* range;
	int* switchMode;
	int* delay;
	bool* pause;
	bool* support;
	bool* bed;
	bool* once;
	bool* enabled;
};

enum FbStatus { FB_ST_IDLE, FB_ST_NO_TARGET, FB_ST_NO_ITEM, FB_ST_NO_SPOT, FB_ST_COVERED, FB_ST_PAUSED, FB_ST_WORKING };

struct FbState {
	bool was = false;
	int delayCounter = 0;
	int pauseTicks = 0;
	std::atomic<int> status{FB_ST_IDLE};
};
static FbState g_fbSand, g_fbAnvil;

static std::string FbStatusText(const FbState& s, bool sand) {
	switch (s.status.load()) {
		case FB_ST_NO_TARGET: return T(S_AcxStNoTarget);
		case FB_ST_NO_ITEM: return MsText(sand ? "no hay arena en la hotbar|no sand in the hotbar" : "no hay yunques en la hotbar|no anvils in the hotbar");
		case FB_ST_NO_SPOT: return MsText("no hay lugar libre sobre el rival|no free cell above the target");
		case FB_ST_COVERED: return MsText(sand ? "el rival ya tiene arena encima|the target is already covered" : "el rival ya tiene un yunque encima|the target is already covered");
		case FB_ST_PAUSED: return T(S_AcxStPaused);
		case FB_ST_WORKING: return MsText("colocando|placing");
	}
	return T(S_AcxStOff);
}
static std::string AutoSandStatusText() { return FbStatusText(g_fbSand, true); }

// El pilar del original: x+1 de los pies, de los pies a dos arriba. Solo
// rellena cuando alguna de las tres celdas ya tiene un bloque.
static void FbSupportPillar(LocalPlayer* lp, GameMode* gm, BlockSource* region, const FbConf& c, const vec3_ti& feet) {
	const vec3_ti pillar[3] = {{feet.x + 1, feet.y, feet.z}, {feet.x + 1, feet.y + 1, feet.z}, {feet.x + 1, feet.y + 2, feet.z}};
	bool needsSupport = false;
	for (const vec3_ti& p : pillar) {
		if (!AcIsAir(AcBlockAt(region, p))) {
			needsSupport = true;
			break;
		}
	}
	if (!needsSupport) return;
	int obsidianSlot = DxHotbarSlot(lp, "obsidian");
	if (obsidianSlot == -1) return;
	int oldSlot = -1;
	if (*c.switchMode == 2) oldSlot = AcClientSlot(lp);
	if (*c.switchMode != 0) DxSwitchSlot(lp, obsidianSlot);
	for (const vec3_ti& p : pillar) {
		if (AcIsAir(AcBlockAt(region, p))) DxTryPlaceBlock(lp, gm, region, p, false, false);
	}
	if (*c.switchMode == 2 && oldSlot != -1) DxSwitchSlot(lp, oldSlot);
}

static void FbTick(LocalPlayer* lp, Level* level, GameMode* gm, FbState& s, const FbConf& c) {
	if (!lp || !GaxValid(lp) || lp->getHealth() <= 0 || !level || !gm) return;
	BlockSource* region = lp->getDimensionBlockSource();
	if (!region) return;
	if (DxItemUseDuration(lp) > 0) {
		s.status = FB_ST_PAUSED;
		return;
	}
	if (DxPacketMinePause(s.pauseTicks)) {
		s.status = FB_ST_PAUSED;
		return;
	}

	AcEntity target;
	if (!DxNearestTarget(lp, level, (float)*c.range, target)) {
		s.status = FB_ST_NO_TARGET;
		return;
	}

	// Pies desde la caja: centro en x/z y el piso de la caja.
	const GaxBox& box = target.box;
	const vec3_ti feet{(int)floorf((box.lower.x + box.upper.x) * 0.5f), (int)floorf(box.lower.y), (int)floorf((box.lower.z + box.upper.z) * 0.5f)};
	const vec3_ti head{feet.x, feet.y + 1, feet.z};
	const vec3_ti above{feet.x, feet.y + 2, feet.z};

	// Support arma el pilar y sigue a la arena en el mismo tick.
	if (*c.support) FbSupportPillar(lp, gm, region, c, feet);

	if (s.delayCounter > 0) {
		s.delayCounter--;
		return;
	}

	if (*c.pause && (AcBlockIs(AcBlockAt(region, head), c.block) || AcBlockIs(AcBlockAt(region, above), c.block))) {
		s.status = FB_ST_COVERED;
		return;
	}

	int slot = DxHotbarSlot(lp, c.block);
	if (slot == -1) {
		s.status = FB_ST_NO_ITEM;
		return;
	}

	const vec3_ti candidates[6] = {
		head,
		above,
		{feet.x + 1, feet.y + 1, feet.z},
		{feet.x - 1, feet.y + 1, feet.z},
		{feet.x, feet.y + 1, feet.z + 1},
		{feet.x, feet.y + 1, feet.z - 1},
	};
	GaxV3 me = GaxPos(lp);
	const float range2 = (float)(*c.range * *c.range);
	vec3_ti placePos{0, 0, 0};
	bool found = false;
	for (const vec3_ti& cand : candidates) {
		if (!AcIsAir(AcBlockAt(region, cand))) continue;
		float dx = cand.x + 0.5f - me.x, dy = cand.y + 0.5f - me.y, dz = cand.z + 0.5f - me.z;
		if (dx * dx + dy * dy + dz * dz > range2) continue;
		placePos = cand;
		found = true;
		break;
	}
	if (!found) {
		s.status = FB_ST_NO_SPOT;
		return;
	}

	int oldSlot = -1;
	if (*c.switchMode == 2) oldSlot = AcClientSlot(lp);
	if (*c.switchMode != 0) DxSwitchSlot(lp, slot);

	DxTryPlaceBlock(lp, gm, region, placePos, false, false);
	if (*c.bed) DxTryPlaceBlock(lp, gm, region, {placePos.x + 1, placePos.y, placePos.z}, false, false);

	if (*c.switchMode == 2 && oldSlot != -1) DxSwitchSlot(lp, oldSlot);
	s.status = FB_ST_WORKING;

	s.delayCounter = *c.delay;

	if (*c.once) *c.enabled = false;
}

static void FbRun(LocalPlayer* lp, Level* level, GameMode* gm, FbState& s, const FbConf& c, bool on) {
	on = on && !panic;
	if (on && !s.was) {  // onEnable
		s.delayCounter = 0;
		s.pauseTicks = 0;
	}
	s.was = on;
	if (!on) {
		s.status = FB_ST_IDLE;
		return;
	}
	if (inMenu) return;
	FbTick(lp, level, gm, s, c);
}

static void DirectAurasOnNormalTick(LocalPlayer* lp, Level* level, GameMode* gm) {
	static const FbConf sand = {"sand", &sndRange, &sndSwitch, &sndDelay, &sndPause, &sndSupport, &sndBed, &sndOnce, &autoSand};
	static const FbConf anvil = {"anvil", &anvtRange, &anvtSwitch, &anvtDelay, &anvtPause, &anvtSupport, &anvtBed, &anvtOnce, &autoAnvil};
	FbRun(lp, level, gm, g_fbSand, sand, autoSand);
	FbRun(lp, level, gm, g_fbAnvil, anvil, autoAnvil && anvMode == 1);
}

static std::string AutoAnvilTargetStatusText() { return FbStatusText(g_fbAnvil, false); }

#else
static void AadEngineTick(LocalPlayer*, Level*, GameMode*) {}
static void AadRender(ImDrawList*) {}
static std::string AadStatusText() { return ""; }
static void DirectAurasOnNormalTick(LocalPlayer*, Level*, GameMode*) {}
static std::string AutoSandStatusText() { return ""; }
static std::string AutoAnvilTargetStatusText() { return ""; }
#endif

MS_REGISTER(autoSand, kAutoSandItems, AutoSandStatusText);
