#pragma once
// Identidad visual de Gatyo: paleta, temas, estilo de ImGui y colores
// compartidos (flow / RGB) para HUD y modulos visuales. Ningun otro archivo
// define colores de interfaz: todo pasa por GatyoGetPalette().

#include <cmath>

struct GatyoPalette {
	ImVec4 bg;
	ImVec4 panel;
	ImVec4 border;
	ImVec4 text;
	ImVec4 muted;
	ImVec4 accent;
	ImVec4 secondary;
	ImVec4 hover;
	ImVec4 off;
	bool light;
};

static inline ImVec4 GatyoRgb(int r, int g, int b, int a = 255) {
	return ImVec4(r / 255.0f, g / 255.0f, b / 255.0f, a / 255.0f);
}

static inline ImVec4 GatyoRgb(const float* c, float a = 1.0f) {
	return ImVec4(c[0], c[1], c[2], a);
}

static inline ImVec4 GatyoAlpha(ImVec4 c, float a) {
	c.w = a;
	return c;
}

static inline ImVec4 GatyoMix(const ImVec4& a, const ImVec4& b, float t) {
	return ImVec4(a.x + (b.x - a.x) * t, a.y + (b.y - a.y) * t, a.z + (b.z - a.z) * t, a.w + (b.w - a.w) * t);
}

static inline ImU32 GatyoU32(const ImVec4& c) {
	return ImGui::ColorConvertFloat4ToU32(c);
}

// Colores fijos de estado (lista de jugadores, errores, vida en el ESP).
// Ninguno es blanco o negro puro.
namespace GatyoState {
	static const ImVec4 Danger   = GatyoRgb(244, 96, 128);
	static const ImVec4 Friend   = GatyoRgb(125, 211, 252);
	static const ImVec4 Bot      = GatyoRgb(252, 211, 77);
	static const ImVec4 Healthy  = GatyoRgb(110, 231, 160);
	static const ImVec4 Warning  = GatyoRgb(251, 191, 36);
	static const ImVec4 Shadow   = GatyoRgb(10, 6, 16);
}

struct GatyoAccentPreset {
	int r, g, b;
};

// Nombres en la tabla de idioma (S_AccentViolet .. S_AccentCoral), mismo orden.
static const GatyoAccentPreset kAccentPresets[] = {
	{168, 85, 247},   // violeta Gatyo
	{236, 72, 153},   // rosa
	{140, 110, 255},  // lavanda
	{34, 211, 238},   // cian
	{52, 211, 153},   // menta
	{251, 191, 36},   // ambar
	{251, 113, 133},  // coral
};

