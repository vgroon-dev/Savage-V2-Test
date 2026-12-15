#pragma once
// Modo Tarjetas (uiLayout 2): una ventana grande al estilo de los clientes
// modernos. Arriba la marca, el perfil activo, el buscador y cerrar; a la
// izquierda las categorias con cuantos modulos tienen prendidos; a la derecha
// los modulos en tarjetas de una o dos columnas con nombre, descripcion, fijar
// (favoritos) e interruptor. La flecha despliega los ajustes dentro de la
// tarjeta, con los mismos ajustes del ClickGUI (CgModuleSettings) dibujados en
// estilo de fila (GatyoMaterial::cards). Las paginas sin modulos (Binds,
// Configs, Ajustes, Info) y la "pagina completa" de cada categoria se dibujan
// con el contenido del panel (DrawPanelPage). Cerrar lo deja en la misma
// burbuja que el ClickGUI.

void DrawPanelPage(int page);  // menu.h

// Barra lateral: primero las categorias con modulos, despues las paginas de
// herramientas, separadas por una linea.
static const int kCdModulePages[] = {PAGE_COMBAT, PAGE_VISUALS, PAGE_MOVEMENT, PAGE_BUILDING, PAGE_PLAYERS, PAGE_HUD, PAGE_OTHER};
static const int kCdToolPages[] = {PAGE_KEYBINDS, PAGE_CONFIG, PAGE_APPEARANCE, PAGE_INFO};
static const StrId kCdPageDesc[PAGE_COUNT] = {
	S_CdDescMovement, S_CdDescCombat, S_CdDescBuilding, S_CdDescPlayers, S_CdDescVisuals, S_CdDescHud,
	S_CdDescAppearance, S_CdDescKeybinds, S_CdDescOther, S_CdDescConfig, S_CdDescInfo,
};
static const int kCdPinnedKey = -2;  // entrada "Fijados" de la barra lateral

static bool g_cdPinned = false;           // mostrando los fijados en vez de una categoria
static bool g_cdClassic[PAGE_COUNT] = {};  // categoria vista como en el panel
static bool g_cdExpanded[MOD_COUNT] = {};
static float g_cdOpen[MOD_COUNT] = {};        // animacion de despliegue (0..1)
static float g_cdBodyHeight[MOD_COUNT] = {};  // alto de los ajustes el frame anterior
static float g_cdExtrasHeight = 0.0f;
static float g_cdSelY = -1.0f;            // resaltado de la barra lateral (y local, animada)
static double g_cdPageTime = -10.0;
static int g_cdLastView = -100;
static bool g_cdDragged = false;
static ImDrawListSplitter g_cdSplitter;   // fondo de la tarjeta detras de sus ajustes
// NoInputs mientras la ventana se cierra animada: un toque justo despues de
// cerrar (el boton de saltar del juego queda debajo) no cae en un interruptor
// o en un slider de la pagina. Va en la ventana y en sus dos hijas, porque
// ImGui no hereda NoMouseInputs a las ventanas hijas.
static ImGuiWindowFlags g_cdInputFlags = 0;

static bool CdIsToolPage(int page) {
	return page == PAGE_KEYBINDS || page == PAGE_CONFIG || page == PAGE_APPEARANCE || page == PAGE_INFO;
}

static void CdOpenClassic(int page) {
	g_cdPinned = false;
	g_searchQuery.clear();
	pageId = ImClamp(page, 0, PAGE_COUNT - 1);
	if (!CdIsToolPage(pageId)) g_cdClassic[pageId] = true;
}

// ---------------------------------------------------------------------------
// Colores: monocromo (grises neutros, interruptores blancos) o los del tema.
// ---------------------------------------------------------------------------
struct CdColors {
	ImVec4 bg, card, cardHover, border, divider, text, muted, faint, selected;
	ImVec4 on, onKnob, off, offKnob, badge, badgeText, badgeSel, badgeSelText, dotOn;
	bool light;
};

static CdColors CdGetColors() {
	GatyoPalette p = GatyoGetPalette();
	CdColors c;
	c.light = p.light;
	if (cdColorMode == 0) {
		if (!p.light) {
			c.bg = GatyoRgb(12, 12, 14);
			c.card = GatyoRgb(22, 22, 25);
			c.cardHover = GatyoRgb(30, 30, 34);
			c.border = GatyoRgb(38, 38, 43);
			c.divider = GatyoRgb(31, 31, 35);
			c.text = GatyoRgb(240, 240, 243);
			c.muted = GatyoRgb(152, 152, 160);
			c.faint = GatyoRgb(100, 100, 108);
			c.selected = GatyoRgb(28, 28, 32);
			c.on = GatyoRgb(244, 244, 246);
			c.onKnob = GatyoRgb(14, 14, 16);
			c.off = GatyoRgb(48, 48, 54);
			c.offKnob = GatyoRgb(122, 122, 130);
			c.badge = GatyoRgb(50, 50, 56);
			c.badgeText = GatyoRgb(222, 222, 228);
			c.badgeSel = GatyoRgb(244, 244, 246);
			c.badgeSelText = GatyoRgb(14, 14, 16);
		} else {
			c.bg = GatyoRgb(244, 244, 247);
			c.card = GatyoRgb(255, 255, 255);
			c.cardHover = GatyoRgb(248, 248, 250);
			c.border = GatyoRgb(222, 222, 228);
			c.divider = GatyoRgb(228, 228, 233);
			c.text = GatyoRgb(22, 22, 26);
			c.muted = GatyoRgb(108, 108, 116);
			c.faint = GatyoRgb(150, 150, 158);
			c.selected = GatyoRgb(232, 232, 237);
			c.on = GatyoRgb(22, 22, 26);
			c.onKnob = GatyoRgb(255, 255, 255);
			c.off = GatyoRgb(214, 214, 220);
			c.offKnob = GatyoRgb(255, 255, 255);
			c.badge = GatyoRgb(222, 222, 228);
			c.badgeText = GatyoRgb(40, 40, 46);
			c.badgeSel = GatyoRgb(22, 22, 26);
			c.badgeSelText = GatyoRgb(255, 255, 255);
		}
		c.dotOn = GatyoRgb(52, 199, 89);
	} else {
		c.bg = p.bg;
		c.card = GatyoMix(p.bg, p.panel, 0.7f);
		c.cardHover = GatyoMix(p.bg, p.panel, 1.0f);
		c.border = GatyoMix(p.bg, p.border, 0.45f);
		c.divider = GatyoMix(p.bg, p.border, 0.3f);
		c.text = p.text;
		c.muted = p.muted;
		c.faint = GatyoMix(p.muted, p.bg, 0.4f);
		c.selected = GatyoMix(p.bg, p.panel, 0.95f);
		c.on = p.accent;
		c.onKnob = GatyoRgb(250, 250, 252);
		c.off = p.off;
		c.offKnob = GatyoMix(p.muted, p.off, 0.25f);
		c.badge = p.off;
		c.badgeText = p.text;
		c.badgeSel = p.accent;
		c.badgeSelText = CgTextOn(p.accent);
		c.dotOn = p.accent;
	}
	return c;
}

// Color con la opacidad del estilo (fundido de abrir y de cambiar de pagina).
static ImU32 CdU32(ImVec4 c, float mul = 1.0f) {
	c.w *= ImGui::GetStyle().Alpha * mul;
	return ImGui::ColorConvertFloat4ToU32(c);
}

