#pragma once
// AutoMapart Studio: la interfaz propia del AutoMapart (como la ventana de GatoClient). Mientras
// esta abierto reemplaza al menu, igual que el editor de HUD, y se abre desde la tarjeta del modulo.
// Incluido despues de automapart_ui_gatyo.h y antes de menu.h. Todo se dibuja con g_amMutex tomado.

static void AmSetPreset(int preset) {
    auto &o = g_am.options;
    for (size_t i = 0; i < o.enabled.size(); ++i) {
        int family = Mapart::palette()[i].family;
        o.enabled[i] = preset < 3 ? family == preset : preset == 3 ? (family == 1 || family == 2) : preset == 4;
    }
}
static void AmMarkDirty() {
    g_am.dirty = true;
    g_am.dirtyAt = AmNow();
}
static ImVec4 AmMaterialColor(size_t i) {
    const auto &c = Mapart::palette()[i].color;
    return ImVec4(float(c.r / 255), float(c.g / 255), float(c.b / 255), 1.f);
}
static void AmLabel(const char *text) {
    GatyoPalette pal = GatyoGetPalette();
    ImGui::Dummy(ImVec2(0, 2.f * scaleGlobal));
    ImGui::PushStyleColor(ImGuiCol_Text, uiLiquidGlass ? pal.muted : pal.accent);
    ImGui::TextUnformatted(text);
    ImGui::PopStyleColor();
}
static bool AmSliderD(const char *label, double &value, float lo, float hi, const char *fmt = "%.2f") {
    float v = float(value);
    if (ImGui::SliderFloat(label, &v, lo, hi, fmt)) {
        value = v;
        return true;
    }
    return false;
}

// ---------------------------------------------------------------------------
// Vista previa con progreso: lo construido con su color, lo pendiente oscurecido (azulado si ya tiene base),
// y se marcan el jugador, la siguiente parada de la ruta y los limites de cada mapa de 128x128.
// ---------------------------------------------------------------------------
static void AmUiPreview() {
    GatyoPalette pal = GatyoGetPalette();
    if (!g_am.plan) {
        MutedText(g_am.conversion.valid() ? "Convirtiendo la imagen..."
                                          : "Elige una imagen y pulsa Generar para ver el diseno aqui.");
        return;
    }
    const Mapart::Plan &pl = *g_am.plan;
    GLuint tex[3];
    if (!AmPreviewTextures(pl, tex))
        return;
    bool progress = AmProgressMatches() && (g_am.running || AmDoneSteps() > 0);
    ImGui::RadioButton(progress ? "Progreso" : "Mapa", &g_amPreviewView, 0);
    ImGui::SameLine();
    ImGui::RadioButton("Original", &g_amPreviewView, 1);
    ImGui::SameLine();
    ImGui::RadioButton("Comparar", &g_amPreviewView, 2);
    ImGui::SameLine();
    ImGui::Checkbox("Cuadricula", &g_am.showGrid);
    ImVec2 area = ImGui::GetContentRegionAvail();
    float info = ImGui::GetTextLineHeightWithSpacing() * 2.2f;
    int panes = g_amPreviewView == 2 ? 2 : 1;
    float spacing = ImGui::GetStyle().ItemSpacing.x;
    float aspect = float(pl.h) / float(pl.w);
    float w = std::max(40.f, std::min((area.x - spacing * (panes - 1)) / panes, (area.y - info) / aspect));
    float h = w * aspect;
    ImDrawList *dl = ImGui::GetWindowDrawList();
    AmRuntimeInfo rt = AmRuntime();
    for (int pane = 0; pane < panes; ++pane) {
        // Comparar: original a la izquierda, mapa a la derecha.
        bool mapPane = panes == 1 ? g_amPreviewView != 1 : pane == 1;
        GLuint t = !mapPane ? tex[0] : progress ? tex[2] : tex[1];
        if (pane)
            ImGui::SameLine();
        ImVec2 p0 = ImGui::GetCursorScreenPos(), p1(p0.x + w, p0.y + h);
        ImGui::Image((ImTextureID)(intptr_t)t, ImVec2(w, h));
        float sx = w / float(pl.w), sy = h / float(pl.h);
        if (g_am.showGrid) {
            ImU32 line = IM_COL32(255, 255, 255, 110);
            for (int x = 128; x < pl.w; x += 128)
                dl->AddLine(ImVec2(p0.x + x * sx, p0.y), ImVec2(p0.x + x * sx, p1.y), line);
            for (int y = 128; y < pl.h; y += 128)
                dl->AddLine(ImVec2(p0.x, p0.y + y * sy), ImVec2(p1.x, p0.y + y * sy), line);
            dl->AddRect(p0, p1, IM_COL32(255, 255, 255, 160));
        }
        if (mapPane && rt.hasGoal && g_am.running) {
            ImVec2 c(p0.x + (float(rt.goalX) + .5f) * sx, p0.y + (float(rt.goalZ) + .5f) * sy);
            dl->AddCircle(c, std::max(4.f, 3.f * scaleGlobal), GatyoU32(pal.accent), 12, 2.f);
        }
        // Posicion del jugador sobre el diseno (copia del tick; no se toca el actor desde aqui).
        float px = globalPlayerPos.x - float(g_am.origin[0]), pz = globalPlayerPos.z - float(g_am.origin[2]);
        if (mapPane && g_am.originSet && px >= 0 && pz >= 0 && px < pl.w && pz < pl.h)
            dl->AddCircleFilled(ImVec2(p0.x + px * sx, p0.y + pz * sy), std::max(3.f, 2.5f * scaleGlobal),
                                IM_COL32(255, 70, 70, 255));
    }
    size_t used = size_t(std::count_if(pl.counts.begin(), pl.counts.end(), [](int n) { return n > 0; }));
    ImGui::Text("%d x %d bloques | %zu materiales | error medio Delta E: %.2f", pl.w, pl.h, used, pl.meanError);
    if (g_am.originSet)
        MutedText(("Origen " + std::to_string(g_am.origin[0]) + ", " + std::to_string(g_am.origin[1]) + ", " +
                   std::to_string(g_am.origin[2]) + "  |  punto rojo: tu posicion, circulo: siguiente parada")
                      .c_str());
    else if (AmHasSavedProgress())
        MutedText(("Obra guardada en " + std::to_string(g_am.origin[0]) + ", " + std::to_string(g_am.origin[1]) + ", " +
                   std::to_string(g_am.origin[2]) + ": confirma el origen para seguir.")
                      .c_str());
}

