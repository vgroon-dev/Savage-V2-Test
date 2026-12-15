#pragma once
// ShulkerPreview portado de GatoClient (HoverRenderHook + ShulkerPreviewShared):
// muestra los 27 slots de una shulker con un panel del color de la caja, su
// nombre arriba y la cantidad de cada stack.
//
// En PC aparece en el tooltip al pasar el mouse. En el celular no hay hover,
// asi que aca sale mientras la shulker esta seleccionada en el inventario. Hay
// dos fuentes: el item que se esta moviendo (slot 0, CursorSelected, del
// PlayerUIContainer) y el slot seleccionado de la pantalla de contenedor (ver
// ContainerTick). El overlay no recibe los
// toques que van al juego, asi que el panel no sigue al dedo: va en el borde
// que se elija en los ajustes.
//
// Como en PC, el contenido sale del NBT del item ("Items" de su user data),
// pero aca se lee directo del CompoundTag en vez de crear 27 ItemStack: el hilo
// del juego arma la copia (ShulkerPreviewOnNormalTick) y el overlay solo la
// dibuja. Los iconos son los del atlas de items de las Nametags.
//
// Direcciones y layouts de libminecraftpe.so 1.21.111 arm64 (IDA):
//   - PlayerUIContainer en Player + 0x838: lo construye el ctor de Player
//     (llamada a 0xC92C590 en 0xCE00654, 54 slots), el mismo que deja el
//     PlayerInventory en + 0x570.
//   - ItemStackBase + 0x10: unique_ptr<CompoundTag> del user data (ctor de
//     copia 0xD3DF7B8, lo clona con CompoundTag::clone 0x9CD63F8).
//   - CompoundTag: vtable + std::map<string, CompoundTagVariant> (raiz en + 16).
//     Nodo: clave en + 32, el Tag del variant en + 56 (0x9CD67F8 los recorre).
//   - Tag::getId es el slot 6 de la vtable (ListTag devuelve 9, CompoundTag 10).
//     ByteTag/ShortTag/IntTag guardan el valor en + 8, StringTag su string en
//     + 8 y ListTag su vector<unique_ptr<Tag>> en + 8 (ListTag::copy 0x9CDB2FC).

namespace GatyoNbt {
	enum : int { Byte = 1, Short = 2, Int = 3, Int64 = 4, String = 8, List = 9, Compound = 10 };
	static const int kTagGetId = 6;        // vtable de Tag
	static const int kTagValue = 8;        // valor de los tags simples / string / vector de la lista
	static const int kCompoundRoot = 16;   // raiz del arbol del map (end_node.left)
	static const int kNodeKey = 32;
	static const int kNodeValue = 56;
	static const int kPlayerUIContainer = 0x838;
	static const int kStackUserData = 0x10;
}

static const int kSpSlots = 27;

struct SpPreview {
	std::string title;   // nombre propio de la caja ("" = el de por defecto)
	ImVec4 tint;         // color de la caja
	NtItem slots[kSpSlots];
	bool enchanted[kSpSlots] = {};
};

static std::mutex g_spMutex;
static bool g_spActive = false;  // los dos con g_spMutex
static SpPreview g_spShared;

// Colores del original (getPanelTintFromContent), por el prefijo exacto del
// nombre: en PC "gray" ganaba sobre "light_gray" porque buscaba subcadenas.
static ImVec4 SpTintOf(const char* name) {
	struct Tint { const char* color; ImVec4 c; };
	static const Tint tints[] = {
		{"white", ImVec4(0.93f, 0.93f, 0.93f, 1)}, {"orange", ImVec4(0.92f, 0.54f, 0.20f, 1)},
		{"magenta", ImVec4(0.73f, 0.36f, 0.75f, 1)}, {"light_blue", ImVec4(0.42f, 0.61f, 0.85f, 1)},
		{"yellow", ImVec4(0.86f, 0.78f, 0.24f, 1)}, {"lime", ImVec4(0.50f, 0.76f, 0.28f, 1)},
		{"pink", ImVec4(0.94f, 0.56f, 0.68f, 1)}, {"gray", ImVec4(0.28f, 0.30f, 0.32f, 1)},
		{"light_gray", ImVec4(0.62f, 0.62f, 0.62f, 1)}, {"silver", ImVec4(0.62f, 0.62f, 0.62f, 1)},
		{"cyan", ImVec4(0.20f, 0.50f, 0.58f, 1)}, {"purple", ImVec4(0.50f, 0.35f, 0.66f, 1)},
		{"blue", ImVec4(0.27f, 0.34f, 0.73f, 1)}, {"brown", ImVec4(0.48f, 0.34f, 0.20f, 1)},
		{"green", ImVec4(0.35f, 0.45f, 0.22f, 1)}, {"red", ImVec4(0.65f, 0.25f, 0.25f, 1)},
		{"black", ImVec4(0.15f, 0.15f, 0.16f, 1)},
	};
	const char* cut = strstr(name, "_shulker_box");
	if (cut) {
		size_t len = cut - name;
		for (const Tint& t : tints) {
			if (strlen(t.color) == len && strncmp(name, t.color, len) == 0) return t.c;
		}
	}
	return ImVec4(0.55f, 0.42f, 0.69f, 1);  // la shulker sin teñir
}

