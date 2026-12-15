#pragma once
// HUD de efectos (pociones activas con su nivel y tiempo) y de armadura (las
// cuatro piezas, la mano y la segunda mano con su durabilidad), mas el texto
// de "modo" que la lista de modulos muestra junto a cada nombre.
//
// Mismo contrato de hilos que visuals_gatyo.h: el juego lee en NormalTick y
// publica una copia con su mutex; el overlay solo dibuja desde la copia.
//
// Direcciones de libminecraftpe.so 1.21.111 arm64 (IDA):
//   - Actor::getAllEffects (0xC958F24): el vector<MobEffectInstance> del
//     MobEffectsComponent (EnTT, hash 0xE6A1B550). Lo usa HudMobEffectsRenderer
//     (vtable _ZTV21HudMobEffectsRenderer, render en 0x6372744) para el jugador
//     local, asi que el componente siempre existe en el LocalPlayer. Una
//     entrada por id de efecto (0..36); las vacias tienen el id de NO_EFFECT
//     (0x10717570, se llena al arrancar).
//   - MobEffectInstance (ctor 0xCD5ED68, 128 bytes): id en + 0, duracion en
//     ticks en + 4 (-1 = infinito, el HUD del juego parpadea con < 200),
//     amplificador en + 32 (getDisplayName 0xCD5F370 arma "potion.potency.N").
//   - La durabilidad de las armaduras sale del NBT del stack ("Damage" en el
//     user data, ver shulkerpreview_gatyo.h); el maximo, de una tabla por nombre.

#include "Images/effect_atlas_gatyo.h"

struct EffectSnap {
	int id;
	int amplifier;
	int duration;  // ticks; -1 infinito
};

static const int kArmorHudSlots = 6;  // casco, pechera, pantalones, botas, mano, segunda mano
struct ArmorSnap {
	NtItem item;
	int damage = 0;
	int maxDamage = 0;
};

static std::mutex g_hudExtraMutex;
// reloj propio: el hilo del juego no toca el contexto de ImGui
static double HudExtraNow() {
	return std::chrono::duration<double>(std::chrono::steady_clock::now().time_since_epoch()).count();
}
static std::vector<EffectSnap> g_effectsShared;
static double g_effectsStamp = 0.0;
static ArmorSnap g_armorShared[kArmorHudSlots];

// Nombres y colores por id de efecto de Bedrock (MobEffect::getById).
static const char* const kEffectNames[37][2] = {
	{"", ""}, {"Velocidad", "Speed"}, {"Lentitud", "Slowness"}, {"Prisa", "Haste"},
	{"Fatiga minera", "Mining Fatigue"}, {"Fuerza", "Strength"}, {"Curación instantánea", "Instant Health"},
	{"Daño instantáneo", "Instant Damage"}, {"Impulso", "Jump Boost"}, {"Náuseas", "Nausea"},
	{"Regeneración", "Regeneration"}, {"Resistencia", "Resistance"}, {"Resistencia al fuego", "Fire Resistance"},
	{"Respiración acuática", "Water Breathing"}, {"Invisibilidad", "Invisibility"}, {"Ceguera", "Blindness"},
	{"Visión nocturna", "Night Vision"}, {"Hambre", "Hunger"}, {"Debilidad", "Weakness"}, {"Veneno", "Poison"},
	{"Descomposición", "Wither"}, {"Vida extra", "Health Boost"}, {"Absorción", "Absorption"},
	{"Saturación", "Saturation"}, {"Levitación", "Levitation"}, {"Veneno fatal", "Fatal Poison"},
	{"Poder del conducto", "Conduit Power"}, {"Caída lenta", "Slow Falling"}, {"Mal presagio", "Bad Omen"},
	{"Héroe de la aldea", "Hero of the Village"}, {"Oscuridad", "Darkness"}, {"Presagio de desafío", "Trial Omen"},
	{"Carga de viento", "Wind Charged"}, {"Tejido", "Weaving"}, {"Supuración", "Oozing"},
	{"Infestación", "Infested"}, {"Presagio de asalto", "Raid Omen"},
};