// ---------------------------------------------------------------------------
// Pestanas
// ---------------------------------------------------------------------------
static void AmUiImageTab() {
    bool busy = g_am.conversion.valid();
    bool changed = false;
    auto &o = g_am.options;
    ImGui::BeginDisabled(busy || g_am.running);
    if (AccentButton("Elegir imagen", ImVec2(-1, 0)))
        RequestFile(FILE_IMAGE_MAPART, false, "image/*", "", FileTempPath("mapart"));
    if (!g_am.imageName.empty())
        MutedText(g_am.imageName.c_str());
    AmLabel("Tamano y encuadre");
    changed |= ImGui::SliderInt("Mapas horizontal", &o.mapsX, 1, 4);
    changed |= ImGui::SliderInt("Mapas vertical", &o.mapsZ, 1, 4);
    changed |= ImGui::Combo("Encuadre", &o.fit, "Encajar con fondo\0Recortar al centro\0Estirar\0");
    float bg[3] = {float(o.background.r / 255), float(o.background.g / 255), float(o.background.b / 255)};
    if (ImGui::ColorEdit3("Fondo / transparencia", bg)) {
        o.background = {bg[0] * 255., bg[1] * 255., bg[2] * 255.};
        changed = true;
    }
    AmLabel("Color");
    changed |= ImGui::Combo("Comparacion de color", &o.metric, "RGB (rapido)\0CIEDE2000 (fidelidad)\0");
    changed |= ImGui::Combo("Dithering", &o.dither, "Ninguno\0Floyd-Steinberg serpentino\0Atkinson serpentino\0");
    changed |= AmSliderD("Intensidad dithering", o.ditherStrength, 0, 1);
    changed |= AmSliderD("Brillo", o.brightness, -100, 100, "%.0f");
    changed |= AmSliderD("Contraste", o.contrast, .2f, 2);
    changed |= AmSliderD("Saturacion", o.saturation, 0, 2);
    changed |= AmSliderD("Gamma", o.gamma, .2f, 3);
    if (ImGui::Button("Restablecer color")) {
        o.brightness = 0;
        o.contrast = o.saturation = o.gamma = 1;
        changed = true;
    }
    if (changed)
        AmMarkDirty();
    ImGui::Dummy(ImVec2(0, 4.f * scaleGlobal));
    GatyoSwitch("Regenerar solo al cambiar ajustes", &g_am.autoRegen);
    Tip("Tras soltar un control espera un instante y vuelve a convertir sin pulsar Generar.");
    if (ImGui::Button("Generar / actualizar", ImVec2(-1, 0)) && !g_am.imagePath.empty())
        AmConvert(g_am.imagePath, g_am.imageName);
    ImGui::EndDisabled();
    if (g_am.dirty && g_am.plan)
        MutedText("Hay cambios sin generar: el diseno mostrado es el anterior.");
    AmLabel("Proyecto");
    GatyoSwitch("Guardar solo (ajustes, diseno y progreso)", &g_am.autosave);
    Tip("Se guarda en automapart.json de la carpeta de Savage: al cambiar ajustes, cada 20 s mientras construye, al "
        "pausar, al registrar un cofre y al salir del mundo. Se carga solo al abrir el juego.");
    ImGui::BeginDisabled(busy || g_am.running);
    float half = (ImGui::GetContentRegionAvail().x - ImGui::GetStyle().ItemSpacing.x) * .5f;
    if (ImGui::Button("Guardar ahora", ImVec2(half, 0)))
        AmSaveProject();
    ImGui::SameLine();
    if (ImGui::Button("Cargar guardado", ImVec2(-1, 0)))
        AmLoadProject();
    if (ImGui::Button("Exportar archivo...", ImVec2(half, 0)))
        AmExportProject();
    ImGui::SameLine();
    if (ImGui::Button("Importar archivo...", ImVec2(-1, 0)))
        RequestFile(FILE_MAPART_PROJECT_IMPORT, false, "*/*", "", FileTempPath("mapart_import.json"));
    ImGui::EndDisabled();
    MutedText("El archivo exportado lleva la imagen, todos los ajustes, el diseno, el progreso de cada capa, el origen y "
              "los cofres. Al cargarlo o importarlo hay que confirmar el origen en el mundo.");
    if (g_am.plan && AmProgressMatches() && AmDoneSteps() > 0) {
        static double armedAt = -10;
        bool armed = ImGui::GetTime() - armedAt < 3.0;
        ImGui::BeginDisabled(g_am.running);
        if (ImGui::Button(armed ? "Toca otra vez para borrar el progreso" : "Reiniciar progreso", ImVec2(-1, 0))) {
            if (armed) {
                AmResetProgress();
                g_am.saveRequested = true;
                g_am.message = "Progreso reiniciado: la obra empieza de cero (lo que ya este en el mundo se salta).";
                armedAt = -10;
            } else
                armedAt = ImGui::GetTime();
        }
        ImGui::EndDisabled();
    }
}

static void AmUiBlocksTab() {
    auto &o = g_am.options;
    bool changed = false;
    ImGui::BeginDisabled(g_am.running || g_am.conversion.valid());
    if (ImGui::Combo("Preset", &g_amPreset, "Lana\0Concreto\0Terracota\0Concreto + terracota\0Todos\0Ninguno\0")) {
        if (g_amPreset == 5)
            std::fill(o.enabled.begin(), o.enabled.end(), uint8_t(0));
        else
            AmSetPreset(g_amPreset);
        changed = true;
    }
    static char filter[64] = {};
    ImGui::InputText("Filtrar", filter, sizeof(filter));
    float sw = ImGui::GetFrameHeight() * .8f;
    ImDrawList *dl = ImGui::GetWindowDrawList();
    int enabledCount = int(std::count(o.enabled.begin(), o.enabled.end(), uint8_t(1)));
    ImGui::Text("%d de %zu bloques activos", enabledCount, o.enabled.size());
    for (size_t i = 0; i < o.enabled.size(); ++i) {
        const auto &m = Mapart::palette()[i];
        if (*filter && m.id.find(filter) == std::string::npos)
            continue;
        ImGui::PushID(int(i));
        ImVec2 p = ImGui::GetCursorScreenPos();
        dl->AddRectFilled(p, ImVec2(p.x + sw, p.y + sw), GatyoU32(AmMaterialColor(i)), 3.f);
        dl->AddRect(p, ImVec2(p.x + sw, p.y + sw), IM_COL32(255, 255, 255, 70), 3.f);
        ImGui::Dummy(ImVec2(sw, sw));
        ImGui::SameLine();
        bool selected = o.enabled[i];
        int used = g_am.plan && i < g_am.plan->counts.size() ? g_am.plan->counts[i] : 0;
        char label[96];
        if (used)
            snprintf(label, sizeof(label), "%s (%d)", m.id.c_str(), used);
        else
            snprintf(label, sizeof(label), "%s", m.id.c_str());
        if (ImGui::Checkbox(label, &selected)) {
            o.enabled[i] = selected;
            changed = true;
        }
        ImGui::PopID();
    }
    ImGui::EndDisabled();
    if (changed)
        AmMarkDirty();
}