// Unidad de medida: sigue al tamaño de letra de la ventana actual.
static float CdUnit() {
	return ImGui::GetFontSize() * 0.8f;
}

// ---------------------------------------------------------------------------
// Texto e iconos
// ---------------------------------------------------------------------------
static float CdTextWidth(const char* text, float size, const char* end = NULL) {
	return ImGui::GetFont()->CalcTextSizeA(size, FLT_MAX, 0.0f, text, end).x;
}

// Texto de un tamaño propio que termina en "..." si no entra hasta maxX.
// Devuelve true si se recorto.
static bool CdText(ImDrawList* dl, ImVec2 pos, float maxX, const char* text, float size, ImU32 color) {
	ImFont* font = ImGui::GetFont();
	const char* end = text + strlen(text);
	float avail = maxX - pos.x;
	if (avail <= 0.0f) return true;
	if (CdTextWidth(text, size, end) <= avail) {
		dl->AddText(font, size, pos, color, text, end);
		return false;
	}
	const char* dots = "...";
	float room = avail - CdTextWidth(dots, size);
	float w = 0.0f;
	const char* cut = text;
	while (cut < end) {
		unsigned int cp = 0;
		int n = ImTextCharFromUtf8(&cp, cut, end);
		if (n <= 0) break;
		float cw = CdTextWidth(cut, size, cut + n);
		if (w + cw > room) break;
		w += cw;
		cut += n;
	}
	while (cut > text && cut[-1] == ' ') cut--;
	dl->AddText(font, size, pos, color, text, cut);
	dl->AddText(font, size, ImVec2(pos.x + w, pos.y), color, dots);
	return true;
}

// Texto espaciado y en negrita falsa (dos pasadas): la marca del encabezado.
static float CdBrandWidth(const char* text, float size, float spacing) {
	float w = 0.0f;
	for (const char* c = text; *c; c++) w += CdTextWidth(c, size, c + 1) + spacing;
	return w - spacing;
}

static void CdBrandText(ImDrawList* dl, ImVec2 pos, const char* text, float size, float spacing, ImU32 color) {
	ImFont* font = ImGui::GetFont();
	float bold = ImMax(1.0f, size * 0.045f);
	for (const char* c = text; *c; c++) {
		dl->AddText(font, size, pos, color, c, c + 1);
		dl->AddText(font, size, ImVec2(pos.x + bold, pos.y), color, c, c + 1);
		pos.x += CdTextWidth(c, size, c + 1) + spacing;
	}
}

static float CdStroke() {
	return ImMax(1.5f, 1.8f * scaleGlobal * uiScale);
}

static void CdIconSearch(ImDrawList* dl, ImVec2 c, float s, ImU32 col) {
	float r = s * 0.30f;
	ImVec2 o(c.x - s * 0.08f, c.y - s * 0.08f);
	dl->AddCircle(o, r, col, 20, CdStroke());
	dl->AddLine(ImVec2(o.x + r * 0.72f, o.y + r * 0.72f), ImVec2(o.x + r * 1.75f, o.y + r * 1.75f), col, CdStroke() * 1.15f);
}

static void CdIconClose(ImDrawList* dl, ImVec2 c, float s, ImU32 col) {
	float k = s * 0.24f;
	dl->AddLine(ImVec2(c.x - k, c.y - k), ImVec2(c.x + k, c.y + k), col, CdStroke() * 1.1f);
	dl->AddLine(ImVec2(c.x + k, c.y - k), ImVec2(c.x - k, c.y + k), col, CdStroke() * 1.1f);
}

// Alfiler: cabeza redonda y punta. Relleno cuando el modulo esta fijado.
static void CdIconPin(ImDrawList* dl, ImVec2 c, float s, ImU32 col, bool filled) {
	float r = s * 0.17f;
	ImVec2 head(c.x, c.y - s * 0.10f);
	if (filled) dl->AddCircleFilled(head, r, col, 18);
	else dl->AddCircle(head, r, col, 18, CdStroke());
	dl->AddLine(ImVec2(c.x, head.y + r), ImVec2(c.x, c.y + s * 0.30f), col, CdStroke());
}

// Flecha de linea: ">" cerrada, "v" abierta.
static void CdIconChevron(ImDrawList* dl, ImVec2 c, float s, float open, ImU32 col) {
	float a = open * IM_PI * 0.5f;
	ImVec2 pts[3] = {ImVec2(-0.12f, -0.24f), ImVec2(0.12f, 0.0f), ImVec2(-0.12f, 0.24f)};
	for (ImVec2& p : pts) {
		float x = p.x * cosf(a) - p.y * sinf(a);
		float y = p.x * sinf(a) + p.y * cosf(a);
		p = ImVec2(c.x + x * s, c.y + y * s);
	}
	dl->AddPolyline(pts, 3, col, ImDrawFlags_None, CdStroke());
}

// Cuatro cuadritos: volver a las tarjetas.
static void CdIconGrid(ImDrawList* dl, ImVec2 c, float s, ImU32 col) {
	float q = s * 0.16f, g = s * 0.05f;
	for (int i = 0; i < 4; i++) {
		float x = c.x + (i % 2 ? g : -g - q * 2.0f), y = c.y + (i / 2 ? g : -g - q * 2.0f);
		dl->AddRectFilled(ImVec2(x, y), ImVec2(x + q * 2.0f, y + q * 2.0f), col, q * 0.5f);
	}
}

// Pastilla con el numero de modulos prendidos.
static void CdBadge(ImDrawList* dl, ImVec2 center, int count, float e, ImU32 bg, ImU32 fg) {
	char text[8];
	snprintf(text, sizeof(text), "%d", ImMin(count, 99));
	float size = e * 0.78f;
	float w = CdTextWidth(text, size);
	float r = e * 0.62f;
	float half = ImMax(r, w * 0.5f + e * 0.3f);
	dl->AddRectFilled(ImVec2(center.x - half, center.y - r), ImVec2(center.x + half, center.y + r), bg, r);
	dl->AddText(ImGui::GetFont(), size, ImVec2(center.x - w * 0.5f, center.y - size * 0.5f), fg, text);
}

// Boton cuadrado con icono (encabezado). Devuelve true al tocarlo.
static bool CdIconButton(const char* id, ImVec2 pos, float size, const CdColors& c, ImVec2* center) {
	ImGui::SetCursorScreenPos(pos);
	bool pressed = ImGui::InvisibleButton(id, ImVec2(size, size));
	bool hovered = ImGui::IsItemHovered();
	bool held = ImGui::IsItemActive();
	ImDrawList* dl = ImGui::GetWindowDrawList();
	ImVec2 max(pos.x + size, pos.y + size);
	dl->AddRectFilled(pos, max, CdU32(held ? c.cardHover : hovered ? GatyoMix(c.card, c.cardHover, 0.6f) : c.card), size * 0.28f);
	dl->AddRect(pos, max, CdU32(c.border), size * 0.28f, 0, ImMax(1.0f, scaleGlobal));
	*center = ImVec2(pos.x + size * 0.5f, pos.y + size * 0.5f);
	return pressed && !g_touchScrolled;
}

// ---------------------------------------------------------------------------
// Modulos de cada vista
// ---------------------------------------------------------------------------
static int CdActiveIn(int page) {
	int active = 0;
	for (int i = 0; i < MOD_COUNT; i++) {
		if (kModules[i].page == page && CgParentOf(i) < 0 && *kModules[i].value) active++;
	}
	return active;
}