static const uint32_t kEffectColors[37] = {
	0xFFFFFF, 0x33EBFF, 0x8BAFE0, 0xD9C043, 0x4A4217, 0xFFC700, 0xF82423, 0xA9656A, 0xFDFF84, 0x551D4A,
	0xCD5CAB, 0x9146F0, 0xFF9900, 0x98DAC0, 0xF6F6F6, 0x1F1F23, 0xC2FF66, 0x587653, 0x484D48, 0x87A363,
	0x736156, 0xF87D23, 0x2552A5, 0xF82423, 0xCEFFFF, 0x4E9331, 0x1DC2D1, 0xF3CFB9, 0x0B6138, 0x44FF44,
	0x292721, 0x16A6A6, 0xBDC9FF, 0x78695A, 0x99FFA3, 0x8C9B8C, 0xDE4058,
};

static ImVec4 EffectColor(int id) {
	uint32_t c = kEffectColors[ImClamp(id, 0, 36)];
	// los muy oscuros (ceguera, oscuridad) se aclaran para que se lean
	ImVec4 v((c >> 16 & 0xFF) / 255.0f, (c >> 8 & 0xFF) / 255.0f, (c & 0xFF) / 255.0f, 1.0f);
	float lum = v.x * 0.3f + v.y * 0.59f + v.z * 0.11f;
	if (lum < 0.35f) v = GatyoMix(v, ImVec4(1, 1, 1, 1), 0.45f);
	return v;
}

static void EffectRoman(int level, char* out, size_t size) {
	static const char* const roman[] = {"", "I", "II", "III", "IV", "V", "VI", "VII", "VIII", "IX", "X"};
	if (level >= 1 && level <= 10) snprintf(out, size, "%s", roman[level]);
	else snprintf(out, size, "%d", level);
}

// Durabilidad maxima de Bedrock por nombre (0 = no se gasta).
static int ArmorMaxDamage(const char* name) {
	static const struct { const char* name; int max; } kTable[] = {
		{"leather_helmet", 55}, {"leather_chestplate", 80}, {"leather_leggings", 75}, {"leather_boots", 65},
		{"chainmail_helmet", 165}, {"chainmail_chestplate", 240}, {"chainmail_leggings", 225}, {"chainmail_boots", 195},
		{"iron_helmet", 165}, {"iron_chestplate", 240}, {"iron_leggings", 225}, {"iron_boots", 195},
		{"golden_helmet", 77}, {"golden_chestplate", 112}, {"golden_leggings", 105}, {"golden_boots", 91},
		{"diamond_helmet", 363}, {"diamond_chestplate", 528}, {"diamond_leggings", 495}, {"diamond_boots", 429},
		{"netherite_helmet", 407}, {"netherite_chestplate", 592}, {"netherite_leggings", 555}, {"netherite_boots", 481},
		{"turtle_helmet", 275}, {"elytra", 432}, {"shield", 336}, {"trident", 250}, {"mace", 500},
		{"bow", 384}, {"crossbow", 464}, {"fishing_rod", 384}, {"flint_and_steel", 64}, {"shears", 238},
		{"wooden_sword", 59}, {"stone_sword", 131}, {"iron_sword", 250}, {"golden_sword", 32},
		{"diamond_sword", 1561}, {"netherite_sword", 2031},
		{"wooden_axe", 59}, {"stone_axe", 131}, {"iron_axe", 250}, {"golden_axe", 32},
		{"diamond_axe", 1561}, {"netherite_axe", 2031},
		{"wooden_pickaxe", 59}, {"stone_pickaxe", 131}, {"iron_pickaxe", 250}, {"golden_pickaxe", 32},
		{"diamond_pickaxe", 1561}, {"netherite_pickaxe", 2031},
		{"wooden_shovel", 59}, {"stone_shovel", 131}, {"iron_shovel", 250}, {"golden_shovel", 32},
		{"diamond_shovel", 1561}, {"netherite_shovel", 2031},
	};
	if (!name || !*name) return 0;
	for (const auto& e : kTable) {
		if (strcmp(e.name, name) == 0) return e.max;
	}
	return 0;
}

#if defined(__aarch64__)
namespace GatyoEffects {
	enum : uintptr_t {
		ActorGetAllEffects = 0xC958F24,  // Actor::getAllEffects() const
		NoEffect = 0x10717570,           // MobEffectInstance::NO_EFFECT
	};
	static const int kInstanceSize = 128;
	static const int kInstanceDuration = 4;
	static const int kInstanceAmplifier = 32;
	static const int kMaxId = 36;
}