GatyoPalette GatyoGetPalette() {
	GatyoPalette p;
	p.light = false;
    if (uiLiquidGlass) {
        p.light = uiTheme == 2 || (uiTheme == 3 && uiManualBg[0]+uiManualBg[1]+uiManualBg[2]>1.8f);
        p.bg = p.light ? GatyoRgb(242,242,247) : GatyoRgb(18,18,20);
        p.panel = p.light ? GatyoRgb(250,250,252) : GatyoRgb(44,44,46);
        p.border = p.light ? GatyoRgb(174,174,178) : GatyoRgb(99,99,102);
        p.text = p.light ? GatyoRgb(28,28,30) : GatyoRgb(245,245,247);
        p.muted = p.light ? GatyoRgb(99,99,106) : GatyoRgb(174,174,184);
        p.off = p.light ? GatyoRgb(209,209,214) : GatyoRgb(72,72,76);
        p.accent = GatyoRgb(uiAccent);
        p.secondary = p.accent;
        p.hover = GatyoAlpha(p.text, .12f);
        return p;
    }

	switch (uiTheme) {
		case 1: // Oscuro: neutro, sin tinte violeta en las superficies
			p.bg        = GatyoRgb(16, 16, 22);
			p.panel     = GatyoRgb(30, 30, 38);
			p.border    = GatyoRgb(66, 66, 82);
			p.text      = GatyoRgb(236, 236, 244);
			p.muted     = GatyoRgb(156, 156, 174);
			p.secondary = GatyoRgb(249, 168, 212);
			p.off       = GatyoRgb(52, 52, 64);
			break;
		case 2: // Claro: lavanda clara, nunca blanco puro
			p.bg        = GatyoRgb(244, 240, 250);
			p.panel     = GatyoRgb(230, 222, 244);
			p.border    = GatyoRgb(184, 160, 224);
			p.text      = GatyoRgb(36, 22, 58);
			p.muted     = GatyoRgb(104, 84, 136);
			p.secondary = GatyoRgb(214, 100, 164);
			p.off       = GatyoRgb(206, 194, 228);
			p.light     = true;
			break;
		case 3: // Manual
			p.bg        = GatyoRgb(uiManualBg);
			p.panel     = GatyoRgb(uiManualPanel);
			p.border    = GatyoRgb(uiManualBorder);
			p.text      = GatyoRgb(uiManualText);
			p.muted     = GatyoRgb(uiManualMuted);
			p.secondary = GatyoRgb(uiManualSecondary);
			p.off       = GatyoRgb(uiManualOff);
			p.light     = (uiManualBg[0] + uiManualBg[1] + uiManualBg[2]) > 1.8f;
			break;
		case 4: // Medianoche: azul profundo
			p.bg        = GatyoRgb(10, 14, 30);
			p.panel     = GatyoRgb(20, 28, 54);
			p.border    = GatyoRgb(52, 72, 132);
			p.text      = GatyoRgb(232, 238, 255);
			p.muted     = GatyoRgb(150, 166, 210);
			p.secondary = GatyoRgb(125, 211, 252);
			p.off       = GatyoRgb(38, 48, 84);
			break;
		case 5: // Bosque: verdes apagados
			p.bg        = GatyoRgb(12, 22, 18);
			p.panel     = GatyoRgb(24, 40, 32);
			p.border    = GatyoRgb(56, 104, 80);
			p.text      = GatyoRgb(232, 248, 238);
			p.muted     = GatyoRgb(160, 200, 176);
			p.secondary = GatyoRgb(190, 242, 100);
			p.off       = GatyoRgb(40, 64, 52);
			break;
		case 6: // AMOLED: negro casi puro, bordes finos
			p.bg        = GatyoRgb(4, 4, 6);
			p.panel     = GatyoRgb(14, 14, 18);
			p.border    = GatyoRgb(44, 44, 54);
			p.text      = GatyoRgb(240, 240, 245);
			p.muted     = GatyoRgb(140, 140, 156);
			p.secondary = GatyoRgb(249, 168, 212);
			p.off       = GatyoRgb(30, 30, 38);
			break;
		default: // Gatyo: negro, blanco y azul
			p.bg        = GatyoRgb(8, 12, 20);
			p.panel     = GatyoRgb(18, 26, 40);
			p.border    = GatyoRgb(38, 64, 104);
			p.text      = GatyoRgb(245, 248, 255);
			p.muted     = GatyoRgb(166, 184, 210);
			p.secondary = GatyoRgb(120, 190, 255);
			p.off       = GatyoRgb(32, 46, 68);
			break;
	}
	p.accent = GatyoRgb(uiAccent);
	p.hover = GatyoAlpha(p.accent, 120 / 255.0f);
	return p;
}

// ---------------------------------------------------------------------------
// Tiempo de animacion. Con las animaciones apagadas se congela, asi el flow,
// los puntos del fondo y las transiciones quedan quietos.
// ---------------------------------------------------------------------------
float GatyoAnimTime() {
	static float accumulated = 0.0f;
	static int lastFrame = -1;
	int frame = ImGui::GetFrameCount();
	if (frame != lastFrame) {
		lastFrame = frame;
		if (uiAnimations) accumulated += ImGui::GetIO().DeltaTime * uiAnimSpeed;
	}
	return accumulated;
}

// Progreso 0..1 de una transicion que empezo en `start` (tiempo de ImGui).
float GatyoTransition(double start, float duration = 0.22f) {
	if (!uiAnimations) return 1.0f;
	float t = (float)(ImGui::GetTime() - start) / (duration / ImMax(uiAnimSpeed, 0.05f));
	t = ImSaturate(t);
	return 1.0f - (1.0f - t) * (1.0f - t);
}

// ---------------------------------------------------------------------------
// Paleta compartida: flow (A -> B -> A desplazandose) o RGB. La usan el
// watermark, la lista de modulos, el ESP, los tracers y los numeros de dano.
// ---------------------------------------------------------------------------
static float GatyoFlowLength() {
	return 260.0f * ImMax(scaleGlobal, 0.25f);
}