static std::vector<int> CdPinnedModules() {
	std::vector<int> mods;
	for (const std::string& key : uiFavorites) {
		int mod = FindModuleByKey(key);
		if (mod >= 0) mods.push_back(mod);
	}
	return mods;
}

// Modulos de una categoria (sin las sub-opciones, que van dentro de los
// ajustes de su modulo), por nombre.
static std::vector<int> CdPageModules(int page) {
	std::vector<int> mods;
	for (int i = 0; i < MOD_COUNT; i++) {
		if (kModules[i].page == page && CgParentOf(i) < 0) mods.push_back(i);
	}
	std::stable_sort(mods.begin(), mods.end(), [](int a, int b) {
		return FoldForSearch(ModName(a)) < FoldForSearch(ModName(b));
	});
	return mods;
}

static std::vector<int> CdSearchModules(const std::string& query) {
	std::vector<int> mods;
	for (int i = 0; i < MOD_COUNT; i++) {
		if (ModuleMatches(i, query)) mods.push_back(i);
	}
	return mods;
}

// ---------------------------------------------------------------------------
// Ajustes dentro de una tarjeta
// ---------------------------------------------------------------------------
static void CdPushControls(const CdColors& c) {
	float frame = ImGui::GetFrameHeight();
	float e = CdUnit();
	GatyoMaterial::cards = true;
	ImGui::PushStyleVar(ImGuiStyleVar_FrameRounding, frame * 0.5f);
	ImGui::PushStyleVar(ImGuiStyleVar_GrabRounding, frame * 0.5f);
	ImGui::PushStyleVar(ImGuiStyleVar_PopupRounding, e * 0.6f);
	ImGui::PushStyleVar(ImGuiStyleVar_ItemSpacing, ImVec2(e * 0.5f, e * 0.55f));
	ImGui::PushStyleVar(ImGuiStyleVar_FramePadding, ImVec2(e * 0.7f, ImGui::GetStyle().FramePadding.y));
	ImVec4 frameBg = GatyoMix(c.card, c.off, 0.55f);
	ImGui::PushStyleColor(ImGuiCol_Text, c.text);
	ImGui::PushStyleColor(ImGuiCol_FrameBg, frameBg);
	ImGui::PushStyleColor(ImGuiCol_FrameBgHovered, GatyoMix(frameBg, c.text, 0.08f));
	ImGui::PushStyleColor(ImGuiCol_FrameBgActive, GatyoMix(frameBg, c.text, 0.14f));
	ImGui::PushStyleColor(ImGuiCol_Button, frameBg);
	ImGui::PushStyleColor(ImGuiCol_ButtonHovered, GatyoMix(frameBg, c.text, 0.08f));
	ImGui::PushStyleColor(ImGuiCol_ButtonActive, GatyoMix(frameBg, c.text, 0.16f));
	ImGui::PushStyleColor(ImGuiCol_PopupBg, GatyoAlpha(c.card, 0.98f));
	ImGui::PushStyleColor(ImGuiCol_Header, c.selected);
	ImGui::PushStyleColor(ImGuiCol_HeaderHovered, GatyoMix(c.selected, c.text, 0.08f));
	ImGui::PushStyleColor(ImGuiCol_HeaderActive, GatyoMix(c.selected, c.text, 0.14f));
	ImGui::PushStyleColor(ImGuiCol_CheckMark, c.on);
	ImGui::PushStyleColor(ImGuiCol_SliderGrab, c.on);
	ImGui::PushStyleColor(ImGuiCol_SliderGrabActive, c.on);
	ImGui::PushStyleColor(ImGuiCol_Border, c.border);
	ImGui::PushStyleColor(ImGuiCol_Separator, c.divider);
}

static void CdPopControls() {
	ImGui::PopStyleColor(16);
	ImGui::PopStyleVar(5);
	GatyoMaterial::cards = false;
}

// Pagina completa en monocromo: marcos, botones y pestañas en gris para que
// no desentonen con la ventana (los interruptores siguen con el acento).
static int CdPushClassicColors(const CdColors& c) {
	if (cdColorMode != 0) return 0;
	ImVec4 frameBg = GatyoMix(c.card, c.off, 0.55f);
	struct Entry { ImGuiCol col; ImVec4 value; };
	const Entry colors[] = {
		{ImGuiCol_Text, c.text},
		{ImGuiCol_FrameBg, frameBg},
		{ImGuiCol_FrameBgHovered, GatyoMix(frameBg, c.text, 0.08f)},
		{ImGuiCol_Button, frameBg},
		{ImGuiCol_ButtonHovered, GatyoMix(frameBg, c.text, 0.08f)},
		{ImGuiCol_ButtonActive, GatyoMix(frameBg, c.text, 0.16f)},
		{ImGuiCol_Header, c.selected},
		{ImGuiCol_HeaderHovered, GatyoMix(c.selected, c.text, 0.08f)},
		{ImGuiCol_PopupBg, GatyoAlpha(c.card, 0.98f)},
		{ImGuiCol_Border, c.border},
		{ImGuiCol_Separator, c.divider},
		{ImGuiCol_Tab, c.card},
		{ImGuiCol_TabHovered, c.cardHover},
		{ImGuiCol_TabActive, GatyoMix(c.card, c.text, 0.12f)},
		{ImGuiCol_ChildBg, GatyoAlpha(c.card, 0.35f)},
	};
	for (const Entry& entry : colors) ImGui::PushStyleColor(entry.col, entry.value);
	return IM_ARRAYSIZE(colors);
}

// Recorta el area de trabajo de la ventana a [left, right] mientras se dibujan
// los ajustes, asi los anchos -1 y los separadores no se pasan a la otra columna.
struct CdRegion {
	ImGuiWindow* window;
	float work, content;
	CdRegion(float right) : window(ImGui::GetCurrentWindow()) {
		work = window->WorkRect.Max.x;
		content = window->ContentRegionRect.Max.x;
		window->WorkRect.Max.x = window->ContentRegionRect.Max.x = right;
	}
	~CdRegion() {
		window->WorkRect.Max.x = work;
		window->ContentRegionRect.Max.x = content;
	}
};

// Fondo de una tarjeta. Se dibuja al final (canal 0) porque recien ahi se
// sabe el alto, y queda detras de lo que se dibujo en el canal 1.
static void CdCardBackground(ImDrawList* dl, ImVec2 min, ImVec2 max, const CdColors& c, bool hovered, float rounding) {
	dl->AddRectFilled(min, max, CdU32(hovered ? c.cardHover : c.card), rounding);
	dl->AddRect(min, max, CdU32(c.border), rounding, 0, ImMax(1.0f, scaleGlobal));
}

static bool CdZone(const ImRect& bb, ImGuiID id, bool* hovered, bool* held) {
	ImGui::KeepAliveID(id);
	bool pressed = ImGui::ButtonBehavior(bb, id, hovered, held, ImGuiButtonFlags_PressedOnRelease);
	if (*held) g_touchPressedItem = id;
	return pressed && !g_touchScrolled;
}

