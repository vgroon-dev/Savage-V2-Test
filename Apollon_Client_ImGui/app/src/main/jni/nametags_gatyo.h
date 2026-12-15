#pragma once
// Nametags portado de GatoClient (NoveraNametags.cpp): un recuadro sobre cada
// jugador con su nombre, los totems que uso (" -N" con el degradado de la
// paleta), el nombre de los amigos en degradado y, arriba, la segunda mano, la
// armadura y el item de la mano con su cantidad.
//
// Igual que el original, el hilo del juego arma la lista (NametagsOnNormalTick)
// y el overlay solo dibuja la ultima copia.
//
// La posicion no sale del tick: en LocalPlayer::normalTick el jugador todavia
// no se movio (va un tick atrasado) y repartir el tick con un reloj propio no
// coincide con lo que dibuja el juego, asi que al moverse el recuadro quedaba
// atras del cuerpo. En cada frame (NametagsOnFrame, desde setupFog) se lee lo
// mismo que usa el juego para dibujar a cada jugador: su posicion anterior y
// la actual del StateVector, mezcladas con el alpha del reloj (TimerAlpha), y
// la camara de ese frame. El overlay dibuja el recuadro a la misma distancia
// de su camara. Si eso falta, se interpola entre ticks como antes.
//
// Los iconos salen del atlas de items (Images/item_atlas_gatyo.h, generado con
// tools/gen_item_atlas.py) y se eligen por el nombre del item (Item + 0xF0, ver
// AcItemName). Lo que no tiene icono se dibuja como un cuadro con su inicial.
// Fuera del original: la vida junto al nombre y los colores del nombre del
// servidor (opcionales). Los tags de mobs e items tirados no se portaron.

#include "Images/item_atlas_gatyo.h"
#include <unordered_map>

static const int kNtSlots = 6;  // segunda mano, casco, pechera, pantalones, botas, mano

struct NtItem {
	int16_t icon = -1;  // celda del atlas, -1 = sin icono
	uint8_t count = 0;
	char letter = 0;    // 0 = slot vacio
};

struct NtTag {
	std::string name;     // nombre de la cuenta (amigos)
	std::string nameTag;  // nametag con los colores del servidor
	glm::vec3 eye, prevEye;
	int health = 0, pops = 0;
	bool isFriend = false, self = false;
	uintptr_t actor = 0;  // para buscar su posicion del frame; nunca se desreferencia aca
	NtItem items[kNtSlots];
};

// Lo que NametagsOnFrame lee en cada frame.
struct NtActorRef {
	uintptr_t actor;
	glm::vec3 tickEye;  // posicion del tick: descarta lecturas de un actor ya borrado
};

struct NtFramePos {
	uintptr_t actor;
	glm::vec3 eye;
};

static std::mutex g_ntMutex;
static std::vector<NtTag> g_ntShared;  // la escribe el juego con g_ntMutex
static double g_ntStamp = 0.0;         // cuando se publico (para interpolar)
static std::vector<NtActorRef> g_ntActors;
static std::vector<NtFramePos> g_ntFrame;  // posiciones del ultimo frame del juego
static glm::vec3 g_ntFrameCam;             // y su camara
static double g_ntFrameStamp = -100.0;
static int g_ntTickTid = 0;
static const float kNtFrameMaxDrift = 12.0f;  // del tick al frame no se mueve mas que esto
static const double kNtFrameMaxAge = 0.25;

// La tabla viene ordenada por nombre (orden de bytes, el de strcmp).
static int NtIconIndex(const char* name) {
	int lo = 0, hi = (int)IM_ARRAYSIZE(kItemAtlasEntries) - 1;
	while (lo <= hi) {
		int mid = (lo + hi) / 2;
		int c = strcmp(kItemAtlasEntries[mid].name, name);
		if (c == 0) return kItemAtlasEntries[mid].cell;
		if (c < 0) lo = mid + 1;
		else hi = mid - 1;
	}
	return -1;
}

// aux >= 0 busca primero la variante "nombre#aux" (pociones, flechas con
// efecto, camas) y si no hay, el icono comun del item.
static NtItem NtItemFromName(const char* name, int count, int aux = -1) {
	NtItem out;
	if (!name || !*name) return out;
	out.icon = -1;
	if (aux >= 0) {
		char variant[96];
		snprintf(variant, sizeof(variant), "%s#%d", name, aux);
		out.icon = (int16_t)NtIconIndex(variant);
	}
	if (out.icon < 0) out.icon = (int16_t)NtIconIndex(name);
	out.count = (uint8_t)ImClamp(count, 0, 255);
	out.letter = (char)toupper((unsigned char)name[0]);
	return out;
}