static void EffectsRead(LocalPlayer* lp, std::vector<EffectSnap>& out) {
	char** vec = OffhandFn<char** (*)(void*)>(GatyoEffects::ActorGetAllEffects)(lp);
	if (!vec) return;
	char* begin = vec[0];
	char* end = vec[1];
	if (!begin || end < begin || (end - begin) % GatyoEffects::kInstanceSize || (end - begin) / GatyoEffects::kInstanceSize > 64) return;
	uint32_t none = *(uint32_t*)(OffhandBase() + GatyoEffects::NoEffect);
	for (char* e = begin; e < end; e += GatyoEffects::kInstanceSize) {
		uint32_t id = *(uint32_t*)e;
		if (id == none || id == 0 || id > GatyoEffects::kMaxId) continue;
		int duration = *(int*)(e + GatyoEffects::kInstanceDuration);
		if (duration == 0 || duration < -1) continue;
		int amplifier = *(int*)(e + GatyoEffects::kInstanceAmplifier);
		out.push_back({(int)id, ImClamp(amplifier, 0, 255), duration});
	}
}

static ArmorSnap ArmorFromStack(void* stack) {
	ArmorSnap snap;
	snap.item = NtItemFromStack(stack);
	if (!snap.item.letter || !stack) return snap;
	snap.maxDamage = ArmorMaxDamage(AcItemName(stack));
	void* userData = *(void**)((char*)stack + GatyoNbt::kStackUserData);
	if (snap.maxDamage > 0 && userData) snap.damage = ImClamp(SpNumber(userData, "Damage", 0), 0, snap.maxDamage);
	return snap;
}

static void ArmorRead(LocalPlayer* lp, ArmorSnap* out) {
	char* equip = OffhandFn<char* (*)(void*)>(Ac::ActorEquipment)((char*)lp + 8);
	void* armor = equip ? *(void**)(equip + Ac::kEquipmentArmor) : nullptr;
	for (int slot = 0; slot < 4; slot++) out[slot] = armor ? ArmorFromStack(OffhandSlotItem(armor, slot)) : ArmorSnap();
	int held = AcClientSlot(lp);
	void* container = OffhandContainer(lp);
	out[4] = container && held >= 0 && held < kAcHotbarSlots ? ArmorFromStack(OffhandSlotItem(container, held)) : ArmorSnap();
	out[5] = ArmorFromStack(OffhandFn<void* (*)(void*)>(GatyoInventory::ActorGetOffhandSlot)(lp));
}
#endif

// Desde NormalTick.
void HudExtraOnNormalTick(LocalPlayer* lp) {
	std::vector<EffectSnap> effects;
	ArmorSnap armor[kArmorHudSlots];
#if defined(__aarch64__)
	if (effectsHud) EffectsRead(lp, effects);
	if (armorHud) ArmorRead(lp, armor);
#endif
	std::lock_guard<std::mutex> lock(g_hudExtraMutex);
	g_effectsShared.swap(effects);
	g_effectsStamp = HudExtraNow();
	for (int i = 0; i < kArmorHudSlots; i++) g_armorShared[i] = armor[i];
}

// Al salir del mundo.
void HudExtraReset() {
	std::lock_guard<std::mutex> lock(g_hudExtraMutex);
	g_effectsShared.clear();
	for (ArmorSnap& a : g_armorShared) a = ArmorSnap();
}

// ---------------------------------------------------------------------------
// Overlay
// ---------------------------------------------------------------------------
static GLuint EffectAtlasTexture() {
	static GLuint texture = 0;
	static bool tried = false;
	if (!tried) {
		tried = true;
		texture = CreateTextureFromMemoryPNG(const_cast<unsigned char*>(kEffectAtlasPng), (int)sizeof(kEffectAtlasPng));
		if (texture) {
			glBindTexture(GL_TEXTURE_2D, texture);
			glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
			glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
		}
	}
	return texture;
}