#if defined(__aarch64__)
static int SpTagId(void* tag) {
	typedef int (*GetId)(void*);
	return tag ? ((*(GetId**)tag)[GatyoNbt::kTagGetId](tag) & 0xFF) : 0;
}

// Busca la clave en el arbol del map (ordenado como std::less<std::string>).
static void* SpFind(void* compound, const char* key, int type) {
	if (!compound || SpTagId(compound) != GatyoNbt::Compound) return nullptr;
	char* node = *(char**)((char*)compound + GatyoNbt::kCompoundRoot);
	for (int depth = 0; node && depth < 64; depth++) {
		int c = ((const std::string*)(node + GatyoNbt::kNodeKey))->compare(key);
		if (c == 0) {
			void* tag = node + GatyoNbt::kNodeValue;
			return SpTagId(tag) == type ? tag : nullptr;
		}
		node = *(char**)(node + (c > 0 ? 0 : 8));  // izquierda si la clave del nodo es mayor
	}
	return nullptr;
}

static int SpNumber(void* compound, const char* key, int fallback) {
	for (int type : {GatyoNbt::Byte, GatyoNbt::Short, GatyoNbt::Int}) {
		char* tag = (char*)SpFind(compound, key, type);
		if (!tag) continue;
		if (type == GatyoNbt::Byte) return *(uint8_t*)(tag + GatyoNbt::kTagValue);
		if (type == GatyoNbt::Short) return *(int16_t*)(tag + GatyoNbt::kTagValue);
		return *(int32_t*)(tag + GatyoNbt::kTagValue);
	}
	return fallback;
}

static const std::string* SpString(void* compound, const char* key) {
	char* tag = (char*)SpFind(compound, key, GatyoNbt::String);
	return tag ? (const std::string*)(tag + GatyoNbt::kTagValue) : nullptr;
}

// Los elementos de una ListTag: [begin, end) de punteros a Tag.
static void** SpListBegin(void* list) { return *(void***)((char*)list + GatyoNbt::kTagValue); }
static void** SpListEnd(void* list)   { return *(void***)((char*)list + GatyoNbt::kTagValue + 8); }

static void SpReadContents(void* userData, SpPreview& out) {
	if (!userData) return;  // una shulker vacia no lleva NBT
	if (const std::string* custom = SpString(SpFind(userData, "display", GatyoNbt::Compound), "Name")) out.title = *custom;
	void* items = SpFind(userData, "Items", GatyoNbt::List);
	if (!items) return;
	void** begin = SpListBegin(items);
	void** end = SpListEnd(items);
	if (!begin || end < begin || end - begin > 256) return;
	int index = 0;
	for (void** it = begin; it != end; it++, index++) {
		void* entry = *it;
		if (!entry || SpTagId(entry) != GatyoNbt::Compound) continue;
		int slot = SpNumber(entry, "Slot", index);
		if (slot < 0 || slot >= kSpSlots) continue;
		const std::string* name = SpString(entry, "Name");
		int count = SpNumber(entry, "Count", 1);
		int damage = SpNumber(entry, "Damage", 0);
		if (!name || name->empty() || count <= 0) continue;
		size_t cut = name->find(':');
		out.slots[slot] = NtItemFromName(name->c_str() + (cut == std::string::npos ? 0 : cut + 1), count, damage);
		void* ench = SpFind(SpFind(entry, "tag", GatyoNbt::Compound), "ench", GatyoNbt::List);
		out.enchanted[slot] = ench && SpListEnd(ench) != SpListBegin(ench);
	}
}