#if defined(__aarch64__)
static NtItem NtItemFromStack(void* stack) {
	return NtItemFromName(AcItemName(stack), AcStackCount(stack), AcStackAux(stack));
}

static void NtReadItems(Player* p, NtItem* items) {
	items[0] = NtItemFromStack(OffhandFn<void* (*)(void*)>(GatyoInventory::ActorGetOffhandSlot)(p));
	char* equip = OffhandFn<char* (*)(void*)>(Ac::ActorEquipment)((char*)p + 8);
	void* armor = equip ? *(void**)(equip + Ac::kEquipmentArmor) : nullptr;
	for (int slot = 0; slot < 4; slot++) items[1 + slot] = armor ? NtItemFromStack(OffhandSlotItem(armor, slot)) : NtItem();
	// mano: el slot elegido de su inventario (lo actualiza el MobEquipment del servidor)
	int held = AcClientSlot((LocalPlayer*)p);
	void* container = OffhandContainer((LocalPlayer*)p);
	items[5] = container && held >= 0 && held < kAcHotbarSlots ? NtItemFromStack(OffhandSlotItem(container, held)) : NtItem();
}

// El jugador falso virtual no tiene actor: lleva el equipo del ajuste.
static void NtFakeItems(NtItem* items) {
	int set = ImClamp(fakePlayerArmor, 0, 3);
	auto bare = [](const char* full) { return full ? strchr(full, ':') + 1 : nullptr; };
	items[0] = FakePlayerHoldsTotem() ? NtItemFromName("totem_of_undying", 1) : NtItem();
	for (int slot = 0; slot < 4; slot++) items[1 + slot] = NtItemFromName(bare(kNpcGear[set][slot]), 1);
	items[5] = NtItemFromName(bare(kNpcGear[set][4]), 1);
}
#endif

// Desde NormalTick, despues de armar nearPlayerList (y del jugador falso).
static void NametagsOnNormalTick(LocalPlayer* lp, const std::vector<Player*>& players) {
	static std::unordered_map<std::string, glm::vec3> lastEye;
	if (!nametags || !lp) {
		std::lock_guard<std::mutex> lock(g_ntMutex);
		g_ntShared.clear();
		g_ntActors.clear();
		lastEye.clear();
		return;
	}
	g_ntTickTid = gettid();
	std::vector<NtTag> tags;
	auto push = [&](NtTag& tag) {
		auto it = lastEye.find(tag.name);
		// un salto grande (teleport, reaparecer) no se interpola
		tag.prevEye = it != lastEye.end() && glm::length(it->second - tag.eye) < 6.0f ? it->second : tag.eye;
		tags.push_back(std::move(tag));
	};
	for (const PlayerStruct& p : nearPlayerList) {
		if (p.isBot) continue;
		NtTag tag;
		tag.name = p.nickname;
		tag.nameTag = p.nameTag.empty() ? p.nickname : p.nameTag;
		tag.eye = glm::vec3(p.position.x, p.position.y, p.position.z);
		tag.health = p.health;
		tag.pops = p.pops;
		tag.isFriend = p.isFriend;
#if defined(__aarch64__)
		Player* actor = nullptr;
		for (Player* a : players) {
			if ((Actor*)a != (Actor*)lp && a->getName() == p.nickname) { actor = a; break; }
		}
		tag.actor = (uintptr_t)actor;
		if (ntArmor) {
			if (actor) NtReadItems(actor, tag.items);
			else if (p.nickname == kFakePlayerName) NtFakeItems(tag.items);
		}
#endif
		push(tag);
	}
	if (ntSelf) {
		NtTag tag;
		tag.name = lp->getName();
		tag.nameTag = lp->getNameTag();
		if (tag.nameTag.empty()) tag.nameTag = tag.name;
		const vec3_t* pos = lp->getPosition();
		tag.eye = glm::vec3(pos->x, pos->y, pos->z);
		tag.health = lp->getHealth();
		auto pops = g_popCounts.find(tag.name);
		if (pops != g_popCounts.end()) tag.pops = pops->second;
		tag.self = true;
		tag.actor = (uintptr_t)lp;
#if defined(__aarch64__)
		if (ntArmor) NtReadItems((Player*)lp, tag.items);
#endif
		push(tag);
	}
	lastEye.clear();
	std::vector<NtActorRef> refs;
	for (const NtTag& t : tags) {
		lastEye[t.name] = t.eye;
		if (t.actor) refs.push_back({t.actor, t.eye});
	}
	std::lock_guard<std::mutex> lock(g_ntMutex);
	g_ntShared.swap(tags);
	g_ntActors.swap(refs);
	g_ntStamp = GatyoNow();
}