static void DrawEffectIcon(ImDrawList* dl, int id, ImVec2 min, float size, float alpha) {
	GLuint tex = (kEffectAtlasHasIcon >> id) & 1 ? EffectAtlasTexture() : 0;
	if (tex) {
		float cw = 1.0f / kEffectAtlasCols, ch = 1.0f / kEffectAtlasRows;
		ImVec2 uv0((id % kEffectAtlasCols) * cw, (id / kEffectAtlasCols) * ch);
		dl->AddImage((ImTextureID)(intptr_t)tex, min, ImVec2(min.x + size, min.y + size), uv0, ImVec2(uv0.x + cw, uv0.y + ch),
		             GatyoU32(ImVec4(1, 1, 1, alpha)));
		return;
	}
	// sin icono (instantaneos, saturacion): un punto del color del efecto
	dl->AddCircleFilled(ImVec2(min.x + size * 0.5f, min.y + size * 0.5f), size * 0.32f, GatyoU32(GatyoAlpha(EffectColor(id), alpha)));
}

static void RenderEffectsHud(ImDrawList* dl, bool preview) {
	std::vector<EffectSnap> effects;
	double stamp;
	{
		std::lock_guard<std::mutex> lock(g_hudExtraMutex);
		effects = g_effectsShared;
		stamp = g_effectsStamp;
	}
	bool sample = false;
	if (inMenu) effects.clear();
	if (effects.empty()) {
		if (!preview) return;
		// en el editor: ejemplos para poder ubicarlo
		effects = {{1, 1, 1800}, {5, 0, 900}, {12, 0, 2400}};
		sample = true;
	}
	GatyoPalette p = GatyoGetPalette();
	float s = scaleGlobal * ImClamp(effectsHudScale, 0.5f, 2.5f);
	float fontSize = 20.0f * s;
	float icon = effectsHudIcons ? 26.0f * s : 0.0f;
	float pad = 7.0f * s;
	float gap = 6.0f * s;
	float rowH = ImMax(icon, fontSize * 2.0f) + pad;
	// la duracion llega a 20 por segundo: se descuenta lo que paso desde entonces
	float elapsedTicks = sample ? 0.0f : (float)(HudExtraNow() - stamp) * 20.0f;
	int lang = uiLang == 1 ? 1 : 0;

	struct Line { int id; std::string name, time; float textW; bool ending; };
	std::vector<Line> lines;
	for (const EffectSnap& e : effects) {
		Line l;
		l.id = e.id;
		char level[16] = "";
		if (e.amplifier > 0) EffectRoman(e.amplifier + 1, level, sizeof(level));
		l.name = std::string(kEffectNames[ImClamp(e.id, 0, 36)][lang]) + (level[0] ? std::string(" ") + level : "");
		if (e.duration < 0) {
			l.time = T(S_EffectInfinite);
			l.ending = false;
		} else {
			int ticks = ImMax(0, e.duration - (int)elapsedTicks);
			int secs = (ticks + 19) / 20;
			char buf[24];
			if (secs >= 3600) snprintf(buf, sizeof(buf), "%d:%02d:%02d", secs / 3600, secs / 60 % 60, secs % 60);
			else snprintf(buf, sizeof(buf), "%d:%02d", secs / 60, secs % 60);
			l.time = buf;
			l.ending = ticks < 200;
		}
		l.textW = ImMax(HudTextWidth(l.name.c_str(), fontSize), HudTextWidth(l.time.c_str(), fontSize * 0.9f));
		lines.push_back(l);
	}
	// en orden de id, como la pantalla de efectos del juego
	std::stable_sort(lines.begin(), lines.end(), [](const Line& a, const Line& b) { return a.id < b.id; });

	ImVec2 origin = HudGetPos(HUD_EFFECTS);
	float cellW = 0.0f;
	for (const Line& l : lines) cellW = ImMax(cellW, pad * 2.0f + (icon > 0 ? icon + gap : 0.0f) + l.textW);
	ImVec2 size = effectsHudVertical ? ImVec2(cellW, rowH * lines.size() + pad)
	                                 : ImVec2(cellW * lines.size() + gap * (lines.size() - 1), rowH + pad);
	ImVec2 max(origin.x + size.x, origin.y + size.y);
	GatyoGlassPanel(dl, origin, max, 1.0f, false);
	float blink = 0.55f + 0.45f * sinf((float)ImGui::GetTime() * 7.0f);
	for (size_t i = 0; i < lines.size(); i++) {
		const Line& l = lines[i];
		ImVec2 cell = effectsHudVertical ? ImVec2(origin.x, origin.y + rowH * i) : ImVec2(origin.x + (cellW + gap) * i, origin.y);
		float alpha = effectsHudBlink && l.ending ? blink : 1.0f;
		float x = cell.x + pad;
		float textTop = cell.y + pad + (rowH - pad - fontSize * 1.9f) * 0.5f;
		if (icon > 0) {
			DrawEffectIcon(dl, l.id, ImVec2(x, cell.y + pad + (rowH - pad - icon) * 0.5f), icon, alpha);
			x += icon + gap;
		}
		ImVec4 nameColor = effectsHudColors ? EffectColor(l.id) : p.text;
		dl->AddText(nullptr, fontSize, ImVec2(x + 1.2f * s, textTop + 1.2f * s), GatyoU32(GatyoAlpha(GatyoState::Shadow, 0.5f * alpha)), l.name.c_str());
		dl->AddText(nullptr, fontSize, ImVec2(x, textTop), GatyoU32(GatyoAlpha(nameColor, alpha)), l.name.c_str());
		ImVec4 timeColor = l.ending ? GatyoState::Danger : p.muted;
		dl->AddText(nullptr, fontSize * 0.9f, ImVec2(x, textTop + fontSize * 0.98f), GatyoU32(GatyoAlpha(timeColor, alpha)), l.time.c_str());
	}
	HudRegister(HUD_EFFECTS, origin, max);
}