// GATYO_PROBE: este MIUI no muestra los logs INFO, asi que lo que ve el modulo
// va tambien a gatyo/shulker_probe.txt (como mucho 200 lineas por sesion).
static void SpProbe(const char* fmt, ...) {
	static int lines = 0;
	char buf[256];
	va_list args;
	va_start(args, fmt);
	vsnprintf(buf, sizeof(buf), fmt, args);
	va_end(args);
	__android_log_print(ANDROID_LOG_WARN, "Savage", "shulker: %s", buf);
	if (lines >= 200) return;
	lines++;
	if (FILE* f = fopen((GatyoDir() + "/shulker_probe.txt").c_str(), lines == 1 ? "w" : "a")) {
		fprintf(f, "%.2f %s\n", GatyoNow(), buf);
		fclose(f);
	}
}

static void SpFill(void* stack, const char* name, SpPreview& out) {
	out.tint = SpTintOf(name);
	SpReadContents(*(void**)((char*)stack + GatyoNbt::kStackUserData), out);
}

static int SpFilled(const SpPreview& p) {
	int filled = 0;
	for (const NtItem& it : p.slots) if (it.letter) filled++;
	return filled;
}

// Segunda fuente: el slot seleccionado de la pantalla. El tooltip (lo que
// engancha PC) no sirve en el celular: el juego lo arma para todos los items
// del inventario cada vez que refresca la pantalla, no solo para el elegido
// (en el build 75 salian y se pisaban todas las shulkers).
//
// ContainerScreenController guarda el slot tocado en + 0xB88: {string con el
// nombre de la coleccion, int slot en + 0x18, -1 = nada}. Es lo que lee el
// binding #show_hovered_selected_inventory_slot (0x5F7C128 -> 0xCD6D580) y lo
// que compara _handleSelectSlot (0x5F4B014, slot 65 de la vtable). El item sale
// de 0x5F1FA3C(controller, coleccion, slot). Se lee desde el tick del
// controlador (0x5F473A0, slot 3; los que lo sobreescriben, como el del
// inventario, lo llaman igual), asi nunca se usa un controlador ya destruido.
namespace GatyoContainerUi {
	enum : uintptr_t {
		Tick = 0x5F473A0,     // ContainerScreenController::tick
		GetItem = 0x5F1FA3C,  // ContainerScreenController::_getItemStack(string const&, int)
	};
	static const int kSelected = 0xB88;        // SlotData: nombre de la coleccion
	static const int kSelectedSlot = 0xB88 + 0x18;
}

static SpPreview g_spSelected;       // con g_spMutex
static bool g_spSelectedShulker = false;
static double g_spTickAt = -1.0;     // ultimo tick de una pantalla de contenedor
static std::string g_spSelCollection; // el slot seleccionado (para ubicar su icono)
static int g_spSelSlot = -1;

static uint32_t (*old_ContainerTick)(void*);
static uint32_t ContainerTick(void* controller) {
	uint32_t dirty = old_ContainerTick(controller);
	AmContainerTick(controller);
	if (!shulkerPreview || panic) return dirty;
	const std::string& collection = *(const std::string*)((char*)controller + GatyoContainerUi::kSelected);
	int slot = *(int*)((char*)controller + GatyoContainerUi::kSelectedSlot);
	bool shulker = false;
	SpPreview preview;
	const char* name = "";
	if (!collection.empty() && slot >= 0) {
		void* stack = OffhandFn<void* (*)(void*, const std::string&, int)>(GatyoContainerUi::GetItem)(controller, collection, slot);
		name = AcItemName(stack);
		if (strstr(name, "shulker_box")) {
			SpFill(stack, name, preview);
			shulker = true;
		}
	}
	static std::string lastSel;
	std::string sel = collection + "#" + std::to_string(slot) + " " + name;
	if (sel != lastSel) {
		SpProbe("seleccion %s, %d slots con items", sel.c_str(), SpFilled(preview));
		lastSel = sel;
	}
	std::lock_guard<std::mutex> lock(g_spMutex);
	g_spTickAt = GatyoNow();
	g_spSelectedShulker = shulker;
	g_spSelCollection = shulker ? collection : std::string();
	g_spSelSlot = shulker ? slot : -1;
	if (shulker) g_spSelected = std::move(preview);
	return dirty;
}