// Tarjeta de un modulo: nombre, descripcion, flecha (si tiene ajustes),
// alfiler e interruptor; desplegada, sus ajustes debajo de una linea.
static void CdCard(int mod, float width, const CdColors& c, bool showPage) {
	ImGuiWindow* window = ImGui::GetCurrentWindow();
	if (window->SkipItems) return;
	ImGuiIO& io = ImGui::GetIO();
	const float F = ImGui::GetFontSize();
	const float e = CdUnit();
	const float pad = 1.05f * e;
	const float rounding = 0.62f * e;
	const float gap = 0.7f * e;
	const bool hasSettings = CgParentOf(mod) < 0 && CgHasSettings(mod);
	const bool blocked = ModuleBlocked(mod);
	const bool on = *kModules[mod].value;
	const float headH = (cdShowDesc ? 3.55f : 2.65f) * e;

	ImGui::PushID(mod);
	ImGuiID bodyId = window->GetID("##card");
	ImGuiID chevId = window->GetID("##chevron");
	ImGuiID pinId = window->GetID("##pin");
	ImGuiID swId = window->GetID("##switch");

	float& open = g_cdOpen[mod];
	float target = (g_cdExpanded[mod] && hasSettings) ? 1.0f : 0.0f;
	open = uiAnimations ? open + (target - open) * ImMin(1.0f, io.DeltaTime * 14.0f * uiAnimSpeed) : target;
	if (fabsf(open - target) < 0.004f) open = target;

	ImVec2 pos = window->DC.CursorPos;
	ImRect headBb(pos, ImVec2(pos.x + width, pos.y + headH));
	// zonas tactiles de derecha a izquierda: interruptor, alfiler, flecha, cuerpo
	const float swH = 1.42f * e, swW = swH * 1.85f;
	const float icon = 2.0f * e;
	ImRect swBb(ImVec2(headBb.Max.x - pad - swW - 0.35f * e, pos.y), headBb.Max);
	ImRect pinBb(ImVec2(swBb.Min.x - icon, pos.y), ImVec2(swBb.Min.x, headBb.Max.y));
	ImRect chevBb(ImVec2(pinBb.Min.x - (hasSettings ? icon : 0.0f), pos.y), ImVec2(pinBb.Min.x, headBb.Max.y));
	ImRect mainBb(headBb.Min, ImVec2(chevBb.Min.x, headBb.Max.y));

	ImDrawList* dl = window->DrawList;
	g_cdSplitter.Split(dl, 2);
	g_cdSplitter.SetCurrentChannel(dl, 1);

	ImGui::ItemSize(headBb);
	bool headVisible = ImGui::ItemAdd(headBb, bodyId);
	bool anyHovered = false;
	if (headVisible) {
		bool hovered = false, held = false;
		bool pressed = ImGui::ButtonBehavior(mainBb, bodyId, &hovered, &held, ImGuiButtonFlags_PressedOnRelease);
		if (held) g_touchPressedItem = bodyId;
		if (pressed && !g_touchScrolled) {
			if (hasSettings) g_cdExpanded[mod] = !g_cdExpanded[mod];
			else if (!blocked) ToggleModuleFromShortcut(mod);
		}
		bool chevHovered = false, chevHeld = false;
		if (hasSettings && CdZone(chevBb, chevId, &chevHovered, &chevHeld)) g_cdExpanded[mod] = !g_cdExpanded[mod];
		bool pinHovered = false, pinHeld = false;
		if (CdZone(pinBb, pinId, &pinHovered, &pinHeld)) ToggleFavorite(mod);
		bool swHovered = false, swHeld = false;
		if (CdZone(swBb, swId, &swHovered, &swHeld) && !blocked) ToggleModuleFromShortcut(mod);
		anyHovered = hovered || chevHovered || pinHovered || swHovered;

		// textos
		float textX = pos.x + pad;
		float textMax = chevBb.Min.x - 0.3f * e;
		float nameSize = F;
		float descSize = F * 0.8f;
		ImU32 nameColor = CdU32(blocked ? c.faint : c.text);
		if (cdShowDesc) {
			float block = nameSize + 0.3f * e + descSize;
			float y = pos.y + (headH - block) * 0.5f;
			CdText(dl, ImVec2(textX, y), textMax, ModName(mod), nameSize, nameColor);
			std::string desc = blocked ? T(S_BlockedByAntiCheat) : ModDesc(mod);
			if (showPage) desc = std::string(T(kPageNames[kModules[mod].page])) + "  ·  " + desc;
			bool cut = CdText(dl, ImVec2(textX, y + nameSize + 0.3f * e), textMax, desc.c_str(), descSize, CdU32(c.muted));
			if (cut && hovered) Tip(ModDesc(mod));
		} else {
			CdText(dl, ImVec2(textX, pos.y + (headH - nameSize) * 0.5f), textMax, ModName(mod), nameSize, nameColor);
			if (hovered) Tip(blocked ? T(S_BlockedByAntiCheat) : ModDesc(mod));
		}

		// flecha, alfiler e interruptor
		float iconSize = e * 1.9f;
		if (hasSettings) {
			ImU32 col = CdU32(chevHovered || open > 0.5f ? c.text : c.muted);
			CdIconChevron(dl, chevBb.GetCenter(), iconSize, open, col);
		}
		bool pinned = IsFavorite(mod);
		CdIconPin(dl, pinBb.GetCenter(), iconSize, CdU32(pinned ? c.text : pinHovered ? c.muted : c.faint), pinned);

		float swTarget = on ? 1.0f : 0.0f;
		float sw = window->StateStorage.GetFloat(swId, swTarget);
		sw = uiAnimations ? sw + (swTarget - sw) * ImMin(1.0f, io.DeltaTime * 16.0f * uiAnimSpeed) : swTarget;
		if (fabsf(sw - swTarget) < 0.002f) sw = swTarget;
		window->StateStorage.SetFloat(swId, sw);
		ImVec2 swMin(headBb.Max.x - pad - swW, pos.y + (headH - swH) * 0.5f);
		float swAlpha = blocked ? 0.4f : 1.0f;
		GatyoMaterial::CardSwitch(dl, swMin, ImVec2(swMin.x + swW, swMin.y + swH), sw, swHovered && !blocked, ImGui::GetStyle().Alpha * swAlpha);
	}

	// ajustes desplegados
	float bodyH = 0.0f;
	if (open > 0.001f && hasSettings) {
		float bodyTop = pos.y + headH;
		bool animating = open < 0.999f;
		ImVec2 backupMax = window->DC.CursorMaxPos;
		if (animating) ImGui::PushClipRect(ImVec2(pos.x, bodyTop), ImVec2(pos.x + width, bodyTop + g_cdBodyHeight[mod] * open), true);
		dl->AddLine(ImVec2(pos.x + pad, bodyTop), ImVec2(pos.x + width - pad, bodyTop), CdU32(c.divider), ImMax(1.0f, scaleGlobal));
		ImGui::SetCursorScreenPos(ImVec2(pos.x, bodyTop + 0.75f * e));
		ImGui::Indent(pad);
		{
			CdRegion region(pos.x + width - pad);
			CdPushControls(c);
			ImGui::BeginGroup();
			CgModuleSettings(mod);
			ImGui::EndGroup();
			CdPopControls();
		}
		float bottom = ImGui::GetItemRectMax().y;
		ImGui::Unindent(pad);
		g_cdBodyHeight[mod] = bottom + 0.9f * e - bodyTop;
		bodyH = g_cdBodyHeight[mod] * open;
		if (animating) {
			ImGui::PopClipRect();
			window->DC.CursorMaxPos = backupMax;
		}
	}

	float cardBottom = pos.y + headH + bodyH;
	g_cdSplitter.SetCurrentChannel(dl, 0);
	CdCardBackground(dl, pos, ImVec2(pos.x + width, cardBottom), c, anyHovered, rounding);
	g_cdSplitter.Merge(dl);

	ImGui::SetCursorScreenPos(ImVec2(pos.x, cardBottom));
	ImGui::Dummy(ImVec2(width, ImMax(0.0f, gap - ImGui::GetStyle().ItemSpacing.y)));
	ImGui::PopID();
}