// ---------------------------------------------------------------------------
// Indicador de la cuadricula de mapas: en que cuadro de 128x128 estas, donde dentro de el y si el origen del
// diseno coincide con la cuadricula (el mapa vacio creado ahi lo cubre exacto).
// ---------------------------------------------------------------------------
struct AmGrid {
    bool valid = false, hasOrigin = false, inside = false;
    int x = 0, z = 0;           // bloque del jugador
    int ix = 0, iz = 0;         // indice del cuadro (centro = indice * 128)
    int nwX = 0, nwZ = 0;       // esquina noroeste del cuadro
    int offX = 0, offZ = 0;     // jugador dentro del cuadro, 0..127
    int misX = 0, misZ = 0;     // bloques que el origen se pasa al este/sur de la esquina de cuadricula mas cercana
    int w = 0, h = 0;           // tamano del diseno en bloques
};
static AmGrid AmGridNow() {
    std::lock_guard<std::recursive_mutex> lock(g_amMutex);
    AmGrid g;
    if (AmNow() - g_amPosAt > 2.0)
        return g;
    g.valid = true;
    g.x = int(std::floor(g_amPosX));
    g.z = int(std::floor(g_amPosZ));
    g.ix = Mapart::mapIndex(g.x);
    g.iz = Mapart::mapIndex(g.z);
    g.nwX = Mapart::mapOrigin(g.x);
    g.nwZ = Mapart::mapOrigin(g.z);
    g.offX = g.x - g.nwX;
    g.offZ = g.z - g.nwZ;
    g.w = g_am.plan ? g_am.plan->w : g_am.options.mapsX * 128;
    g.h = g_am.plan ? g_am.plan->h : g_am.options.mapsZ * 128;
    g.hasOrigin = g_am.originSet;
    if (g.hasOrigin) {
        g.misX = Mapart::cornerOffset(g_am.origin[0]);
        g.misZ = Mapart::cornerOffset(g_am.origin[2]);
        g.inside = g.x >= g_am.origin[0] && g.x < g_am.origin[0] + g.w && g.z >= g_am.origin[2] &&
                   g.z < g_am.origin[2] + g.h;
    }
    return g;
}
static std::string AmGridCellText(const AmGrid &g) {
    return "Cuadro " + std::to_string(g.ix) + ", " + std::to_string(g.iz) + " | centro " + std::to_string(g.ix * 128) +
           ", " + std::to_string(g.iz * 128);
}
static std::string AmGridPosText(const AmGrid &g) {
    return "Estas en +" + std::to_string(g.offX) + ", +" + std::to_string(g.offZ) + " | esquina NO " +
           std::to_string(g.nwX) + ", " + std::to_string(g.nwZ);
}
static bool AmGridAligned(const AmGrid &g) { return g.misX == 0 && g.misZ == 0; }
static std::string AmGridOriginText(const AmGrid &g) {
    if (!g.hasOrigin)
        return "Origen sin confirmar";
    std::string t = AmGridAligned(g) ? "Origen alineado con la cuadricula"
                                     : "Origen desalineado (X " + std::string(g.misX > 0 ? "+" : "") +
                                           std::to_string(g.misX) + ", Z " + std::string(g.misZ > 0 ? "+" : "") +
                                           std::to_string(g.misZ) + ")";
    return t + (g.inside ? " | dentro del diseno" : " | fuera del diseno");
}
// El cuadro del jugador a escala (norte arriba, este a la derecha): borde, mitades, la parte del diseno que cae
// dentro y un punto donde estas.
static void AmDrawGridDiagram(ImDrawList *dl, ImVec2 p, float size, const AmGrid &g) {
    GatyoPalette pal = GatyoGetPalette();
    float u = ImMax(scaleGlobal, .5f), k = size / 128.f;
    ImVec2 q(p.x + size, p.y + size);
    dl->AddRectFilled(p, q, GatyoU32(GatyoAlpha(pal.bg, .6f)), 3.f * u);
    ImU32 faint = GatyoU32(GatyoAlpha(pal.muted, .3f));
    dl->AddLine(ImVec2(p.x + size * .5f, p.y), ImVec2(p.x + size * .5f, q.y), faint);
    dl->AddLine(ImVec2(p.x, p.y + size * .5f), ImVec2(q.x, p.y + size * .5f), faint);
    if (g.hasOrigin) {
        float x0 = float(std::max(g_am.origin[0] - g.nwX, 0)), x1 = float(std::min(g_am.origin[0] + g.w - g.nwX, 128)),
              z0 = float(std::max(g_am.origin[2] - g.nwZ, 0)), z1 = float(std::min(g_am.origin[2] + g.h - g.nwZ, 128));
        if (x1 > x0 && z1 > z0) {
            ImVec2 a(p.x + x0 * k, p.y + z0 * k), b(p.x + x1 * k, p.y + z1 * k);
            dl->AddRectFilled(a, b, GatyoU32(GatyoAlpha(pal.accent, .3f)));
            dl->AddRect(a, b, GatyoU32(pal.accent), 0.f, 0, 1.5f);
        }
    }
    dl->AddRect(p, q, GatyoU32(pal.text), 3.f * u, 0, 1.5f);
    ImVec2 c(p.x + (g.offX + .5f) * k, p.y + (g.offZ + .5f) * k);
    dl->AddCircleFilled(c, 4.f * u, GatyoU32(pal.text));
    dl->AddCircle(c, 4.f * u, GatyoU32(pal.accent), 0, 1.5f);
    dl->AddText(ImVec2(p.x + size * .5f - ImGui::CalcTextSize("N").x * .5f, p.y + 1.f), GatyoU32(pal.muted), "N");
}
static void AmUiGridCard() {
    AmGrid g = AmGridNow();
    if (!g.valid) {
        MutedText("Entra a un mundo para ver en que cuadro de mapa estas.");
        return;
    }
    float size = ImGui::GetFrameHeight() * 4.5f;
    ImVec2 p = ImGui::GetCursorScreenPos();
    AmDrawGridDiagram(ImGui::GetWindowDrawList(), p, size, g);
    ImGui::Dummy(ImVec2(size, size));
    ImGui::SameLine();
    ImGui::BeginGroup();
    ImGui::TextWrapped("%s", AmGridCellText(g).c_str());
    ImGui::TextWrapped("%s", AmGridPosText(g).c_str());
    bool ok = g.hasOrigin && AmGridAligned(g);
    ImGui::PushStyleColor(ImGuiCol_Text, ok ? GatyoState::Friend : (g.hasOrigin ? GatyoState::Danger : GatyoGetPalette().muted));
    ImGui::TextWrapped("%s", AmGridOriginText(g).c_str());
    ImGui::PopStyleColor();
    if (g.hasOrigin && !AmGridAligned(g))
        MutedText(("Esquina de cuadricula mas cercana: " + std::to_string(g_am.origin[0] - g.misX) + ", " +
                   std::to_string(g_am.origin[2] - g.misZ))
                      .c_str());
    ImGui::EndGroup();
    MutedText("El recuadro es el cuadro de 128x128 donde estas (norte arriba); lo azul es el diseno. Para que el mapa "
              "salga completo, la esquina noroeste del diseno tiene que ser la del cuadro.");
}

