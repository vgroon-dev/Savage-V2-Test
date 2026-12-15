#pragma once
// Included after gatyo_ui.h: Android file picker, shared UI helpers and storage.
#include "automapart_project_gatyo.h"

// Uploads the previews (adjusted original / converted map / map with the progress) and returns their GL textures:
// the first two once per design, the progress one at most twice a second while it changes. Recreated when the
// EGL context changes; the unpack/PBO state of the game is restored.
static bool AmPreviewTextures(const Mapart::Plan &p, GLuint out[3]) {
    static GLuint textures[3] = {};
    static uint64_t rev = ~uint64_t(0), progress = ~uint64_t(0);
    static const Mapart::Plan *uploaded = nullptr;
    static EGLContext context = EGL_NO_CONTEXT;
    static double progressAt = 0;
    static std::vector<uint8_t> pixels;
    auto current = eglGetCurrentContext();
    if (context != current) {
        textures[0] = textures[1] = textures[2] = 0;
        context = current;
        rev = progress = ~uint64_t(0);
    }
    bool design = rev != g_am.revision || uploaded != &p;
    double now = AmNow();
    bool progressDue = design || (progress != g_am.progressVersion && now - progressAt > .5);
    if (design || progressDue) {
        GLint binding = 0, align = 0, row = 0, skipRows = 0, skipPixels = 0, pbo = 0;
        glGetIntegerv(GL_TEXTURE_BINDING_2D, &binding);
        glGetIntegerv(GL_UNPACK_ALIGNMENT, &align);
        const char *version = (const char *)glGetString(GL_VERSION);
        bool es3 = version && strstr(version, "OpenGL ES 3");
        if (es3) {
            glGetIntegerv(GL_UNPACK_ROW_LENGTH, &row);
            glGetIntegerv(GL_UNPACK_SKIP_ROWS, &skipRows);
            glGetIntegerv(GL_UNPACK_SKIP_PIXELS, &skipPixels);
            glGetIntegerv(GL_PIXEL_UNPACK_BUFFER_BINDING, &pbo);
            glBindBuffer(GL_PIXEL_UNPACK_BUFFER, 0);
            glPixelStorei(GL_UNPACK_ROW_LENGTH, 0);
            glPixelStorei(GL_UNPACK_SKIP_ROWS, 0);
            glPixelStorei(GL_UNPACK_SKIP_PIXELS, 0);
        }
        glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
        if (!textures[0])
            glGenTextures(3, textures);
        // Progress: built cells in their colour, base-only cells bluish, the rest dimmed.
        pixels.assign(p.preview.begin(), p.preview.end());
        if (AmProgressMatches()) {
            const auto &art = g_am.layers[1].done, &base = g_am.layers[0].done;
            for (size_t k = 0; k < p.blocks.size(); ++k) {
                if (art[k])
                    continue;
                uint8_t *px = &pixels[k * 4];
                bool b = g_am.baseMode && base[k];
                px[0] = uint8_t(px[0] * .3f + (b ? 25 : 0));
                px[1] = uint8_t(px[1] * .3f + (b ? 45 : 0));
                px[2] = uint8_t(px[2] * .3f + (b ? 90 : 0));
            }
        } else
            for (size_t k = 0; k < p.blocks.size(); ++k)
                for (int c = 0; c < 3; ++c)
                    pixels[k * 4 + c] = uint8_t(pixels[k * 4 + c] * .3f);
        for (int i = design ? 0 : 2; i < 3; ++i) {
            glBindTexture(GL_TEXTURE_2D, textures[i]);
            glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
            glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
            glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
            glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
            glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, p.w, p.h, 0, GL_RGBA, GL_UNSIGNED_BYTE,
                         i == 0 ? p.original.data() : i == 1 ? p.preview.data() : pixels.data());
        }
        glBindTexture(GL_TEXTURE_2D, binding);
        glPixelStorei(GL_UNPACK_ALIGNMENT, align);
        if (es3) {
            glPixelStorei(GL_UNPACK_ROW_LENGTH, row);
            glPixelStorei(GL_UNPACK_SKIP_ROWS, skipRows);
            glPixelStorei(GL_UNPACK_SKIP_PIXELS, skipPixels);
            glBindBuffer(GL_PIXEL_UNPACK_BUFFER, pbo);
        }
        rev = g_am.revision;
        uploaded = &p;
        progress = g_am.progressVersion;
        progressAt = now;
    }
    for (int i = 0; i < 3; ++i)
        out[i] = textures[i];
    return textures[0] && textures[1] && textures[2];
}

