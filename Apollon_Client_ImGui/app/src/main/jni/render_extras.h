#ifndef GATYO_RENDER_EXTRAS
#define GATYO_RENDER_EXTRAS

#include <map>
#include <string>
#include <vector>
#include <cstdio>
#include <algorithm>
#include "build_info.h"

// ---------------------------------------------------------------------------
// TPS: se calcula con los ticks reales del servidor local, no con el framerate.
// g_tickCount se incrementa en ClientInstance_onTick (main.cpp).
// ---------------------------------------------------------------------------
static float g_tpsValue = 20.0f;
static float g_tpsSampleTime = -1.0f;
static long long g_tpsSampleTicks = 0;

void UpdateTpsSample() {
    float now = ImGui::GetTime();
    if (g_tpsSampleTime < 0.0f) {
        g_tpsSampleTime = now;
        g_tpsSampleTicks = g_tickCount;
        return;
    }
    float elapsed = now - g_tpsSampleTime;
    if (elapsed >= 0.5f) {
        g_tpsValue = (float)(g_tickCount - g_tpsSampleTicks) / elapsed;
        g_tpsSampleTime = now;
        g_tpsSampleTicks = g_tickCount;
    }
}

// Historial de FPS a 10 muestras por segundo, hasta 30 s.
static const int kFpsHistorySize = 300;
static float g_fpsHistory[kFpsHistorySize];
static int g_fpsHistoryHead = 0;
static int g_fpsHistoryCount = 0;
static double g_fpsLastSample = 0.0;

void UpdateFpsHistory() {
    double now = ImGui::GetTime();
    if (now - g_fpsLastSample < 0.1) return;
    g_fpsLastSample = now;
    g_fpsHistory[g_fpsHistoryHead] = ImGui::GetIO().Framerate;
    g_fpsHistoryHead = (g_fpsHistoryHead + 1) % kFpsHistorySize;
    if (g_fpsHistoryCount < kFpsHistorySize) g_fpsHistoryCount++;
}

void DrawOutlinedText(ImDrawList* draw_list, ImVec2 pos, ImU32 color, const char* text, float fontSize, ImU32 outline) {
    draw_list->AddText(nullptr, fontSize, ImVec2(pos.x - 1, pos.y - 1), outline, text);
    draw_list->AddText(nullptr, fontSize, ImVec2(pos.x + 1, pos.y + 1), outline, text);
    draw_list->AddText(nullptr, fontSize, ImVec2(pos.x - 1, pos.y + 1), outline, text);
    draw_list->AddText(nullptr, fontSize, ImVec2(pos.x + 1, pos.y - 1), outline, text);
    draw_list->AddText(nullptr, fontSize, pos, color, text);
}

static float HudTextWidth(const char* text, float fontSize) {
    return ImGui::CalcTextSize(text).x * (fontSize / ImGui::GetFontSize());
}

// ---------------------------------------------------------------------------
// Elementos del HUD. Cada uno guarda su posicion en la config y registra su
// rectangulo en pantalla cada frame para que el editor pueda arrastrarlo.
// ---------------------------------------------------------------------------
enum HudElement {
    HUD_WATERMARK, HUD_COORDS, HUD_NEAR, HUD_FPS, HUD_ARRAYLIST,
    HUD_TARGET, HUD_ITEMS, HUD_INFO, HUD_SESSION, HUD_TEXT, HUD_IMAGE,
    HUD_EFFECTS, HUD_ARMOR,
    HUD_COUNT
};

// Elementos de visuals_gatyo.h (TargetHUD, items, info, sesion, texto, imagen).
void RenderVisualHud(ImDrawList* draw_list, bool preview);
// Efectos y armadura (hudextra_gatyo.h).
void RenderExtraHud(ImDrawList* draw_list, bool preview);
// Modo o valor principal de un modulo para la lista ("" = nada) (hudextra_gatyo.h).
std::string ArrayListModeOf(int mod);

struct HudRect {
    ImVec2 min;
    ImVec2 max;
    bool visible;
};
static HudRect g_hudRects[HUD_COUNT];

static void HudRegister(int element, ImVec2 min, ImVec2 max) {
    g_hudRects[element].min = min;
    g_hudRects[element].max = max;
    g_hudRects[element].visible = true;
}