static void AmUiBuildTab() {
    bool locked = g_am.running || g_am.conversion.valid();
    ImGui::BeginDisabled(locked);
    AmLabel("Origen");
    ImGui::Combo("Referencia", &g_am.originMode,
                 "Esquina noroeste en mi bloque\0Diseno centrado en mi posicion\0Cuadricula de mapas (recomendado)\0");
    Tip("El juego ajusta un mapa nuevo a una cuadricula de 128 bloques (centro en multiplos de 128). Con esta opcion "
        "la esquina noroeste cae en ella: crea el mapa vacio estando dentro del diseno y lo cubre exacto. Con varios "
        "mapas, ponte en el cuadro noroeste.");
    if (AccentButton("Usar mi posicion como origen", ImVec2(-1, 0)))
        g_am.captureOrigin = true;
    if (ImGui::InputInt3("X / Y / Z (noroeste)", g_am.origin)) {
        g_am.originSet = false;
        ++g_am.revision;
    }
    if (ImGui::Button("Confirmar origen en este mundo", ImVec2(-1, 0))) {
        if (std::abs(double(g_am.origin[0])) <= 29000000 && std::abs(double(g_am.origin[2])) <= 29000000 &&
            g_am.origin[1] >= -63 && g_am.origin[1] <= 318) {
            bool kept = AmHasSavedProgress();
            g_am.originSet = true;
            AmEnsureProgress();
            ++g_am.revision;
            g_am.saveRequested = true;
            g_am.message = kept ? "Origen confirmado: se sigue la obra guardada." : "Origen confirmado.";
            AmLog("origen confirmado a mano");
        } else
            g_am.message = "Origen fuera de los limites del Overworld.";
    }
    ImGui::PushStyleColor(ImGuiCol_Text, g_am.originSet ? GatyoState::Friend : GatyoState::Danger);
    ImGui::TextUnformatted(g_am.originSet ? "Origen confirmado" : "Origen sin confirmar");
    ImGui::PopStyleColor();
    MutedText("El diseno crece hacia +X (este) y +Z (sur). Piso solido en Y-1 y la capa de arte despejada en Y.");
    AmLabel("Cuadricula de mapas");
    AmUiGridCard();

    AmLabel("Base automatica");
    bool baseOn = g_am.baseMode;
    if (GatyoSwitch("Colocar la base bajo el diseno (Y-1)", &baseOn))
        AmSetBaseMode(baseOn);
    Tip("Antes del mapa se cubre la huella completa a Y-1 con el bloque elegido. Lo que ya es solido se respeta; "
        "sobre agua, lava o plantas se construye encima. Como Platform, la base crece desde el bloque donde estas: "
        "primero lo que tienes al alcance (lo mas cercano antes) y solo camina cuando no queda nada. Sobre el vacio "
        "basta un bloque bajo tus pies, no hace falta ir a la esquina; sin ningun bloque necesita AirPlace.");
    if (g_am.baseMode) {
        static const char *const kQuick[] = {"stone", "cobblestone", "dirt", "oak_planks", "stone_bricks", "smooth_stone",
                                             "deepslate", "cobbled_deepslate", "andesite", "netherrack", "obsidian",
                                             "glass", "black_concrete", "white_concrete"};
        int quick = -1;
        for (int i = 0; i < int(IM_ARRAYSIZE(kQuick)); ++i)
            if (g_am.baseBlock == kQuick[i])
                quick = i;
        if (ImGui::BeginCombo("Bloque de la base", quick >= 0 ? kQuick[quick] : "(personalizado)")) {
            for (int i = 0; i < int(IM_ARRAYSIZE(kQuick)); ++i)
                if (ImGui::Selectable(kQuick[i], quick == i))
                    g_am.baseBlock = kQuick[i];
            ImGui::EndCombo();
        }
        char id[64];
        snprintf(id, sizeof(id), "%s", g_am.baseBlock.c_str());
        if (ImGui::InputText("Id del bloque", id, sizeof(id)))
            g_am.baseBlock = AmSanitizeId(id);
        // What the game reports for the inventory: picking from here matches the real item name.
        if (!g_am.invItems.empty()) {
            if (ImGui::BeginCombo("Elegir de mi inventario", "Tocar para elegir")) {
                for (const auto &item : g_am.invItems) {
                    char label[112];
                    snprintf(label, sizeof(label), "%s (%d)", item.first.c_str(), item.second);
                    if (ImGui::Selectable(label, item.first == g_am.baseBlock))
                        g_am.baseBlock = AmSanitizeId(item.first);
                }
                ImGui::EndCombo();
            }
        } else
            MutedText("No leo objetos del inventario todavia (entra a un mundo y espera un segundo).");
        bool valid = AmBaseOk(g_am.baseBlock);
        ImGui::PushStyleColor(ImGuiCol_Text, valid ? GatyoState::Friend : GatyoState::Danger);
        if (valid)
            ImGui::Text("Base: %s | en inventario %d%s", g_am.baseBlock.c_str(), g_am.inventory[AmBaseMaterial()],
                        AmChestFor(AmBaseMaterial()).set ? " | cofre registrado" : " | sin cofre");
        else
            ImGui::TextUnformatted("Bloque no valido: cae, abre una pantalla o no es un cubo completo.");
        ImGui::PopStyleColor();
        if (valid && g_am.inventory[AmBaseMaterial()] == 0 && !g_am.invItems.empty()) {
            std::string seen;
            for (size_t i = 0; i < g_am.invItems.size() && i < 8; ++i)
                seen += (i ? ", " : "") + g_am.invItems[i].first;
            MutedText(("No veo '" + g_am.baseBlock + "' en tu inventario. Veo: " + seen +
                       (g_am.invItems.size() > 8 ? ", ..." : ""))
                          .c_str());
        }
        MutedText("El cofre de la base se registra en la pestana Cofres. Si el mapa usa el mismo bloque y ya tiene "
                  "cofre, se comparte.");
    }
    ImGui::SliderInt("Stacks por material y viaje", &g_am.refillStacks, 1, 36);
    Tip("Al quedarse sin un material va a los cofres y trae todo lo que le falta de esa capa (cada material con menos "
        "de un stack), hasta este numero de stacks por material, lo que la obra aun necesite y los huecos libres. "
        "Visita los cofres del mas cercano al mas lejano.");

    AmLabel("Movimiento");
    if (ImGui::Combo("Modo", &g_am.movement, "Manual\0Caminar\0Fly (Motion)\0"))
        g_am.walk = g_am.movement != 0;
    Tip("Caminar: recorre el diseno por franjas (camina por la fila del medio y construye toda la franja a su alcance) "
        "y calcula el camino a los cofres con A*. Manual: tu te mueves y coloca todo lo que tengas al alcance.");
    if (g_am.movement == 1)
        ImGui::SliderFloat("Velocidad al caminar (bloques/tick)", &g_am.walkSpeed, .1f, .35f, "%.2f");
    if (g_am.movement == 2) {
        ImGui::SliderFloat("Velocidad Fly (bloques/tick)", &g_am.flySpeed, .1f, 1.5f);
        ImGui::SliderFloat("Altura de crucero", &g_am.cruiseHeight, 1.25f, 8.f);
    }
    ImGui::SliderFloat("Alcance de construccion", &g_am.reach, 3.f, 8.f);
    {
        // Same formula as AmStripHalf: rows each side of the walked line that stay in reach.
        float dy = .62f + (g_am.movement == 2 ? 1.25f : 0.f);
        float hz = std::sqrt(std::max(.25f, g_am.reach * g_am.reach - dy * dy)) - .3f;
        int rows = 2 * std::clamp(int(std::floor(hz + .5f)), 1, 8) + 1;
        MutedText(("Franjas de " + std::to_string(rows) + " filas por pasada con este alcance.").c_str());
    }
    GatyoSwitch("Empezar por la esquina mas cercana", &g_am.autoCorner);

    AmLabel("Colocacion");
    ImGui::Combo("Soporte", &g_am.placement, "Con apoyo\0AirPlace experimental\0");
    ImGui::Combo("Equipo (MobEquipment)", &g_am.equipment,
                 "Restaurar slot despues de colocar\0Mantener material seleccionado\0");
    ImGui::SliderInt("Bloques por tick", &g_am.perTick, 1, 16);
    Tip("Cuantos bloques manda en cada tick (20 por segundo). Si el servidor rechaza bloques, bajalo.");
    ImGui::SliderInt("Bloques sin confirmar (max)", &g_am.budget, 1, 64);
    ImGui::SliderInt("Espera de confirmacion (ms)", &g_am.timeoutMs, 750, 5000);
    ImGui::TextUnformatted("Slots de la hotbar para material");
    {
        float bw = (ImGui::GetContentRegionAvail().x - ImGui::GetStyle().ItemSpacing.x * 8) / 9.f;
        for (int i = 0; i < 9; ++i) {
            if (i)
                ImGui::SameLine();
            bool on = g_am.hotbarMask & (1 << i);
            char label[8];
            snprintf(label, sizeof(label), "%d##hb%d", i + 1, i);
            ImGui::PushStyleColor(ImGuiCol_Button, on ? GatyoGetPalette().accent : ImGui::GetStyleColorVec4(ImGuiCol_FrameBg));
            if (ImGui::Button(label, ImVec2(std::max(bw, ImGui::GetFrameHeight()), 0))) {
                int mask = g_am.hotbarMask ^ (1 << i);
                if (mask)
                    g_am.hotbarMask = mask;
            }
            ImGui::PopStyleColor();
        }
    }
    Tip("Llena estos slots con lo que viene (en la base, todos con el bloque de la base) y los rellena en segundo plano "
        "mientras construye. Lo que haya en ellos y no se use se pasa al inventario.");
    GatyoSwitch("Rotar hacia la ultima celda", &g_am.rotate);
    GatyoSwitch("Animacion de golpe", &g_am.swing);
    GatyoSwitch("Saltar celdas con entidades (se reintentan)", &g_am.skipEntities);
    GatyoSwitch("Reponer desde cofres", &g_am.restock);
    GatyoSwitch("Verificacion final por zonas", &g_am.finalVerify);
    GatyoSwitch("HUD de progreso con el Studio cerrado", &g_am.miniHud);
    GatyoSwitch("Indicador de cuadricula con el Studio cerrado", &g_am.gridHud);
    ImGui::EndDisabled();
    MutedText("Fly y AirPlace dependen del servidor y pueden ser rechazados. La colocacion usa buildBlock; "
              "no hay paquete de transaccion propio.");
}