// Tarjeta de ancho completo con los ajustes de la categoria que no son
// modulos (velocidades, niebla, etc.) y el acceso a la pagina completa.
static void CdExtrasCard(int page, float width, const CdColors& c) {
	bool extras = CgHasPageExtras(page) && page != PAGE_APPEARANCE;
	// estas paginas ya traen su boton "Abrir en el panel" (lleva a la pagina completa)
	bool ownButton = page != PAGE_COMBAT && page != PAGE_PLAYERS && page != PAGE_VISUALS;
	if (!extras && !ownButton) return;
	ImGuiWindow* window = ImGui::GetCurrentWindow();
	const float F = ImGui::GetFontSize();
	const float e = CdUnit();
	const float pad = 1.05f * e;
	ImVec2 pos = window->DC.CursorPos;
	ImDrawList* dl = window->DrawList;

	g_cdSplitter.Split(dl, 2);
	g_cdSplitter.SetCurrentChannel(dl, 1);
	dl->AddText(ImGui::GetFont(), F, ImVec2(pos.x + pad, pos.y + pad), CdU32(c.text), T(S_CdPageSettings));
	ImGui::SetCursorScreenPos(ImVec2(pos.x, pos.y + pad + F + 0.7f * e));
	ImGui::Indent(pad);
	{
		CdRegion region(pos.x + width - pad);
		CdPushControls(c);
		ImGui::BeginGroup();
		ImGui::PushID("cd_extras");
		if (extras) CgPageExtras(page);
		if (ownButton) {
			if (ImGui::Button(TL(S_CdFullPage), ImVec2(-1, 0))) CdOpenClassic(page);
			Tip(S_TipCdFullPage);
		}
		ImGui::PopID();
		ImGui::EndGroup();
		CdPopControls();
	}
	float bottom = ImGui::GetItemRectMax().y + pad;
	ImGui::Unindent(pad);
	g_cdExtrasHeight = bottom - pos.y;
	g_cdSplitter.SetCurrentChannel(dl, 0);
	CdCardBackground(dl, pos, ImVec2(pos.x + width, bottom), c, false, 0.62f * e);
	g_cdSplitter.Merge(dl);
	ImGui::SetCursorScreenPos(ImVec2(pos.x, bottom));
	ImGui::Dummy(ImVec2(width, 0.0f));
}

// Tarjetas en columnas independientes: desplegar una solo empuja las de su
// columna, como en los clientes de PC.
static void CdCardGrid(const std::vector<int>& mods, const CdColors& c, bool showPage) {
	const float F = ImGui::GetFontSize();
	const float e = CdUnit();
	float avail = ImGui::GetContentRegionAvail().x;
	int cols = cdColumns == 1 ? 1 : cdColumns == 2 ? 2 : (avail >= F * 26.0f ? 2 : 1);
	float gap = 0.7f * e;
	float colW = floorf((avail - gap * (cols - 1)) / cols);
	ImVec2 start = ImGui::GetCursorScreenPos();
	float bottom = start.y;
	for (int col = 0; col < cols; col++) {
		ImGui::SetCursorScreenPos(ImVec2(start.x + col * (colW + gap), start.y));
		ImGui::BeginGroup();
		for (size_t i = col; i < mods.size(); i += cols) CdCard(mods[i], colW, c, showPage);
		ImGui::Dummy(ImVec2(colW, 0.0f));
		ImGui::EndGroup();
		bottom = ImMax(bottom, ImGui::GetItemRectMax().y);
	}
	ImGui::SetCursorScreenPos(ImVec2(start.x, bottom));
	ImGui::Dummy(ImVec2(avail, 0.0f));
}

// ---------------------------------------------------------------------------
// Partes de la ventana
// ---------------------------------------------------------------------------
static float CdHeaderHeight() {
	return 3.9f * CdUnit();
}

static ImVec2 CdWindowSize() {
	float maxW = (float)screenWidth * 0.95f, maxH = (float)screenHeight * 0.9f;
	return ImVec2(ImMin(maxW, maxH * 1.72f) * cdWinScale, maxH * cdWinScale);
}

static ImVec2 CdWindowPos(ImVec2 size) {
	ImVec2 pos(cdX < 0 ? ((float)screenWidth - size.x) * 0.5f : cdX, cdY < 0 ? ((float)screenHeight - size.y) * 0.5f : cdY);
	float keep = 90.0f * scaleGlobal;
	pos.x = ImClamp(pos.x, keep - size.x, (float)screenWidth - keep);
	pos.y = ImClamp(pos.y, 0.0f, (float)screenHeight - CdHeaderHeight());
	return pos;
}

static void CdClose() {
	// con animacion se cierra al terminar (PanelAnimCgFrame)
	if (!PanelAnimCgClose(CgBubbleCenter())) {
		g_cgOpen = false;
		g_cgOpenTime = ImGui::GetTime();
	}
}