// Posicion de anclaje de cada elemento. Coordenadas y jugadores cerca usan los
// desplazamientos historicos respecto del centro de la pantalla; la lista de
// modulos se ancla por su borde derecho.
ImVec2 HudGetPos(int element) {
    float s = scaleGlobal;
    switch (element) {
        case HUD_WATERMARK:
            // por defecto debajo de los corazones del juego
            return ImVec2(hudWatermarkX < 0 ? 16.0f * s : hudWatermarkX, hudWatermarkY < 0 ? 72.0f * s : hudWatermarkY);
        case HUD_COORDS:
            return ImVec2(screenWidth * 0.5f + offsetTextPosX, screenHeight * 0.5f + offsetTextPosY);
        case HUD_NEAR:
            return ImVec2(screenWidth * 0.5f + offsetTextPlayerNearPosX, screenHeight * 0.5f + offsetTextPlayerNearPosY);
        case HUD_FPS:
            return ImVec2(hudFpsGraphX < 0 ? 16.0f * s : hudFpsGraphX, hudFpsGraphY < 0 ? screenHeight * 0.45f : hudFpsGraphY);
        case HUD_ARRAYLIST:
            return ImVec2(hudArrayListX < 0 ? screenWidth - 16.0f * s : hudArrayListX, hudArrayListY < 0 ? 16.0f * s : hudArrayListY);
        case HUD_TARGET:
            // debajo de la mira
            return ImVec2(hudTargetX < 0 ? screenWidth * 0.5f - 160.0f * s : hudTargetX, hudTargetY < 0 ? screenHeight * 0.5f + 70.0f * s : hudTargetY);
        case HUD_ITEMS:
            return ImVec2(hudItemsX < 0 ? 16.0f * s : hudItemsX, hudItemsY < 0 ? screenHeight * 0.30f : hudItemsY);
        case HUD_INFO:
            return ImVec2(hudInfoX < 0 ? 16.0f * s : hudInfoX, hudInfoY < 0 ? screenHeight * 0.66f : hudInfoY);
        case HUD_SESSION:
            return ImVec2(hudSessionX < 0 ? screenWidth * 0.78f : hudSessionX, hudSessionY < 0 ? screenHeight * 0.42f : hudSessionY);
        case HUD_TEXT:
            return ImVec2(hudTextX < 0 ? screenWidth * 0.42f : hudTextX, hudTextY < 0 ? 16.0f * s : hudTextY);
        case HUD_IMAGE:
            return ImVec2(hudImageX < 0 ? screenWidth * 0.40f : hudImageX, hudImageY < 0 ? screenHeight * 0.12f : hudImageY);
        case HUD_EFFECTS:
            return ImVec2(hudEffectsX < 0 ? screenWidth - 300.0f * s : hudEffectsX, hudEffectsY < 0 ? screenHeight * 0.36f : hudEffectsY);
        case HUD_ARMOR:
            // a la izquierda de la barra de items del juego
            return ImVec2(hudArmorX < 0 ? screenWidth * 0.5f - 470.0f * s : hudArmorX, hudArmorY < 0 ? screenHeight - 120.0f * s : hudArmorY);
    }
    return ImVec2(0, 0);
}

void HudSetPos(int element, ImVec2 pos) {
    switch (element) {
        case HUD_WATERMARK: hudWatermarkX = pos.x; hudWatermarkY = pos.y; break;
        case HUD_COORDS: offsetTextPosX = pos.x - screenWidth * 0.5f; offsetTextPosY = pos.y - screenHeight * 0.5f; break;
        case HUD_NEAR: offsetTextPlayerNearPosX = pos.x - screenWidth * 0.5f; offsetTextPlayerNearPosY = pos.y - screenHeight * 0.5f; break;
        case HUD_FPS: hudFpsGraphX = pos.x; hudFpsGraphY = pos.y; break;
        case HUD_ARRAYLIST: hudArrayListX = pos.x; hudArrayListY = pos.y; break;
        case HUD_TARGET: hudTargetX = pos.x; hudTargetY = pos.y; break;
        case HUD_ITEMS: hudItemsX = pos.x; hudItemsY = pos.y; break;
        case HUD_INFO: hudInfoX = pos.x; hudInfoY = pos.y; break;
        case HUD_SESSION: hudSessionX = pos.x; hudSessionY = pos.y; break;
        case HUD_TEXT: hudTextX = pos.x; hudTextY = pos.y; break;
        case HUD_IMAGE: hudImageX = pos.x; hudImageY = pos.y; break;
        case HUD_EFFECTS: hudEffectsX = pos.x; hudEffectsY = pos.y; break;
        case HUD_ARMOR: hudArmorX = pos.x; hudArmorY = pos.y; break;
    }
}