// ---------------------------------------------------------------------------
// Shared actions (module panel, Studio and progress HUD)
// ---------------------------------------------------------------------------
static bool g_amStudio = false;         // the Studio replaces the menu while true (like the HUD editor)
static double g_amStudioOpenTime = -10.0;
static void AmOpenStudio() {
    g_amStudio = true;
    g_amStudioOpenTime = ImGui::GetTime();
}
static const char *AmPhaseName(int phase) {
    switch (phase) {
    case AM_PAUSED:  return "En pausa";
    case AM_WALKING: return "Moviendose";
    case AM_RESTOCK: return "Reponiendo";
    case AM_SWAP:    return "Cambiando hotbar";
    case AM_PLACING: return "Colocando";
    case AM_WAITING: return "Esperando";
    case AM_VERIFY:  return "Verificando";
    case AM_DONE:    return "Terminado";
    }
    return "Inactivo";
}
// A saved build waiting for the origin to be confirmed in the world.
static bool AmHasSavedProgress() {
    return g_am.plan && !g_am.originSet && AmProgressMatches() &&
           (g_am.layers[0].doneCount || g_am.layers[1].doneCount);
}
// Caller holds g_amMutex.
static void AmRequestStart() {
#if defined(__aarch64__)
    if (!autoMapart) {
        g_am.message = "Activa el modulo AutoMapart antes de construir.";
    } else if (!g_am.plan || g_am.dirty || !g_am.originSet) {
        g_am.message = "Genera el diseno y confirma el origen antes de construir.";
    } else if (autoHotbar || platform || basePlace || autoObsidian) {
        g_am.message = "Desactiva AutoHotbar, Platform, BasePlace y AutoObsidian antes de construir.";
    } else if (g_am.baseMode && !AmBaseOk(g_am.baseBlock)) {
        g_am.message = "El bloque de la base no es valido (cae, abre una pantalla o no es un cubo completo).";
    } else {
        AmEnsureProgress();
        AmOnStart();
        g_am.bind = -1;
        g_am.running = true;
        g_am.phase = AM_WAITING;
        g_am.message = "Iniciando...";
        AmLog("iniciar: origen " + std::to_string(g_am.origin[0]) + "," + std::to_string(g_am.origin[1]) + "," +
              std::to_string(g_am.origin[2]) + " hecho " + std::to_string(AmDoneSteps()) + "/" +
              std::to_string(AmTotalSteps()));
    }
#else
    g_am.message = "La construccion requiere arm64 y Minecraft 1.21.111.";
#endif
}
// Confirms the saved origin in the current world and starts where the build was left.
static void AmContinueSaved() {
    g_am.originSet = true;
    AmLog("origen guardado confirmado: " + std::to_string(g_am.origin[0]) + "," + std::to_string(g_am.origin[1]) + "," +
          std::to_string(g_am.origin[2]));
    AmRequestStart();
}
static bool AmCanStart() {
    return !(g_am.conversion.valid() && !g_am.conversionPreviewOnly) && !g_am.dirty && g_am.plan && g_am.originSet &&
           (!g_am.baseMode || AmBaseOk(g_am.baseBlock));
}
static float AmProgress() {
    size_t total = AmTotalSteps();
    return total ? std::clamp(float(AmDoneSteps()) / float(total), 0.f, 1.f) : 0.f;
}
static const char *AmLayerName() {
    return !g_am.baseMode ? "" : g_am.layer == 0 ? "Base (Y-1)" : "Mapa (Y)";
}
// Build rate (cells done per second, smoothed) for the ETA. Render thread only.
static float AmRate() {
    static size_t lastDone = 0;
    static double lastAt = 0;
    static float rate = 0;
    double now = AmNow();
    size_t done = AmDoneSteps();
    if (!g_am.running) {
        lastDone = done;
        lastAt = now;
        rate = 0;
        return 0;
    }
    if (now - lastAt >= 2.0) {
        float instant = float(double(done >= lastDone ? done - lastDone : 0) / (now - lastAt));
        rate = rate <= 0 ? instant : rate * .8f + instant * .2f;
        lastDone = done;
        lastAt = now;
    }
    return rate;
}
static std::string AmDuration(double secs) {
    int s = int(secs);
    char buf[32];
    if (s >= 3600)
        snprintf(buf, sizeof(buf), "%dh %02dm", s / 3600, s / 60 % 60);
    else
        snprintf(buf, sizeof(buf), "%dm %02ds", s / 60, s % 60);
    return buf;
}
static std::string AmEta(float rate) {
    if (!g_am.plan || rate < .2f)
        return "";
    size_t left = AmTotalSteps() > AmDoneSteps() ? AmTotalSteps() - AmDoneSteps() : 0;
    return AmDuration(double(left) / rate);
}