static void RenderArmorHud(ImDrawList* dl, bool preview) {
	ArmorSnap armor[kArmorHudSlots];
	{
		std::lock_guard<std::mutex> lock(g_hudExtraMutex);
		for (int i = 0; i < kArmorHudSlots; i++) armor[i] = g_armorShared[i];
	}
	int count = armorHudHands ? kArmorHudSlots : 4;
	bool any = false;
	for (int i = 0; i < count; i++) any |= armor[i].item.letter != 0;
	if (inMenu) any = false;
	if (!any) {
		if (!preview) return;
		static const char* const sample[kArmorHudSlots] = {"netherite_helmet", "netherite_chestplate", "netherite_leggings", "netherite_boots", "netherite_sword", "totem_of_undying"};
		for (int i = 0; i < kArmorHudSlots; i++) {
			armor[i].item = NtItemFromName(sample[i], 1);
			armor[i].maxDamage = ArmorMaxDamage(sample[i]);
			armor[i].damage = armor[i].maxDamage / (i + 2);
		}
	}
	GatyoPalette p = GatyoGetPalette();
	float s = scaleGlobal * ImClamp(armorHudScale, 0.5f, 2.5f);
	float icon = 34.0f * s;
	float pad = 6.0f * s;
	float fontSize = 16.0f * s;
	float textH = armorHudDurability ? fontSize + 2.0f * s : 0.0f;
	float barH = armorHudDurability ? 3.0f * s : 0.0f;
	float cellW = ImMax(icon, armorHudDurability ? HudTextWidth("100%", fontSize) : 0.0f) + pad;
	float cellH = icon + textH + barH + pad;
	ImVec2 origin = HudGetPos(HUD_ARMOR);
	ImVec2 size = armorHudVertical ? ImVec2(cellW + pad, cellH * count + pad) : ImVec2(cellW * count + pad, cellH + pad);
	ImVec2 max(origin.x + size.x, origin.y + size.y);
	GatyoGlassPanel(dl, origin, max, 1.0f, false);
	for (int i = 0; i < count; i++) {
		ImVec2 cell = armorHudVertical ? ImVec2(origin.x + pad, origin.y + pad + cellH * i) : ImVec2(origin.x + pad + cellW * i, origin.y + pad);
		const ArmorSnap& a = armor[i];
		ImVec2 imin(cell.x + (cellW - pad - icon) * 0.5f, cell.y);
		if (!a.item.letter) {
			dl->AddRect(imin, ImVec2(imin.x + icon, imin.y + icon), GatyoU32(GatyoAlpha(p.border, 0.5f)), icon * 0.12f);
			continue;
		}
		NtDrawItem(dl, a.item, imin, icon, fontSize * 1.2f, 1.0f);
		if (!armorHudDurability || a.maxDamage <= 0) continue;
		float left = 1.0f - (float)a.damage / a.maxDamage;
		ImVec4 color = GatyoMix(GatyoState::Danger, GatyoState::Healthy, ImSaturate(left));
		char pct[8];
		snprintf(pct, sizeof(pct), "%d%%", (int)(left * 100.0f + 0.5f));
		float tw = HudTextWidth(pct, fontSize);
		float ty = imin.y + icon + 1.0f * s;
		dl->AddText(nullptr, fontSize, ImVec2(cell.x + (cellW - pad - tw) * 0.5f, ty), GatyoU32(color), pct);
		ImVec2 bMin(imin.x, ty + fontSize + 1.0f * s), bMax(imin.x + icon, ty + fontSize + 1.0f * s + barH);
		dl->AddRectFilled(bMin, bMax, GatyoU32(GatyoAlpha(GatyoState::Shadow, 0.7f)));
		dl->AddRectFilled(bMin, ImVec2(bMin.x + icon * ImSaturate(left), bMax.y), GatyoU32(color));
	}
	HudRegister(HUD_ARMOR, origin, max);
}