// Mueve un elemento sin dejar que salga de la pantalla.
void HudMove(int element, ImVec2 delta) {
    HudRect& r = g_hudRects[element];
    ImVec2 size(r.max.x - r.min.x, r.max.y - r.min.y);
    float dx = ImClamp(delta.x, -r.min.x, screenWidth - r.max.x);
    float dy = ImClamp(delta.y, -r.min.y, screenHeight - r.max.y);
    if (size.x <= 0 || size.y <= 0) { dx = delta.x; dy = delta.y; }
    ImVec2 pos = HudGetPos(element);
    HudSetPos(element, ImVec2(pos.x + dx, pos.y + dy));
}

void HudResetPositions() {
    hudWatermarkX = hudWatermarkY = -1;
    hudFpsGraphX = hudFpsGraphY = -1;
    hudArrayListX = hudArrayListY = -1;
    hudTargetX = hudTargetY = hudItemsX = hudItemsY = hudInfoX = hudInfoY = -1;
    hudSessionX = hudSessionY = hudTextX = hudTextY = hudImageX = hudImageY = -1;
    hudEffectsX = hudEffectsY = hudArmorX = hudArmorY = -1;
    offsetTextPosX = offsetTextPosY = 0;
    offsetTextPlayerNearPosX = offsetTextPlayerNearPosY = 0;
}

static void FormatCoords(char* out, size_t size, float x, float y, float z) {
    if (hudCoordsDecimals) snprintf(out, size, "%.2f, %.2f, %.2f", x, y, z);
    else snprintf(out, size, "%.0f, %.0f, %.0f", x, y, z);
}

static void FormatVersion(char* out, size_t size) {
    snprintf(out, size, "v%s · b%d", GATYO_VERSION, GATYO_BUILD);
}