// Desde LevelRendererPlayer::setupFog: el frame ya corrio sus ticks y tiene su
// camara puesta (la niebla depende de donde esta). Los actores son los del
// ultimo tick; si alguno se borro despues, la lectura segura falla o da algo
// lejos de su posicion del tick y se descarta.
static void NametagsOnFrame() {
#if defined(__aarch64__)
	if (!nametags || panic || inMenu || !CI) return;
	std::vector<NtActorRef> refs;
	{
		std::lock_guard<std::mutex> lock(g_ntMutex);
		refs = g_ntActors;
	}
	if (refs.empty()) return;
	float alpha = 0.0f;
	if (!TimerAlpha(CI, alpha)) return;
	LevelRenderer* lr = CI->getLevelRenderer();
	LevelRendererCamera* camera = lr ? lr->getLevelRendererPlayer() : nullptr;
	if (!camera) return;
	const vec3_t& cam = camera->getCameraPos();
	std::vector<NtFramePos> frame;
	frame.reserve(refs.size());
	for (const NtActorRef& ref : refs) {
		// StateVectorComponent: posicion + 0, anterior + 12
		uintptr_t state = 0;
		float sv[6];
		if (!ExSafeRead(ref.actor + Fields64::GetPosition, &state, 8) || !state || !ExSafeRead(state, sv, sizeof(sv))) continue;
		glm::vec3 pos(sv[0], sv[1], sv[2]), old(sv[3], sv[4], sv[5]);
		glm::vec3 eye = old + (pos - old) * alpha;
		if (!std::isfinite(eye.x) || !std::isfinite(eye.y) || !std::isfinite(eye.z)) continue;
		if (glm::length(eye - ref.tickEye) > kNtFrameMaxDrift) continue;
		frame.push_back({ref.actor, eye});
	}
	// GATYO_PROBE: en que hilo corre y con que alpha
	static int probes = 0;
	if (probes < 2) {
		probes++;
		__android_log_print(ANDROID_LOG_WARN, "Savage", "nametags: frame alpha %.2f hilo %d (tick %d) %d/%d", alpha, (int)gettid(),
			g_ntTickTid, (int)frame.size(), (int)refs.size());
	}
	std::lock_guard<std::mutex> lock(g_ntMutex);
	g_ntFrame.swap(frame);
	g_ntFrameCam = glm::vec3(cam.x, cam.y, cam.z);
	g_ntFrameStamp = GatyoNow();
#endif
}

static void NametagsReset() {
	std::lock_guard<std::mutex> lock(g_ntMutex);
	g_ntShared.clear();
	g_ntActors.clear();
	g_ntFrame.clear();
	g_ntFrameStamp = -100.0;
}

// ---------------------------------------------------------------------------
// Render
// ---------------------------------------------------------------------------
// Una sola textura para todos los iconos; se sube la primera vez que se dibuja.
static GLuint NtAtlasTexture() {
	static GLuint texture = 0;
	static bool tried = false;
	if (!tried) {
		tried = true;
		texture = CreateTextureFromMemoryPNG(kItemAtlasPng, (int)sizeof(kItemAtlasPng));
		if (texture) {
			// pixel art: sin suavizado al agrandarlo
			glBindTexture(GL_TEXTURE_2D, texture);
			glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
			glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
		}
	}
	return texture;
}

static void NtOutlinedText(ImDrawList* dl, float size, ImVec2 pos, ImU32 color, const char* text, float alpha) {
	ImU32 shadow = GatyoU32(ImVec4(0, 0, 0, 0.8f * alpha));
	dl->AddText(nullptr, size, ImVec2(pos.x + 1, pos.y + 1), shadow, text);
	dl->AddText(nullptr, size, pos, color, text);
}