// Llamado por RenderHud (render_extras.h).
void RenderExtraHud(ImDrawList* dl, bool preview) {
	if (effectsHud) RenderEffectsHud(dl, preview);
	if (armorHud) RenderArmorHud(dl, preview);
}

// ---------------------------------------------------------------------------
// Modo de cada modulo en la lista de modulos activos
// ---------------------------------------------------------------------------
std::string TimerSuffix();  // timer_gatyo.h

std::string ArrayListModeOf(int mod) {
	char buf[48];
	switch (mod) {
		case MOD_timer:
			return TimerSuffix();
		case MOD_killAura:
			snprintf(buf, sizeof(buf), "%.1f", killRange);
			return buf;
		case MOD_mobAura:
			snprintf(buf, sizeof(buf), "%.1f", mobAuraRange);
			return buf;
		case MOD_gatoAuraX:
			return gaxRotationMode == GAX_ROT_NONE ? T(S_GaxRotNone) : kGaxRotNames[ImClamp(gaxRotationMode, 0, GAX_ROT_COUNT - 1)];
#if defined(__aarch64__)
		case MOD_plus999Aura:
			return p9RotationMode == P9_ROT_NONE ? T(S_GaxRotNone) : kP9RotNames[ImClamp(p9RotationMode, 0, P9_ROT_COUNT - 1)];
#endif
		case MOD_offhand:
			return offhandSmart ? T(S_OffhandSmartShort) : T(offhandItem == 1 ? S_OffhandShield : S_OffhandTotem);
		case MOD_welcomer:
			return welcomerPublic ? "Chat" : "";
		case MOD_chatModule:
			return chatFancy ? "Fancy" : "";
	}
	return "";
}

// ---------------------------------------------------------------------------
// Ajustes (pagina HUD y filas del ClickGUI). `narrow`: etiqueta arriba.
// ---------------------------------------------------------------------------
void DrawEffectsHudSettings(float width, bool narrow) {
	ImGui::PushID("effectshud");
	ModToggle(MOD_effectsHudIcons);
	if (!narrow) ImGui::SameLine();
	ModToggle(MOD_effectsHudColors);
	ModToggle(MOD_effectsHudVertical);
	if (!narrow) ImGui::SameLine();
	ModToggle(MOD_effectsHudBlink);
	ImGui::PushItemWidth(width);
	if (narrow) MutedText(T(S_HudScale));
	ImGui::SliderFloat(narrow ? "##scale" : TL(S_HudScale), &effectsHudScale, 0.5f, 2.5f, "%.2fx");
	ImGui::PopItemWidth();
	ImGui::PopID();
}

void DrawArmorHudSettings(float width, bool narrow) {
	ImGui::PushID("armorhud");
	ModToggle(MOD_armorHudVertical);
	if (!narrow) ImGui::SameLine();
	ModToggle(MOD_armorHudDurability);
	if (!narrow) ImGui::SameLine();
	ModToggle(MOD_armorHudHands);
	ImGui::PushItemWidth(width);
	if (narrow) MutedText(T(S_HudScale));
	ImGui::SliderFloat(narrow ? "##scale" : TL(S_HudScale), &armorHudScale, 0.5f, 2.5f, "%.2fx");
	ImGui::PopItemWidth();
	ImGui::PopID();
}

bool ArrayListHidden(int mod);                 // render_extras.h
void ArrayListSetHidden(int mod, bool hidden);