// Encabezado: logo, marca y version; perfil, busqueda y cerrar a la derecha.
// Arrastrar la parte libre mueve la ventana.
static void CdDrawHeader(ImVec2 wpos, ImVec2 wsize, const CdColors& c) {
	ImGuiIO& io = ImGui::GetIO();
	ImDrawList* dl = ImGui::GetWindowDrawList();
	const float F = ImGui::GetFontSize();
	const float e = CdUnit();
	const float headH = CdHeaderHeight();
	const float pad = 1.1f * e;
	const float cy = wpos.y + headH * 0.5f;

	// derecha a izquierda: cerrar, buscar, (busqueda activa), perfil
	float btn = 2.05f * e;
	float x = wpos.x + wsize.x - pad - btn;
	ImVec2 iconC;
	if (CdIconButton("##cd_close", ImVec2(x, cy - btn * 0.5f), btn, c, &iconC)) CdClose();
	CdIconClose(dl, iconC, btn, CdU32(c.text));
	Tip(S_Close);
	x -= btn + 0.5f * e;
	if (CdIconButton("##cd_search", ImVec2(x, cy - btn * 0.5f), btn, c, &iconC)) RequestTextInput(T(S_SearchTitle), &g_searchQuery);
	CdIconSearch(dl, iconC, btn, CdU32(c.text));
	Tip(S_Search);

	float pillSize = F * 0.78f;
	if (!g_searchQuery.empty()) {
		// la busqueda activa: tocarla la edita, la x la borra
		float textW = ImMin(CdTextWidth(g_searchQuery.c_str(), pillSize), 9.0f * e);
		float w = textW + btn + 0.9f * e;
		x -= w + 0.5f * e;
		ImVec2 pmin(x, cy - btn * 0.5f), pmax(x + w, cy + btn * 0.5f);
		ImGui::SetCursorScreenPos(pmin);
		if (ImGui::InvisibleButton("##cd_query", ImVec2(w - btn, btn)) && !g_touchScrolled) RequestTextInput(T(S_SearchTitle), &g_searchQuery);
		bool qHovered = ImGui::IsItemHovered();
		ImGui::SetCursorScreenPos(ImVec2(pmax.x - btn, pmin.y));
		bool clear = ImGui::InvisibleButton("##cd_query_clear", ImVec2(btn, btn)) && !g_touchScrolled;
		bool xHovered = ImGui::IsItemHovered();
		Tip(S_ClearSearch);
		dl->AddRectFilled(pmin, pmax, CdU32(qHovered || xHovered ? c.cardHover : c.card), btn * 0.5f);
		dl->AddRect(pmin, pmax, CdU32(c.on, 0.55f), btn * 0.5f, 0, ImMax(1.0f, scaleGlobal));
		CdText(dl, ImVec2(pmin.x + 0.9f * e, cy - pillSize * 0.5f), pmax.x - btn, g_searchQuery.c_str(), pillSize, CdU32(c.text));
		CdIconClose(dl, ImVec2(pmax.x - btn * 0.5f, cy), btn * 0.75f, CdU32(xHovered ? c.text : c.muted));
		if (clear) g_searchQuery.clear();
	}

	// perfil activo (Configs)
	const char* profile = g_activeProfile.empty() ? T(S_CdNoConfig) : g_activeProfile.c_str();
	float profW = ImMin(CdTextWidth(profile, pillSize), 9.0f * e) + 2.4f * e;
	x -= profW + 0.5f * e;
	{
		ImVec2 pmin(x, cy - btn * 0.5f), pmax(x + profW, cy + btn * 0.5f);
		ImGui::SetCursorScreenPos(pmin);
		if (ImGui::InvisibleButton("##cd_profile", ImVec2(profW, btn)) && !g_touchScrolled) CdOpenClassic(PAGE_CONFIG);
		bool hovered = ImGui::IsItemHovered();
		Tip(S_TipCdConfig);
		dl->AddRectFilled(pmin, pmax, CdU32(hovered ? c.cardHover : c.card), btn * 0.32f);
		dl->AddRect(pmin, pmax, CdU32(c.border), btn * 0.32f, 0, ImMax(1.0f, scaleGlobal));
		dl->AddCircleFilled(ImVec2(pmin.x + 0.95f * e, cy), e * 0.2f, CdU32(g_activeProfile.empty() ? c.faint : c.dotOn), 12);
		CdText(dl, ImVec2(pmin.x + 1.55f * e, cy - pillSize * 0.5f), pmax.x - 0.6f * e, profile, pillSize, CdU32(c.text));
	}
	float rightEdge = x - 0.5f * e;

	// izquierda: logo, marca y version. Toda esa franja arrastra la ventana.
	ImGui::SetCursorScreenPos(wpos);
	ImGui::InvisibleButton("##cd_drag", ImVec2(ImMax(1.0f, rightEdge - wpos.x), headH));
	if (ImGui::IsItemActive() && !ImGui::IsMouseClicked(ImGuiMouseButton_Left)) {
		if (ImGui::IsMouseDragging(ImGuiMouseButton_Left, 14.0f * scaleGlobal)) g_cdDragged = true;
		if (g_cdDragged) {
			cdX = wpos.x + io.MouseDelta.x;
			cdY = wpos.y + io.MouseDelta.y;
		}
	}
	Tip(S_TipCdHeader);

	float logo = 2.35f * e;
	ImVec2 lmin(wpos.x + pad, cy - logo * 0.5f), lmax(lmin.x + logo, lmin.y + logo);
	dl->AddRectFilled(lmin, lmax, CdU32(c.card), logo * 0.26f);
	dl->AddRect(lmin, lmax, CdU32(c.border), logo * 0.26f, 0, ImMax(1.0f, scaleGlobal));
	float glyph = logo * 0.72f;
	float glyphW = CdTextWidth("S", glyph);
	ImVec2 gpos(lmin.x + (logo - glyphW) * 0.5f, lmin.y + (logo - glyph) * 0.40f);
	if (cdColorMode == 1) GatyoFlowText(dl, gpos, "S", glyph, ImGui::GetStyle().Alpha, false);
	else CdBrandText(dl, gpos, "S", glyph, 0.0f, CdU32(c.text));

	float brandSize = F * 1.02f;
	float subSize = F * 0.66f;
	float tx = lmax.x + 0.85f * e;
	float block = brandSize + 0.2f * e + subSize;
	float ty = cy - block * 0.5f;
	CdBrandText(dl, ImVec2(tx, ty), "SAVAGE", brandSize, brandSize * 0.16f, CdU32(c.text));
	char version[64];
	snprintf(version, sizeof(version), "1.21.111  %s  b%d", kArchName, GATYO_BUILD);
	CdText(dl, ImVec2(tx, ty + brandSize + 0.2f * e), rightEdge, version, subSize, CdU32(c.muted));

	dl->AddLine(ImVec2(wpos.x, wpos.y + headH), ImVec2(wpos.x + wsize.x, wpos.y + headH), CdU32(c.divider), ImMax(1.0f, scaleGlobal));
}

struct CdSideEntry {
	int key;  // pagina o kCdPinnedKey
	StrId name;
	int badge;
	bool separator;  // linea antes de la entrada
};

static void CdDrawSidebar(ImVec2 size, const CdColors& c, bool searching) {
	ImGui::PushStyleColor(ImGuiCol_ChildBg, ImVec4(0, 0, 0, 0));
	float eOuter = CdUnit();
	ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(0.75f * eOuter, 0.9f * eOuter));
	ImGui::BeginChild("##cd_side", size, false, ImGuiWindowFlags_NoScrollbar | ImGuiWindowFlags_NoScrollWithMouse | ImGuiWindowFlags_AlwaysUseWindowPadding | g_cdInputFlags);
	ImGui::PopStyleVar();
	ImGui::SetWindowFontScale(0.92f);
	ImGuiWindow* window = ImGui::GetCurrentWindow();
	ImDrawList* dl = window->DrawList;
	const float F = ImGui::GetFontSize();
	const float e = CdUnit();
	const float rowH = 2.75f * e;
	const float spacing = 0.25f * e;
	const float sepH = 1.4f * e;
	const float rowW = ImGui::GetContentRegionAvail().x;

	std::vector<CdSideEntry> entries;
	if (!uiFavorites.empty()) {
		int active = 0;
		for (int mod : CdPinnedModules()) active += *kModules[mod].value ? 1 : 0;
		entries.push_back({kCdPinnedKey, S_CdPinned, active, false});
	}
	for (int i = 0; i < IM_ARRAYSIZE(kCdModulePages); i++) {
		int page = kCdModulePages[i];
		entries.push_back({page, kPageNames[page], CdActiveIn(page), false});
	}
	for (int i = 0; i < IM_ARRAYSIZE(kCdToolPages); i++) {
		entries.push_back({kCdToolPages[i], kPageNames[kCdToolPages[i]], 0, i == 0});
	}

	// posiciones locales (deterministicas) para animar el resaltado antes de dibujar
	ImVec2 start = ImGui::GetCursorScreenPos();
	float selTarget = -1.0f;
	{
		float y = 0.0f;
		for (const CdSideEntry& entry : entries) {
			if (entry.separator) y += sepH;
			bool selected = !searching && (entry.key == kCdPinnedKey ? g_cdPinned : (!g_cdPinned && pageId == entry.key));
			if (selected) selTarget = y;
			y += rowH + spacing;
		}
	}
	if (selTarget >= 0.0f) {
		if (g_cdSelY < 0.0f || !uiAnimations) g_cdSelY = selTarget;
		else g_cdSelY += (selTarget - g_cdSelY) * ImMin(1.0f, ImGui::GetIO().DeltaTime * 18.0f * uiAnimSpeed);
		if (fabsf(g_cdSelY - selTarget) < 0.3f) g_cdSelY = selTarget;
		ImVec2 smin(start.x, start.y + g_cdSelY);
		dl->AddRectFilled(smin, ImVec2(smin.x + rowW, smin.y + rowH), CdU32(c.selected), 0.62f * e);
		float barH = rowH * 0.5f;
		float barX = window->Pos.x + 0.22f * e;
		dl->AddRectFilled(ImVec2(barX, smin.y + (rowH - barH) * 0.5f), ImVec2(barX + 0.16f * e, smin.y + (rowH + barH) * 0.5f), CdU32(c.on), 0.08f * e);
	}

	ImGui::PushStyleVar(ImGuiStyleVar_ItemSpacing, ImVec2(0.0f, spacing));
	for (const CdSideEntry& entry : entries) {
		if (entry.separator) {
			ImVec2 p = ImGui::GetCursorScreenPos();
			float ly = p.y + (sepH - spacing) * 0.5f;
			dl->AddLine(ImVec2(p.x + 0.4f * e, ly), ImVec2(p.x + rowW - 0.4f * e, ly), CdU32(c.divider), ImMax(1.0f, scaleGlobal));
			ImGui::Dummy(ImVec2(rowW, sepH - spacing));
		}
		bool selected = !searching && (entry.key == kCdPinnedKey ? g_cdPinned : (!g_cdPinned && pageId == entry.key));
		ImGui::PushID(entry.key + 10);
		ImVec2 p = ImGui::GetCursorScreenPos();
		if (ImGui::InvisibleButton("##entry", ImVec2(rowW, rowH)) && !g_touchScrolled) {
			g_searchQuery.clear();
			if (entry.key == kCdPinnedKey) {
				g_cdPinned = true;
			} else {
				g_cdPinned = false;
				// tocar otra vez la categoria abierta vuelve de la pagina completa a las tarjetas
				if (pageId == entry.key && !CdIsToolPage(entry.key)) g_cdClassic[entry.key] = false;
				pageId = entry.key;
			}
		}
		bool hovered = ImGui::IsItemHovered();
		if (hovered && !selected) dl->AddRectFilled(p, ImVec2(p.x + rowW, p.y + rowH), CdU32(c.selected, 0.55f), 0.62f * e);
		float textMax = p.x + rowW - (entry.badge > 0 ? 2.4f * e : 0.6f * e);
		CdText(dl, ImVec2(p.x + 1.05f * e, p.y + (rowH - F) * 0.5f), textMax, T(entry.name), F, CdU32(selected ? c.text : c.muted));
		if (entry.badge > 0) {
			CdBadge(dl, ImVec2(p.x + rowW - 1.25f * e, p.y + rowH * 0.5f), entry.badge, e,
			        CdU32(selected ? c.badgeSel : c.badge), CdU32(selected ? c.badgeSelText : c.badgeText));
		}
		ImGui::PopID();
	}
	ImGui::PopStyleVar();
	TouchScroll();
	ImGui::EndChild();
	ImGui::PopStyleColor();
}