ImVec4 GatyoFlowAt(float x, float y, float alpha = 1.0f) {
	float phase = (x + y * 0.35f) / GatyoFlowLength() + GatyoAnimTime() * flowSpeed * 0.35f;
	float t = fmodf(phase, 2.0f);
	if (t < 0.0f) t += 2.0f;
	if (t > 1.0f) t = 2.0f - t;
	t = t * t * (3.0f - 2.0f * t);
	return GatyoAlpha(GatyoMix(GatyoRgb(flowColorA), GatyoRgb(flowColorB), t), alpha);
}

ImVec4 GatyoRainbowAt(float x, float y, float alpha = 1.0f) {
	float hue = fmodf(GatyoAnimTime() * 0.12f * flowSpeed + (x + y * 0.35f) / (GatyoFlowLength() * 4.0f), 1.0f);
	if (hue < 0.0f) hue += 1.0f;
	ImVec4 c(0, 0, 0, alpha);
	ImGui::ColorConvertHSVtoRGB(hue, 0.62f, 1.0f, c.x, c.y, c.z);
	return c;
}

// Color de la paleta compartida en un punto de la pantalla.
ImVec4 GatyoVisualColor(ImVec2 pos, float alpha = 1.0f) {
	switch (visualColorMode) {
		case 1: return GatyoFlowAt(pos.x, pos.y, alpha);
		case 2: return GatyoRainbowAt(pos.x, pos.y, alpha);
		default: return GatyoAlpha(GatyoRgb(uiAccent), alpha);
	}
}

// Recolorea los vertices [start, end) segun su posicion, conservando el alpha
// de cada vertice. Sirve para texto y rectangulos con degradado vivo.
void GatyoShadeVerts(ImDrawList* draw_list, int start, int end, bool usePalette) {
	ImDrawVert* verts = draw_list->VtxBuffer.Data;
	for (int i = start; i < end; i++) {
		ImDrawVert& v = verts[i];
		float alpha = ((v.col >> IM_COL32_A_SHIFT) & 0xFF) / 255.0f;
		ImVec4 c = usePalette ? GatyoVisualColor(v.pos, alpha) : GatyoFlowAt(v.pos.x, v.pos.y, alpha);
		v.col = GatyoU32(c);
	}
}

// Texto con el degradado de marca (siempre flow, independiente del modo de la
// paleta de modulos). `shadow` dibuja una sombra suave debajo.
void GatyoFlowText(ImDrawList* draw_list, ImVec2 pos, const char* text, float fontSize, float alpha = 1.0f, bool shadow = true) {
    if (uiLiquidGlass) {
        draw_list->AddText(nullptr,fontSize,pos,GatyoU32(GatyoAlpha(GatyoGetPalette().text,alpha)),text);
        return;
    }
	if (shadow) {
		ImVec4 s = GatyoAlpha(GatyoState::Shadow, 0.55f * alpha);
		draw_list->AddText(nullptr, fontSize, ImVec2(pos.x + 1.5f, pos.y + 1.5f), GatyoU32(s), text);
	}
	int start = draw_list->VtxBuffer.Size;
	draw_list->AddText(nullptr, fontSize, pos, GatyoU32(ImVec4(1, 1, 1, alpha)), text);
	GatyoShadeVerts(draw_list, start, draw_list->VtxBuffer.Size, false);
}

// Linea con degradado entre dos colores: ImGui solo pinta lineas de un color,
// asi que se parte en tramos.
void GatyoGradientLine(ImDrawList* draw_list, ImVec2 a, ImVec2 b, ImVec4 colA, ImVec4 colB, float thickness, int segments = 12) {
	for (int i = 0; i < segments; i++) {
		float t0 = (float)i / segments;
		float t1 = (float)(i + 1) / segments;
		ImVec2 p0(a.x + (b.x - a.x) * t0, a.y + (b.y - a.y) * t0);
		ImVec2 p1(a.x + (b.x - a.x) * t1, a.y + (b.y - a.y) * t1);
		draw_list->AddLine(p0, p1, GatyoU32(GatyoMix(colA, colB, (t0 + t1) * 0.5f)), thickness);
	}
}