// ---------------------------------------------------------------------------
// Watermark: compacto (una fila), extendido (caja con filas) o solo texto.
// ---------------------------------------------------------------------------
void RenderWatermark(ImDrawList* draw_list) {
    UpdateTpsSample();
    UpdateFpsHistory();
    if (!watermark) return;

    GatyoPalette palette = GatyoGetPalette();
    float s = scaleGlobal;
    ImVec2 origin = HudGetPos(HUD_WATERMARK);
    ImU32 textColor = GatyoU32(palette.text);
    ImU32 mutedColor = GatyoU32(palette.muted);
    ImU32 shadow = GatyoU32(GatyoAlpha(GatyoState::Shadow, 0.6f));

    char fps[32], tps[32], xyz[96], version[48];
    snprintf(fps, sizeof(fps), "%d", (int)(ImGui::GetIO().Framerate + 0.5f));
    snprintf(tps, sizeof(tps), "%.1f", g_tpsValue);
    FormatCoords(xyz, sizeof(xyz), CameraPos.x, CameraPos.y, CameraPos.z);
    FormatVersion(version, sizeof(version));

    struct Stat { const char* label; const char* value; };
    std::vector<Stat> stats;
    if (watermarkFps) stats.push_back({"fps", fps});
    if (watermarkTps) stats.push_back({"tps", tps});
    if (watermarkCoords) stats.push_back({"xyz", xyz});

    if (watermarkStyle == 0) {
        // compacto: "Savage · 60 fps · 20.0 tps · ..." en una barra
        float fontSize = 22.0f * s;
        float brandSize = 24.0f * s;
        float pad = 10.0f * s;
        float gap = 8.0f * s;
        float height = brandSize + pad * 1.4f;

        const char* brand = watermarkText.empty() ? "Savage" : watermarkText.c_str();
        float width = pad * 2.0f + HudTextWidth(brand, brandSize);
        std::vector<std::string> parts;
        for (const Stat& st : stats) parts.push_back(std::string(st.value) + " " + st.label);
        if (watermarkVersion) parts.push_back(version);
        for (const std::string& part : parts) width += gap * 2.0f + HudTextWidth("·", fontSize) + HudTextWidth(part.c_str(), fontSize);

        ImVec2 max(origin.x + width, origin.y + height);
        GatyoGlassPanel(draw_list, origin, max);
        float x = origin.x + pad;
        float baseY = origin.y + (height - brandSize) * 0.5f;
        GatyoFlowText(draw_list, ImVec2(x, baseY), brand, brandSize);
        x += HudTextWidth(brand, brandSize);
        float textY = origin.y + (height - fontSize) * 0.5f;
        for (const std::string& part : parts) {
            x += gap;
            draw_list->AddText(nullptr, fontSize, ImVec2(x, textY), mutedColor, "·");
            x += HudTextWidth("·", fontSize) + gap;
            draw_list->AddText(nullptr, fontSize, ImVec2(x, textY), textColor, part.c_str());
            x += HudTextWidth(part.c_str(), fontSize);
        }
        HudRegister(HUD_WATERMARK, origin, max);
        return;
    }

    if (watermarkStyle == 2) {
        // solo texto: marca grande con sombra y datos debajo, sin caja
        float brandSize = 36.0f * s;
        float fontSize = 20.0f * s;
        float line = 24.0f * s;
        const char* brand = watermarkText.empty() ? "Savage" : watermarkText.c_str();
        GatyoFlowText(draw_list, origin, brand, brandSize);
        float width = HudTextWidth(brand, brandSize);
        float y = origin.y + brandSize + 2.0f * s;
        if (watermarkVersion) {
            DrawOutlinedText(draw_list, ImVec2(origin.x, y), mutedColor, version, fontSize, shadow);
            width = ImMax(width, HudTextWidth(version, fontSize));
            y += line;
        }
        for (const Stat& st : stats) {
            std::string row = std::string(st.label) + "  " + st.value;
            DrawOutlinedText(draw_list, ImVec2(origin.x, y), textColor, row.c_str(), fontSize, shadow);
            width = ImMax(width, HudTextWidth(row.c_str(), fontSize));
            y += line;
        }
        HudRegister(HUD_WATERMARK, origin, ImVec2(origin.x + width, y));
        return;
    }

    // extendido: caja con marca, version y una fila por dato
    float pad = 12.0f * s;
    float brandSize = 30.0f * s;
    float fontSize = 21.0f * s;
    float line = 26.0f * s;
    float labelWidth = HudTextWidth("xyz", fontSize) + 12.0f * s;

    const char* brand = watermarkText.empty() ? "Savage" : watermarkText.c_str();
    float width = HudTextWidth(brand, brandSize);
    if (watermarkVersion) width += 14.0f * s + HudTextWidth(version, fontSize * 0.85f);
    for (const Stat& st : stats) width = ImMax(width, labelWidth + HudTextWidth(st.value, fontSize));
    float height = pad + brandSize + (stats.empty() ? 0.0f : 6.0f * s + line * stats.size()) + pad * 0.6f;

    ImVec2 max(origin.x + width + pad * 2.0f, origin.y + height);
    GatyoGlassPanel(draw_list, origin, max);
    GatyoFlowText(draw_list, ImVec2(origin.x + pad, origin.y + pad * 0.7f), brand, brandSize);
    if (watermarkVersion) {
        float vSize = fontSize * 0.85f;
        float vx = max.x - pad - HudTextWidth(version, vSize);
        draw_list->AddText(nullptr, vSize, ImVec2(vx, origin.y + pad * 0.7f + (brandSize - vSize) * 0.6f), mutedColor, version);
    }
    float y = origin.y + pad * 0.7f + brandSize + 6.0f * s;
    for (const Stat& st : stats) {
        draw_list->AddText(nullptr, fontSize, ImVec2(origin.x + pad, y), mutedColor, st.label);
        draw_list->AddText(nullptr, fontSize, ImVec2(origin.x + pad + labelWidth, y), textColor, st.value);
        y += line;
    }
    HudRegister(HUD_WATERMARK, origin, max);
}

// Panel de texto movible (posicion y jugadores cerca).
static void HudTextPanel(ImDrawList* draw_list, int element, const std::vector<std::pair<std::string, ImVec4>>& rows) {
    float s = scaleGlobal;
    float pad = 8.0f * s;
    float fontSize = ImGui::GetFontSize();
    float line = fontSize + 4.0f * s;
    float width = 0.0f;
    for (auto& row : rows) width = ImMax(width, ImGui::CalcTextSize(row.first.c_str()).x);

    ImVec2 origin = HudGetPos(element);
    ImVec2 max(origin.x + width + pad * 2.0f, origin.y + line * rows.size() + pad * 1.5f);
    GatyoGlassPanel(draw_list, origin, max, 1.0f, false);
    float y = origin.y + pad;
    for (auto& row : rows) {
        draw_list->AddText(ImVec2(origin.x + pad, y), GatyoU32(row.second), row.first.c_str());
        y += line;
    }
    HudRegister(element, origin, max);
}

void RenderCoordsPanel(ImDrawList* draw_list) {
    char coords[96];
    FormatCoords(coords, sizeof(coords), playerPosX, playerPosY, playerPosZ);
    HudTextPanel(draw_list, HUD_COORDS, {{TF(S_HudPosition, coords), GatyoGetPalette().text}});
}