// Texto con el degradado de la paleta, letra por letra.
static void NtGradientText(ImDrawList* dl, ImFont* font, float size, ImVec2 pos, const std::string& text, float alpha) {
	ImU32 shadow = GatyoU32(ImVec4(0, 0, 0, 0.8f * alpha));
	const char* s = text.c_str();
	const char* end = s + text.size();
	while (s < end) {
		unsigned int c = 0;
		int len = ImTextCharFromUtf8(&c, s, end);
		if (len <= 0) break;
		std::string glyph(s, len);
		float w = font->CalcTextSizeA(size, FLT_MAX, 0.0f, glyph.c_str()).x;
		ImU32 color = GatyoU32(GatyoVisualColor(ImVec2(pos.x + w * 0.5f, pos.y), alpha));
		dl->AddText(font, size, ImVec2(pos.x + 1, pos.y + 1), shadow, glyph.c_str());
		dl->AddText(font, size, pos, color, glyph.c_str());
		pos.x += w;
		s += len;
	}
}

static void NtDrawItem(ImDrawList* dl, const NtItem& item, ImVec2 min, float size, float fontSize, float alpha) {
	ImVec2 max(min.x + size, min.y + size);
	GLuint tex = item.icon >= 0 ? NtAtlasTexture() : 0;
	if (tex) {
		float cw = 1.0f / kItemAtlasCols, ch = 1.0f / kItemAtlasRows;
		ImVec2 uv0((item.icon % kItemAtlasCols) * cw, (item.icon / kItemAtlasCols) * ch);
		dl->AddImage((ImTextureID)(intptr_t)tex, min, max, uv0, ImVec2(uv0.x + cw, uv0.y + ch), GatyoU32(ImVec4(1, 1, 1, alpha)));
	} else {
		// sin textura: un cuadro con la inicial del item
		dl->AddRectFilled(min, max, GatyoU32(ImVec4(0.1f, 0.1f, 0.12f, 0.7f * alpha)), size * 0.18f);
		dl->AddRect(min, max, GatyoU32(ImVec4(1, 1, 1, 0.35f * alpha)), size * 0.18f);
		char letter[2] = {item.letter, 0};
		ImVec2 ts = ImGui::GetFont()->CalcTextSizeA(fontSize, FLT_MAX, 0.0f, letter);
		dl->AddText(nullptr, fontSize, ImVec2(min.x + (size - ts.x) * 0.5f, min.y + (size - ts.y) * 0.5f), GatyoU32(ImVec4(1, 1, 1, alpha)), letter);
	}
	if (item.count > 1) {
		char count[8];
		snprintf(count, sizeof(count), "%d", item.count);
		float countSize = fontSize * 0.8f;
		ImVec2 ts = ImGui::GetFont()->CalcTextSizeA(countSize, FLT_MAX, 0.0f, count);
		NtOutlinedText(dl, countSize, ImVec2(max.x - ts.x + size * 0.08f, max.y - ts.y + size * 0.12f), GatyoU32(ImVec4(1, 1, 1, alpha)), count, alpha);
	}
}