static void AmUiChestsTab() {
    if (!g_am.plan) {
        MutedText("Genera el diseno para ver los materiales necesarios.");
        return;
    }
    const auto &counts = g_am.plan->counts;
    long total = 0, stacks = 0;
    for (int n : counts) {
        total += n;
        stacks += (n + 63) / 64;
    }
    // Upper bound for the base: the whole footprint (cells that are already solid cost nothing).
    long baseMax = g_am.baseMode ? long(g_am.plan->blocks.size()) : 0;
    ImGui::Text("%ld bloques | %ld stacks | %.1f shulkers", total, stacks, double(stacks) / 27.);
    if (baseMax)
        ImGui::Text("Base: hasta %ld bloques de %s (%ld stacks)", baseMax, g_am.baseBlock.c_str(), (baseMax + 63) / 64);
    if (ImGui::Button("Exportar lista CSV")) {
        std::string csv = "material,bloques,stacks,resto,en_inventario\n";
        for (size_t i = 0; i < counts.size(); ++i) {
            int n = counts[i];
            if (n)
                csv += Mapart::palette()[i].id + "," + std::to_string(n) + "," + std::to_string(n / 64) + "," +
                       std::to_string(n % 64) + "," + std::to_string(g_am.inventory[i]) + "\n";
        }
        if (baseMax)
            csv += "base:" + g_am.baseBlock + "," + std::to_string(baseMax) + "," + std::to_string(baseMax / 64) + "," +
                   std::to_string(baseMax % 64) + "," + std::to_string(g_am.inventory[AmBaseMaterial()]) + "\n";
        auto path = FileTempPath("materiales.csv");
        if (writeFile(path, csv))
            RequestFile(FILE_MAPART_EXPORT, true, "text/csv", "Mapart-materiales.csv", path);
    }
    MutedText("Registrar cofre: pulsa el boton, el Studio se cierra y abres el cofre del material en el mundo. "
              "Cada material admite varios cofres, barriles o shulkers (usa el mas cercano y sigue con los demas cuando se vacia), "
              "y un mismo contenedor puede servir a varios materiales. Se guarda solo con el proyecto.");
    if (g_am.bind >= 0 && ImGui::Button("Cancelar registro de cofre"))
        g_am.bind = -1;
    ImDrawList *dl = ImGui::GetWindowDrawList();
    float sw = ImGui::GetFrameHeight() * .8f;
    // The base is one more row, after the palette materials the map uses (index counts.size()).
    for (size_t i = 0; i <= counts.size(); ++i) {
        bool isBase = i == counts.size();
        int n = isBase ? int(baseMax) : counts[i];
        if (!n)
            continue;
        ImGui::PushID(int(i));
        ImVec2 p = ImGui::GetCursorScreenPos();
        if (isBase)
            dl->AddRectFilled(p, ImVec2(p.x + sw, p.y + sw), IM_COL32(150, 150, 150, 255), 3.f);
        else
            dl->AddRectFilled(p, ImVec2(p.x + sw, p.y + sw), GatyoU32(AmMaterialColor(i)), 3.f);
        ImGui::Dummy(ImVec2(sw, sw));
        ImGui::SameLine();
        int have = g_am.inventory[i];
        auto &c = g_am.chests[i];
        bool short_ = have < n && AmChestsFor(int(i)).empty();
        ImGui::PushStyleColor(ImGuiCol_Text, short_ ? GatyoState::Danger : GatyoGetPalette().text);
        ImGui::Text("%s%s: %s%d (%d+%d) | inv %d", isBase ? "Base " : "", AmMaterialName(int(i)).c_str(), isBase ? "hasta " : "",
                    n, n / 64, n % 64, have);
        ImGui::PopStyleColor();
        // Every registered container of the material (chest, barrel or shulker box), each with its own remove button.
        auto all = AmChestsFor(int(i));
        for (size_t k = 0; k < all.size(); ++k) {
            const AmChest &sc = all[k];
            bool own = c.set && c.x == sc.x && c.y == sc.y && c.z == sc.z;
            ImGui::PushID(int(k) + 1000);
            MutedText(("Contenedor " + std::to_string(k + 1) + ": " + std::to_string(sc.x) + ", " + std::to_string(sc.y) + ", " +
                       std::to_string(sc.z) + (c.set ? "" : " (compartido con el material del mapa)"))
                          .c_str());
            if (c.set || own) {
                ImGui::SameLine();
                ImGui::BeginDisabled(g_am.running);
                if (ImGui::SmallButton("Quitar")) {
                    auto &more = g_am.moreChests[i];
                    if (own) {
                        // The next one becomes the main container.
                        if (more.empty())
                            c.set = false;
                        else {
                            c = more.front();
                            more.erase(more.begin());
                        }
                    } else
                        more.erase(std::remove_if(more.begin(), more.end(), [&](const AmChest &m) {
                                       return m.x == sc.x && m.y == sc.y && m.z == sc.z;
                                   }), more.end());
                    g_am.saveRequested = true;
                }
                ImGui::EndDisabled();
            }
            ImGui::PopID();
        }
        ImGui::BeginDisabled(g_am.running);
        if (ImGui::Button(g_am.bind == int(i) ? "Esperando contenedor..." : (all.empty() ? "Registrar cofre / shulker" : "Anadir otro"))) {
            g_am.bind = int(i);
            g_am.message = "Abre un cofre, barril o shulker con " + AmMaterialName(int(i)) + " en el mundo.";
            g_amStudio = false;  // hay que poder tocar el juego
        }
        ImGui::EndDisabled();
        ImGui::PopID();
    }
}