void RenderNearPanel(ImDrawList* draw_list) {
    GatyoPalette palette = GatyoGetPalette();
    std::vector<std::pair<std::string, ImVec4>> rows;
    if (g_world.nearCount == 0) rows.push_back({T(S_HudNoPlayers), GatyoState::Danger});
    else rows.push_back({TF(S_HudPlayersNear, g_world.nearCount), palette.text});
    if (g_world.friendCount > 0) rows.push_back({TF(S_HudFriendsNear, g_world.friendCount), GatyoState::Friend});
    HudTextPanel(draw_list, HUD_NEAR, rows);
}

// Grafico de linea de los FPS de los ultimos segundos.
void RenderFpsGraph(ImDrawList* draw_list) {
    GatyoPalette palette = GatyoGetPalette();
    float s = scaleGlobal;
    ImVec2 origin = HudGetPos(HUD_FPS);
    ImVec2 size(240.0f * s, 96.0f * s);
    ImVec2 max(origin.x + size.x, origin.y + size.y);
    float pad = 8.0f * s;
    float fontSize = 19.0f * s;

    int samples = ImClamp(hudFpsGraphSeconds, 5, 30) * 10;
    int count = ImMin(samples, g_fpsHistoryCount);
    float minFps = 9999.0f, maxFps = 0.0f;
    for (int i = 0; i < count; i++) {
        float v = g_fpsHistory[(g_fpsHistoryHead - 1 - i + kFpsHistorySize) % kFpsHistorySize];
        minFps = ImMin(minFps, v);
        maxFps = ImMax(maxFps, v);
    }
    if (count == 0) minFps = maxFps = ImGui::GetIO().Framerate;

    GatyoGlassPanel(draw_list, origin, max);
    char title[32], stats[64];
    snprintf(title, sizeof(title), "FPS %d", (int)(ImGui::GetIO().Framerate + 0.5f));
    snprintf(stats, sizeof(stats), T(S_HudFpsStats), (int)minFps, (int)maxFps);
    draw_list->AddText(nullptr, fontSize, ImVec2(origin.x + pad, origin.y + pad * 0.6f), GatyoU32(palette.text), title);
    draw_list->AddText(nullptr, fontSize * 0.85f, ImVec2(max.x - pad - HudTextWidth(stats, fontSize * 0.85f), origin.y + pad * 0.8f), GatyoU32(palette.muted), stats);

    ImVec2 plotMin(origin.x + pad, origin.y + fontSize + pad * 1.4f);
    ImVec2 plotMax(max.x - pad, max.y - pad);
    float top = ImMax(maxFps * 1.1f, 30.0f);
    draw_list->AddLine(ImVec2(plotMin.x, plotMax.y), plotMax, GatyoU32(GatyoAlpha(palette.border, 0.6f)));

    if (count >= 2) {
        std::vector<ImVec2> line;
        line.reserve(count);
        for (int i = count - 1; i >= 0; i--) {
            float v = g_fpsHistory[(g_fpsHistoryHead - 1 - i + kFpsHistorySize) % kFpsHistorySize];
            float x = plotMin.x + (plotMax.x - plotMin.x) * (1.0f - (float)i / (samples - 1));
            float y = plotMax.y - (plotMax.y - plotMin.y) * ImSaturate(v / top);
            line.push_back(ImVec2(x, y));
        }
        // relleno tenue bajo la curva
        ImU32 fill = GatyoU32(GatyoAlpha(palette.accent, 0.14f));
        for (size_t i = 1; i < line.size(); i++) {
            draw_list->AddQuadFilled(line[i - 1], line[i], ImVec2(line[i].x, plotMax.y), ImVec2(line[i - 1].x, plotMax.y), fill);
        }
        int start = draw_list->VtxBuffer.Size;
        draw_list->AddPolyline(line.data(), (int)line.size(), GatyoU32(ImVec4(1, 1, 1, 1)), 0, 2.0f * s);
        GatyoShadeVerts(draw_list, start, draw_list->VtxBuffer.Size, true);
    }
    HudRegister(HUD_FPS, origin, max);
}

// Lista de modulos activos. Cada fila entra y sale deslizandose (alAnimate),
// se alinea al lado de la pantalla donde se deje (o al elegido) y se ordena
// por largo, por nombre o por categoria.
static float g_alAnim[MOD_COUNT];

// Modulos que el usuario saco de la lista. alHidden (config) guarda claves;
// aca se pasa a una mascara por indice y se rehace solo cuando cambia.
static bool g_alHiddenMask[MOD_COUNT];
static std::vector<std::string> g_alHiddenSeen;
static bool g_alHiddenReady = false;