// Titulo de la vista con su subtitulo; a la derecha el conteo o el boton
// para volver a las tarjetas.
static void CdContentHeader(const char* title, const char* subtitle, const char* right, bool backToCards, int page, const CdColors& c) {
	ImDrawList* dl = ImGui::GetWindowDrawList();
	const float F = ImGui::GetFontSize();
	const float e = CdUnit();
	float titleSize = F * 1.22f, subSize = F * 0.78f;
	ImVec2 p = ImGui::GetCursorScreenPos();
	float avail = ImGui::GetContentRegionAvail().x;
	float rightW = 0.0f;
	if (backToCards) {
		const char* label = T(S_CdBackToCards);
		float h = 2.0f * e;
		rightW = CdTextWidth(label, subSize) + h + 1.0f * e;
		ImVec2 bmin(p.x + avail - rightW, p.y + (titleSize - h) * 0.5f);
		ImGui::SetCursorScreenPos(bmin);
		if (ImGui::InvisibleButton("##cd_back", ImVec2(rightW, h)) && !g_touchScrolled) g_cdClassic[page] = false;
		bool hovered = ImGui::IsItemHovered();
		ImVec2 bmax(bmin.x + rightW, bmin.y + h);
		dl->AddRectFilled(bmin, bmax, CdU32(hovered ? c.cardHover : c.card), h * 0.5f);
		dl->AddRect(bmin, bmax, CdU32(c.border), h * 0.5f, 0, ImMax(1.0f, scaleGlobal));
		CdIconGrid(dl, ImVec2(bmin.x + h * 0.62f, bmin.y + h * 0.5f), h, CdU32(c.text));
		dl->AddText(ImGui::GetFont(), subSize, ImVec2(bmin.x + h * 1.05f, bmin.y + (h - subSize) * 0.5f), CdU32(c.text), label);
	} else if (right && *right) {
		rightW = CdTextWidth(right, subSize);
		dl->AddText(ImGui::GetFont(), subSize, ImVec2(p.x + avail - rightW, p.y + (titleSize - subSize) * 0.5f), CdU32(c.muted), right);
	}
	float textMax = p.x + avail - rightW - 0.8f * e;
	CdText(dl, p, textMax, title, titleSize, CdU32(c.text));
	CdText(dl, ImVec2(p.x, p.y + titleSize + 0.25f * e), p.x + avail, subtitle, subSize, CdU32(c.muted));
	ImGui::SetCursorScreenPos(p);
	ImGui::Dummy(ImVec2(avail, titleSize + 0.25f * e + subSize + 0.55f * e));
}