static void AmUiStatusTab() {
    AmLabel("Antes de construir");
    auto check = [](bool ok, const char *text) {
        ImGui::PushStyleColor(ImGuiCol_Text, ok ? GatyoState::Friend : GatyoState::Danger);
        ImGui::Text("%s %s", ok ? "[ok]" : "[ ]", text);
        ImGui::PopStyleColor();
    };
    check(autoMapart, "Modulo AutoMapart activo");
    check(g_am.plan && !g_am.dirty, "Diseno generado y al dia");
    check(g_am.originSet, "Origen confirmado en este mundo");
    bool conflict = autoHotbar || platform || basePlace || autoObsidian;
    check(!conflict, "Sin AutoHotbar / Platform / BasePlace / AutoObsidian");
    if (g_am.baseMode)
        check(AmBaseOk(g_am.baseBlock), "Bloque de la base valido");
    bool material = g_am.plan != nullptr;
    int missing = 0;
    if (g_am.plan)
        for (size_t i = 0; i < g_am.plan->counts.size(); ++i) {
            int n = g_am.plan->counts[i];
            if (n && g_am.inventory[i] < n && AmChestsFor(int(i)).empty())
                ++missing;
        }
    if (g_am.baseMode && g_am.inventory[AmBaseMaterial()] == 0 && !AmChestFor(AmBaseMaterial()).set)
        ++missing;
    material = material && missing == 0;
    check(material, missing ? "Material en inventario o cofre (faltan materiales)" : "Material en inventario o cofre");
#if defined(__aarch64__)
    check(true, "Arquitectura arm64 / Minecraft 1.21.111");
#else
    check(false, "Arquitectura arm64 / Minecraft 1.21.111");
#endif
    AmLabel("Contadores");
    AmRuntimeInfo rt = AmRuntime();
    ImGui::Text("Fase: %s | hecho %zu / %zu | en vuelo %zu", AmPhaseName(g_am.phase), AmDoneSteps(), AmTotalSteps(),
                rt.inFlight);
    ImGui::Text("Enviados %u | sin confirmar %u | con entidades %u", g_am.sentTotal, g_am.rejectedTotal,
                g_am.deferredTotal);
    ImGui::Text("Cambios de hotbar %u | viajes a cofres %u | tiempo construyendo %s", g_am.swapTotal, g_am.tripTotal,
                AmDuration(g_am.buildSeconds).c_str());
    if (rt.stripRows)
        ImGui::Text("Pasada %d | franjas de %d filas | celdas para la siguiente pasada %zu | ocupadas %zu", rt.pass,
                    rt.stripRows, rt.skipped, rt.blocked);
    if (rt.trip)
        ImGui::Text("Viaje a cofres: %s", rt.tripText.c_str());
    if (g_am.baseMode)
        ImGui::Text("Capa actual: %s", AmLayerName());
    AmLabel("Registro");
    if (ImGui::Button("Limpiar registro"))
        g_amLog.clear();
    ImGui::BeginChild("##am_log", ImVec2(0, ImGui::GetTextLineHeightWithSpacing() * 12), true);
    for (auto it = g_amLog.rbegin(); it != g_amLog.rend(); ++it)
        ImGui::TextWrapped("%s", it->c_str());
    if (g_amLog.empty())
        MutedText("Sin eventos todavia.");
    TouchScroll();
    ImGui::EndChild();
    MutedText("El mismo registro sale en logcat con la etiqueta SavageMapart.");
}