static void ArrayListSyncHidden() {
    if (g_alHiddenReady && g_alHiddenSeen == alHidden) return;
    g_alHiddenSeen = alHidden;
    g_alHiddenReady = true;
    memset(g_alHiddenMask, 0, sizeof(g_alHiddenMask));
    for (const std::string& key : alHidden) {
        int mod = FindModuleByKey(key);
        if (mod >= 0) g_alHiddenMask[mod] = true;
    }
}

bool ArrayListHidden(int mod) {
    ArrayListSyncHidden();
    return mod >= 0 && mod < MOD_COUNT && g_alHiddenMask[mod];
}

void ArrayListSetHidden(int mod, bool hidden) {
    if (mod < 0 || mod >= MOD_COUNT || ArrayListHidden(mod) == hidden) return;
    const std::string key = kModules[mod].key;
    if (hidden) alHidden.push_back(key);
    else alHidden.erase(std::remove(alHidden.begin(), alHidden.end(), key), alHidden.end());
    ArrayListSyncHidden();
}

static bool ArrayListShows(int mod) {
    const ModuleInfo& m = kModules[mod];
    if (!(m.flags & MF_LIST) || !*m.value) return false;
    if ((m.flags & MF_NOLAN) && isLANGame) return false;
    if (alHideVisuals && m.page == PAGE_VISUALS) return false;
    if (g_alHiddenMask[mod]) return false;
    return true;
}

static std::string ArrayListCase(const char* text) {
    std::string out = text;
    if (alLowercase) for (char& c : out) c = (char)tolower((unsigned char)c);
    return out;
}