static void CdDrawContent(ImVec2 size, const CdColors& c, bool searching) {
	float eOuter = CdUnit();
	// vista actual: al cambiar, la pagina se funde y vuelve arriba
	int view = searching ? -3 : g_cdPinned ? -2 : pageId * 2 + (g_cdClassic[pageId] ? 1 : 0);
	if (view != g_cdLastView) {
		g_cdLastView = view;
		g_cdPageTime = ImGui::GetTime();
		ImGui::SetNextWindowScroll(ImVec2(0.0f, 0.0f));
	}
	bool classic = !searching && !g_cdPinned && (CdIsToolPage(pageId) || g_cdClassic[pageId]);
	float fade = GatyoTransition(g_cdPageTime, 0.22f);
	ImGui::PushStyleVar(ImGuiStyleVar_Alpha, ImGui::GetStyle().Alpha * fade);
	ImGui::PushStyleColor(ImGuiCol_ChildBg, ImVec4(0, 0, 0, 0));
	ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(1.4f * eOuter, 1.1f * eOuter));
	ImGui::BeginChild("##cd_content", size, false, ImGuiWindowFlags_NoScrollbar | ImGuiWindowFlags_NoScrollWithMouse | ImGuiWindowFlags_AlwaysUseWindowPadding | g_cdInputFlags);
	ImGui::PopStyleVar();
	ImGui::SetWindowFontScale(classic ? 1.0f : 0.92f);

	if (searching) {
		std::vector<int> mods = CdSearchModules(FoldForSearch(g_searchQuery.c_str()));
		std::string sub = TF(S_SearchResults, g_searchQuery.c_str());
		CdContentHeader(T(S_CdResults), sub.c_str(), TF(S_CdActiveOf, (int)std::count_if(mods.begin(), mods.end(), [](int m) { return *kModules[m].value; }), (int)mods.size()).c_str(), false, 0, c);
		if (mods.empty()) MutedText(T(S_NoResults));
		else CdCardGrid(mods, c, true);
	} else if (g_cdPinned) {
		std::vector<int> mods = CdPinnedModules();
		int active = 0;
		for (int m : mods) active += *kModules[m].value ? 1 : 0;
		CdContentHeader(T(S_CdPinned), T(S_CdDescPinned), TF(S_CdActiveOf, active, (int)mods.size()).c_str(), false, 0, c);
		if (mods.empty()) MutedText(T(S_CdPinnedEmpty));
		else CdCardGrid(mods, c, true);
	} else if (classic) {
		CdContentHeader(T(kPageNames[pageId]), T(kCdPageDesc[pageId]), nullptr, !CdIsToolPage(pageId), pageId, c);
		int pushed = CdPushClassicColors(c);
		DrawPanelPage(pageId);
		ImGui::PopStyleColor(pushed);
	} else {
		std::vector<int> mods = CdPageModules(pageId);
		int active = 0;
		for (int m : mods) active += *kModules[m].value ? 1 : 0;
		CdContentHeader(T(kPageNames[pageId]), T(kCdPageDesc[pageId]), TF(S_CdActiveOf, active, (int)mods.size()).c_str(), false, pageId, c);
		CdCardGrid(mods, c, false);
		CdExtrasCard(pageId, ImGui::GetContentRegionAvail().x, c);
	}
	ImGui::Dummy(ImVec2(0.0f, 0.4f * eOuter));

	// las tarjetas guardan sus sliders (CgGuardSlider): el arrastre vertical
	// puede quitarle el toque a cualquier control. La pagina completa usa los
	// sliders del panel, que no lo admiten.
	TouchScroll(!classic);
	float scrollMax = ImGui::GetScrollMaxY();
	if (scrollMax > 0.5f) {
		ImGuiWindow* w = ImGui::GetCurrentWindow();
		float h = w->Size.y, visible = h / (h + scrollMax);
		float barH = ImMax(h * visible, 2.0f * eOuter), barY = w->Pos.y + (h - barH) * (ImGui::GetScrollY() / scrollMax);
		float bx = w->Pos.x + w->Size.x - 0.35f * eOuter;
		w->DrawList->AddRectFilled(ImVec2(bx, barY + 0.3f * eOuter), ImVec2(bx + 0.16f * eOuter, barY + barH - 0.3f * eOuter), CdU32(c.faint, 0.8f), 0.08f * eOuter);
	}
	ImGui::EndChild();
	ImGui::PopStyleColor();
	ImGui::PopStyleVar();
}

// Ajustes del modo (pagina Ajustes > Diseño del menu).
void DrawCardGuiSettings(float width) {
	ImGui::PushItemWidth(width);
	static float pendingSize = 1.0f;
	ImGui::SliderFloat(TL(S_CdWindowSize), &pendingSize, 0.6f, 1.0f, "%.2fx");
	// se aplica al soltar: cambiar el tamaño mientras se arrastra mueve el slider
	if (ImGui::IsItemDeactivatedAfterEdit()) cdWinScale = pendingSize;
	if (!ImGui::IsItemActive()) pendingSize = cdWinScale;
	ImGui::SliderFloat(TL(S_CdOpacity), &cdOpacity, 0.3f, 1.0f, "%.2f");
	static const StrId colorModes[] = {S_CdColorsMono, S_CdColorsTheme};
	ComboT(TL(S_CdColors), &cdColorMode, colorModes, IM_ARRAYSIZE(colorModes));
	Tip(S_TipCdColors);
	static const StrId columns[] = {S_CdColumnsAuto, S_CdColumnsOne, S_CdColumnsTwo};
	ComboT(TL(S_CdColumns), &cdColumns, columns, IM_ARRAYSIZE(columns));
	ImGui::PopItemWidth();
	GatyoSwitch(TL(S_CdShowDesc), &cdShowDesc);
	if (ImGui::Button(TL(S_CdCenter))) cdX = cdY = -1.0f;
}

void DrawCardGui() {
	if (ImGui::IsMouseClicked(ImGuiMouseButton_Left)) {
		g_cdDragged = false;
		g_cgHeaderDragged = false;  // la burbuja es la del ClickGUI
	}
	PanelAnimCgFrame(&g_cgOpen, &g_cgOpenTime, CgBubbleCenter());
	if (!g_cgOpen) {
		DrawCgBubble();
		return;
	}
	if (g_cdPinned && uiFavorites.empty()) g_cdPinned = false;  // se quito el ultimo fijado

	CdColors c = CdGetColors();
	GatyoMaterial::cardOn = c.on;
	GatyoMaterial::cardOnKnob = c.onKnob;
	GatyoMaterial::cardOff = c.off;
	GatyoMaterial::cardOffKnob = c.offKnob;
	GatyoMaterial::cardText = c.text;

	ImVec2 size = CdWindowSize();
	ImVec2 pos = CdWindowPos(size);
	ImGui::PushStyleVar(ImGuiStyleVar_Alpha, PanelAnimCgAlpha(GatyoTransition(g_cgOpenTime, 0.3f)));
	ImGui::SetNextWindowPos(pos, ImGuiCond_Always);
	ImGui::SetNextWindowSize(size, ImGuiCond_Always);
	ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(0, 0));
	g_cdInputFlags = PanelAnimCgClosing() ? ImGuiWindowFlags_NoInputs : 0;
	ImGuiWindowFlags flags = ImGuiWindowFlags_NoDecoration | ImGuiWindowFlags_NoSavedSettings | ImGuiWindowFlags_NoBackground |
	                         ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoScrollWithMouse | g_cdInputFlags;
	bool visible = ImGui::Begin("##cd_window###GatyoCards", NULL, flags);
	ImGui::PopStyleVar();
	if (visible) {
		g_window = ImGui::GetCurrentWindow();
		PanelAnimCapture(g_window);
		ImDrawList* dl = ImGui::GetWindowDrawList();
		const float e = CdUnit();
		const float radius = 1.05f * e;
		ImVec2 max(pos.x + size.x, pos.y + size.y);

		// fondo: color propio + imagen/video/efecto del menu
		ImU32 fill = CdU32(c.bg, cdOpacity);
		if (!(uiLiquidGlass && GatyoLiquid::ComposeGuiBackground(dl, pos, max, fill, radius, DrawMenuBackgroundSource))) {
			dl->AddRectFilled(pos, max, fill, radius);
			DrawMenuBackgroundSource(dl, pos, max, radius);
		}
		dl->AddRect(pos, max, CdU32(c.border), radius, 0, ImMax(1.0f, scaleGlobal));

		bool searching = !g_searchQuery.empty();
		CdDrawHeader(pos, size, c);

		float headH = CdHeaderHeight();
		float sideW = ImClamp(size.x * 0.175f, 7.5f * e, 12.5f * e);
		ImVec2 bodyPos(pos.x, pos.y + headH + ImMax(1.0f, scaleGlobal));
		float bodyH = max.y - bodyPos.y - 0.3f * e;
		ImGui::SetCursorScreenPos(bodyPos);
		CdDrawSidebar(ImVec2(sideW, bodyH), c, searching);
		dl->AddLine(ImVec2(pos.x + sideW, bodyPos.y), ImVec2(pos.x + sideW, max.y - radius * 0.5f), CdU32(c.divider), ImMax(1.0f, scaleGlobal));
		ImGui::SetCursorScreenPos(ImVec2(pos.x + sideW + ImMax(1.0f, scaleGlobal), bodyPos.y));
		CdDrawContent(ImVec2(size.x - sideW - ImMax(1.0f, scaleGlobal) - 0.3f * e, bodyH), c, searching);
		DrawConfirmModal();
	}
	ImGui::End();
	ImGui::PopStyleVar();
}