// ---------------------------------------------------------------------------
// Ventana
// ---------------------------------------------------------------------------
static void DrawAutoMapartStudio() {
    std::lock_guard<std::recursive_mutex> lock(g_amMutex);
    GatyoPalette pal = GatyoGetPalette();
    ImGuiIO &io = ImGui::GetIO();
    AmPollConversion();
    // Regeneracion automatica: solo tras un cambio del usuario (dirtyAt), nunca en bucle tras un error.
    if (g_am.autoRegen && g_am.dirtyAt > 0 && !g_am.imagePath.empty() && !g_am.conversion.valid() && !g_am.running &&
        AmNow() - g_am.dirtyAt > .7) {
        g_am.dirtyAt = 0;
        AmConvert(g_am.imagePath, g_am.imageName);
    }
    ImVec2 size(ImMin(io.DisplaySize.x * .97f, io.DisplaySize.x), ImMin(io.DisplaySize.y * .94f, io.DisplaySize.y));
    ImGui::SetNextWindowPos(ImGui::GetMainViewport()->GetCenter(), ImGuiCond_Always, ImVec2(.5f, .5f));
    ImGui::SetNextWindowSize(size, ImGuiCond_Always);
    ImGui::PushStyleVar(ImGuiStyleVar_Alpha, GatyoTransition(g_amStudioOpenTime, .3f));
    bool open = ImGui::Begin("AutoMapart Studio###GatyoAmStudio", NULL,
                             ImGuiWindowFlags_NoResize | ImGuiWindowFlags_NoCollapse | ImGuiWindowFlags_NoScrollbar |
                                 ImGuiWindowFlags_NoScrollWithMouse);
    if (open) {
        g_window = ImGui::GetCurrentWindow();
        DrawMenuBackground();
        const ImGuiStyle &style = ImGui::GetStyle();

        // Cabecera: estado y acciones globales.
        ImGui::PushStyleColor(ImGuiCol_Text, g_am.running ? pal.accent : pal.muted);
        ImGui::Text("%s", AmPhaseName(g_am.running ? g_am.phase : (g_am.phase == AM_DONE ? AM_DONE : AM_IDLE)));
        ImGui::PopStyleColor();
        ImGui::SameLine();
        bool moduleOn = autoMapart;
        if (GatyoSwitch("Modulo activo", &moduleOn))
            ToggleModuleFromShortcut(MOD_autoMapart);
        float closeW = ImGui::CalcTextSize("Cerrar").x + style.FramePadding.x * 2.f;
        ImGui::SameLine(ImGui::GetWindowContentRegionMax().x - closeW);
        if (AccentButton("Cerrar")) {
            g_amStudio = false;
            g_am.saveRequested = true;
            onFunctionSound = true;
        }
        ImGui::TextWrapped("%s", g_am.message.c_str());

        float footerH = ImGui::GetFrameHeightWithSpacing() * 2.f + style.ItemSpacing.y;
        float bodyH = std::max(80.f, ImGui::GetContentRegionAvail().y - footerH);
        bool wide = io.DisplaySize.x >= io.DisplaySize.y * 1.15f;
        auto tabs = [&] {
            if (!BeginSlideTabBar("##am_tabs"))
                return;
            auto tab = [&](const char *name, void (*fn)()) {
                if (ImGui::BeginTabItem(name)) {
                    ImGui::BeginChild("##am_tab_body", ImVec2(0, 0), false);
                    fn();
                    TouchScroll();
                    ImGui::EndChild();
                    ImGui::EndTabItem();
                }
            };
            tab("Imagen", AmUiImageTab);
            tab("Bloques", AmUiBlocksTab);
            tab("Construccion", AmUiBuildTab);
            tab("Cofres", AmUiChestsTab);
            tab("Estado", AmUiStatusTab);
            EndSlideTabBar();
        };
        if (wide) {
            float leftW = ImGui::GetContentRegionAvail().x * .46f;
            ImGui::BeginChild("##am_left", ImVec2(leftW, bodyH), true);
            AmUiPreview();
            ImGui::EndChild();
            ImGui::SameLine();
            ImGui::BeginChild("##am_right", ImVec2(0, bodyH), false);
            tabs();
            ImGui::EndChild();
        } else {
            // Vertical: vista previa plegable arriba y pestanas debajo, todo en un solo scroll.
            ImGui::BeginChild("##am_stack", ImVec2(0, bodyH), false);
            if (ImGui::CollapsingHeader("Vista previa", ImGuiTreeNodeFlags_DefaultOpen)) {
                ImGui::BeginChild("##am_prev", ImVec2(0, ImGui::GetContentRegionAvail().x * .8f), false);
                AmUiPreview();
                ImGui::EndChild();
            }
            ImGui::BeginChild("##am_tabs_box", ImVec2(0, std::max(bodyH * .9f, 240.f)), false);
            tabs();
            ImGui::EndChild();
            TouchScroll();
            ImGui::EndChild();
        }

        // Pie: progreso, ETA y la accion principal.
        float rate = AmRate();
        std::string eta = g_am.running ? AmEta(rate) : "";
        if (!eta.empty())
            eta = "quedan " + eta + " (" + std::to_string(int(rate * 60.f)) + "/min)";
        char overlay[96];
        snprintf(overlay, sizeof(overlay), "%s%s%zu / %zu  (%d%%)%s%s", AmLayerName(), *AmLayerName() ? "  " : "",
                 AmDoneSteps(), AmTotalSteps(), int(AmProgress() * 100.f), eta.empty() ? "" : "  |  ", eta.c_str());
        ImGui::ProgressBar(AmProgress(), ImVec2(-1, 0), overlay);
        if (!g_am.running && AmHasSavedProgress()) {
            char label[96];
            snprintf(label, sizeof(label), "Continuar obra guardada (%d, %d, %d)", g_am.origin[0], g_am.origin[1],
                     g_am.origin[2]);
            if (AccentButton(label, ImVec2(-1, 0)))
                AmContinueSaved();
        } else {
            ImGui::BeginDisabled(!g_am.running && !AmCanStart());
            if (AccentButton(g_am.running ? "Pausar construccion" : "Iniciar / reanudar", ImVec2(-1, 0))) {
                if (g_am.running)
                    AmPause("Construccion pausada.");
                else
                    AmRequestStart();
            }
            ImGui::EndDisabled();
        }
    }
    ImGui::End();
    ImGui::PopStyleVar();
}

