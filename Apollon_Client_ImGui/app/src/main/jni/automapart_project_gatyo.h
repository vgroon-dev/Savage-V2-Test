#pragma once
// AutoMapart project file: settings, design, progress, origin and chests (automapart.json), autosave and
// export/import. No ImGui or GL here, so the test harness can exercise it (tools/test_automapart_runtime.cpp).
// Included by automapart_ui_gatyo.h, after gatyo_ui.h (file picker, storage helpers).
static int g_amPreviewView = 0;  // 0 mapa convertido, 1 original ajustada, 2 comparar
static int g_amPreset = 3;
static std::string AmProjectPath() { return GatyoDir() + "/automapart.json"; }
static std::string AmImagePath() { return GatyoDir() + "/automapart.png"; }

// ---------------------------------------------------------------------------
// Project file (automapart.json, version 2): every setting of the module, the design itself (block grid), the
// progress of each layer (cells seen built, route), origin, chests and counters. Saved on its own (autosave)
// and loaded when the game starts; exported with the image inside so it can be moved to another device.
// ---------------------------------------------------------------------------
static json AmSettingsJson() {
    json j;
    auto &o = g_am.options;
    j["mapsX"] = o.mapsX;
    j["mapsZ"] = o.mapsZ;
    j["fit"] = o.fit;
    j["dither"] = o.dither;
    j["metric"] = o.metric;
    j["brightness"] = o.brightness;
    j["contrast"] = o.contrast;
    j["saturation"] = o.saturation;
    j["gamma"] = o.gamma;
    j["strength"] = o.ditherStrength;
    j["background"] = {o.background.r, o.background.g, o.background.b};
    j["enabled"] = o.enabled;
    j["walk"] = g_am.walk;
    j["movement"] = g_am.movement;
    j["placement"] = g_am.placement;
    j["equipment"] = g_am.equipment;
    j["flySpeed"] = g_am.flySpeed;
    j["cruiseHeight"] = g_am.cruiseHeight;
    j["reach"] = g_am.reach;
    j["walkSpeed"] = g_am.walkSpeed;
    j["restock"] = g_am.restock;
    j["budget"] = g_am.budget;
    j["timeout"] = g_am.timeoutMs;
    j["perTick"] = g_am.perTick;
    j["hotbarMask"] = g_am.hotbarMask;
    j["baseMode"] = g_am.baseMode;
    j["baseBlock"] = g_am.baseBlock;
    j["refillStacks"] = g_am.refillStacks;
    j["originMode"] = g_am.originMode;
    j["rotate"] = g_am.rotate;
    j["swing"] = g_am.swing;
    j["skipEntities"] = g_am.skipEntities;
    j["autoCorner"] = g_am.autoCorner;
    j["finalVerify"] = g_am.finalVerify;
    j["autoRegen"] = g_am.autoRegen;
    j["miniHud"] = g_am.miniHud;
    j["showGrid"] = g_am.showGrid;
    j["gridHud"] = g_am.gridHud;
    j["autosave"] = g_am.autosave;
    j["previewView"] = g_amPreviewView;
    j["preset"] = g_amPreset;
    return j;
}
static json AmChestsJson() {
    json a = json::array();
    for (size_t i = 0; i < g_am.chests.size(); ++i) {
        auto c = g_am.chests[i];
        if (c.set)
            a.push_back({{"material", int(i) == AmBaseMaterial() ? std::string("@base") : Mapart::palette()[i].id},
                         {"pos", {c.x, c.y, c.z}}});
        if (i < g_am.moreChests.size())
            for (auto &m : g_am.moreChests[i])
                if (m.set)
                    a.push_back({{"material", int(i) == AmBaseMaterial() ? std::string("@base") : Mapart::palette()[i].id},
                                 {"pos", {m.x, m.y, m.z}}});
    }
    return a;
}
static json AmProjectJson(bool embedImage) {
    json j;
    j["version"] = 2;
    j["app"] = "Savage AutoMapart";
    j["settings"] = AmSettingsJson();
    j["imageName"] = g_am.imageName;
    j["origin"] = {g_am.origin[0], g_am.origin[1], g_am.origin[2]};
    j["chests"] = AmChestsJson();
    j["stats"] = {{"sent", g_am.sentTotal},       {"rejected", g_am.rejectedTotal}, {"deferred", g_am.deferredTotal},
                  {"swaps", g_am.swapTotal},      {"trips", g_am.tripTotal}};
    if (embedImage) {
        std::string png = readFile(AmImagePath());
        if (!png.empty())
            j["image"] = Mapart::base64Encode(png);
    }
    if (g_am.plan) {
        const auto &p = *g_am.plan;
        std::string bytes(p.blocks.size(), '\0');
        for (size_t i = 0; i < p.blocks.size(); ++i)
            bytes[i] = char(p.blocks[i]);
        j["plan"] = {{"w", p.w}, {"h", p.h}, {"hash", g_am.planHash}, {"meanError", p.meanError},
                     {"blocks", Mapart::base64Encode(bytes)}};
        if (AmProgressMatches()) {
            json layers = json::array();
            for (auto &l : g_am.layers)
                layers.push_back({{"done", Mapart::base64Encode(Mapart::packBits(l.done))},
                                  {"slice", l.slice},
                                  {"pass", l.pass},
                                  {"half", l.half},
                                  {"routeSet", l.routeSet},
                                  {"flipX", l.flipX},
                                  {"flipZ", l.flipZ},
                                  {"complete", l.complete}});
            j["progress"] = {{"origin", {g_am.progressOrigin[0], g_am.progressOrigin[1], g_am.progressOrigin[2]}},
                             {"hash", g_am.progressHash},
                             {"layer", g_am.layer},
                             {"buildSeconds", g_am.buildSeconds},
                             {"layers", layers}};
        }
    }
    return j;
}
// Validates everything first and only then replaces the live state. `imported`: the image travels inside the file.
static void AmApplyProject(const json &j, bool imported) {
    if (!j.is_object())
        throw std::runtime_error("No es un proyecto de AutoMapart");
    int version = j.value("version", 0);
    if (version != 1 && version != 2)
        throw std::runtime_error("Version de proyecto invalida");
    // Version 1 kept the settings at the top level with the same keys.
    const json &s = version == 2 ? j.at("settings") : j;
    auto o = g_am.options;
    auto integer = [&](const char *key, int fallback, int lo, int hi) {
        if (!s.contains(key))
            return fallback;
        return std::clamp(s.at(key).get<int>(), lo, hi);
    };
    auto number = [&](const char *key, double fallback, double lo, double hi) {
        double v = s.contains(key) ? s.at(key).get<double>() : fallback;
        if (!std::isfinite(v))
            throw std::runtime_error("Numero invalido");
        return std::clamp(v, lo, hi);
    };
    auto flag = [&](const char *key, bool fallback) { return s.contains(key) ? s.at(key).get<bool>() : fallback; };
    o.mapsX = integer("mapsX", 1, 1, 4);
    o.mapsZ = integer("mapsZ", 1, 1, 4);
    o.fit = integer("fit", 0, 0, 2);
    o.dither = integer("dither", 1, 0, 2);
    o.metric = integer("metric", 1, 0, 1);
    o.brightness = number("brightness", 0, -100, 100);
    o.contrast = number("contrast", 1, .2, 2);
    o.saturation = number("saturation", 1, 0, 2);
    o.gamma = number("gamma", 1, .2, 3);
    o.ditherStrength = number("strength", 1, 0, 1);
    if (s.contains("background")) {
        auto bg = s.at("background").get<std::array<double, 3>>();
        for (auto &c : bg) {
            if (!std::isfinite(c))
                throw std::runtime_error("Color invalido");
            c = Mapart::clamp(c);
        }
        o.background = {bg[0], bg[1], bg[2]};
    }
    if (s.contains("enabled")) {
        o.enabled = s.at("enabled").get<std::vector<uint8_t>>();
        if (o.enabled.size() != Mapart::palette().size())
            throw std::runtime_error("Paleta incompatible");
    }
    auto origin = j.at("origin").get<std::array<int, 3>>();
    if (std::abs(double(origin[0])) > 29000000 || std::abs(double(origin[2])) > 29000000 || origin[1] < -63 ||
        origin[1] > 318)
        throw std::runtime_error("Origen fuera de limites");
    std::vector<AmChest> chests(Mapart::palette().size() + 1);
    std::vector<std::vector<AmChest>> moreChests(Mapart::palette().size() + 1);
    // The first container of a material is the main one; the rest of that material are the extra ones.
    auto addChest = [&](size_t i, const std::array<int, 3> &p) {
        if (!chests[i].set)
            chests[i] = {true, p[0], p[1], p[2]};
        else
            moreChests[i].push_back({true, p[0], p[1], p[2]});
    };
    if (j.contains("chests"))
        for (auto &item : j.at("chests")) {
            auto id = item.at("material").get<std::string>();
            auto p = item.at("pos").get<std::array<int, 3>>();
            if (std::abs(double(p[0])) > 29000000 || std::abs(double(p[2])) > 29000000 || p[1] < -64 || p[1] > 319)
                throw std::runtime_error("Cofre fuera de limites");
            if (id == "@base")
                addChest(size_t(AmBaseMaterial()), p);
            for (size_t i = 0; i < Mapart::palette().size(); ++i)
                if (Mapart::palette()[i].id == id)
                    addChest(i, p);
        }
    int movement = integer("movement", flag("walk", true) ? 1 : 0, 0, 2);
    std::string baseBlock = AmSanitizeId(s.value("baseBlock", std::string("stone")));
    bool baseMode = flag("baseMode", false);
    if (!AmBaseOk(baseBlock)) {
        baseBlock = "stone";
        baseMode = false;
    }
    int mask = integer("hotbarMask", 0x1FF, 0, 0x1FF);
    // The design and its progress.
    std::shared_ptr<Mapart::Plan> plan;
    uint32_t planHash = 0;
    if (j.contains("plan")) {
        auto &pj = j.at("plan");
        int w = pj.at("w").get<int>(), h = pj.at("h").get<int>();
        std::string bytes = Mapart::base64Decode(pj.at("blocks").get<std::string>());
        if (w <= 0 || h <= 0 || w > 512 || h > 512 || bytes.size() != size_t(w) * h)
            throw std::runtime_error("Diseno guardado incompleto");
        std::vector<uint16_t> blocks(bytes.size());
        for (size_t i = 0; i < bytes.size(); ++i)
            blocks[i] = uint8_t(bytes[i]);
        plan = std::make_shared<Mapart::Plan>(Mapart::planFromBlocks(w, h, blocks, pj.value("meanError", 0.0)));
        planHash = Mapart::planHash(plan->blocks, w, h);
        if (pj.contains("hash") && pj.at("hash").get<uint32_t>() != planHash)
            throw std::runtime_error("Diseno guardado danado (la huella no coincide)");
    }
    AmLayer layers[2];
    int progressOrigin[3] = {0, INT_MIN, 0};
    uint32_t progressHash = 0;
    int layer = 1;
    double buildSeconds = 0;
    bool haveProgress = false;
    if (plan && j.contains("progress")) {
        auto &pr = j.at("progress");
        auto po = pr.at("origin").get<std::array<int, 3>>();
        progressHash = pr.at("hash").get<uint32_t>();
        if (progressHash == planHash) {
            auto &arr = pr.at("layers");
            if (!arr.is_array() || arr.size() != 2)
                throw std::runtime_error("Progreso guardado danado");
            for (int i = 0; i < 2; ++i) {
                auto &lj = arr.at(i);
                auto &l = layers[i];
                l.done = Mapart::unpackBits(Mapart::base64Decode(lj.at("done").get<std::string>()), plan->blocks.size());
                l.doneCount = size_t(std::count(l.done.begin(), l.done.end(), uint8_t(1)));
                l.slice = lj.value("slice", size_t(0));
                l.pass = std::clamp(lj.value("pass", 0), 0, 1000000);
                l.half = std::clamp(lj.value("half", 0), 0, 8);
                l.routeSet = lj.value("routeSet", false) && l.half > 0;
                l.flipX = lj.value("flipX", false);
                l.flipZ = lj.value("flipZ", false);
                l.complete = lj.value("complete", false);
            }
            std::copy(po.begin(), po.end(), progressOrigin);
            layer = std::clamp(pr.value("layer", 1), 0, 1);
            buildSeconds = std::max(0.0, pr.value("buildSeconds", 0.0));
            haveProgress = true;
        }
    }
    std::string imageData;
    if (imported && j.contains("image")) {
        imageData = Mapart::base64Decode(j.at("image").get<std::string>());
        int w, h, n;
        if (!stbi_info_from_memory((const stbi_uc *)imageData.data(), (int)imageData.size(), &w, &h, &n))
            throw std::runtime_error("La imagen del proyecto esta danada");
    }
    std::string name = j.value("imageName", std::string());
    // Everything is valid: replace the live state.
    AmPause(imported ? "Proyecto importado. Ve al mundo, confirma el origen y reanuda."
                     : "Proyecto cargado. Confirma el origen en el mundo y reanuda.");
    if (!imageData.empty()) {
        EnsureGatyoDirs();
        if (!writeFile(AmImagePath(), imageData))
            throw std::runtime_error("No se pudo guardar la imagen del proyecto");
    }
    g_am.options = std::move(o);
    g_am.chests = std::move(chests);
    g_am.moreChests = std::move(moreChests);
    std::copy(origin.begin(), origin.end(), g_am.origin);
    g_am.movement = movement;
    g_am.walk = movement != 0;
    g_am.placement = integer("placement", 0, 0, 1);
    g_am.equipment = integer("equipment", 0, 0, 1);
    g_am.flySpeed = float(number("flySpeed", .35, .1, 1.5));
    g_am.cruiseHeight = float(number("cruiseHeight", 2, 1.25, 8));
    g_am.reach = float(number("reach", 3.8, 3, 8));
    g_am.walkSpeed = float(number("walkSpeed", .24, .1, .35));
    g_am.restock = flag("restock", true);
    g_am.budget = integer("budget", 32, 1, 64);
    g_am.timeoutMs = integer("timeout", 1500, 750, 5000);
    g_am.perTick = integer("perTick", 6, 1, 16);
    g_am.hotbarMask = mask ? mask : 0x1FF;
    g_am.originMode = integer("originMode", 2, 0, 2);
    g_am.baseBlock = baseBlock;
    g_am.baseMode = baseMode;
    g_am.refillStacks = integer("refillStacks", 27, 1, 36);
    g_am.rotate = flag("rotate", true);
    g_am.swing = flag("swing", true);
    g_am.skipEntities = flag("skipEntities", true);
    g_am.autoCorner = flag("autoCorner", true);
    g_am.finalVerify = flag("finalVerify", true);
    g_am.autoRegen = flag("autoRegen", true);
    g_am.miniHud = flag("miniHud", true);
    g_am.showGrid = flag("showGrid", true);
    g_am.gridHud = flag("gridHud", true);
    g_am.autosave = flag("autosave", true);
    g_amPreviewView = integer("previewView", 0, 0, 2);
    g_amPreset = integer("preset", 3, 0, 5);
    if (j.contains("stats")) {
        auto &st = j.at("stats");
        g_am.sentTotal = st.value("sent", 0u);
        g_am.rejectedTotal = st.value("rejected", 0u);
        g_am.deferredTotal = st.value("deferred", 0u);
        g_am.swapTotal = st.value("swaps", 0u);
        g_am.tripTotal = st.value("trips", 0u);
    }
    g_am.imageName = name;
    g_am.imagePath = AmImagePath();
    g_am.originSet = false;
    if (plan) {
        g_am.plan = plan;
        g_am.planHash = planHash;
        g_am.dirty = false;
        if (haveProgress) {
            for (int i = 0; i < 2; ++i)
                g_am.layers[i] = std::move(layers[i]);
            std::copy(progressOrigin, progressOrigin + 3, g_am.progressOrigin);
            g_am.progressHash = progressHash;
            g_am.buildSeconds = buildSeconds;
            g_am.layer = layer;
        }
        AmEnsureProgress();
        AmSelectLayer();
        ++g_am.progressVersion;
    } else {
        g_am.plan.reset();
        g_am.dirty = true;
    }
    ++g_am.revision;
    size_t done = AmProgressMatches() ? g_am.layers[0].doneCount + g_am.layers[1].doneCount : 0;
    AmLog(std::string(imported ? "proyecto importado: " : "proyecto cargado: ") + name +
          (done ? " (" + std::to_string(done) + " celdas hechas)" : ""));
    // The image copy lives next to the project: the saved blocks stay the design; converting again only brings
    // back the "original" view (or rebuilds a version 1 project, which had no blocks saved).
    if (!g_am.conversion.valid() && ImageFileValid(g_am.imagePath)) {
        if (plan)
            AmConvert(g_am.imagePath, g_am.imageName, true);
        else if (g_am.autoRegen)
            AmConvert(g_am.imagePath, g_am.imageName);
    }
}
static bool AmWriteProject(bool quiet) {
    EnsureGatyoDirs();
    auto path = AmProjectPath();
    std::string data = AmProjectJson(false).dump(1);
    // The previous save stays as .bak: a bad save never takes the only copy with it.
    if (FileExists(path))
        rename(path.c_str(), (path + ".bak").c_str());
    bool ok = writeFile(path, data);
    if (!quiet)
        g_am.message = ok ? "Proyecto guardado (ajustes, diseno, progreso y cofres)." : "No se pudo guardar el proyecto.";
    return ok;
}
static void AmSaveProject() {
    std::lock_guard<std::recursive_mutex> lock(g_amMutex);
    AmWriteProject(false);
}
static void AmLoadProject(bool quiet = false) {
    std::lock_guard<std::recursive_mutex> lock(g_amMutex);
    auto path = AmProjectPath();
    for (const std::string &p : {path, path + ".bak"}) {
        std::string data = readFile(p);
        if (data.empty())
            continue;
        try {
            AmApplyProject(json::parse(data), false);
            if (p != path)
                g_am.message = "Se cargo la copia anterior del proyecto (el ultimo guardado estaba danado).";
            return;
        } catch (const std::exception &e) {
            AmLog(std::string("no se pudo cargar ") + p + ": " + e.what());
            if (!quiet)
                g_am.message = std::string("No se pudo cargar: ") + e.what();
        }
    }
    if (!quiet && g_am.message.rfind("No se pudo", 0) != 0)
        g_am.message = "No hay proyecto guardado.";
}
static void AmExportProject() {
    std::lock_guard<std::recursive_mutex> lock(g_amMutex);
    std::string data = AmProjectJson(true).dump(1);
    auto path = FileTempPath("mapart_export.json");
    std::string base = g_am.imageName;
    size_t dot = base.rfind('.');
    if (dot != std::string::npos && dot > 0)
        base.resize(dot);
    std::string title = "Mapart-" + (base.empty() ? std::string("proyecto") : base) + ".json";
    if (writeFile(path, data)) {
        RequestFile(FILE_MAPART_PROJECT_EXPORT, true, "application/json", title, path);
        g_am.message = "Elige donde guardar el proyecto exportado.";
    } else
        g_am.message = "No se pudo preparar la exportacion.";
}
static void AmImportProjectFile(const std::string &path) {
    std::lock_guard<std::recursive_mutex> lock(g_amMutex);
    std::string data = readFile(path);
    remove(path.c_str());
    try {
        AmApplyProject(json::parse(data), true);
        AmWriteProject(true);
        Notify("Proyecto de AutoMapart importado", NOTIFY_ON);
    } catch (const std::exception &e) {
        g_am.message = std::string("No se pudo importar: ") + e.what();
        Notify(g_am.message.c_str(), NOTIFY_ERROR);
    }
}
// Render thread, every frame: loads the project once at startup, then saves when something changed (settings
// at once, progress every 20 s, and right away on a pause, a finished layer, a chest or leaving the world).
static void AmAutosaveTick() {
    static bool loaded = false;
    if (!loaded) {
        loaded = true;
        if (FileExists(AmProjectPath()) || FileExists(AmProjectPath() + ".bak"))
            AmLoadProject(true);
    }
    static double lastCheck = 0, lastSave = 0;
    static std::string lastSettings;
    static uint64_t lastProgress = 0, lastRevision = 0;
    double now = AmNow();
    if (now - lastCheck < 1.0 && !g_am.saveRequested)
        return;
    lastCheck = now;
    if (!g_am.autosave) {
        g_am.saveRequested = false;
        return;
    }
    // Wait for a new design to arrive before saving over the old one.
    if (g_am.conversion.valid() && !g_am.conversionPreviewOnly)
        return;
    std::string settings = AmSettingsJson().dump() + AmChestsJson().dump() + g_am.imageName +
                           std::to_string(g_am.origin[0]) + "," + std::to_string(g_am.origin[1]) + "," +
                           std::to_string(g_am.origin[2]);
    bool changed = settings != lastSettings || lastRevision != g_am.revision;
    bool progressed = lastProgress != g_am.progressVersion;
    if (lastSettings.empty()) {
        // First look after loading: remember the state, nothing to write yet.
        lastSettings = settings;
        lastRevision = g_am.revision;
        lastProgress = g_am.progressVersion;
        lastSave = now;
        if (!g_am.saveRequested)
            return;
    }
    if (!g_am.saveRequested && !(changed && now - lastSave > 2) && !(progressed && now - lastSave > 20))
        return;
    if (!g_am.plan && !FileExists(GatyoDir() + "/automapart.png") && g_am.imageName.empty() && !g_am.saveRequested)
        return; // nothing worth a file yet
    AmWriteProject(true);
    g_am.saveRequested = false;
    lastSettings = settings;
    lastRevision = g_am.revision;
    lastProgress = g_am.progressVersion;
    lastSave = now;
}
static void AmImportImage(const std::string &path, const std::string &name) {
    std::lock_guard<std::recursive_mutex> lock(g_amMutex);
    if (g_am.conversion.valid()) {
        g_am.message = "Espera a que termine la conversion actual.";
        return;
    }
    if (!ImageFileValid(path)) {
        g_am.message = "Imagen invalida.";
        return;
    }
    EnsureGatyoDirs();
    std::string dest = AmImagePath();
    if (!writeFile(dest, readFile(path))) {
        g_am.message = "No se pudo guardar la imagen.";
        return;
    }
    AmConvert(dest, name);
}