// ---------------------------------------------------------------------------
// Module panel / ClickGUI card: status and the two actions that matter. Everything else is in
// the Studio, which is a window of its own (a 128x128 plan does not fit a settings card).
// ---------------------------------------------------------------------------
static void DrawAutoMapartSettings(float width) {
    std::lock_guard<std::recursive_mutex> lock(g_amMutex);
    ImGui::PushID("automapart");
    if (width > 0)
        ImGui::PushItemWidth(width);
    AmPollConversion();
    GatyoPalette pal = GatyoGetPalette();
    ImGui::PushStyleColor(ImGuiCol_Text, g_am.running ? pal.accent : pal.muted);
    ImGui::Text("%s%s", AmPhaseName(g_am.running ? g_am.phase : (g_am.phase == AM_DONE ? AM_DONE : AM_IDLE)),
                g_am.conversion.valid() && !g_am.conversionPreviewOnly ? " | convirtiendo..." : "");
    ImGui::PopStyleColor();
    ImGui::TextWrapped("%s", g_am.message.c_str());
    if (g_am.plan) {
        char overlay[64];
        snprintf(overlay, sizeof(overlay), "%s%s%zu / %zu", AmLayerName(), *AmLayerName() ? "  " : "", AmDoneSteps(),
                 AmTotalSteps());
        ImGui::ProgressBar(AmProgress(), ImVec2(-1, 0), overlay);
    }
    if (!autoMapart)
        MutedText("Modulo apagado: puedes preparar el diseno en el Studio; activalo para construir.");
    if (AccentButton("Abrir AutoMapart Studio", ImVec2(-1, 0)))
        AmOpenStudio();
    if (AmHasSavedProgress() && !g_am.running) {
        char label[96];
        snprintf(label, sizeof(label), "Continuar obra guardada (%d, %d, %d)", g_am.origin[0], g_am.origin[1],
                 g_am.origin[2]);
        if (ImGui::Button(label, ImVec2(-1, 0)))
            AmContinueSaved();
    }
    ImGui::BeginDisabled(!g_am.running && !AmCanStart());
    if (ImGui::Button(g_am.running ? "Pausar construccion" : "Iniciar / reanudar", ImVec2(-1, 0))) {
        if (g_am.running)
            AmPause("Construccion pausada.");
        else
            AmRequestStart();
    }
    ImGui::EndDisabled();
    MutedText("Imagen, bloques, origen, cofres y diagnostico estan en el Studio.");
    if (width > 0)
        ImGui::PopItemWidth();
    ImGui::PopID();
}