void RenderArrayList(ImDrawList* draw_list, bool preview) {
    float s = scaleGlobal;
    float fontSize = 22.0f * s * ImClamp(alTextScale, 0.6f, 1.8f);
    float padX = 9.0f * s * ImClamp(alTextScale, 0.6f, 1.8f);
    float rowHeight = fontSize + 6.0f * s;
    float edge = alBarStyle <= 1 ? 3.0f * s : 0.0f;
    float dt = ImGui::GetIO().DeltaTime;

    struct Row { std::string name, mode; float anim, width; int page; };
    std::vector<Row> rows;
    ArrayListSyncHidden();
    for (int i = 0; i < MOD_COUNT; i++) {
        bool on = ArrayListShows(i);
        float& anim = g_alAnim[i];
        float target = on ? 1.0f : 0.0f;
        if (alAnimate && uiAnimations) anim += (target - anim) * ImMin(1.0f, dt * 12.0f * uiAnimSpeed);
        else anim = target;
        if (anim < 0.01f) {
            anim = on ? anim : 0.0f;
            if (!on) continue;
        }
        Row r;
        r.name = ArrayListCase(ModName(i));
        r.mode = alSuffix ? ArrayListCase(ArrayListModeOf(i).c_str()) : std::string();
        r.anim = anim;
        r.page = kModules[i].page;
        rows.push_back(r);
    }
    if (rows.empty()) {
        if (!preview) {
            g_hudRects[HUD_ARRAYLIST].visible = false;
            return;
        }
        rows.push_back({T(S_HudEmptyList), "", 1.0f, 0.0f, 0});
    }
    for (Row& r : rows) {
        r.width = HudTextWidth(r.name.c_str(), fontSize);
        if (!r.mode.empty()) r.width += HudTextWidth((" " + r.mode).c_str(), fontSize);
    }
    std::stable_sort(rows.begin(), rows.end(), [&](const Row& a, const Row& b) {
        if (alSort == 1) return a.name < b.name;
        if (alSort == 2 && a.page != b.page) return a.page < b.page;
        return a.width > b.width;
    });

    GatyoPalette palette = GatyoGetPalette();
    ImVec2 anchor = HudGetPos(HUD_ARRAYLIST);
    bool right = alAlign == 1 || (alAlign == 0 && anchor.x > screenWidth * 0.5f);
    float widest = 0.0f;
    for (const Row& r : rows) widest = ImMax(widest, r.width + padX * 2.0f + edge);
    ImU32 shadow = GatyoU32(GatyoAlpha(GatyoState::Shadow, 0.55f));
    ImVec4 custom = GatyoRgb(alColor);
    const bool glassList=uiLiquidGlass && uiLiquidHud && alBgOpacity>0;
    if(glassList) {
        GatyoLiquid::Shape shapes[GatyoLiquid::kMaxShapes];
        int count=0;
        float glassY=anchor.y;
        for(size_t i=0;i<rows.size();++i) {
            const Row& r=rows[i];
            const float w=r.width+padX*2+edge, h=rowHeight*r.anim;
            const float x=right ? anchor.x-w+(1-r.anim)*w : anchor.x-(1-r.anim)*w;
            if(h>.5f) shapes[count++]={ImVec4(x,glassY,x+w,glassY+h),ImVec4(ImMin(h*.4f,8*s),0,0,0)};
            glassY+=h;
            if(count==GatyoLiquid::kMaxShapes || (i+1==rows.size() && count>0)) {
                GatyoLiquid::Group(draw_list,shapes,count,GatyoU32(GatyoAlpha(palette.bg,alBgOpacity)),uiLiquidFusion*s);
                count=0;
            }
        }
    }
    float y = anchor.y;
    for (const Row& r : rows) {
        float w = r.width + padX * 2.0f + edge;
        float slide = (1.0f - r.anim) * w;
        float h = rowHeight * r.anim;
        // fila: [barra?][texto] alineada contra el borde del ancla
        float x0 = right ? anchor.x - w + slide : anchor.x - slide;
        float x1 = x0 + w;
        ImVec2 rowMin(x0, y), rowMax(x1, y + h);
        float alpha = r.anim;
        draw_list->PushClipRect(ImVec2(right ? anchor.x - widest - 2.0f : anchor.x - 2.0f, y),
                                ImVec2(right ? anchor.x + 2.0f : anchor.x + widest + 2.0f, y + h), true);
        if (!glassList && alBgOpacity > 0.0f) draw_list->AddRectFilled(rowMin, rowMax, GatyoU32(GatyoAlpha(palette.bg, alBgOpacity * alpha)));
        // barra: exterior = del lado del borde de la pantalla, interior = del otro
        bool outerBar = alBarStyle == 0;
        bool barOnRight = right == outerBar;
        float textX = x0 + padX + (alBarStyle <= 1 && !barOnRight ? edge : 0.0f);
        float textY = y + (rowHeight - fontSize) * 0.5f - (rowHeight - h) * 0.5f;
        if (alBarStyle <= 1) {
            ImVec2 bMin(barOnRight ? x1 - edge : x0, y), bMax(barOnRight ? x1 : x0 + edge, y + h);
            if (alColorMode == 1) draw_list->AddRectFilled(bMin, bMax, GatyoU32(GatyoAlpha(custom, alpha)));
            else {
                int start = draw_list->VtxBuffer.Size;
                draw_list->AddRectFilled(bMin, bMax, GatyoU32(ImVec4(1, 1, 1, alpha)));
                GatyoShadeVerts(draw_list, start, draw_list->VtxBuffer.Size, true);
            }
        } else if (alBarStyle == 3) {
            ImVec4 line = alColorMode == 1 ? custom : palette.accent;
            draw_list->AddRect(rowMin, rowMax, GatyoU32(GatyoAlpha(line, 0.8f * alpha)), 0.0f, 0, ImMax(1.0f, s));
        }
        if (alShadow) draw_list->AddText(nullptr, fontSize, ImVec2(textX + 1.5f * s, textY + 1.5f * s), GatyoU32(GatyoAlpha(GatyoState::Shadow, 0.55f * alpha)), r.name.c_str());
        if (alColorMode == 1) {
            draw_list->AddText(nullptr, fontSize, ImVec2(textX, textY), GatyoU32(GatyoAlpha(custom, alpha)), r.name.c_str());
        } else if (alColorMode == 2) {
            draw_list->AddText(nullptr, fontSize, ImVec2(textX, textY), GatyoU32(GatyoAlpha(palette.text, alpha)), r.name.c_str());
        } else {
            int start = draw_list->VtxBuffer.Size;
            draw_list->AddText(nullptr, fontSize, ImVec2(textX, textY), GatyoU32(ImVec4(1, 1, 1, alpha)), r.name.c_str());
            GatyoShadeVerts(draw_list, start, draw_list->VtxBuffer.Size, true);
        }
        if (!r.mode.empty()) {
            float mx = textX + HudTextWidth((r.name + " ").c_str(), fontSize);
            if (alShadow) draw_list->AddText(nullptr, fontSize, ImVec2(mx + 1.5f * s, textY + 1.5f * s), shadow, r.mode.c_str());
            draw_list->AddText(nullptr, fontSize, ImVec2(mx, textY), GatyoU32(GatyoAlpha(palette.muted, alpha)), r.mode.c_str());
        }
        draw_list->PopClipRect();
        y += h;
    }
    float yEnd = ImMax(y, anchor.y + rowHeight * 0.5f);
    if (right) HudRegister(HUD_ARRAYLIST, ImVec2(anchor.x - widest, anchor.y), ImVec2(anchor.x, yEnd));
    else HudRegister(HUD_ARRAYLIST, ImVec2(anchor.x, anchor.y), ImVec2(anchor.x + widest, yEnd));
}