// Que modulos pueden salir en la lista: un combo con una casilla por modulo
// (los que tienen MF_LIST), agrupados por pagina.
static void DrawArrayListModulePicker(bool narrow) {
	int listed = 0, shown = 0;
	for (int i = 0; i < MOD_COUNT; i++) {
		if (!(kModules[i].flags & MF_LIST)) continue;
		listed++;
		if (!ArrayListHidden(i)) shown++;
	}
	std::string preview = shown == listed ? std::string(T(S_AlModulesAll)) : TF(S_AlModulesCount, shown, listed);
	if (narrow) MutedText(T(S_AlModules));
	if (ImGui::BeginCombo(narrow ? "##modules" : TL(S_AlModules), preview.c_str(), ImGuiComboFlags_HeightLarge)) {
		bool showAll = ImGui::Button(TL(S_AlShowAll));
		ImGui::SameLine();
		bool hideAll = ImGui::Button(TL(S_AlHideAll));
		if (showAll || hideAll) {
			for (int i = 0; i < MOD_COUNT; i++) {
				if (kModules[i].flags & MF_LIST) ArrayListSetHidden(i, hideAll);
			}
		}
		GatyoPalette palette = GatyoGetPalette();
		for (int page = 0; page < PAGE_COUNT; page++) {
			bool header = false;
			// con "Ocultar visuales" esa pagina no sale igual: se ve apagada
			ImGui::BeginDisabled(alHideVisuals && page == PAGE_VISUALS);
			for (int i = 0; i < MOD_COUNT; i++) {
				if (kModules[i].page != page || !(kModules[i].flags & MF_LIST)) continue;
				if (!header) {
					ImGui::PushStyleColor(ImGuiCol_Text, palette.accent);
					ImGui::TextUnformatted(T(kPageNames[page]));
					ImGui::PopStyleColor();
					header = true;
				}
				bool show = !ArrayListHidden(i);
				ImGui::PushID(i);
				if (ImGui::Checkbox(ModName(i), &show)) ArrayListSetHidden(i, !show);
				ImGui::PopID();
			}
			ImGui::EndDisabled();
		}
		ImGui::EndCombo();
	}
	Tip(S_TipAlModules);
}

void DrawArrayListSettings(float width, bool narrow) {
	static const StrId aligns[] = {S_AlAlignAuto, S_AlAlignRight, S_AlAlignLeft};
	static const StrId sorts[] = {S_AlSortWidth, S_AlSortName, S_AlSortCategory};
	static const StrId colors[] = {S_AlColorPalette, S_AlColorCustom, S_AlColorWhite};
	static const StrId bars[] = {S_AlBarOuter, S_AlBarInner, S_AlBarNone, S_AlBarOutline};
	ImGui::PushID("arraylist");
	ImGui::PushItemWidth(width);
	auto label = [&](StrId id, const char* hidden) {
		if (narrow) MutedText(T(id));
		return narrow ? hidden : TL(id);
	};
	DrawArrayListModulePicker(narrow);
	ComboT(label(S_AlAlign, "##align"), &alAlign, aligns, IM_ARRAYSIZE(aligns));
	Tip(S_TipAlAlign);
	if (!narrow) ImGui::SameLine();
	ComboT(label(S_AlSort, "##sort"), &alSort, sorts, IM_ARRAYSIZE(sorts));
	ComboT(label(S_AlColorMode, "##color"), &alColorMode, colors, IM_ARRAYSIZE(colors));
	if (alColorMode == 1) {
		ImGui::SameLine();
		ImGui::ColorEdit3("##alcolor", alColor, ImGuiColorEditFlags_NoInputs);
	}
	if (!narrow) ImGui::SameLine();
	ComboT(label(S_AlBarStyle, "##bar"), &alBarStyle, bars, IM_ARRAYSIZE(bars));
	ImGui::SliderFloat(label(S_AlBgOpacity, "##bg"), &alBgOpacity, 0.0f, 1.0f, "%.2f");
	if (!narrow) ImGui::SameLine();
	ImGui::SliderFloat(label(S_AlTextScale, "##text"), &alTextScale, 0.6f, 1.8f, "%.2fx");
	ImGui::PopItemWidth();
	ModToggle(MOD_alShadow);
	if (!narrow) ImGui::SameLine();
	ModToggle(MOD_alSuffix);
	if (!narrow) ImGui::SameLine();
	ModToggle(MOD_alLowercase);
	ModToggle(MOD_alAnimate);
	if (!narrow) ImGui::SameLine();
	ModToggle(MOD_alHideVisuals);
	ImGui::PopID();
}