// Posicion "junto a la shulker": InventoryItemRenderer::render (0x63783AC, slot
// 17 de su vtable) dibuja el icono de cada slot con (ctx, client, owner, pass,
// RectangleArea&). El control lleva un binding collection_details, asi que su
// property bag (0x63A973C(owner) + 8, un Json::Value) tiene #collection_index
// y #collection_name; si coinciden con el seleccionado, ese es su rectangulo.
// RectangleArea es {x0, x1, y0, y1} en unidades de UI (es el area que dibujo,
// la escribe despues de dibujar): por GuiData::guiScale
// (ClientInstance + 0x558 -> GuiData, + 0x5C; el ctor 0x63585C0 lo deja en 3)
// pasa a pixeles.
namespace GatyoItemUi {
	enum : uintptr_t {
		Render = 0x63783AC,         // InventoryItemRenderer::render
		PropertyBag = 0x63A973C,    // UIControl::getPropertyBag
		JsonIsObject = 0xCFA60D8,   // Json::Value::isObject
		JsonGet = 0xCFA60E4,        // Json::Value::operator[](const char*) const
		JsonIsInt = 0xCFA6144,
		JsonIsUInt = 0xCFA6150,
		JsonAsInt = 0xCFA615C,      // asInt(default)
		BagString = 0x507DF70,      // string de una clave del property bag (con default)
	};
	static const int kClientGuiData = 0x558;
	static const int kGuiScale = 0x5C;
}

static ImVec4 g_spSlotRect;          // en pixeles: x0, y0, x1, y1 (con g_spMutex)
static double g_spSlotRectAt = -1.0;

static bool SpOwnerIs(void* owner, const std::string& collection, int slot) {
	void* bag = (char*)OffhandFn<void* (*)(void*)>(GatyoItemUi::PropertyBag)(owner) + 8;
	if (!OffhandFn<bool (*)(void*)>(GatyoItemUi::JsonIsObject)(bag)) return false;
	void* index = OffhandFn<void* (*)(void*, const char*)>(GatyoItemUi::JsonGet)(bag, "#collection_index");
	if (!OffhandFn<bool (*)(void*)>(GatyoItemUi::JsonIsInt)(index) && !OffhandFn<bool (*)(void*)>(GatyoItemUi::JsonIsUInt)(index)) return false;
	if (OffhandFn<int (*)(void*, int)>(GatyoItemUi::JsonAsInt)(index, -1) != slot) return false;
	std::string fallback;
	std::string name = OffhandFn<std::string (*)(void*, const char*, int, std::string*)>(GatyoItemUi::BagString)(bag, "#collection_name", 16, &fallback);
	return name == collection;
}

static void (*old_ItemRender)(void*, void*, void*, void*, int, float*);
static void ItemRender(void* self, void* ctx, void* client, void* owner, int pass, float* rect) {
	old_ItemRender(self, ctx, client, owner, pass, rect);
	if (!rect || rect[1] <= rect[0]) return;  // no dibujo nada (slot vacio)
	if (!shulkerPreview || spPosition != 4 || panic || !owner || !rect || !CI) return;
	std::string collection;
	int slot;
	{
		std::lock_guard<std::mutex> lock(g_spMutex);
		if (g_spSelSlot < 0) return;
		collection = g_spSelCollection;
		slot = g_spSelSlot;
	}
	if (!SpOwnerIs(owner, collection, slot)) return;
	char* gui = *(char**)((char*)CI + GatyoItemUi::kClientGuiData);
	float scale = gui ? *(float*)(gui + GatyoItemUi::kGuiScale) : 0.0f;
	if (scale <= 0.0f || scale > 20.0f) return;
	// el renderer deja un rect de 1x1 en la esquina del icono (x, x+1, y, y+1,
	// ver 0x6378C94); el icono mide 16 unidades
	ImVec4 px(rect[0] * scale, rect[2] * scale, (rect[0] + 16.0f) * scale, (rect[2] + 16.0f) * scale);
	static std::string lastProbe;
	std::string key = collection + "#" + std::to_string(slot);
	if (key != lastProbe) {
		SpProbe("icono %s: ui %.1f,%.1f-%.1f,%.1f escala %.2f", key.c_str(), rect[0], rect[2], rect[1], rect[3], scale);
		lastProbe = key;
	}
	std::lock_guard<std::mutex> lock(g_spMutex);
	g_spSlotRect = px;
	g_spSlotRectAt = GatyoNow();
}