// Dibuja todo el HUD fijo. `preview` fuerza los elementos que solo se ven en
// partida (para posicionarlos desde el editor).
void RenderHud(ImDrawList* draw_list, bool preview) {
    for (HudRect& r : g_hudRects) r.visible = false;
    RenderWatermark(draw_list);
    bool inGame = !inMenu;
    if (showPosition && (inGame || preview)) RenderCoordsPanel(draw_list);
    if (playerNear && (inGame || preview)) RenderNearPanel(draw_list);
    if (hudFpsGraph) RenderFpsGraph(draw_list);
    if (hudArrayList) RenderArrayList(draw_list, preview);
    RenderVisualHud(draw_list, preview);
    RenderExtraHud(draw_list, preview);
}

// ---------------------------------------------------------------------------
// Damage indicators: numeros flotantes cuando la vida de un jugador cambia.
// Se guarda la ultima vida conocida por nickname; el popup vive dmgDuration s.
// ---------------------------------------------------------------------------
struct DamagePopup {
    ImVec2 position;
    int amount;
    bool heal;
    float life;
};

static std::vector<DamagePopup> g_damagePopups;
static std::map<std::string, int> g_lastHealth;
static std::map<std::string, float> g_lastSeen;

void UpdateDamageIndicators(ImDrawList* draw_list, vec3_t cameraPos, glm::vec2 axisFov, glm::mat4 viewMatrix) {
    if (!damageIndicators) {
        g_damagePopups.clear();
        g_lastHealth.clear();
        g_lastSeen.clear();
        return;
    }

    glm::vec2 displaySize = glm::vec2(screenWidth, screenHeight);
    glm::vec3 camPos = glm::vec3(cameraPos.x, cameraPos.y, cameraPos.z);
    float now = ImGui::GetTime();
    float fontSize = 26.0f * scaleGlobal * ImClamp(dmgSize, 0.5f, 2.5f);

    for (PlayerStruct& player : g_world.players) {
        g_lastSeen[player.nickname] = now;

        auto previous = g_lastHealth.find(player.nickname);
        if (previous == g_lastHealth.end()) {
            g_lastHealth[player.nickname] = player.health;
            continue;
        }
        if (previous->second == player.health) continue;

        int delta = previous->second - player.health;
        previous->second = player.health;
        if (delta == 0) continue;

        glm::vec2 screenPos;
        float correctedPosY = player.position.y - 1.62f + player.hitBox.y + 0.4f;
        if (!OWorldToScreen(camPos, glm::vec3(player.position.x, correctedPosY, player.position.z), screenPos, axisFov, displaySize, viewMatrix)) {
            continue;
        }

        DamagePopup popup;
        popup.position = ImVec2(screenPos.x, screenPos.y);
        popup.amount = delta > 0 ? delta : -delta;
        popup.heal = delta < 0;
        popup.life = 0.0f;
        g_damagePopups.push_back(popup);
    }

    // limpia jugadores que desaparecieron del mundo
    for (auto it = g_lastSeen.begin(); it != g_lastSeen.end();) {
        if (now - it->second > 3.0f) {
            g_lastHealth.erase(it->first);
            it = g_lastSeen.erase(it);
        } else {
            ++it;
        }
    }

    float deltaTime = ImGui::GetIO().DeltaTime;
    const float lifetime = ImClamp(dmgDuration, 0.3f, 4.0f);

    for (auto it = g_damagePopups.begin(); it != g_damagePopups.end();) {
        it->life += deltaTime;
        if (it->life >= lifetime) {
            it = g_damagePopups.erase(it);
            continue;
        }

        float progress = it->life / lifetime;
        float alpha = 1.0f - progress;
        float rise = 60.0f * scaleGlobal * progress;

        char text[16];
        snprintf(text, sizeof(text), it->heal ? "+%d" : "-%d", it->amount);

        ImVec2 pos(it->position.x, it->position.y - rise);
        pos.x -= HudTextWidth(text, fontSize) * 0.5f;

        ImVec4 color;
        if (it->heal) color = GatyoState::Healthy;
        else if (dmgColorMode == 1) color = GatyoVisualColor(pos);
        else if (dmgColorMode == 2) color = GatyoRgb(dmgColor);
        else color = GatyoState::Danger;
        color.w = alpha;
        ImU32 outline = GatyoU32(GatyoAlpha(GatyoState::Shadow, 0.9f * alpha));

        DrawOutlinedText(draw_list, pos, GatyoU32(color), text, fontSize, outline);
        ++it;
    }
}

#endif