// Registrando un cofre el menu entero se aparta: solo queda esta franja (con Cancelar) para poder tocar el
// cofre en el mundo. Al registrarse, el Studio vuelve solo (AmUiTick).
static void AmUiTick() {
    std::lock_guard<std::recursive_mutex> lock(g_amMutex);
    if (g_am.reopenStudio) {
        g_am.reopenStudio = false;
        AmOpenStudio();
    }
}
static bool AmRegistering() {
    std::lock_guard<std::recursive_mutex> lock(g_amMutex);
    return g_am.bind >= 0;
}
static void DrawAmRegisterBanner() {
    std::lock_guard<std::recursive_mutex> lock(g_amMutex);
    if (g_am.bind < 0)
        return;
    ImGuiIO &io = ImGui::GetIO();
    float u = ImMax(scaleGlobal, .5f);
    ImGui::SetNextWindowPos(ImVec2(io.DisplaySize.x * .5f, 12.f * u), ImGuiCond_Always, ImVec2(.5f, 0.f));
    ImGui::SetNextWindowSize(ImVec2(ImMin(io.DisplaySize.x * .8f, 520.f * u), 0.f), ImGuiCond_Always);
    if (ImGui::Begin("##AmRegisterBanner", NULL,
                     ImGuiWindowFlags_NoResize | ImGuiWindowFlags_NoCollapse | ImGuiWindowFlags_NoScrollbar |
                         ImGuiWindowFlags_NoScrollWithMouse | ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_AlwaysAutoResize)) {
        g_window = ImGui::GetCurrentWindow();
        ImGui::TextWrapped("Registrando cofre de %s%s: toca el cofre en el mundo.", AmMaterialName(g_am.bind).c_str(),
                           g_am.bind == AmBaseMaterial() ? " (base)" : "");
        MutedText("Usa el cofre o barril de donde saldra ese material. Al abrirlo vuelve el Studio.");
        if (AccentButton("Cancelar", ImVec2(-1, 0))) {
            g_am.bind = -1;
            AmOpenStudio();
        }
    }
    ImGui::End();
}

// Barra de progreso sobre el juego cuando el Studio esta cerrado: construccion en curso o conversion.
// Solo dibuja; no toma toques.
// Devuelve el borde inferior de lo que dibujo (0 si no dibuja nada).
static float AmDrawProgressHud(ImDrawList *dl) {
    // Registering a chest has its own banner (DrawAmRegisterBanner).
    if (g_amStudio || !autoMapart || !g_am.miniHud || inMenu || g_am.bind >= 0)
        return 0.f;
    bool converting = g_am.conversion.valid();
    if (!g_am.running && !converting)
        return 0.f;
    GatyoPalette pal = GatyoGetPalette();
    ImGuiIO &io = ImGui::GetIO();
    float u = ImMax(scaleGlobal, .5f);
    float w = ImMin(io.DisplaySize.x * .6f, 420.f * u), pad = 8.f * u;
    float fs = ImGui::GetFontSize();
    ImVec2 min((io.DisplaySize.x - w) * .5f, 10.f * u), max(min.x + w, min.y + pad * 2 + fs * 2.f + 8.f * u);
    if (!GatyoLiquid::Paint(dl, min, max, GatyoU32(GatyoAlpha(pal.bg, .85f)), 12.f * u, GatyoMaterial::Surface))
        dl->AddRectFilled(min, max, GatyoU32(GatyoAlpha(pal.bg, .85f)), 10.f * u);
    char head[128];
    if (converting)
        snprintf(head, sizeof(head), "AutoMapart | convirtiendo imagen...");
    else
        snprintf(head, sizeof(head), "AutoMapart | %s%s%s | %d%%", AmLayerName(), *AmLayerName() ? " | " : "",
                 AmPhaseName(g_am.phase), int(AmProgress() * 100.f));
    dl->AddText(ImVec2(min.x + pad, min.y + pad), GatyoU32(pal.text), head);
    std::string msg = g_am.message;
    float maxChars = (w - pad * 2) / (fs * .5f);
    if (msg.size() > size_t(maxChars) && maxChars > 4)
        msg = msg.substr(0, size_t(maxChars) - 3) + "...";
    dl->AddText(ImVec2(min.x + pad, min.y + pad + fs + 2.f * u), GatyoU32(pal.muted), msg.c_str());
    if (g_am.running) {
        float by = max.y - 5.f * u;
        dl->AddRectFilled(ImVec2(min.x + pad, by), ImVec2(max.x - pad, by + 3.f * u), GatyoU32(GatyoAlpha(pal.off, .8f)));
        dl->AddRectFilled(ImVec2(min.x + pad, by), ImVec2(min.x + pad + (w - pad * 2) * AmProgress(), by + 3.f * u),
                          GatyoU32(pal.accent));
    }
    return max.y;
}
// Cuadro de mapa en el que estas, bajo el HUD de progreso (o arriba si no hay). Solo dibuja.
static void AmDrawGridHud(ImDrawList *dl, float top) {
    if (g_amStudio || !autoMapart || !g_am.gridHud || inMenu || !inHudScreen || g_am.bind >= 0)
        return;
    AmGrid g = AmGridNow();
    if (!g.valid)
        return;
    GatyoPalette pal = GatyoGetPalette();
    ImGuiIO &io = ImGui::GetIO();
    float u = ImMax(scaleGlobal, .5f), pad = 8.f * u, fs = ImGui::GetFontSize();
    float dsz = fs * 3.4f, w = ImMin(io.DisplaySize.x * .6f, 400.f * u);
    ImVec2 min((io.DisplaySize.x - w) * .5f, top > 0.f ? top + 6.f * u : 10.f * u);
    ImVec2 max(min.x + w, min.y + pad * 2 + dsz);
    if (!GatyoLiquid::Paint(dl, min, max, GatyoU32(GatyoAlpha(pal.bg, .8f)), 12.f * u, GatyoMaterial::Surface))
        dl->AddRectFilled(min, max, GatyoU32(GatyoAlpha(pal.bg, .8f)), 10.f * u);
    AmDrawGridDiagram(dl, ImVec2(min.x + pad, min.y + pad), dsz, g);
    float tx = min.x + pad * 2 + dsz, maxChars = (max.x - pad - tx) / (fs * .5f);
    auto fit = [&](std::string t) {
        if (t.size() > size_t(maxChars) && maxChars > 4)
            t = t.substr(0, size_t(maxChars) - 3) + "...";
        return t;
    };
    float lineH = (dsz - fs) / 2.f;
    bool ok = g.hasOrigin && AmGridAligned(g);
    dl->AddText(ImVec2(tx, min.y + pad), GatyoU32(pal.text), fit(AmGridCellText(g)).c_str());
    dl->AddText(ImVec2(tx, min.y + pad + lineH), GatyoU32(pal.muted), fit(AmGridPosText(g)).c_str());
    dl->AddText(ImVec2(tx, min.y + pad + lineH * 2.f),
                GatyoU32(ok ? GatyoState::Friend : (g.hasOrigin ? GatyoState::Danger : pal.muted)),
                fit(AmGridOriginText(g)).c_str());
}
static void AmDrawMiniHud(ImDrawList *dl) {
    std::lock_guard<std::recursive_mutex> lock(g_amMutex);
    AmPollConversion();
    AmAutosaveTick();
    AmDrawGridHud(dl, AmDrawProgressHud(dl));
}