static void ShulkerPreviewInstallHooks() {
	A64HookFunction((void*)getAbsoluteAddress(MineLib, GatyoContainerUi::Tick), (void*)ContainerTick, (void**)&old_ContainerTick);
	A64HookFunction((void*)getAbsoluteAddress(MineLib, GatyoItemUi::Render), (void*)ItemRender, (void**)&old_ItemRender);
}

// Desde NormalTick: la shulker en el cursor y, si no hay, la seleccionada.
static void ShulkerPreviewOnNormalTick(LocalPlayer* lp) {
	static std::string lastLogged;
	bool active = false;
	SpPreview preview;
	if (shulkerPreview && !inHudScreen) {
		void* cursor = OffhandSlotItem((char*)lp + GatyoNbt::kPlayerUIContainer, 0);
		const char* name = AcItemName(cursor);
		if (strstr(name, "shulker_box")) {
			SpFill(cursor, name, preview);
			active = true;
		}
		if (lastLogged != name) {
			SpProbe("cursor '%s', %d slots con items", name, SpFilled(preview));
			lastLogged = name;
		}
	}
	std::lock_guard<std::mutex> lock(g_spMutex);
	// el tick del controlador corre cada frame: si dejo de llegar, la pantalla se cerro
	if (shulkerPreview && !inHudScreen && !active && g_spSelectedShulker && GatyoNow() - g_spTickAt < 0.3) {
		preview = g_spSelected;
		active = true;
	}
	g_spActive = active;
	if (active) g_spShared = std::move(preview);
}
#else
static void ShulkerPreviewOnNormalTick(LocalPlayer*) {}
static void ShulkerPreviewInstallHooks() {}
#endif

// ---------------------------------------------------------------------------
// Render
// ---------------------------------------------------------------------------
static ImVec4 SpShade(const ImVec4& c, float k, float alpha) {
	return ImVec4(ImSaturate(c.x * k), ImSaturate(c.y * k), ImSaturate(c.z * k), alpha);
}