// Desde el bloque de overlays del mundo (menu.h), con g_view armada.
static void RenderNametags(ImDrawList* dl) {
	if (!nametags) return;
	std::vector<NtTag> tags;
	std::vector<NtFramePos> frame;
	glm::vec3 frameCam;
	double stamp, frameStamp;
	{
		std::lock_guard<std::mutex> lock(g_ntMutex);
		tags = g_ntShared;
		stamp = g_ntStamp;
		frame = g_ntFrame;
		frameCam = g_ntFrameCam;
		frameStamp = g_ntFrameStamp;
	}
	if (tags.empty()) return;
	double now = GatyoNow();
	float t = ImSaturate((float)((now - stamp) / 0.05));
	bool useFrame = now - frameStamp < kNtFrameMaxAge;
	ImFont* font = ImGui::GetFont();
	float baseFont = ImGui::GetFontSize() * 0.62f;
	float alpha = 1.0f;

	for (NtTag& tag : tags) {
		const NtFramePos* at = nullptr;
		if (useFrame && tag.actor) {
			for (const NtFramePos& f : frame) {
				if (f.actor == tag.actor) { at = &f; break; }
			}
		}
		// la misma distancia a la camara que en el frame del juego (si la
		// camara del overlay ya es la del frame siguiente, el recuadro la sigue)
		if (at) tag.prevEye = g_view.cam + (at->eye - frameCam);
		else tag.prevEye = tag.prevEye + (tag.eye - tag.prevEye) * t;
	}
	// los lejanos primero, asi los cercanos quedan encima
	std::sort(tags.begin(), tags.end(), [](const NtTag& a, const NtTag& b) {
		return glm::length(a.prevEye - g_view.cam) > glm::length(b.prevEye - g_view.cam);
	});

	for (const NtTag& tag : tags) {
		glm::vec3 eye = tag.prevEye;  // ya interpolada
		float dist = glm::length(eye - g_view.cam);
		// el propio solo en tercera persona (la camara lejos de los ojos)
		if (tag.self && dist < 1.0f) continue;
		ImVec2 anchor;
		if (!GatyoWorldToScreen(g_view, eye + glm::vec3(0.0f, 0.75f, 0.0f), anchor)) continue;
		float scale = ntDynamic ? fmaxf(0.5f, fminf(2.0f, 3.0f / ImMax(dist, 0.1f))) * ntTextSize : ntTextSize;
		float fontSize = baseFont * scale;
		float padX = 3.0f * scale * scaleGlobal, padY = 1.0f * scale * scaleGlobal;

		// partes del texto: nombre (con o sin colores), vida y " -N"
		std::vector<ColoredText> parts = convertMinecraftColorsToImGui(tag.nameTag, ImVec4(1, 1, 1, 1));
		std::string plain;
		for (const auto& p : parts) plain += p.text;
		for (char& c : plain) if (c == '\n') c = ' ';
		for (auto& p : parts) for (char& c : p.text) if (c == '\n') c = ' ';
		std::string health = ntHealth ? " " + std::to_string(tag.health) : "";
		std::string pops = tag.pops > 0 ? " -" + std::to_string(tag.pops) : "";
		float nameW = font->CalcTextSizeA(fontSize, FLT_MAX, 0.0f, plain.c_str()).x;
		float healthW = health.empty() ? 0.0f : font->CalcTextSizeA(fontSize, FLT_MAX, 0.0f, health.c_str()).x;
		float popsW = pops.empty() ? 0.0f : font->CalcTextSizeA(fontSize, FLT_MAX, 0.0f, pops.c_str()).x;
		float textW = nameW + healthW + popsW;
		float textH = fontSize;

		ImVec2 rmin(anchor.x - textW * 0.5f - padX, anchor.y - textH * 0.5f - padY);
		ImVec2 rmax(anchor.x + textW * 0.5f + padX, anchor.y + textH * 0.5f + padY);
		dl->AddRectFilled(rmin, rmax, GatyoU32(ImVec4(0, 0, 0, ntOpacity / 255.0f)));
		ImU32 rect = GatyoU32(ImVec4(ntRectColor[0], ntRectColor[1], ntRectColor[2], ntRectColor[3]));
		if (ntMode == 1) dl->AddRectFilled(ImVec2(rmin.x, rmax.y), ImVec2(rmax.x, rmax.y + 1.5f * scale * scaleGlobal), rect);
		else if (ntMode == 2) dl->AddRect(rmin, rmax, rect, 0.0f, 0, ImMax(1.0f, 1.0f * scale * scaleGlobal));

		ImVec2 pos(rmin.x + padX, rmin.y + padY);
		if (tag.isFriend) {
			NtGradientText(dl, font, fontSize, pos, plain, alpha);
		} else if (ntColoredNames) {
			ImVec2 at = pos;
			for (const auto& p : parts) {
				NtOutlinedText(dl, fontSize, at, GatyoU32(ImVec4(p.color.x, p.color.y, p.color.z, alpha)), p.text.c_str(), alpha);
				at.x += font->CalcTextSizeA(fontSize, FLT_MAX, 0.0f, p.text.c_str()).x;
			}
		} else {
			NtOutlinedText(dl, fontSize, pos, GatyoU32(ImVec4(1, 1, 1, alpha)), plain.c_str(), alpha);
		}
		pos.x += nameW;
		if (!health.empty()) {
			ImVec4 hc = tag.health > 10 ? GatyoState::Healthy : (tag.health > 5 ? GatyoState::Warning : GatyoState::Danger);
			hc.w = alpha;
			NtOutlinedText(dl, fontSize, pos, GatyoU32(hc), health.c_str(), alpha);
			pos.x += healthW;
		}
		if (!pops.empty()) NtGradientText(dl, font, fontSize, pos, pops, alpha);

		if (!ntArmor) continue;
		int count = 0;
		for (const NtItem& it : tag.items) if (it.letter) count++;
		if (count == 0) continue;
		float icon = fontSize * 1.25f;
		float spacing = icon * 1.08f;
		float x = anchor.x - spacing * count * 0.5f + (spacing - icon) * 0.5f;
		float y = rmin.y - icon - 2.0f * scale * scaleGlobal;
		for (const NtItem& it : tag.items) {
			if (!it.letter) continue;
			NtDrawItem(dl, it, ImVec2(x, y), icon, fontSize * 0.7f, alpha);
			x += spacing;
		}
	}
}