// Radio de las esquinas de los paneles del HUD (ajuste de Apariencia).
static inline float GatyoHudRounding() {
	return (uiLiquidGlass ? ImMax(uiRounding, 16.0f) : uiRounding) * ImMax(scaleGlobal, 0.5f);
}

// Sombra suave debajo de un panel del HUD (si esta activada en Apariencia).
void GatyoPanelShadow(ImDrawList* draw_list, ImVec2 min, ImVec2 max, float alpha = 1.0f) {
	if (!uiHudShadow) return;
	float r = GatyoHudRounding();
	float s = ImMax(scaleGlobal, 0.5f);
	for (int i = 1; i <= 3; i++) {
		float grow = 2.0f * s * i;
		draw_list->AddRectFilled(ImVec2(min.x - grow * 0.5f, min.y + grow * 0.5f), ImVec2(max.x + grow * 0.5f, max.y + grow),
		                         GatyoU32(GatyoAlpha(GatyoState::Shadow, 0.10f * alpha)), r + grow);
	}
}

// Panel de vidrio: fondo translucido, borde y filo de acento.
void GatyoGlassPanel(ImDrawList* draw_list, ImVec2 min, ImVec2 max, float alpha = 1.0f, bool accentEdge = true) {
	GatyoPalette p = GatyoGetPalette();
	float r = GatyoHudRounding();
    if (uiLiquidGlass && uiLiquidHud && GatyoLiquid::Paint(draw_list,min,max,GatyoU32(GatyoAlpha(p.bg,alpha)),r,GatyoMaterial::Surface)) return;
	GatyoPanelShadow(draw_list, min, max, alpha);
	draw_list->AddRectFilled(min, max, GatyoU32(GatyoAlpha(p.bg, uiGlassOpacity * 0.85f * alpha)), r);
	draw_list->AddRect(min, max, GatyoU32(GatyoAlpha(p.border, 0.75f * alpha)), r, 0, 1.0f);
	if (accentEdge) {
		int start = draw_list->VtxBuffer.Size;
		float edge = 2.0f * ImMax(scaleGlobal, 0.5f);
		draw_list->AddRectFilled(ImVec2(min.x + r * 0.5f, min.y), ImVec2(max.x - r * 0.5f, min.y + edge), GatyoU32(ImVec4(1, 1, 1, alpha)), r > 0.0f ? edge * 0.5f : 0.0f);
		GatyoShadeVerts(draw_list, start, draw_list->VtxBuffer.Size, false);
	}
}

// ---------------------------------------------------------------------------
// Estilo de ImGui. El tamano base se fija una vez (escala de pantalla) y la
// escala del menu se aplica encima cuando cambia.
// ---------------------------------------------------------------------------
static ImGuiStyle g_baseStyle;
static bool g_baseStyleReady = false;
static float g_appliedScale = -1.0f;
static float g_appliedRounding = -1.0f;

void GatyoInitStyle() {
	ImGuiStyle& style = ImGui::GetStyle();
	style.WindowPadding    = ImVec2(8.0f, 8.0f);
	style.FramePadding     = ImVec2(5.0f, 2.0f);
	style.CellPadding      = ImVec2(6.0f, 6.0f);
	style.ItemSpacing      = ImVec2(6.0f, 6.0f);
	style.ItemInnerSpacing = ImVec2(6.0f, 6.0f);
	style.IndentSpacing    = 25.0f;
	style.ScrollbarSize    = 10.0f;
	style.GrabMinSize      = 10.0f;
	style.TabBarBorderSize = 0.0f;
	style.WindowTitleAlign = ImVec2(0.5f, 0.5f);
	style.ButtonTextAlign  = ImVec2(0.5f, 0.5f);
	style.WindowRounding = style.ChildRounding = style.FrameRounding = 0.0f;
	style.PopupRounding = style.ScrollbarRounding = style.GrabRounding = style.TabRounding = 0.0f;
	style.HoverDelayShort = 0.35f;
}

// Llamar despues de escalar el estilo a la pantalla (resize).
void GatyoCaptureBaseStyle() {
	g_baseStyle = ImGui::GetStyle();
	g_baseStyleReady = true;
	g_appliedScale = -1.0f;
}