// Fuera del HUD (inventario, cofres...), con el menu de Gatyo cerrado.
static void RenderShulkerPreview(ImDrawList* dl) {
	SpPreview p;
	ImVec4 slotRect;
	bool nearSlot;
	{
		std::lock_guard<std::mutex> lock(g_spMutex);
		if (!shulkerPreview || !g_spActive) return;
		p = g_spShared;
		slotRect = g_spSlotRect;
		nearSlot = spPosition == 4 && g_spSelSlot >= 0 && GatyoNow() - g_spSlotRectAt < 0.3;
	}
	float alpha = spOpacity / 255.0f;
	ImVec4 tint = spTint ? p.tint : ImVec4(0.78f, 0.78f, 0.78f, 1);
	// como el original: panel claro del color de la caja, slots hundidos y el
	// titulo en el mismo color pero oscuro
	ImVec4 panel = ImVec4(tint.x * 0.55f + 0.45f, tint.y * 0.55f + 0.45f, tint.z * 0.55f + 0.45f, alpha);
	ImVec4 border = SpShade(tint, 0.55f, alpha);
	ImVec4 slotBg = SpShade(tint, 0.42f, 0.85f * alpha);
	ImVec4 title = SpShade(tint, 0.30f, 1);

	float slot = 50.0f * calcResX * spScale;
	float pad = slot * 0.2f;
	float header = slot * 0.6f;
	ImVec2 size(slot * 9 + pad * 2, header + slot * 3 + pad * 2);
	float margin = 16.0f * calcResX;
	ImVec2 pos;
	if (nearSlot) {
		// a la derecha del icono, centrado en su altura; si no entra, a la izquierda
		float gap = 8.0f * calcResX;
		float cy = (slotRect.y + slotRect.w) * 0.5f;
		pos = ImVec2(slotRect.z + gap, cy - size.y * 0.5f);
		if (pos.x + size.x > screenWidth) pos.x = slotRect.x - gap - size.x;
	} else switch (spPosition) {
		case 1: pos = ImVec2((screenWidth - size.x) * 0.5f, screenHeight - size.y - margin); break;  // abajo
		case 2: pos = ImVec2(margin, (screenHeight - size.y) * 0.5f); break;                       // izquierda
		case 3: pos = ImVec2(screenWidth - size.x - margin, (screenHeight - size.y) * 0.5f); break; // derecha
		default: pos = ImVec2((screenWidth - size.x) * 0.5f, margin); break;                        // arriba (y "junto" sin icono)
	}
	pos.x = ImClamp(pos.x, 0.0f, ImMax(0.0f, screenWidth - size.x));
	pos.y = ImClamp(pos.y, 0.0f, ImMax(0.0f, screenHeight - size.y));
	ImVec2 end(pos.x + size.x, pos.y + size.y);
	float rounding = slot * 0.12f;

	dl->AddRectFilled(ImVec2(pos.x + 3, pos.y + 3), ImVec2(end.x + 3, end.y + 3), GatyoU32(ImVec4(0, 0, 0, 0.35f * alpha)), rounding);
	dl->AddRectFilled(pos, end, GatyoU32(panel), rounding);
	dl->AddRect(pos, end, GatyoU32(border), rounding, 0, ImMax(1.5f, slot * 0.06f));

	ImFont* font = ImGui::GetFont();
	float titleSize = header * 0.72f;
	std::vector<ColoredText> parts = convertMinecraftColorsToImGui(p.title.empty() ? std::string(T(S_SpTitle)) : p.title, title);
	ImVec2 at(pos.x + pad, pos.y + pad + (header - titleSize) * 0.5f);
	float maxX = end.x - pad;
	// nombres con letras de otras fuentes: cada parte pasa a glifos que la
	// fuente tiene, y lo que no entra en el panel se recorta
	dl->PushClipRect(ImVec2(pos.x + pad, pos.y), ImVec2(maxX, pos.y + pad + header), true);
	for (const auto& part : parts) {
		if (at.x >= maxX) break;
		if (part.text == "\n") break;  // el titulo va en una sola linea
		std::string text = GatyoPlainGlyphs(part.text);
		if (text.empty()) continue;
		dl->AddText(font, titleSize, at, GatyoU32(ImVec4(part.color.x, part.color.y, part.color.z, 1)), text.c_str());
		at.x += font->CalcTextSizeA(titleSize, FLT_MAX, 0.0f, text.c_str()).x;
	}
	dl->PopClipRect();

	float glow = 0.25f + 0.15f * sinf((float)GatyoNow() * 4.0f);
	for (int i = 0; i < kSpSlots; i++) {
		ImVec2 smin(pos.x + pad + slot * (i % 9), pos.y + pad + header + slot * (i / 9));
		ImVec2 inMin(smin.x + slot * 0.05f, smin.y + slot * 0.05f);
		ImVec2 inMax(smin.x + slot * 0.95f, smin.y + slot * 0.95f);
		dl->AddRectFilled(inMin, inMax, GatyoU32(slotBg), slot * 0.06f);
		// borde hundido como el de la textura de slot del juego
		dl->AddLine(ImVec2(inMin.x, inMax.y), inMax, GatyoU32(ImVec4(1, 1, 1, 0.35f * alpha)));
		dl->AddLine(ImVec2(inMax.x, inMin.y), inMax, GatyoU32(ImVec4(1, 1, 1, 0.35f * alpha)));
		const NtItem& item = p.slots[i];
		if (!item.letter) continue;
		float icon = slot * 0.72f;
		ImVec2 imin(smin.x + (slot - icon) * 0.5f, smin.y + (slot - icon) * 0.5f);
		NtDrawItem(dl, item, imin, icon, slot * 0.42f, 1.0f);
		if (p.enchanted[i]) {
			dl->AddRectFilled(imin, ImVec2(imin.x + icon, imin.y + icon), GatyoU32(ImVec4(0.66f, 0.33f, 1.0f, glow)), icon * 0.15f);
		}
	}
}