void GatyoApplyTheme() {
	ImGuiStyle& style = ImGui::GetStyle();
	ImGuiIO& io = ImGui::GetIO();

    static bool appliedLiquid = false;
    if (appliedLiquid != uiLiquidGlass) {
        appliedLiquid = uiLiquidGlass;
        g_appliedScale = g_appliedRounding = -1.0f;
    }
	if (g_baseStyleReady && uiScale != g_appliedScale) {
		style = g_baseStyle;
		style.ScaleAllSizes(uiScale);
		float border = ImMax(1.0f, scaleGlobal * 1.5f);
		style.WindowBorderSize = style.ChildBorderSize = style.PopupBorderSize = border;
		style.FrameBorderSize = ImMax(1.0f, scaleGlobal);
		style.TabBorderSize = 0.0f;
		io.FontGlobalScale = scaleGlobal * uiScale;
		g_appliedScale = uiScale;
		g_appliedRounding = -1.0f;
	}
	if (g_baseStyleReady && uiRounding != g_appliedRounding) {
		// el redondeo va en px de referencia: se escala con la pantalla y el menu
		float r = (uiLiquidGlass ? ImMax(uiRounding, 20.0f) : uiRounding) * ImMax(scaleGlobal, 0.5f) * uiScale;
		style.WindowRounding = style.ChildRounding = style.PopupRounding = r;
		style.FrameRounding = style.GrabRounding = style.TabRounding = r * 0.6f;
		style.ScrollbarRounding = r;
		g_appliedRounding = uiRounding;
	}

    if (uiLiquidGlass) {
        float s = ImMax(scaleGlobal,.5f)*uiScale;
        style.WindowPadding = ImVec2(12*s,12*s);
        style.FramePadding = ImVec2(10*s,7*s);
        style.ItemSpacing = ImVec2(8*s,8*s);
        style.ItemInnerSpacing = ImVec2(8*s,6*s);
        style.FrameRounding = style.TabRounding = uiLiquidControlRadius*s;
        style.GrabRounding = 10*s;
        style.WindowRounding = style.PopupRounding = style.ChildRounding = uiLiquidSurfaceRadius*s;
        style.WindowBorderSize = style.ChildBorderSize = style.FrameBorderSize = 0;
        style.PopupBorderSize = 0;
        style.GrabMinSize = 16*s;
        style.TabBarBorderSize = 0;
    }
	GatyoPalette p = GatyoGetPalette();
	float glass = ImClamp(uiGlassOpacity, 0.2f, 1.0f);
	ImVec4* c = style.Colors;

	c[ImGuiCol_Text]                  = p.text;
	c[ImGuiCol_TextDisabled]          = GatyoAlpha(p.muted, 0.7f);
	c[ImGuiCol_WindowBg]              = GatyoAlpha(p.bg, glass);
	c[ImGuiCol_ChildBg]               = GatyoAlpha(p.panel, glass * 0.25f);
	c[ImGuiCol_PopupBg]               = GatyoAlpha(p.panel, 0.97f);
	c[ImGuiCol_Border]                = GatyoAlpha(p.border, 0.95f);
	c[ImGuiCol_BorderShadow]          = ImVec4(0, 0, 0, 0);
	ImVec4 frame = GatyoMix(p.panel, p.border, p.light ? 0.15f : 0.22f);
	c[ImGuiCol_FrameBg]               = GatyoAlpha(frame, 0.95f);
	c[ImGuiCol_FrameBgHovered]        = p.hover;
	c[ImGuiCol_FrameBgActive]         = GatyoAlpha(p.accent, 0.55f);
	c[ImGuiCol_TitleBg]               = GatyoAlpha(p.bg, ImMin(1.0f, glass + 0.1f));
	c[ImGuiCol_TitleBgActive]         = GatyoAlpha(p.panel, ImMin(1.0f, glass + 0.1f));
	c[ImGuiCol_TitleBgCollapsed]      = GatyoAlpha(p.bg, glass * 0.6f);
	c[ImGuiCol_MenuBarBg]             = GatyoAlpha(p.panel, glass);
	c[ImGuiCol_ScrollbarBg]           = GatyoAlpha(p.bg, 0.25f);
	c[ImGuiCol_ScrollbarGrab]         = GatyoAlpha(p.off, 0.9f);
	c[ImGuiCol_ScrollbarGrabHovered]  = p.hover;
	c[ImGuiCol_ScrollbarGrabActive]   = p.accent;
	c[ImGuiCol_CheckMark]             = p.accent;
	c[ImGuiCol_SliderGrab]            = p.accent;
	c[ImGuiCol_SliderGrabActive]      = p.secondary;
	c[ImGuiCol_Button]                = GatyoAlpha(frame, 0.95f);
	c[ImGuiCol_ButtonHovered]         = p.hover;
	c[ImGuiCol_ButtonActive]          = GatyoAlpha(p.accent, 0.85f);
	c[ImGuiCol_Header]                = GatyoAlpha(p.accent, 0.35f);
	c[ImGuiCol_HeaderHovered]         = p.hover;
	c[ImGuiCol_HeaderActive]          = GatyoAlpha(p.accent, 0.70f);
	c[ImGuiCol_Separator]             = GatyoAlpha(p.border, 0.9f);
	c[ImGuiCol_SeparatorHovered]      = p.hover;
	c[ImGuiCol_SeparatorActive]       = p.accent;
	c[ImGuiCol_ResizeGrip]            = GatyoAlpha(p.accent, 0.25f);
	c[ImGuiCol_ResizeGripHovered]     = p.hover;
	c[ImGuiCol_ResizeGripActive]      = p.accent;
	c[ImGuiCol_Tab]                   = GatyoAlpha(frame, 0.75f);
	c[ImGuiCol_TabHovered]            = p.hover;
	c[ImGuiCol_TabActive]             = GatyoAlpha(p.accent, 0.80f);
	c[ImGuiCol_TabUnfocused]          = GatyoAlpha(p.panel, 0.45f);
	c[ImGuiCol_TabUnfocusedActive]    = GatyoAlpha(p.accent, 0.55f);
	c[ImGuiCol_PlotLines]             = p.accent;
	c[ImGuiCol_PlotLinesHovered]      = p.secondary;
	c[ImGuiCol_PlotHistogram]         = p.accent;
	c[ImGuiCol_PlotHistogramHovered]  = p.secondary;
	c[ImGuiCol_TableHeaderBg]         = GatyoAlpha(p.panel, 0.9f);
	c[ImGuiCol_TableBorderStrong]     = GatyoAlpha(p.border, 0.9f);
	c[ImGuiCol_TableBorderLight]      = GatyoAlpha(p.border, 0.45f);
	c[ImGuiCol_TableRowBg]            = ImVec4(0, 0, 0, 0);
	c[ImGuiCol_TableRowBgAlt]         = GatyoAlpha(p.panel, 0.25f);
	c[ImGuiCol_TextSelectedBg]        = GatyoAlpha(p.accent, 0.35f);
	c[ImGuiCol_DragDropTarget]        = p.secondary;
	c[ImGuiCol_NavHighlight]          = p.accent;
	c[ImGuiCol_NavWindowingHighlight] = GatyoAlpha(p.accent, 0.7f);
	c[ImGuiCol_NavWindowingDimBg]     = GatyoAlpha(p.bg, 0.4f);
	c[ImGuiCol_ModalWindowDimBg]      = GatyoAlpha(p.bg, 0.55f);
    if (uiLiquidGlass) {
        c[ImGuiCol_ChildBg] = ImVec4(0,0,0,0);
        c[ImGuiCol_Separator] = GatyoAlpha(p.muted,.16f);
        c[ImGuiCol_Border] = GatyoAlpha(p.muted,.18f);
        c[ImGuiCol_ScrollbarBg] = ImVec4(0,0,0,0);
        c[ImGuiCol_ScrollbarGrab] = GatyoAlpha(p.muted,.35f);
        c[ImGuiCol_ButtonHovered] = GatyoAlpha(GatyoMix(p.panel,p.text,.12f),.96f);
        c[ImGuiCol_FrameBgHovered] = c[ImGuiCol_ButtonHovered];
        c[ImGuiCol_ButtonActive] = GatyoAlpha(p.accent,.9f);
        c[ImGuiCol_TabActive] = GatyoAlpha(p.text,.13f);
        c[ImGuiCol_TabHovered] = GatyoAlpha(p.text,.09f);
    }
}
