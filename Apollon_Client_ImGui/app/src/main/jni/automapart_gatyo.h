#pragma once
#include "automapart_core.h"
#include <climits>
#include <cstdarg>
#include <future>
#include <map>
#include <memory>
#include <deque>
#include <queue>
#include <unordered_map>
#include <unordered_set>

struct AmChest {
    bool set = false;
    int x = 0, y = 0, z = 0;
};
// What the builder is doing right now; shown by the Studio and the progress HUD so a stall
// always has a visible reason instead of a silent "nothing happens".
enum AmPhase {
    AM_IDLE,
    AM_PAUSED,
    AM_WALKING,
    AM_RESTOCK,
    AM_SWAP,
    AM_PLACING,
    AM_WAITING,
    AM_VERIFY,
    AM_DONE
};
// Progress of one layer (0 = base at Y-1, 1 = art at Y): the cells seen finished in the world and the position
// on the strip route. Saved with the project, so a build resumes where it was after closing the game.
struct AmLayer {
    std::vector<uint8_t> done;
    size_t doneCount = 0;
    size_t slice = 0;   // route cursor (strip column); only moves forward inside a pass
    int pass = 0;
    int half = 0;       // strip half-width the route was laid out with (rows each side of the walked line)
    bool routeSet = false, flipX = false, flipZ = false, complete = false;
};
struct AmState {
    Mapart::Options options;
    std::shared_ptr<const Mapart::Plan> plan;
    std::future<Mapart::Plan> conversion;
    // The running conversion only refreshes the "original" view of a plan restored from a save.
    bool conversionPreviewOnly = false;
    std::string imagePath, imageName, message = "Elige una imagen y genera el diseno.";
    // One extra slot after the palette: the base block (AmBaseMaterial()).
    std::vector<AmChest> chests = std::vector<AmChest>(Mapart::palette().size() + 1);
    // More chests / barrels / shulker boxes for the same material (the first one is `chests[m]`): a trip takes from
    // the nearest first and goes on to the next when the first has run out.
    std::vector<std::vector<AmChest>> moreChests = std::vector<std::vector<AmChest>>(Mapart::palette().size() + 1);
    std::vector<int> inventory = std::vector<int>(Mapart::palette().size() + 1);
    int origin[3] = {-64, 64, -64};
    bool running = false, walk = true, restock = true, originSet = false, dirty = true;
    // budget = placements waiting for the world to confirm them; perTick = blocks sent per game tick.
    int budget = 32, timeoutMs = 1500, perTick = 6;
    // Hotbar slots (bit i = slot i+1) the builder may fill with material. Placement can use any hotbar slot.
    int hotbarMask = 0x1FF;
    int movement = 1, placement = 0, equipment = 0; // manual/walk/fly; supported/air; restore/keep
    float flySpeed = .35f, cruiseHeight = 2.f, reach = 3.8f, walkSpeed = .24f;
    int bind = -1;
    bool captureOrigin = false;
    uint64_t revision = 0;
    // Origin capture: corner at my block (GatoClient), centred on me, or snapped to the 128-block map
    // grid (default: the game's MapItemSavedData::setOrigin snaps a new map to that grid, so a map made
    // inside the area covers the art exactly).
    int originMode = 2;
    // Placement extras: aim the silent rotation at the last cell, swing, wait out entities.
    bool rotate = true, swing = true, skipEntities = true;
    // Route: start at the corner nearest the player; final check of the art against the world.
    bool autoCorner = true, finalVerify = true;
    // Studio/HUD conveniences.
    bool autoRegen = true, miniHud = true, showGrid = true, gridHud = true;
    // Save everything (settings, design, progress) to automapart.json on its own.
    bool autosave = true;
    bool saveRequested = false;
    // Automatic base: a layer of `baseBlock` at Y-1 under the whole footprint, built (and verified)
    // before the art layer. layer 0 = base, 1 = art. Cells that are already solid are left alone.
    bool baseMode = false;
    std::string baseBlock = "stone";
    int layer = 1;
    AmLayer layers[2];
    // What `layers` belongs to: done cells only mean something for this origin and this design.
    int progressOrigin[3] = {0, INT_MIN, 0};
    uint32_t progressHash = 0, planHash = 0;
    uint64_t progressVersion = 0;
    double buildSeconds = 0;
    // Stacks fetched per material on a trip to the chests (capped by what the build still needs and free slots).
    int refillStacks = 27;
    // What the game reports for the inventory (item name, count), refreshed once a second even with the
    // module off, so the Studio can show what it sees and offer those items as the base block.
    std::vector<std::pair<std::string, int>> invItems;
    // Set by the use hook once a chest is registered: the render thread brings the Studio back.
    bool reopenStudio = false;
    double dirtyAt = 0;
    int phase = AM_IDLE;
    uint32_t sentTotal = 0, rejectedTotal = 0, deferredTotal = 0, swapTotal = 0, tripTotal = 0;
    AmState() {
        for (const auto &p : Mapart::palette())
            options.enabled.push_back(p.family == 1 || p.family == 2);
    }
};
static AmState g_am;
static std::recursive_mutex g_amMutex;
static std::atomic<bool> g_amCloseScreen{false};
// Added to the clock; only the test harness moves it (simulated seconds instead of real ones).
static double g_amClockOffset = 0;
static double AmNow() {
    return std::chrono::duration<double>(std::chrono::steady_clock::now().time_since_epoch()).count() + g_amClockOffset;
}
// Where the player was at the last tick (x/z only), for the map-grid indicator; stale after a couple of seconds.
static float g_amPosX = 0, g_amPosZ = 0;
static double g_amPosAt = -1e9;
static int AmBaseMaterial() { return int(Mapart::palette().size()); }
static const std::string &AmMaterialName(int material) {
    static const std::string none;
    if (material >= 0 && material < AmBaseMaterial())
        return Mapart::palette()[material].id;
    return material == AmBaseMaterial() ? g_am.baseBlock : none;
}
// The chest that feeds a material. The base block falls back to the chest of the palette material
// that has the same id, so a base of stone and a map that uses stone share one trip.
static AmChest AmChestFor(int material) {
    if (material < 0 || material >= int(g_am.chests.size()))
        return {};
    AmChest c = g_am.chests[material];
    if (!c.set && material == AmBaseMaterial())
        for (int i = 0; i < AmBaseMaterial(); ++i)
            if (g_am.chests[i].set && Mapart::palette()[i].id == g_am.baseBlock)
                return g_am.chests[i];
    return c;
}
// Every container registered for a material (the base falls back to the chests of the same palette material).
static std::vector<AmChest> AmChestsFor(int material) {
    std::vector<AmChest> out;
    if (material < 0 || material >= int(g_am.chests.size()))
        return out;
    auto add = [&](const AmChest &c) {
        if (!c.set)
            return;
        for (auto &o : out)
            if (o.x == c.x && o.y == c.y && o.z == c.z)
                return;
        out.push_back(c);
    };
    AmChest first = AmChestFor(material);
    add(first);
    if (material < int(g_am.moreChests.size()))
        for (auto &c : g_am.moreChests[material])
            add(c);
    return out;
}
// Item ids are lowercase [a-z0-9_]; a "minecraft:" prefix is dropped.
static std::string AmSanitizeId(std::string id) {
    if (id.rfind("minecraft:", 0) == 0)
        id.erase(0, 10);
    std::string out;
    for (char c : id) {
        c = char(std::tolower((unsigned char)c));
        if ((c >= 'a' && c <= 'z') || (c >= '0' && c <= '9') || c == '_')
            out += c;
    }
    return out;
}
// Blocks that make a bad floor: they fall, open a screen, or are not a full solid cube.
static bool AmBaseOk(const std::string &id) {
    if (id.empty() || id.size() > 48)
        return false;
    static const char *const exact[] = {"air", "sand", "red_sand", "gravel", "bed", "water", "lava", "anvil"};
    for (const char *e : exact)
        if (id == e)
            return false;
    static const char *const part[] = {"powder", "anvil", "chest", "barrel", "shulker", "door", "sign", "torch", "slab",
                                       "stairs", "carpet", "fence", "glass_pane", "trapdoor", "button", "lever"};
    for (const char *p : part)
        if (id.find(p) != std::string::npos)
            return false;
    for (const char *suffix : {"_bed", "_wall"})
        if (id.size() > strlen(suffix) && id.compare(id.size() - strlen(suffix), strlen(suffix), suffix) == 0)
            return false;
    return true;
}

// ---------------------------------------------------------------------------
// Progress (shared with the UI): one "done" bit per cell and layer, tied to an origin and a design.
// ---------------------------------------------------------------------------
static bool AmProgressMatches() {
    size_t n = g_am.plan ? g_am.plan->blocks.size() : 0;
    return n && g_am.progressHash == g_am.planHash && g_am.progressOrigin[0] == g_am.origin[0] &&
           g_am.progressOrigin[1] == g_am.origin[1] && g_am.progressOrigin[2] == g_am.origin[2] &&
           g_am.layers[0].done.size() == n && g_am.layers[1].done.size() == n;
}
static void AmSelectLayer() {
    g_am.layer = g_am.baseMode && !g_am.layers[0].complete ? 0 : 1;
}
// Forget the progress (new design, other origin, or "Reiniciar progreso").
static void AmResetProgress() {
    size_t n = g_am.plan ? g_am.plan->blocks.size() : 0;
    for (auto &l : g_am.layers) {
        l = AmLayer{};
        l.done.assign(n, 0);
    }
    std::copy(g_am.origin, g_am.origin + 3, g_am.progressOrigin);
    g_am.progressHash = g_am.planHash;
    g_am.buildSeconds = 0;
    AmSelectLayer();
    ++g_am.progressVersion;
}
// Keeps the progress when it belongs to the current origin and design; resets it otherwise.
static void AmEnsureProgress() {
    if (!g_am.plan)
        return;
    if (!AmProgressMatches())
        AmResetProgress();
}
// Back to the start of the route: base first when it is enabled.
static void AmRewind() { AmResetProgress(); }
static void AmSetBaseMode(bool on) {
    g_am.baseMode = on;
    AmSelectLayer();
}
static AmLayer &AmLayerNow() { return g_am.layers[g_am.layer == 0 ? 0 : 1]; }
static void AmMarkDone(int layer, size_t idx) {
    auto &l = g_am.layers[layer];
    if (idx < l.done.size() && !l.done[idx]) {
        l.done[idx] = 1;
        ++l.doneCount;
        ++g_am.progressVersion;
    }
}
static void AmUnmarkDone(int layer, size_t idx) {
    auto &l = g_am.layers[layer];
    if (idx < l.done.size() && l.done[idx]) {
        l.done[idx] = 0;
        --l.doneCount;
        ++g_am.progressVersion;
    }
}

// Ring buffer of the last events (also to logcat on device). Shown in the Studio's status tab.
static std::deque<std::string> g_amLog;
static void AmLog(const std::string &line) {
    std::lock_guard<std::recursive_mutex> lock(g_amMutex);
    static const double t0 = AmNow();
    char stamp[24];
    snprintf(stamp, sizeof(stamp), "[%7.1f] ", AmNow() - t0);
    g_amLog.push_back(stamp + line);
    while (g_amLog.size() > 64)
        g_amLog.pop_front();
#if defined(__ANDROID__)
    __android_log_print(ANDROID_LOG_INFO, "SavageMapart", "%s", line.c_str());
#endif
}
static void AmPause(const std::string &message) {
    if (g_am.running) {
        AmLog("pausa: " + message);
        g_am.saveRequested = true;
    }
    g_am.running = false;
    g_am.message = message;
    g_am.phase = AM_PAUSED;
    g_amCloseScreen = false;
}
static void AmConvert(const std::string &path, const std::string &name, bool previewOnly = false) {
    std::lock_guard<std::recursive_mutex> lock(g_amMutex);
    if (g_am.conversion.valid())
        return;
    if (!previewOnly)
        AmPause("Convirtiendo imagen...");
    g_am.conversionPreviewOnly = previewOnly;
    g_am.imagePath = path;
    g_am.imageName = name;
    auto options = g_am.options;
    g_am.conversion = std::async(std::launch::async, [path, options] {
        int w = 0, h = 0, n = 0;
        if (!stbi_info(path.c_str(), &w, &h, &n) || w <= 0 || h <= 0 || w > 4096 || h > 4096)
            throw std::runtime_error("Imagen invalida o demasiado grande");
        std::unique_ptr<unsigned char, decltype(&stbi_image_free)> pixels(
            stbi_load(path.c_str(), &w, &h, &n, 4), stbi_image_free);
        if (!pixels)
            throw std::runtime_error("No se pudo leer la imagen");
        Mapart::Image image;
        image.w = w;
        image.h = h;
        image.rgba.assign(pixels.get(), pixels.get() + size_t(w) * h * 4);
        return Mapart::convert(image, options);
    });
}
// Installs a design. Progress survives when the design is the same one (same blocks, e.g. the reconversion
// after loading a project); a different design starts from zero.
static void AmSetPlan(Mapart::Plan plan) {
    g_am.planHash = Mapart::planHash(plan.blocks, plan.w, plan.h);
    g_am.plan = std::make_shared<Mapart::Plan>(std::move(plan));
    g_am.dirty = false;
    ++g_am.revision;
    AmEnsureProgress();
    AmSelectLayer();
}
static void AmPollConversion() {
    if (!g_am.conversion.valid() ||
        g_am.conversion.wait_for(std::chrono::seconds(0)) != std::future_status::ready)
        return;
    bool previewOnly = g_am.conversionPreviewOnly;
    g_am.conversionPreviewOnly = false;
    try {
        Mapart::Plan plan = g_am.conversion.get();
        if (previewOnly) {
            // Only the "original" view: the saved blocks stay the design (and keep their progress).
            if (g_am.plan && Mapart::planHash(plan.blocks, plan.w, plan.h) == g_am.planHash) {
                auto copy = std::make_shared<Mapart::Plan>(*g_am.plan);
                copy->original = std::move(plan.original);
                copy->meanError = plan.meanError;
                g_am.plan = copy;
                ++g_am.revision;
            }
            return;
        }
        uint32_t before = g_am.planHash;
        AmSetPlan(std::move(plan));
        g_am.message = before == g_am.planHash && g_am.layers[1].doneCount + g_am.layers[0].doneCount
                           ? "Diseno regenerado (el mismo): se conserva el progreso."
                           : "Diseno listo. Configura origen y cofres antes de iniciar.";
        g_am.saveRequested = true;
    } catch (const std::exception &e) {
        if (!previewOnly)
            g_am.message = e.what();
    }
}
static size_t AmDoneSteps() {
    if (!g_am.plan || !AmProgressMatches())
        return 0;
    size_t n = g_am.plan->blocks.size();
    size_t art = g_am.layers[1].complete ? n : std::min(g_am.layers[1].doneCount, n);
    if (!g_am.baseMode)
        return art;
    size_t base = g_am.layers[0].complete ? n : std::min(g_am.layers[0].doneCount, n);
    return base + art;
}
static size_t AmTotalSteps() {
    return g_am.plan ? g_am.plan->blocks.size() * (g_am.baseMode ? 2 : 1) : 0;
}

#if defined(__aarch64__)
// ---------------------------------------------------------------------------
// Runtime (game thread)
// ---------------------------------------------------------------------------
struct AmPending {
    size_t index;
    double sent;
};
static std::deque<AmPending> g_amPending;
static std::unordered_set<size_t> g_amPendingSet;
static std::unordered_map<size_t, int> g_amFails, g_amAudit;
// Cells left out of the current pass, and why. Failed/anchor/entity/unreachable are retried by the next pass;
// blocked (another block in the cell) stays until the build is resumed by hand.
enum { AM_SKIP_FAILED = 1, AM_SKIP_ANCHOR, AM_SKIP_BLOCKED, AM_SKIP_ENTITY, AM_SKIP_UNREACHABLE };
static std::unordered_map<size_t, uint8_t> g_amSkip;
static size_t g_amPassPlaced = 0;
static bool g_amRetried = false;
static int g_amBlockedArt = 0;
static double g_amQuiesceUntil = 0;
static bool g_amFlying = false;
static float g_amFlightY = 0;
static const void *g_amRegion = nullptr;
static uint64_t g_amPlanRevision = 0;
static double g_amLastInventory = 0, g_amLastTick = 0;
static void *g_amController = nullptr; // identity only; never dereferenced outside ContainerTick
static bool g_amChestRequested = false, g_amMoving = false, g_amCloseIssued = false;
static vec3_ti g_amLastChest{0, 0, 0};
static double g_amLastChestAt = 0;
// Player eye at the last tick, and whether the use hook ever reported a chest: if it never did, a chest
// screen near the player is taken as the chest that was touched (registering and restocking).
static GaxV3 g_amEye{};
static bool g_amChestUseSeen = false;
// Last movement or placement: a build that does neither for a while is stuck.
static double g_amProgressAt = 0;
static vec3_t g_amProgressPos{};
// Cells of the art layer the walker is about to step through: never built before the player passes.
static std::unordered_set<size_t> g_amReserve;
// Hotbar: one swap in flight, retried when the server does not confirm it.
struct AmSwap {
    bool active = false;
    int src = -1, dest = -1, material = -1;
    double at = 0;
};
static AmSwap g_amSwap;
static double g_amSwapCooldown = 0;
static std::map<int, int> g_amSwapFails;
static double g_amSlotUsedAt[9] = {};
// Trip to the chests: every material the layer still needs and is short of, chest after chest.
struct AmShop {
    int material = -1, want = 0, got = 0;
};
// A container to visit and the materials (indices into AmTrip::shop, shared by every container that has the
// material) to take from it. `dry` = this container had none of it.
struct AmTripStop {
    AmChest chest;
    std::vector<int> items;
    std::vector<uint8_t> dry;
};
struct AmTrip {
    bool active = false;
    int trigger = -1, state = 0, opens = 0;
    std::vector<AmShop> shop;
    std::vector<AmTripStop> stops;
    size_t at = 0;
    double openAt = 0;
};
static AmTrip g_amTrip;
static int g_amTransferSlot = -1, g_amTransferItem = -1, g_amStackBase = 0;
static double g_amTransferAt = 0;
// Final check of the art, by 64x64 tiles visited in order.
struct AmVerify {
    bool active = false;
    std::vector<std::pair<int, int>> tiles;
    size_t at = 0;
    int cell = 0, reverted = 0;
};
static AmVerify g_amVerify;
static vec3_ti g_amStepAside{0, INT_MIN, 0};
static double g_amStepAsideAt = 0;

static GaxV3 AmEye(LocalPlayer *lp) {
    auto p = lp->getPosition();
    return {p->x, p->y, p->z};
}
static bool AmItem(void *stack, int material) {
    return material >= 0 && material <= AmBaseMaterial() && !AmMaterialName(material).empty() &&
           AcStackCount(stack) > 0 && strcmp(AcItemName(stack), AmMaterialName(material).c_str()) == 0;
}
static int AmFreeSlots(LocalPlayer *lp) {
    int n = 0;
    void *inv = OffhandContainer(lp);
    if (inv)
        for (int i = 0; i < 36; ++i)
            if (!*AcItemName(OffhandSlotItem(inv, i)))
                ++n;
    return n;
}
static int AmCount(LocalPlayer *lp, int material) {
    int n = 0;
    void *inv = OffhandContainer(lp);
    if (inv)
        for (int i = 0; i < 36; ++i) {
            void *s = OffhandSlotItem(inv, i);
            if (AmItem(s, material))
                n += AcStackCount(s);
        }
    return n;
}
// One read of the 36 slots per tick: everything the builder decides on comes from here.
struct AmInv {
    std::string name[36];
    int count[36] = {};
    std::unordered_map<std::string, int> total;
};
static void AmReadInv(LocalPlayer *lp, AmInv &inv) {
    void *c = OffhandContainer(lp);
    inv.total.clear();
    for (int i = 0; i < 36; ++i) {
        void *s = c ? OffhandSlotItem(c, i) : nullptr;
        int n = s ? AcStackCount(s) : 0;
        const char *name = n > 0 ? AcItemName(s) : "";
        inv.count[i] = *name ? n : 0;
        inv.name[i] = *name ? name : "";
        if (*name)
            inv.total[inv.name[i]] += n;
    }
}
static bool AmInvIs(const AmInv &inv, int slot, int material) {
    return slot >= 0 && slot < 36 && inv.count[slot] > 0 && inv.name[slot] == AmMaterialName(material);
}
static int AmInvTotal(const AmInv &inv, int material) {
    auto it = inv.total.find(AmMaterialName(material));
    return it == inv.total.end() ? 0 : it->second;
}
static int AmInvFree(const AmInv &inv) {
    int n = 0;
    for (int i = 0; i < 36; ++i)
        n += inv.count[i] == 0;
    return n;
}
// One pass over the 36 slots: fills the per-material counts and the list of what the game reports.
static void AmScanInventory(LocalPlayer *lp) {
    std::map<std::string, int> seen;
    void *inv = OffhandContainer(lp);
    if (inv)
        for (int i = 0; i < 36; ++i) {
            void *s = OffhandSlotItem(inv, i);
            int n = AcStackCount(s);
            const char *name = n > 0 ? AcItemName(s) : "";
            if (*name)
                seen[name] += n;
        }
    for (size_t i = 0; i < g_am.inventory.size(); ++i) {
        const std::string &name = AmMaterialName(int(i));
        auto it = name.empty() ? seen.end() : seen.find(name);
        g_am.inventory[i] = it == seen.end() ? 0 : it->second;
    }
    g_am.invItems.assign(seen.begin(), seen.end());
}
// Chests, barrels and shulker boxes (all open the same block-container screen).
static vec3_ti g_amLastTouch{};
static double g_amLastTouchAt = -100;
static bool AmChestBlock(Block *b) {
    return AcBlockIs(b, "chest") || AcBlockIs(b, "trapped_chest") || AcBlockIs(b, "barrel") ||
           strstr(ExBlockName(b), "shulker_box") != nullptr;
}
static void AmStopMotion(LocalPlayer *lp) {
    if (g_amMoving && lp) {
        if (auto v = CpVel(lp))
            v->x = v->z = 0;
    }
    g_amMoving = false;
}
static int AmLayerY() { return g_am.origin[1] - (g_am.layer == 0 ? 1 : 0); }
static int AmMaterialOf(size_t index) {
    return g_am.layer == 0 ? AmBaseMaterial() : g_am.plan->blocks[index];
}
static vec3_ti AmCell(size_t index) {
    return {g_am.origin[0] + int(index % g_am.plan->w), AmLayerY(), g_am.origin[2] + int(index / g_am.plan->w)};
}
// A base cell is done when anything solid is there (existing ground included); an art cell needs
// the exact block of the design.
static bool AmMatches(BlockSource *region, size_t index) {
    Block *b = AcBlockAt(region, AmCell(index));
    if (g_am.layer == 0)
        return b && CpSolid(b) && !ExIsInteractive(b);
    return AcBlockIs(b, Mapart::palette()[g_am.plan->blocks[index]].id.c_str());
}
// Cells the builder may build over: air, liquids and replaceable plants/snow.
static bool AmReplaceable(Block *b) { return AcIsAir(b) || ExIsLiquid(b) || CpPassable(b); }
// A material the build can get: in the inventory, or in a registered chest.
static bool AmMaterialReachable(const AmInv &inv, int material) {
    return AmInvTotal(inv, material) > 0 || (g_am.restock && AmChestFor(material).set);
}
// Restores the player's hand once per tick (client + MobEquipment) when the tick changed it.
struct AmSlotScope {
    LocalPlayer *lp;
    int original, announced;
    bool restore;
    ~AmSlotScope() {
        if (restore && announced != original && original >= 0 && original < 9) {
            AcWriteClientSlot(lp, original);
            AcSendMobEquipment(lp, CI, original);
        }
    }
};
static bool AmStand(BlockSource *region, const vec3_ti &p) {
    Block *floor = AcBlockAt(region, p.x, p.y - 1, p.z);
    return floor && CpSolid(floor) && !ExIsLiquid(floor) && !ExIsInteractive(floor) &&
           !AcBlockIs(floor, "cactus") && !AcBlockIs(floor, "magma") && AcBlockAt(region, p) &&
           AcIsAir(AcBlockAt(region, p)) && AcBlockAt(region, p.x, p.y + 1, p.z) &&
           AcIsAir(AcBlockAt(region, p.x, p.y + 1, p.z));
}
static vec3_ti AmFeetCell(LocalPlayer *lp) {
    auto box = CpAABB(lp);
    if (!box)
        return {0, INT_MIN, 0};
    return {int(std::floor((box->lower.x + box->upper.x) / 2)), int(std::floor(box->lower.y + .1)),
            int(std::floor((box->lower.z + box->upper.z) / 2))};
}
static bool AmBodyOverlaps(const GaxBox *box, const vec3_ti &cell) {
    return box && box->lower.x < cell.x + 1 && box->upper.x > cell.x && box->lower.z < cell.z + 1 &&
           box->upper.z > cell.z && box->lower.y < cell.y + 1 && box->upper.y > cell.y;
}
static void AmSkipCell(size_t idx, uint8_t why) { g_amSkip[idx] = why; }

// ---------------------------------------------------------------------------
// Route: the footprint is cut into strips of (2*half+1) rows; the player walks the middle row of each strip,
// column by column, alternating direction (like GatoClient's sweep). Standing on that row everything of the
// strip is in reach, so a column is built in one stop instead of one row of the map per walk.
// ---------------------------------------------------------------------------
static int AmStripHalf(int layer) {
    float dy = (layer == 0 ? 1.62f : .62f) + (g_am.movement == 2 ? 1.25f : 0.f);
    float h = std::sqrt(std::max(.25f, g_am.reach * g_am.reach - dy * dy)) - .3f;
    return std::clamp(int(std::floor(h + .5f)), 1, 8);
}
static size_t AmSliceCount(const AmLayer &l) {
    int s = 2 * l.half + 1, w = g_am.plan->w, h = g_am.plan->h;
    return size_t((h + s - 1) / s) * size_t(w);
}
static void AmSliceInfo(const AmLayer &l, size_t slice, int &rx, int &rz0, int &rz1) {
    int s = 2 * l.half + 1, w = g_am.plan->w, h = g_am.plan->h;
    int strip = int(slice / w), col = int(slice % w);
    rx = (strip & 1) ? w - 1 - col : col;
    rz0 = strip * s;
    rz1 = std::min(h, rz0 + s);
}
static int AmGx(const AmLayer &l, int rx) { return l.flipX ? g_am.plan->w - 1 - rx : rx; }
static int AmGz(const AmLayer &l, int rz) { return l.flipZ ? g_am.plan->h - 1 - rz : rz; }
static vec3_ti AmSliceGoal(const AmLayer &l, size_t slice) {
    int rx, rz0, rz1;
    AmSliceInfo(l, slice, rx, rz0, rz1);
    int gx = AmGx(l, rx), gz = AmGz(l, (rz0 + rz1 - 1) / 2);
    return {g_am.origin[0] + gx, g_am.origin[1], g_am.origin[2] + gz};
}
// First tick of a layer: strips sized for the reach, starting at the corner nearest to the player.
static void AmLayerSetup(LocalPlayer *lp) {
    auto &l = AmLayerNow();
    int half = AmStripHalf(g_am.layer);
    if (l.routeSet && l.half == half)
        return;
    bool fresh = !l.routeSet;
    l.half = half;
    l.slice = 0;
    l.routeSet = true;
    if (fresh && g_am.autoCorner && lp) {
        auto eye = AmEye(lp);
        l.flipX = eye.x - g_am.origin[0] > g_am.plan->w * .5f;
        l.flipZ = eye.z - g_am.origin[2] > g_am.plan->h * .5f;
    }
    AmLog(std::string(g_am.layer == 0 ? "base" : "mapa") + ": franjas de " + std::to_string(2 * half + 1) +
          " filas desde la esquina " + (l.flipZ ? "sur" : "norte") + (l.flipX ? "este" : "oeste"));
}

// ---------------------------------------------------------------------------
// Walking: A* over the real world (solid floor, two blocks of air, steps of one block up or down), searched a few
// hundred nodes per tick so a long way to a chest does not freeze the game, then followed in straight lines
// where the ground allows it.
// ---------------------------------------------------------------------------
enum { AM_GOAL_CELL = 0, AM_GOAL_CHEST = 1 };
struct AmNav {
    struct Node {
        vec3_ti p;
        int parent;
        float g;
    };
    std::vector<vec3_ti> path;
    size_t at = 0;
    bool havePath = false, partial = false, searching = false;
    vec3_ti goal{0, INT_MIN, 0};
    int kind = -1;
    float radius = 1;
    double plannedAt = 0, replanAt = 0;
    // Closest the player got to the goal, and when: moving without getting closer is also being stuck.
    float closest = 1e30f;
    double closerAt = 0;
    std::vector<Node> nodes;
    std::unordered_map<uint64_t, int> seen;
    std::priority_queue<std::pair<float, int>, std::vector<std::pair<float, int>>, std::greater<std::pair<float, int>>> open;
    std::unordered_map<uint64_t, uint8_t> stand;
    int best = 0, found = -1;
    float bestH = 1e30f;
    int bx0 = 0, bx1 = 0, by0 = 0, by1 = 0, bz0 = 0, bz1 = 0;
};
static AmNav g_amNav;
static const int kAmNavMaxNodes = 40000, kAmNavPerTick = 700;
static void AmNavReset() { g_amNav = AmNav{}; }
static bool AmNavGoal(const AmNav &n, const vec3_ti &p) {
    if (n.kind == AM_GOAL_CHEST)
        return ExDistToBlock({p.x + .5f, p.y + 1.62f, p.z + .5f}, n.goal) <= n.radius;
    return std::hypot(float(p.x - n.goal.x), float(p.z - n.goal.z)) <= n.radius && std::abs(p.y - n.goal.y) <= 3;
}
static float AmNavH(const AmNav &n, const vec3_ti &p) {
    float d = float(std::abs(p.x - n.goal.x) + std::abs(p.z - n.goal.z));
    float r = n.kind == AM_GOAL_CHEST ? n.radius - 1.f : n.radius;
    return std::max(0.f, d - r) + .5f * float(std::abs(p.y - n.goal.y));
}
static bool AmNavStand(BlockSource *region, const vec3_ti &p) {
    uint64_t key = AcPackCell(p.x, p.y, p.z);
    auto it = g_amNav.stand.find(key);
    if (it != g_amNav.stand.end())
        return it->second;
    bool ok = AmStand(region, p);
    g_amNav.stand[key] = ok;
    return ok;
}
static void AmNavStart(const vec3_ti &start, const vec3_ti &goal, int kind, float radius, double now) {
    auto &n = g_amNav;
    n.path.clear();
    n.at = 0;
    n.havePath = n.partial = false;
    n.searching = true;
    n.goal = goal;
    n.kind = kind;
    n.radius = radius;
    n.plannedAt = now;
    n.nodes.clear();
    n.seen.clear();
    n.stand.clear();
    n.open = decltype(n.open)();
    n.nodes.push_back({start, -1, 0.f});
    n.seen[AcPackCell(start.x, start.y, start.z)] = 0;
    n.best = 0;
    n.found = -1;
    n.bestH = AmNavH(n, start);
    n.open.push({n.bestH, 0});
    n.bx0 = std::min(start.x, goal.x) - 48;
    n.bx1 = std::max(start.x, goal.x) + 48;
    n.bz0 = std::min(start.z, goal.z) - 48;
    n.bz1 = std::max(start.z, goal.z) + 48;
    n.by0 = std::min(start.y, goal.y) - 16;
    n.by1 = std::max(start.y, goal.y) + 16;
}
static void AmNavFinish() {
    auto &n = g_amNav;
    int end = n.found >= 0 ? n.found : n.best;
    n.partial = n.found < 0;
    n.path.clear();
    for (int i = end; i > 0; i = n.nodes[i].parent)
        n.path.push_back(n.nodes[i].p);
    std::reverse(n.path.begin(), n.path.end());
    n.at = 0;
    n.havePath = true;
    n.searching = false;
    n.nodes.clear();
    n.seen.clear();
    n.stand.clear();
    n.open = decltype(n.open)();
}
static void AmNavExpand(BlockSource *region, int budget) {
    auto &n = g_amNav;
    static const int dirs[4][2] = {{1, 0}, {-1, 0}, {0, 1}, {0, -1}};
    for (int e = 0; e < budget && !n.open.empty(); ++e) {
        int i = n.open.top().second;
        n.open.pop();
        AmNav::Node cur = n.nodes[i];
        if (n.seen[AcPackCell(cur.p.x, cur.p.y, cur.p.z)] != i)
            continue; // a cheaper way to this cell was found after it was queued
        float h = AmNavH(n, cur.p);
        if (h < n.bestH) {
            n.bestH = h;
            n.best = i;
        }
        if (i > 0 && AmNavGoal(n, cur.p)) {
            n.found = i;
            AmNavFinish();
            return;
        }
        for (auto &d : dirs)
            for (int dy : {0, 1, -1}) {
                vec3_ti p{cur.p.x + d[0], cur.p.y + dy, cur.p.z + d[1]};
                if (p.x < n.bx0 || p.x > n.bx1 || p.z < n.bz0 || p.z > n.bz1 || p.y < n.by0 || p.y > n.by1)
                    continue;
                // Jumping needs head room above the start; stepping down needs the body to fit over the edge.
                if (dy > 0 && !AcIsAir(AcBlockAt(region, cur.p.x, cur.p.y + 2, cur.p.z)))
                    continue;
                if (dy < 0 && !AcIsAir(AcBlockAt(region, p.x, p.y + 2, p.z)))
                    continue;
                if (!AmNavStand(region, p))
                    continue;
                float g = cur.g + 1.f + (dy ? .5f : 0.f);
                uint64_t key = AcPackCell(p.x, p.y, p.z);
                auto it = n.seen.find(key);
                if (it == n.seen.end() || n.nodes[it->second].g > g) {
                    n.nodes.push_back({p, i, g});
                    int k = int(n.nodes.size() - 1);
                    n.seen[key] = k;
                    n.open.push({g + 1.5f * AmNavH(n, p), k});
                }
                break;
            }
        if (int(n.nodes.size()) >= kAmNavMaxNodes)
            break;
    }
    if (n.open.empty() || int(n.nodes.size()) >= kAmNavMaxNodes)
        AmNavFinish();
}
// The player's footprint (0.6 wide) stays on solid ground along the straight line to `to`.
static bool AmLineSafe(BlockSource *region, float x0, float z0, const vec3_ti &to, int y,
                       std::unordered_map<uint64_t, uint8_t> &cache) {
    float x1 = to.x + .5f, z1 = to.z + .5f, len = std::hypot(x1 - x0, z1 - z0);
    int steps = std::max(1, int(len / .25f));
    for (int s = 0; s <= steps; ++s) {
        float t = float(s) / steps, x = x0 + (x1 - x0) * t, z = z0 + (z1 - z0) * t;
        for (float ox : {-.3f, .3f})
            for (float oz : {-.3f, .3f}) {
                vec3_ti c{int(std::floor(x + ox)), y, int(std::floor(z + oz))};
                uint64_t key = AcPackCell(c.x, c.y, c.z);
                auto it = cache.find(key);
                bool ok = it != cache.end() ? it->second : (cache[key] = AmStand(region, c));
                if (!ok)
                    return false;
            }
    }
    return true;
}
// Motion flight: uses the same StateVector velocity and swept collision helper as Fly.
// Hover continues while waiting for inventory or placement; never writes player position.
static void AmHover(LocalPlayer *lp) {
    if (!g_amFlying)
        return;
    auto box = CpAABB(lp);
    auto v = CpVel(lp);
    if (!box || !v)
        return;
    float x = 0, z = 0, y = std::clamp((g_amFlightY - box->lower.y) * .4f, -.25f, .25f);
    BypassFlyClipVelocity(lp, x, y, z);
    v->y = y;
}
static bool AmFlyTo(LocalPlayer *lp, const vec3_ti &target) {
    auto box = CpAABB(lp);
    auto v = CpVel(lp);
    auto pos = lp->getPosition();
    if (!box || !v || !pos)
        return false;
    double now = AmNow();
    if (!g_amProgressAt) {
        g_amProgressAt = now;
        g_amProgressPos = *pos;
    }
    double moved = std::hypot(std::hypot(pos->x - g_amProgressPos.x, pos->z - g_amProgressPos.z),
                              pos->y - g_amProgressPos.y);
    if (moved > .4) {
        g_amProgressAt = now;
        g_amProgressPos = *pos;
    }
    if (now - g_amProgressAt > 8) {
        AmPause("Vuelo bloqueado o corregido por el servidor. Revisa la ruta.");
        AmStopMotion(lp);
        v->y = 0;
        g_amFlying = false;
        return false;
    }
    float dx = target.x + .5f - pos->x, dz = target.z + .5f - pos->z;
    float distance = std::hypot(dx, dz);
    // Ascend before crossing the structure; descend close to the work/chest position.
    g_amFlightY = std::min(318.f, target.y + (distance < 2.f ? 1.25f : g_am.cruiseHeight));
    g_amFlying = true;
    float vy = std::clamp((g_amFlightY - box->lower.y) * .4f, -g_am.flySpeed, g_am.flySpeed);
    float vx = 0, vz = 0;
    if (box->lower.y >= g_amFlightY - .3f && distance > .15f) {
        float speed = std::min(g_am.flySpeed, distance * .5f);
        vx = dx / distance * speed;
        vz = dz / distance * speed;
    }
    BypassFlyClipVelocity(lp, vx, vy, vz);
    v->x = vx;
    v->y = vy;
    v->z = vz;
    g_amMoving = true;
    g_am.phase = AM_WALKING;
    g_am.message = g_amTrip.active ? "Volando al cofre..." : "Volando a la siguiente zona...";
    return false;
}
// 1 = there, 0 = on the way (or still searching), -1 = there is no way to get any closer.
static int AmMoveTo(LocalPlayer *lp, BlockSource *region, const vec3_ti &goal, int kind, float radius, double now) {
    auto pos = lp->getPosition();
    auto eye = AmEye(lp);
    bool there = kind == AM_GOAL_CHEST
                     ? ExDistToBlock(eye, goal) <= radius
                     : std::hypot(pos->x - (goal.x + .5f), pos->z - (goal.z + .5f)) <= radius;
    if (there) {
        AmStopMotion(lp);
        return 1;
    }
    if (g_am.movement == 2) {
        AmFlyTo(lp, goal);
        return 0;
    }
    if (g_am.movement == 0 || !g_am.walk) {
        AmStopMotion(lp);
        g_am.phase = AM_WAITING;
        g_am.message = (kind == AM_GOAL_CHEST ? "Ve al cofre en " : "Acercate a ") + std::to_string(goal.x) + ", " +
                       std::to_string(goal.y) + ", " + std::to_string(goal.z) + " (movimiento manual).";
        return 0;
    }
    auto box = CpAABB(lp);
    auto velocity = CpVel(lp);
    if (!box || !velocity)
        return 0;
    vec3_ti here = AmFeetCell(lp);
    auto &n = g_amNav;
    // Stuck: no movement and nothing placed for a while.
    if (!g_amProgressAt || std::hypot(pos->x - g_amProgressPos.x, pos->z - g_amProgressPos.z) > .3 ||
        std::abs(pos->y - g_amProgressPos.y) > .5) {
        g_amProgressAt = now;
        g_amProgressPos = *pos;
    }
    if (now - g_amProgressAt > 12) {
        AmPause("Movimiento bloqueado: no avanzo en 12 s. Despeja el camino y reanuda.");
        AmStopMotion(lp);
        return 0;
    }
    float toGoal = std::hypot(pos->x - (goal.x + .5f), pos->z - (goal.z + .5f));
    bool newGoal = n.kind != kind || !ExSameCell(goal, n.goal);
    if (newGoal || toGoal < n.closest - .5f) {
        n.closest = toGoal;
        n.closerAt = now;
    }
    if (now - n.closerAt > 15) {
        AmPause("No consigo acercarme a " + std::to_string(goal.x) + ", " + std::to_string(goal.y) + ", " +
                std::to_string(goal.z) + " en 15 s. Despeja el camino y reanuda.");
        AmStopMotion(lp);
        return 0;
    }
    if (newGoal || (now - g_amProgressAt > 4 && now - n.plannedAt > 4) || (now - n.closerAt > 5 && now - n.plannedAt > 5)) {
        float closest = newGoal ? toGoal : n.closest;
        double closerAt = newGoal ? now : n.closerAt;
        AmNavStart(here, goal, kind, radius, now);
        n.closest = closest;
        n.closerAt = closerAt;
    }
    if (n.searching) {
        AmNavExpand(region, kAmNavPerTick);
        if (n.searching) {
            AmStopMotion(lp);
            g_am.phase = AM_WALKING;
            g_am.message = "Calculando ruta...";
            return 0;
        }
    }
    float cx = (box->lower.x + box->upper.x) * .5f, cz = (box->lower.z + box->upper.z) * .5f;
    // Catch up with the path: walking straight lines skips nodes, so the nearest of the next ones is where the
    // player is now (reached when close to it).
    {
        size_t nearest = n.at;
        float nd = 1e30f;
        for (size_t k = n.at; k < n.path.size() && k < n.at + 12; ++k) {
            const auto &p = n.path[k];
            float d = std::hypot(p.x + .5f - cx, p.z + .5f - cz);
            if (std::abs(here.y - p.y) <= 1 && d < nd) {
                nd = d;
                nearest = k;
            }
        }
        if (nd < .45f)
            n.at = nearest + 1;
        else if (nearest > n.at && nd < 1.2f)
            n.at = nearest;
    }
    if (n.at >= n.path.size()) {
        AmStopMotion(lp);
        if (n.partial && n.path.empty())
            return -1;
        // A partial way (nothing closer was walkable) or the world changed: plan again from here shortly.
        if (now - n.plannedAt > .6)
            AmNavStart(here, goal, kind, radius, now);
        return 0;
    }
    if (!AmStand(region, n.path[n.at])) {
        AmStopMotion(lp);
        if (now - n.plannedAt > .3)
            AmNavStart(here, goal, kind, radius, now);
        return 0;
    }
    // Straight line to the furthest node on the same level the footprint can walk to.
    size_t j = n.at;
    if (n.path[n.at].y == here.y) {
        std::unordered_map<uint64_t, uint8_t> cache;
        for (size_t k = n.at + 1; k < n.path.size() && k < n.at + 10; ++k) {
            if (n.path[k].y != here.y || !AmLineSafe(region, cx, cz, n.path[k], here.y, cache))
                break;
            j = k;
        }
    }
    const auto &t = n.path[j];
    float dx = t.x + .5f - cx, dz = t.z + .5f - cz, d = std::hypot(dx, dz);
    float speed = g_am.walkSpeed;
    if (j + 1 >= n.path.size())
        speed = std::min(speed, std::max(.06f, d * .5f));
    float vx = d > 1e-3f ? dx / d * speed : 0, vz = d > 1e-3f ? dz / d * speed : 0, vy = 0;
    if (n.path[n.at].y > here.y && d < 1.6f && CpOnGround(lp, region))
        velocity->y = .42f;
    BypassFlyClipVelocity(lp, vx, vy, vz);
    velocity->x = vx;
    velocity->z = vz;
    g_amMoving = true;
    g_am.phase = AM_WALKING;
    g_am.message = g_amTrip.active ? "Caminando al cofre..." : g_amVerify.active ? "Caminando a la zona a verificar..."
                                                                                : "Caminando a la siguiente franja...";
    return 0;
}
// Off the cell under the feet (the last ones of a strip): to a neighbour that can be stood on, on top of the art
// if needed.
static bool AmStepAsideTarget(BlockSource *region, const vec3_ti &here, vec3_ti &out) {
    static const int dirs[8][2] = {{1, 0}, {-1, 0}, {0, 1}, {0, -1}, {1, 1}, {-1, -1}, {1, -1}, {-1, 1}};
    for (int dist = 1; dist <= 2; ++dist)
        for (auto &d : dirs)
            for (int dy : {0, 1, -1}) {
                vec3_ti p{here.x + d[0] * dist, here.y + dy, here.z + d[1] * dist};
                if (AmStand(region, p)) {
                    out = p;
                    return true;
                }
            }
    return false;
}

// ---------------------------------------------------------------------------
// Placement: everything buildable in reach, nearest first (base, so it grows from its neighbours) or grouped by
// material (art, fewer slot changes); the player only walks on when nothing in reach is left.
// ---------------------------------------------------------------------------
struct AmBatch {
    int sent = 0, left = 0, waitSwap = 0;
    bool body = false;
    int missing = -1; // a material wanted here that is not in the inventory but has a chest
    std::map<int, int> needHere;
    vec3_ti last{0, 0, 0};
};
static int AmHotbarSlotFor(const AmInv &inv, int material, const int *used, int announced) {
    int best = -1;
    for (int s = 0; s < 9; ++s) {
        if (g_amSwap.active && (s == g_amSwap.src || s == g_amSwap.dest))
            continue;
        if (!AmInvIs(inv, s, material) || inv.count[s] - used[s] <= 0)
            continue;
        if (s == announced)
            return s;
        // Smaller stacks first: they empty sooner and get refilled in the background.
        if (best < 0 || inv.count[s] - used[s] < inv.count[best] - used[best])
            best = s;
    }
    return best;
}
static bool AmPlacementAnchor(BlockSource *region, const vec3_ti &cell, vec3_ti &clicked,
                              unsigned char &face) {
    if (CpPlaceAnchor(region, cell, false, clicked, face))
        return true;
    if (g_am.placement != 1)
        return false;
    // Synthetic support below the requested cell: top face produces cell, not cell+Y.
    clicked = {cell.x, cell.y - 1, cell.z};
    face = 1;
    return true;
}
static void AmBuildReserve(LocalPlayer *lp) {
    g_amReserve.clear();
    if (g_am.layer != 1 || g_am.movement != 1 || !g_am.walk)
        return;
    int w = g_am.plan->w, h = g_am.plan->h, y = AmLayerY();
    auto add = [&](int gx, int gz) {
        if (gx >= 0 && gz >= 0 && gx < w && gz < h)
            g_amReserve.insert(size_t(gz) * w + gx);
    };
    for (size_t i = g_amNav.at; i < g_amNav.path.size() && i < g_amNav.at + 16; ++i)
        if (g_amNav.path[i].y == y)
            add(g_amNav.path[i].x - g_am.origin[0], g_amNav.path[i].z - g_am.origin[2]);
    auto &l = AmLayerNow();
    if (!l.routeSet || l.slice >= AmSliceCount(l))
        return;
    // The walked row of the strip ahead of the player, and the turn into the next strip.
    int rx, rz0, rz1;
    AmSliceInfo(l, l.slice, rx, rz0, rz1);
    int strip = int(l.slice / w), dir = (strip & 1) ? -1 : 1, rc = (rz0 + rz1 - 1) / 2;
    auto eye = AmEye(lp);
    int pgx = int(std::floor(eye.x)) - g_am.origin[0], pgz = int(std::floor(eye.z)) - g_am.origin[2];
    int prx = l.flipX ? w - 1 - pgx : pgx, prz = l.flipZ ? h - 1 - pgz : pgz;
    if (std::abs(prz - rc) > 1)
        return;
    // (The turn into the next strip is not kept free: the walker steps over what is already built there.)
    for (int step = 0; step <= 8; ++step)
        if (prx + dir * step >= 0 && prx + dir * step < w)
            add(AmGx(l, prx + dir * step), AmGz(l, rc));
}
static AmBatch AmPlaceBatch(LocalPlayer *lp, BlockSource *region, GameMode *gm, const AmInv &inv, double now) {
    AmBatch out;
    auto &plan = *g_am.plan;
    auto &l = AmLayerNow();
    auto eye = AmEye(lp);
    int span = int(std::ceil(g_am.reach)) + 1;
    int pgx = int(std::floor(eye.x)) - g_am.origin[0], pgz = int(std::floor(eye.z)) - g_am.origin[2];
    struct Cand {
        size_t idx;
        int material;
        float d2;
        vec3_ti cell;
    };
    std::vector<Cand> cands;
    auto box = CpAABB(lp);
    for (int gz = std::max(0, pgz - span); gz <= std::min(plan.h - 1, pgz + span); ++gz)
        for (int gx = std::max(0, pgx - span); gx <= std::min(plan.w - 1, pgx + span); ++gx) {
            size_t idx = size_t(gz) * plan.w + gx;
            if (l.done[idx] || g_amPendingSet.count(idx) || g_amSkip.count(idx))
                continue;
            vec3_ti cell = AmCell(idx);
            if (ExDistToBlock(eye, cell) > g_am.reach)
                continue;
            Block *b = AcBlockAt(region, cell);
            if (!b)
                continue;
            if (AmMatches(region, idx)) {
                AmMarkDone(g_am.layer, idx);
                continue;
            }
            if (!AmReplaceable(b)) {
                AmSkipCell(idx, AM_SKIP_BLOCKED);
                if (g_am.layer == 1 && ++g_amBlockedArt == 24) {
                    AmPause("Muchas celdas ocupadas por otros bloques (" + std::string(ExBlockName(b)) + " en " +
                            std::to_string(cell.x) + ", " + std::to_string(cell.y) + ", " + std::to_string(cell.z) +
                            "): revisa la altura del origen o despeja la zona.");
                    return out;
                }
                AmLog("ocupada por " + std::string(ExBlockName(b)) + ": " + std::to_string(cell.x) + "," +
                      std::to_string(cell.y) + "," + std::to_string(cell.z));
                continue;
            }
            if (AmBodyOverlaps(box, cell)) {
                out.body = true;
                continue;
            }
            if (g_amReserve.count(idx))
                continue;
            int m = AmMaterialOf(idx);
            if (AmInvTotal(inv, m) <= 0) {
                if (g_am.restock && AmChestFor(m).set && out.missing < 0)
                    out.missing = m;
                continue;
            }
            float ex = cell.x + .5f - eye.x, ez = cell.z + .5f - eye.z;
            cands.push_back({idx, m, ex * ex + ez * ez, cell});
        }
    for (auto &c : cands)
        ++out.needHere[c.material];
    if (g_am.layer == 0)
        std::sort(cands.begin(), cands.end(), [](const Cand &a, const Cand &b) { return a.d2 < b.d2; });
    else
        std::sort(cands.begin(), cands.end(), [](const Cand &a, const Cand &b) {
            return a.material != b.material ? a.material < b.material : a.d2 < b.d2;
        });
    // One equip announcement per material change instead of two per block: the hand is restored (and told
    // to the server) once, when this tick is done with it.
    AmSlotScope scope{lp, AcClientSlot(lp), AcClientSlot(lp), g_am.equipment == 0};
    int used[9] = {};
    bool blockersReady = false;
    for (auto &c : cands) {
        if (out.sent >= g_am.perTick || g_amPending.size() >= size_t(g_am.budget)) {
            ++out.left;
            continue;
        }
        int slot = AmHotbarSlotFor(inv, c.material, used, scope.announced);
        if (slot < 0) {
            ++out.waitSwap;
            continue;
        }
        vec3_ti clicked;
        unsigned char face;
        if (!AmPlacementAnchor(region, c.cell, clicked, face)) {
            // The base grows from its neighbours: a nearer cell placed this tick may be the anchor next time.
            if (g_am.layer == 1)
                AmSkipCell(c.idx, AM_SKIP_ANCHOR);
            continue;
        }
        if (ExDistToBlock(eye, clicked) > g_am.reach + .4f)
            continue;
        // Another player/mob inside the cell makes the server refuse the block: leave it for the next pass
        // instead of burning its attempts.
        if (g_am.skipEntities) {
            if (!blockersReady) {
                StCollectBlockers(lp->getLevel(), eye.x - g_am.reach - 2, float(AmLayerY()), eye.z - g_am.reach - 2,
                                  eye.x + g_am.reach + 2, float(AmLayerY() + 1), eye.z + g_am.reach + 2);
                blockersReady = true;
            }
            if (!StCellFree(c.cell.x, c.cell.y, c.cell.z)) {
                AmSkipCell(c.idx, AM_SKIP_ENTITY);
                ++g_am.deferredTotal;
                continue;
            }
        }
        if (scope.announced != slot) {
            AcWriteClientSlot(lp, slot);
            AcSendMobEquipment(lp, CI, slot);
            scope.announced = slot;
        }
        ExBuildAt(gm, clicked, face);
        g_amPending.push_back({c.idx, now});
        g_amPendingSet.insert(c.idx);
        ++used[slot];
        g_amSlotUsedAt[slot] = now;
        ++out.sent;
        ++g_am.sentTotal;
        out.last = c.cell;
        if (g_am.sentTotal <= 3 || g_am.sentTotal % 500 == 0)
            AmLog(std::string(g_am.layer == 0 ? "base " : "colocar ") + AmMaterialName(c.material) + " en " +
                  std::to_string(c.cell.x) + "," + std::to_string(c.cell.y) + "," + std::to_string(c.cell.z) + " cara " +
                  std::to_string(face) + " slot " + std::to_string(slot + 1) + " (" + std::to_string(g_amPending.size()) +
                  " en vuelo, " + std::to_string(g_am.sentTotal) + " en total)");
    }
    if (out.sent) {
        if (g_am.swing)
            lp->swing();
        // Like GatoClient's faceCell: after placing, look at the last cell so the packets that follow
        // carry a plausible rotation. The shared aim expires by itself (AcAdvanceTick).
        if (g_am.rotate)
            AcAimAt(eye, ExCenterOf(out.last));
    }
    return out;
}
// Placements are confirmed once the block is still there after half a second; a block that does not show up
// within the timeout counts as a rejection and the cell goes back to the candidates.
static void AmResolvePending(BlockSource *region, double now) {
    for (auto it = g_amPending.begin(); it != g_amPending.end();) {
        double elapsed = now - it->sent;
        size_t idx = it->index;
        bool match = elapsed >= .5 && AmMatches(region, idx);
        if (match) {
            AmMarkDone(g_am.layer, idx);
            g_amFails.erase(idx);
            ++g_amPassPlaced; // progress of this pass counts confirmed blocks, never clicks the server refused
        } else if (elapsed >= g_am.timeoutMs / 1000.) {
            int tries = ++g_amFails[idx];
            ++g_am.rejectedTotal;
            auto c = AmCell(idx);
            if (g_am.rejectedTotal <= 20 || tries >= 3)
                AmLog("sin confirmar " + std::to_string(c.x) + "," + std::to_string(c.y) + "," + std::to_string(c.z) +
                      " intento " + std::to_string(tries));
            if (tries >= 3)
                AmSkipCell(idx, AM_SKIP_FAILED);
        } else {
            ++it;
            continue;
        }
        g_amPendingSet.erase(idx);
        it = g_amPending.erase(it);
    }
}

// ---------------------------------------------------------------------------
// Hotbar: the work slots are kept full in the background (one swap per tick) with the materials needed in reach
// and in the next strips; spare slots get extra stacks of the same (the whole hotbar for a base). A swap the
// server does not confirm is retried instead of stopping the build.
// ---------------------------------------------------------------------------
static void AmSwapTick(const AmInv &inv, double now) {
    if (!g_amSwap.active)
        return;
    const std::string &name = AmMaterialName(g_amSwap.material);
    if (AmInvIs(inv, g_amSwap.dest, g_amSwap.material)) {
        g_amSwap.active = false;
        g_amSwapFails.erase(g_amSwap.material);
        return;
    }
    if (now - g_amSwap.at < std::max(1.5, g_am.timeoutMs / 1000.))
        return;
    int fails = ++g_amSwapFails[g_amSwap.material];
    AmLog("hotbar: cambio sin confirmar (" + name + " slot " + std::to_string(g_amSwap.src + 1) + " -> " +
          std::to_string(g_amSwap.dest + 1) + ", intento " + std::to_string(fails) + "); se reintenta");
    g_amSwap.active = false;
    g_amSwapCooldown = now + .5;
    if (fails >= 4)
        AmPause("No se pudo traer " + name +
                " a la hotbar: el servidor rechazo el cambio 4 veces. Muevelo a mano o libera un slot y reanuda.");
}
static std::map<int, int> AmNeedAhead() {
    std::map<int, int> ahead;
    auto &l = AmLayerNow();
    if (!l.routeSet)
        return ahead;
    size_t count = AmSliceCount(l), until = std::min(count, l.slice + size_t(2 * (2 * l.half + 1)));
    for (size_t s = l.slice; s < until; ++s) {
        int rx, rz0, rz1;
        AmSliceInfo(l, s, rx, rz0, rz1);
        int gx = AmGx(l, rx);
        for (int rz = rz0; rz < rz1; ++rz) {
            size_t idx = size_t(AmGz(l, rz)) * g_am.plan->w + gx;
            if (!l.done[idx])
                ++ahead[AmMaterialOf(idx)];
        }
    }
    return ahead;
}
static void AmPlanHotbar(LocalPlayer *lp, const AmInv &inv, const AmBatch &batch, double now) {
    if (g_amSwap.active || now < g_amSwapCooldown || !inHudScreen)
        return;
    std::vector<int> work;
    for (int s = 0; s < 9; ++s)
        if (g_am.hotbarMask & (1 << s))
            work.push_back(s);
    if (work.empty())
        return;
    // Priority: cells in reach first, then the next strips.
    std::vector<std::pair<long, int>> prio;
    if (g_am.layer == 0)
        prio.push_back({1, AmBaseMaterial()});
    else {
        auto ahead = AmNeedAhead();
        std::map<int, long> score;
        for (auto &n : batch.needHere)
            score[n.first] += long(n.second) * 100000;
        for (auto &a : ahead)
            score[a.first] += a.second;
        for (auto &s : score)
            prio.push_back({-s.second, s.first});
        std::sort(prio.begin(), prio.end());
    }
    std::vector<int> order;
    for (auto &p : prio)
        if (AmInvTotal(inv, p.second) > 0)
            order.push_back(p.second);
    if (order.empty())
        return;
    // How many hotbar slots each wants: one each in order, then extra stacks while there are free work slots.
    std::map<int, int> want, has, stacks;
    int slots = int(work.size());
    for (int m : order) {
        if (!slots)
            break;
        want[m] = 1;
        --slots;
    }
    for (int m : order)
        for (int s = 0; s < 36; ++s)
            stacks[m] += AmInvIs(inv, s, m);
    for (bool grew = true; slots > 0 && grew;) {
        grew = false;
        for (int m : order)
            if (slots > 0 && want[m] && want[m] < stacks[m]) {
                ++want[m];
                --slots;
                grew = true;
            }
    }
    for (int s = 0; s < 9; ++s)
        for (int m : order)
            if (AmInvIs(inv, s, m))
                ++has[m];
    auto rank = [&](int s) {
        // Lower is a better place to put the new stack; -1 = keep.
        if (now - g_amSlotUsedAt[s] < 1.0)
            return -1; // the server may still be counting the blocks just placed from it
        if (inv.count[s] == 0)
            return 0;
        int pos = -1;
        for (size_t i = 0; i < order.size(); ++i)
            if (AmInvIs(inv, s, order[i]))
                pos = int(i);
        if (pos < 0)
            return 1; // not needed now
        int m = order[pos];
        if (has[m] > want[m])
            return 2 + int(order.size()) - pos; // a spare stack, least needed first
        return -1;
    };
    for (int m : order) {
        if (has[m] >= want[m])
            continue;
        int src = -1;
        for (int s = 9; s < 36; ++s)
            if (AmInvIs(inv, s, m) && (src < 0 || inv.count[s] > inv.count[src]))
                src = s;
        if (src < 0)
            continue;
        int dest = -1, best = INT_MAX;
        for (int s : work) {
            int r = rank(s);
            if (r >= 0 && r < best) {
                best = r;
                dest = s;
            }
        }
        if (dest < 0)
            continue;
        g_amSwap = {true, src, dest, m, now};
        ++g_am.swapTotal;
        if (g_am.swapTotal <= 12 || g_am.swapTotal % 50 == 0)
            AmLog("hotbar: " + AmMaterialName(m) + " slot " + std::to_string(src + 1) + " -> " + std::to_string(dest + 1));
        AhSwap(lp, OffhandContainer(lp), src, dest);
        return;
    }
}

// ---------------------------------------------------------------------------
// Chests: when a material wanted here is gone from the inventory, one trip refills every material of this
// layer that has less than a stack left and a chest, visiting the chests nearest first.
// ---------------------------------------------------------------------------
static bool AmTripStart(const AmInv &inv, int trigger) {
    if (AmInvFree(inv) == 0) {
        AmPause("Inventario lleno: libera espacio para traer " + AmMaterialName(trigger) + ".");
        return false;
    }
    auto &l = AmLayerNow();
    std::vector<long> need(size_t(AmBaseMaterial()) + 1, 0);
    for (size_t i = 0; i < l.done.size(); ++i)
        if (!l.done[i])
            ++need[AmMaterialOf(i)];
    std::vector<std::pair<long, int>> list; // (-need, material)
    for (int m = 0; m <= AmBaseMaterial(); ++m) {
        if (!need[m] || AmChestsFor(m).empty())
            continue;
        int have = AmInvTotal(inv, m);
        if (m != trigger && (have >= 64 || have >= need[m]))
            continue;
        list.push_back({m == trigger ? LONG_MIN : -need[m], m});
    }
    std::sort(list.begin(), list.end());
    g_amTrip = AmTrip{};
    g_amTrip.trigger = trigger;
    for (auto &e : list) {
        int m = e.second;
        long missing = std::max(1L, need[m] - AmInvTotal(inv, m));
        g_amTrip.shop.push_back({m, int(std::clamp<long>((missing + 63) / 64, 1, g_am.refillStacks)), 0});
        int shopIdx = int(g_amTrip.shop.size() - 1);
        for (const AmChest &c : AmChestsFor(m)) {
            auto stop = std::find_if(g_amTrip.stops.begin(), g_amTrip.stops.end(), [&](const AmTripStop &st) {
                return st.chest.x == c.x && st.chest.y == c.y && st.chest.z == c.z;
            });
            if (stop == g_amTrip.stops.end()) {
                g_amTrip.stops.push_back({c, {}, {}});
                stop = g_amTrip.stops.end() - 1;
            }
            stop->items.push_back(shopIdx);
            stop->dry.push_back(0);
        }
    }
    if (g_amTrip.stops.empty())
        return false;
    // Nearest chest next, starting with the one of the trigger material.
    for (size_t i = 1; i < g_amTrip.stops.size(); ++i) {
        auto &prev = g_amTrip.stops[i - 1].chest;
        size_t best = i;
        float bestD = 1e30f;
        for (size_t k = i; k < g_amTrip.stops.size(); ++k) {
            auto &c = g_amTrip.stops[k].chest;
            float d = std::hypot(float(c.x - prev.x), float(c.z - prev.z));
            if (d < bestD) {
                bestD = d;
                best = k;
            }
        }
        std::swap(g_amTrip.stops[i], g_amTrip.stops[best]);
    }
    g_amTrip.active = true;
    ++g_am.tripTotal;
    std::string what;
    for (auto &it : g_amTrip.shop)
        what += (what.empty() ? "" : ", ") + AmMaterialName(it.material) + " x" + std::to_string(it.want);
    AmLog("viaje a " + std::to_string(g_amTrip.stops.size()) + " contenedor(es): " + what);
    return true;
}
static void AmTripEnd(LocalPlayer *lp) {
    int trigger = g_amTrip.trigger;
    g_amTrip = AmTrip{};
    g_amChestRequested = false;
    g_amController = nullptr;
    g_amCloseScreen = false;
    g_amTransferSlot = -1;
    g_amProgressAt = 0;
    AmNavReset();
    if (trigger >= 0 && AmCount(lp, trigger) == 0) {
        AmPause("El cofre de " + AmMaterialName(trigger) + " no tiene " + AmMaterialName(trigger) + ". Rellenalo y reanuda.");
        return;
    }
    g_am.message = "Material repuesto. Volviendo a la obra...";
    AmLog("viaje terminado");
}
static void AmTripTick(LocalPlayer *lp, BlockSource *region, GameMode *gm, double now) {
    // A container whose materials were already taken from the earlier ones is not visited.
    while (g_amTrip.state == 0 && g_amTrip.at < g_amTrip.stops.size()) {
        auto &st = g_amTrip.stops[g_amTrip.at];
        bool needed = false;
        for (int idx : st.items)
            needed = needed || g_amTrip.shop[idx].got < g_amTrip.shop[idx].want;
        if (needed)
            break;
        ++g_amTrip.at;
    }
    if (g_amTrip.at >= g_amTrip.stops.size()) {
        AmTripEnd(lp);
        return;
    }
    auto &stop = g_amTrip.stops[g_amTrip.at];
    vec3_ti p{stop.chest.x, stop.chest.y, stop.chest.z};
    g_am.phase = AM_RESTOCK;
    if (g_amTrip.state == 0) {
        if (!inHudScreen) {
            AmStopMotion(lp);
            g_am.message = "Cierra la pantalla del juego para ir al cofre.";
            return;
        }
        int r = AmMoveTo(lp, region, p, AM_GOAL_CHEST, 3.5f, now);
        if (r < 0) {
            AmPause("No encuentro un camino al cofre en " + std::to_string(p.x) + ", " + std::to_string(p.y) + ", " +
                    std::to_string(p.z) + ". Deja un paso libre (suelo y dos de aire) o usa Fly.");
            return;
        }
        if (r == 0)
            return;
        AmStopMotion(lp);
        if (!AmChestBlock(AcBlockAt(region, p))) {
            AmPause("No hay un cofre valido en " + std::to_string(p.x) + ", " + std::to_string(p.y) + ", " +
                    std::to_string(p.z) + ".");
            return;
        }
        g_amChestRequested = true;
        g_amTrip.state = 1;
        g_amTrip.openAt = now;
        ++g_amTrip.opens;
        g_amTransferSlot = -1;
        g_amCloseIssued = false;
        g_amController = nullptr;
        g_amLastChest = p;
        g_amLastChestAt = now;
        AmLog("abriendo cofre en " + std::to_string(p.x) + "," + std::to_string(p.y) + "," + std::to_string(p.z));
        ExBuildAt(gm, p, ExFaceToward(AmEye(lp), p));
        g_am.message = "Abriendo cofre...";
        return;
    }
    AmStopMotion(lp);
    if (inHudScreen) {
        if (g_amCloseIssued) {
            // This chest is done: on to the next one, or back to work.
            g_amCloseIssued = false;
            g_amChestRequested = false;
            g_amController = nullptr;
            g_amCloseScreen = false;
            if (++g_amTrip.at < g_amTrip.stops.size()) {
                g_amTrip.state = 0;
                g_amTrip.opens = 0;
                AmNavReset();
            } else
                AmTripEnd(lp);
            return;
        }
        // The screen did not open (or was closed by hand before anything happened): click again.
        if (now - g_amTrip.openAt > 3) {
            if (g_amTrip.opens < 3)
                g_amTrip.state = 0;
            else
                AmPause("El cofre en " + std::to_string(p.x) + ", " + std::to_string(p.y) + ", " + std::to_string(p.z) +
                        " no se abre. Revisa que nada lo tape y reanuda.");
        }
        return;
    }
    int stacks = 0;
    for (int idx : stop.items)
        stacks += g_amTrip.shop[idx].want;
    if (now - g_amTrip.openAt > 12 + 2 * stacks)
        AmPause("Tiempo agotado reponiendo en el cofre. Revisa el cofre y reanuda.");
}
static void AmBindChest(int x, int y, int z) {
    auto &c = g_am.chests[g_am.bind];
    bool added = false;
    if (!c.set) {
        c = {true, x, y, z};
        added = true;
    } else {
        bool known = c.x == x && c.y == y && c.z == z;
        for (auto &o : g_am.moreChests[g_am.bind])
            known = known || (o.x == x && o.y == y && o.z == z);
        if (!known) {
            g_am.moreChests[g_am.bind].push_back({true, x, y, z});
            added = true;
        }
    }
    AmLog(std::string(added ? "contenedor registrado para " : "contenedor ya registrado para ") + AmMaterialName(g_am.bind) +
          " en " + std::to_string(x) + "," + std::to_string(y) + "," + std::to_string(z));
    g_am.bind = -1;
    g_am.reopenStudio = true;
    g_am.saveRequested = true;
    g_am.message = added ? "Contenedor registrado (puedes anadir mas del mismo material)." : "Ese contenedor ya estaba registrado.";
}
static void AmOnUse(const vec3_ti *p, Block *block) {
    if (!p)
        return;
    std::lock_guard<std::recursive_mutex> lock(g_amMutex);
    // While registering, every touch is logged: if the chest is not picked up, the Estado tab shows what was.
    if (g_am.bind >= 0)
        AmLog(std::string("toque en ") + ExBlockName(block) + " " + std::to_string(p->x) + "," + std::to_string(p->y) +
              "," + std::to_string(p->z));
    // The target block argument is not always the touched one (shulkers): prefer the world's block at the position.
    g_amLastTouch = *p;
    g_amLastTouchAt = AmNow();
    bool chest = AmChestBlock(block);
    if (!chest && g_amRegion)
        chest = AmChestBlock(AcBlockAt((BlockSource *)g_amRegion, p->x, p->y, p->z));
    if (!chest)
        return;
    g_amLastChest = *p;
    g_amLastChestAt = AmNow();
    g_amChestUseSeen = true;
    if (g_am.bind >= 0)
        AmBindChest(p->x, p->y, p->z);
}
// The chest block nearest to the player's eye within reach, or false. Used only when the use hook has
// never reported a chest (the screen opened but the touch was not seen).
static bool AmNearestChest(vec3_ti &out) {
    if (!g_amRegion)
        return false;
    auto *region = (BlockSource *)g_amRegion;
    float best = 7.f;
    bool found = false;
    int ex = int(std::floor(g_amEye.x)), ey = int(std::floor(g_amEye.y)), ez = int(std::floor(g_amEye.z));
    // A recent touch anchors the search: the container is the one at or right next to the touched block.
    if (AmNow() - g_amLastTouchAt < 4) {
        float nearest = 2.5f;
        for (int dx = -1; dx <= 1; ++dx)
            for (int dy = -1; dy <= 1; ++dy)
                for (int dz = -1; dz <= 1; ++dz) {
                    vec3_ti q{g_amLastTouch.x + dx, g_amLastTouch.y + dy, g_amLastTouch.z + dz};
                    if (!AmChestBlock(AcBlockAt(region, q.x, q.y, q.z)))
                        continue;
                    float d = float(abs(dx) + abs(dy) + abs(dz));
                    if (d < nearest) {
                        nearest = d;
                        out = q;
                        found = true;
                    }
                }
        if (found)
            return true;
    }
    for (int x = ex - 7; x <= ex + 7; ++x)
        for (int y = ey - 7; y <= ey + 7; ++y)
            for (int z = ez - 7; z <= ez + 7; ++z) {
                if (!AmChestBlock(AcBlockAt(region, x, y, z)))
                    continue;
                float d = ExDistToBlock(g_amEye, {x, y, z});
                if (d < best) {
                    best = d;
                    out = {x, y, z};
                    found = true;
                }
            }
    return found;
}
// Verified against 1.21.111 arm64: ContainerScreenController::_handleAutoPlace
// at 0x5F48BC4 takes (this, count, collection string, slot), forwarding to the
// game's stack-request manager. Only a matching, explicitly opened chest is used.
static void AmContainerTick(void *controller) {
    std::lock_guard<std::recursive_mutex> lock(g_amMutex);
    // ChestScreenController / BlockContainerScreenController primary vtables.
    // RTTI 0xFECC880 / 0xFECC838; excludes inventory/crafting UI.
    auto chestScreen = [&] {
        uintptr_t vt = *(uintptr_t *)controller;
        return vt == OffhandBase() + 0xFEC9E80 || vt == OffhandBase() + 0xFEC96B8;
    };
    // Registering without having seen the touch: the chest screen is open, so the chest is the one nearby.
    if (g_am.bind >= 0 && !panic && !g_am.running && (!g_amChestUseSeen || AmNow() - g_amLastTouchAt < 4) && chestScreen()) {
        vec3_ti near{};
        if (AmNearestChest(near)) {
            AmLog("cofre tomado de la pantalla abierta (el toque no llego al modulo)");
            AmBindChest(near.x, near.y, near.z);
        }
        return;
    }
    if (!autoMapart || panic || !g_am.running || !g_amTrip.active || g_amTrip.state != 1 || !g_amChestRequested)
        return;
    double now = AmNow();
    auto &stop = g_amTrip.stops[g_amTrip.at];
    auto c = stop.chest;
    bool opened = now - g_amLastChestAt <= 10 && g_amLastChest.x == c.x && g_amLastChest.y == c.y &&
                  g_amLastChest.z == c.z;
    // Hook never saw a chest touch: trust the screen when the registered chest is within reach.
    if (!opened && !g_amChestUseSeen && c.set)
        opened = ExDistToBlock(g_amEye, {c.x, c.y, c.z}) <= 7.f;
    if (!opened || !chestScreen())
        return;
    if (g_amController && g_amController != controller) {
        AmPause("Cambio de contenedor; reposicion pausada.");
        return;
    }
    g_amController = controller;
    if (!localPlayer)
        return;
    auto closeChest = [&] {
        if (!g_amCloseIssued) {
            g_amCloseScreen = true;
            g_amCloseIssued = true;
            std::string got;
            for (int idx : stop.items) {
                auto &it = g_amTrip.shop[idx];
                if (it.got)
                    got += (got.empty() ? "" : ", ") + AmMaterialName(it.material) + " x" + std::to_string(it.got);
            }
            AmLog("cofre listo: " + (got.empty() ? std::string("nada") : got));
        }
        g_am.message = "Material recibido. Cerrando cofre...";
    };
    if (g_amCloseIssued) {
        closeChest();
        // The close request is consumed by the Java poll even when the back press did nothing: ask again.
        static double lastAsk = 0;
        if (!g_amCloseScreen.load() && now - lastAsk > .7) {
            lastAsk = now;
            g_amCloseScreen = true;
        }
        return;
    }
    // The stack asked for last landed in the inventory (or never will).
    if (g_amTransferSlot >= 0) {
        auto &item = g_amTrip.shop[stop.items[g_amTransferItem]];
        if (AmCount(localPlayer, item.material) > g_amStackBase) {
            ++item.got;
            g_amTransferSlot = -1;
        } else if (now - g_amTransferAt >= g_am.timeoutMs / 1000.) {
            AmLog("el cofre no entrego " + AmMaterialName(item.material));
            stop.dry[g_amTransferItem] = 1;
            g_amTransferSlot = -1;
        } else
            return;
    }
    if (g_amCloseScreen.load())
        return;
    const std::string collection = "container_items";
    auto get = OffhandFn<void *(*)(void *, const std::string &, int)>(0x5F1FA3C);
    // Cursor must be empty; don't redirect an item the player is holding in UI.
    const std::string cursor = "cursor_items";
    if (AcStackCount(get(controller, cursor, 0)) > 0) {
        AmPause("Vacia el cursor del inventario y reanuda.");
        return;
    }
    if (AmFreeSlots(localPlayer) == 0) {
        closeChest();
        return;
    }
    for (size_t i = 0; i < stop.items.size(); ++i) {
        auto &item = g_amTrip.shop[stop.items[i]];
        if (item.got >= item.want || stop.dry[i])
            continue;
        // getItemStack handles invalid collection indices and returns EMPTY_ITEM.
        for (int slot = 0; slot < 54; ++slot) {
            void *s = get(controller, collection, slot);
            if (!AmItem(s, item.material))
                continue;
            g_amTransferSlot = slot;
            g_amTransferItem = int(i);
            g_amStackBase = AmCount(localPlayer, item.material);
            g_amTransferAt = now;
            OffhandFn<void (*)(void *, int, const std::string &, int)>(0x5F48BC4)(controller, 64, collection, slot);
            g_am.message = "Sacando " + AmMaterialName(item.material) + " del cofre...";
            return;
        }
        // Allow container content to arrive before declaring it out of this material.
        if (now - g_amTrip.openAt <= 2)
            return;
        stop.dry[i] = 1;
    }
    closeChest();
}

// ---------------------------------------------------------------------------
// End of a pass, layer change and final check.
// ---------------------------------------------------------------------------
static std::string AmCellText(size_t idx) {
    auto c = AmCell(idx);
    return std::to_string(c.x) + ", " + std::to_string(c.y) + ", " + std::to_string(c.z);
}
static void AmStartVerify(LocalPlayer *lp) {
    g_amVerify = AmVerify{};
    g_amVerify.active = true;
    int w = g_am.plan->w, h = g_am.plan->h;
    std::vector<std::pair<int, int>> tiles;
    for (int z = 0; z < h; z += 64)
        for (int x = 0; x < w; x += 64)
            tiles.push_back({x, z});
    // Nearest tile next, from where the player is.
    auto eye = AmEye(lp);
    float px = eye.x - g_am.origin[0], pz = eye.z - g_am.origin[2];
    while (!tiles.empty()) {
        size_t best = 0;
        float bestD = 1e30f;
        for (size_t i = 0; i < tiles.size(); ++i) {
            float d = std::hypot(tiles[i].first + 32.f - px, tiles[i].second + 32.f - pz);
            if (d < bestD) {
                bestD = d;
                best = i;
            }
        }
        g_amVerify.tiles.push_back(tiles[best]);
        px = tiles[best].first + 32.f;
        pz = tiles[best].second + 32.f;
        tiles.erase(tiles.begin() + best);
    }
    AmLog("verificacion final: " + std::to_string(g_amVerify.tiles.size()) + " zona(s)");
}
static void AmFinish(LocalPlayer *lp) {
    g_am.layers[1].complete = true;
    size_t blocked = 0;
    size_t first = SIZE_MAX;
    for (auto &s : g_amSkip)
        if (s.second == AM_SKIP_BLOCKED) {
            ++blocked;
            first = std::min(first, s.first);
        }
    AmPause(blocked ? "Mapart terminado. " + std::to_string(blocked) + " celda(s) ocupadas por otros bloques (la primera en " +
                          AmCellText(first) + ")."
                    : "Mapart terminado y verificado en el mundo.");
    g_am.phase = AM_DONE;
    AmLog("terminado");
    AmStopMotion(lp);
}
static void AmVerifyTick(LocalPlayer *lp, BlockSource *region, double now) {
    auto &v = g_amVerify;
    auto &l = AmLayerNow();
    g_am.phase = AM_VERIFY;
    if (v.at >= v.tiles.size()) {
        v.active = false;
        if (v.reverted) {
            l.complete = false;
            l.slice = 0;
            ++l.pass;
            g_amPassPlaced = 0;
            g_am.message = "Reparando " + std::to_string(v.reverted) + " bloque(s) que el mundo no tiene...";
            AmLog("verificacion: " + std::to_string(v.reverted) + " bloque(s) a reparar");
            return;
        }
        AmFinish(lp);
        return;
    }
    int w = g_am.plan->w, h = g_am.plan->h;
    int x0 = v.tiles[v.at].first, z0 = v.tiles[v.at].second, x1 = std::min(w, x0 + 64), z1 = std::min(h, z0 + 64);
    vec3_ti center{g_am.origin[0] + (x0 + x1) / 2, g_am.origin[1], g_am.origin[2] + (z0 + z1) / 2};
    auto eye = AmEye(lp);
    float dist = std::hypot(eye.x - (center.x + .5f), eye.z - (center.z + .5f));
    if (dist > 20) {
        if (g_am.movement == 0) {
            // Manual: only what is loaded near the player can be checked.
            if (dist > 64) {
                ++v.at;
                v.cell = 0;
                return;
            }
        } else if (AmMoveTo(lp, region, center, AM_GOAL_CELL, 16.f, now) == 0)
            return;
    }
    AmStopMotion(lp);
    g_am.message = "Verificando el mapa en el mundo (zona " + std::to_string(v.at + 1) + "/" +
                   std::to_string(v.tiles.size()) + ")...";
    int tw = x1 - x0, total = tw * (z1 - z0);
    for (int n = 0; n < 2048 && v.cell < total; ++n, ++v.cell) {
        size_t idx = size_t(z0 + v.cell / tw) * w + x0 + v.cell % tw;
        if (!l.done[idx] || !AcBlockAt(region, AmCell(idx)) || AmMatches(region, idx))
            continue;
        if (++g_amAudit[idx] > 3) {
            AmPause("El mundo revierte el bloque en " + AmCellText(idx) + ". Verifica los permisos y reanuda.");
            return;
        }
        AmUnmarkDone(g_am.layer, idx);
        ++v.reverted;
        AmLog("verificacion: falta " + AmCellText(idx));
    }
    if (v.cell >= total) {
        ++v.at;
        v.cell = 0;
    }
}
static void AmLayerComplete(LocalPlayer *lp) {
    auto &l = AmLayerNow();
    l.complete = true;
    // Skipped cells are indices of this layer; occupied art cells are kept for the final message.
    for (auto it = g_amSkip.begin(); it != g_amSkip.end();)
        it = g_am.layer == 1 && it->second == AM_SKIP_BLOCKED ? std::next(it) : g_amSkip.erase(it);
    g_amFails.clear();
    g_amRetried = false;
    g_amPassPlaced = 0;
    g_amBlockedArt = 0;
    g_am.saveRequested = true;
    AmNavReset();
    if (g_am.layer == 0) {
        g_am.layer = 1;
        g_am.phase = AM_PLACING;
        g_am.message = "Base lista. Construyendo el mapa...";
        AmLog("base completa; empieza el mapa");
        return;
    }
    if (g_am.finalVerify)
        AmStartVerify(lp);
    else
        AmFinish(lp);
}
// The cursor reached the end of the route.
static void AmPassEnd(LocalPlayer *lp, BlockSource *region, const AmInv &inv) {
    auto &l = AmLayerNow();
    if (!g_amPending.empty()) {
        AmStopMotion(lp);
        g_am.phase = AM_WAITING;
        g_am.message = "Esperando la confirmacion de los ultimos bloques...";
        return;
    }
    auto again = [&](const char *why) {
        for (auto it = g_amSkip.begin(); it != g_amSkip.end();)
            it = it->second == AM_SKIP_BLOCKED ? std::next(it) : g_amSkip.erase(it);
        l.slice = 0;
        ++l.pass;
        g_amPassPlaced = 0;
        AmNavReset();
        g_amReserve.clear();
        AmLog(std::string("pasada ") + std::to_string(l.pass + 1) + ": " + why);
    };
    if (g_amPassPlaced > 0) {
        // Something was built: one more pass picks up what was left behind (entities, late anchors...).
        again("repaso de lo que quedo");
        return;
    }
    bool retryable = false;
    for (auto &s : g_amSkip)
        retryable = retryable || s.second != AM_SKIP_BLOCKED;
    if (retryable && !g_amRetried) {
        g_amRetried = true;
        g_amFails.clear();
        again("reintento de celdas rechazadas o sin apoyo");
        return;
    }
    // Nothing could be built in a whole pass: say what is left, or call the layer done.
    std::map<int, int> missing;
    size_t anchor = 0, failed = 0, other = 0, firstAnchor = SIZE_MAX, firstFailed = SIZE_MAX, firstOther = SIZE_MAX;
    bool underFeet = false;
    auto box = CpAABB(lp);
    for (size_t i = 0; i < l.done.size(); ++i) {
        if (l.done[i])
            continue;
        if (AmBodyOverlaps(box, AmCell(i)) && !g_amSkip.count(i) && !AmMatches(region, i)) {
            underFeet = true;
            continue;
        }
        auto s = g_amSkip.find(i);
        if (s != g_amSkip.end()) {
            if (s->second == AM_SKIP_BLOCKED)
                continue;
            if (s->second == AM_SKIP_ANCHOR) {
                ++anchor;
                firstAnchor = std::min(firstAnchor, i);
            } else {
                ++failed;
                firstFailed = std::min(firstFailed, i);
            }
            continue;
        }
        int m = AmMaterialOf(i);
        if (!AmMaterialReachable(inv, m)) {
            ++missing[m];
            continue;
        }
        if (AmMatches(region, i)) {
            AmMarkDone(g_am.layer, i);
            continue;
        }
        ++other;
        firstOther = std::min(firstOther, i);
    }
    AmStopMotion(lp);
    // The last cell is the one under the feet: step off it and let the batch build it.
    if (underFeet && !failed && !other) {
        vec3_ti aside;
        if (AmStepAsideTarget(region, AmFeetCell(lp), aside)) {
            g_amStepAside = aside;
            g_amStepAsideAt = AmNow();
            AmLog("la ultima celda esta bajo los pies: me aparto");
            again("la celda bajo los pies");
            g_amRetried = false;
            return;
        }
    }
    if (!missing.empty()) {
        std::vector<std::pair<int, int>> v(missing.begin(), missing.end());
        std::sort(v.begin(), v.end(), [](auto &a, auto &b) { return a.second > b.second; });
        std::string names;
        for (size_t i = 0; i < v.size() && i < 4; ++i)
            names += (i ? ", " : "") + AmMaterialName(v[i].first) + " x" + std::to_string(v[i].second);
        if (v.size() > 4)
            names += " (+" + std::to_string(v.size() - 4) + ")";
        AmPause("Faltan materiales: " + names + ". Ponlos en el inventario o registra su cofre y reanuda.");
        return;
    }
    if (anchor) {
        AmPause("Sin punto de apoyo para " + std::to_string(anchor) + " celda(s), la primera en " + AmCellText(firstAnchor) +
                ": coloca un bloque junto a la zona o usa AirPlace/Fly y reanuda.");
        return;
    }
    if (failed || other) {
        AmPause(std::to_string(failed + other) + " celda(s) no se pudieron colocar (la primera en " +
                AmCellText(failed ? firstFailed : firstOther) +
                "): revisa alcance, permisos, entidades o el camino y reanuda.");
        return;
    }
    AmLayerComplete(lp);
}
// A column still has work. Reserved cells (the row ahead of the player) count: the player has to walk over them
// before they can be built. The cell under the player does not: it is built once the player moves on.
static bool AmSliceTodo(BlockSource *region, const AmInv &inv, const GaxBox *box, size_t slice, int &budget) {
    auto &l = AmLayerNow();
    int rx, rz0, rz1;
    AmSliceInfo(l, slice, rx, rz0, rz1);
    int gx = AmGx(l, rx);
    for (int rz = rz0; rz < rz1; ++rz) {
        --budget;
        size_t idx = size_t(AmGz(l, rz)) * g_am.plan->w + gx;
        if (l.done[idx] || g_amPendingSet.count(idx) || g_amSkip.count(idx) || AmBodyOverlaps(box, AmCell(idx)))
            continue;
        if (!AmMaterialReachable(inv, AmMaterialOf(idx)))
            continue;
        if (AmMatches(region, idx)) {
            AmMarkDone(g_am.layer, idx);
            continue;
        }
        return true;
    }
    return false;
}
static void AmRouteTick(LocalPlayer *lp, BlockSource *region, const AmInv &inv, const AmBatch &b, double now) {
    auto &l = AmLayerNow();
    // Work in reach, its material on the way to the hotbar, or a trip to the chests about to start once the
    // blocks in flight settle: stay and do it before moving on.
    bool swapping = b.waitSwap > 0 && (g_amSwap.active || now < g_amSwapCooldown);
    if (b.left > 0 || swapping || b.missing >= 0) {
        AmStopMotion(lp);
        g_amProgressAt = now;
        g_amNav.closerAt = now;
        g_am.phase = b.left > 0 ? AM_PLACING : swapping ? AM_SWAP : AM_WAITING;
        g_am.message = b.left > 0      ? std::string("Construyendo...")
                       : swapping       ? "Trayendo material a la hotbar..."
                                        : "Sin " + AmMaterialName(b.missing) + ": esperando los ultimos bloques para ir al cofre...";
        return;
    }
    if (b.sent) {
        g_amProgressAt = now;
        g_amNav.closerAt = now;
    }
    // Stepping off a cell of the art under the feet.
    if (g_amStepAside.y != INT_MIN) {
        if (!b.body || now - g_amStepAsideAt > 3) {
            g_amStepAside.y = INT_MIN;
        } else {
            AmMoveTo(lp, region, g_amStepAside, AM_GOAL_CELL, .3f, now);
            return;
        }
    }
    size_t count = AmSliceCount(l);
    int budget = 6000;
    bool todo = false;
    while (l.slice < count && budget > 0) {
        if ((todo = AmSliceTodo(region, inv, CpAABB(lp), l.slice, budget)))
            break;
        ++l.slice;
    }
    if (!todo && l.slice < count) {
        g_am.message = "Buscando la siguiente zona...";
        return;
    }
    if (l.slice >= count) {
        AmPassEnd(lp, region, inv);
        return;
    }
    vec3_ti goal = AmSliceGoal(l, l.slice);
    if (g_am.movement == 0 || !g_am.walk) {
        int left = int(l.done.size() - std::min(l.done.size(), l.doneCount));
        AmStopMotion(lp);
        g_am.phase = b.sent ? AM_PLACING : AM_WAITING;
        g_am.message = (b.sent ? "Construyendo. " : "") + std::string("Siguiente zona: ") + std::to_string(goal.x) + ", " +
                       std::to_string(goal.z) + " (faltan " + std::to_string(left) + " celdas). Movimiento manual.";
        return;
    }
    int r = AmMoveTo(lp, region, goal, AM_GOAL_CELL, .7f, now);
    if (r == 0)
        return;
    if (b.sent)
        return;
    if (b.body) {
        vec3_ti aside;
        if (AmStepAsideTarget(region, AmFeetCell(lp), aside)) {
            g_amStepAside = aside;
            g_amStepAsideAt = now;
            AmMoveTo(lp, region, aside, AM_GOAL_CELL, .3f, now);
            return;
        }
    }
    // Here (or as close as it gets) and nothing of this column can be built from here: leave it to the next pass.
    if (r < 0 || !b.sent) {
        int rx, rz0, rz1;
        AmSliceInfo(l, l.slice, rx, rz0, rz1);
        int gx = AmGx(l, rx);
        for (int rz = rz0; rz < rz1; ++rz) {
            size_t idx = size_t(AmGz(l, rz)) * g_am.plan->w + gx;
            if (!l.done[idx] && !g_amPendingSet.count(idx) && !g_amSkip.count(idx) && !g_amReserve.count(idx) &&
                !AmBodyOverlaps(CpAABB(lp), AmCell(idx)))
                AmSkipCell(idx, g_am.layer == 0 ? AM_SKIP_ANCHOR : AM_SKIP_UNREACHABLE);
        }
        ++l.slice;
    }
}
static void AmResetRuntime(LocalPlayer *lp) {
    if (g_amFlying && lp) {
        if (auto v = CpVel(lp))
            v->y = 0;
    }
    g_amFlying = false;
    AmStopMotion(lp);
    if (!g_amPending.empty() || g_amSwap.active || g_amTransferSlot >= 0)
        g_amQuiesceUntil = AmNow() + g_am.timeoutMs / 1000.;
    g_amPending.clear();
    g_amPendingSet.clear();
    g_amFails.clear();
    g_amAudit.clear();
    g_amSwap = AmSwap{};
    g_amSwapFails.clear();
    std::fill(std::begin(g_amSlotUsedAt), std::end(g_amSlotUsedAt), 0.0);
    g_amTrip = AmTrip{};
    g_amVerify = AmVerify{};
    g_amTransferSlot = -1;
    g_amController = nullptr;
    g_amChestRequested = false;
    g_amCloseScreen = false;
    g_amCloseIssued = false;
    g_amProgressAt = 0;
    g_amStepAside.y = INT_MIN;
    g_amReserve.clear();
    AmNavReset();
    AcAimClear();
}
// A fresh start (or resume) by the user: cells given up on in earlier passes get another chance.
static void AmOnStart() {
    g_amSkip.clear();
    g_amRetried = false;
    g_amPassPlaced = 0;
    g_amBlockedArt = 0;
    for (auto &l : g_am.layers)
        l.slice = 0;
    // A finished art layer is checked again when started once more.
    g_am.layers[1].complete = false;
    AmSelectLayer();
}
static void AmOnTick(LocalPlayer *lp, BlockSource *region, GameMode *gm) {
    std::lock_guard<std::recursive_mutex> lock(g_amMutex);
    if (g_amRegion != region) {
        if (g_amRegion) {
            AmPause("Cambio de mundo/dimension: confirma el origen para seguir.");
            g_am.originSet = false;
        }
        g_amRegion = region;
        AmResetRuntime(lp);
    }
    // The counts the Studio shows must not depend on the module being on or a build running.
    if (lp && lp->getHealth() > 0) {
        g_amEye = AmEye(lp);
        g_amPosX = g_amEye.x;
        g_amPosZ = g_amEye.z;
        g_amPosAt = AmNow();
        if (AmNow() - g_amLastInventory > 1) {
            AmScanInventory(lp);
            g_amLastInventory = AmNow();
        }
    }
    if (!autoMapart || panic || inMenu || !lp || !region || !gm || lp->getHealth() <= 0) {
        if (g_am.running)
            AmPause("Construccion detenida. Reanuda cuando estes listo.");
        AmResetRuntime(lp);
        return;
    }
    AmPollConversion();
    if (!g_am.running) {
        if (g_am.phase != AM_DONE && g_am.phase != AM_PAUSED)
            g_am.phase = AM_IDLE;
        AmResetRuntime(lp);
        g_amLastTick = 0;
        return;
    }
    // Shared tick counter of the placement suite: the silent aim expires against it.
    AcAdvanceTick();
    if (autoHotbar || platform || basePlace || autoObsidian) {
        AmPause("Otro modulo esta modificando bloques/inventario. Desactivalo y reanuda.");
        AmResetRuntime(lp);
        return;
    }
    if (g_amPlanRevision != g_am.revision) {
        AmResetRuntime(lp);
        g_amPlanRevision = g_am.revision;
    }
    if (!g_am.plan || g_am.dirty || !g_am.originSet) {
        AmPause("Genera el diseno y confirma el origen.");
        return;
    }
    AmEnsureProgress();
    double now = AmNow();
    if (g_amLastTick > 0 && now - g_amLastTick < 1)
        g_am.buildSeconds += now - g_amLastTick;
    g_amLastTick = now;
    if (now < g_amQuiesceUntil) {
        g_am.message = "Esperando acciones anteriores antes de reanudar...";
        return;
    }
    AmHover(lp);
    AmResolvePending(region, now);
    AmInv inv;
    AmReadInv(lp, inv);
    if (g_amTrip.active) {
        AmTripTick(lp, region, gm, now);
        return;
    }
    if (!inHudScreen) {
        AmStopMotion(lp);
        g_am.phase = AM_WAITING;
        g_am.message = "Cierra la pantalla del juego para continuar.";
        return;
    }
    AmSwapTick(inv, now);
    if (!g_am.running)
        return;
    if (g_amVerify.active) {
        AmVerifyTick(lp, region, now);
        return;
    }
    if (AmLayerNow().complete) {
        // Resumed after the art was finished (or the base was already there): straight to the next step.
        AmLayerComplete(lp);
        return;
    }
    AmLayerSetup(lp);
    AmBuildReserve(lp);
    AmBatch batch = AmPlaceBatch(lp, region, gm, inv, now);
    if (!g_am.running)
        return;
    // A material wanted here ran out: go and fetch it (and everything else that is short) once nothing else in
    // reach can be built and the blocks in flight are settled.
    if (batch.missing >= 0 && batch.left == 0 && batch.sent == 0 && g_amPending.empty()) {
        AmStopMotion(lp);
        if (AmTripStart(inv, batch.missing))
            AmTripTick(lp, region, gm, now);
        return;
    }
    AmPlanHotbar(lp, inv, batch, now);
    AmRouteTick(lp, region, inv, batch, now);
}
// Origin from the player. Y is the first solid block under the feet plus one (like GatoClient's
// setOriginFromPlayer): the AABB's own Y wobbles around the integer when the player stands on a block,
// and a floor() on 63.9999 put the whole layer inside the floor.
static void AmCaptureOrigin(LocalPlayer *lp) {
    std::lock_guard<std::recursive_mutex> lock(g_amMutex);
    if (!g_am.captureOrigin)
        return;
    g_am.captureOrigin = false;
    auto box = CpAABB(lp);
    auto region = lp ? lp->getDimensionBlockSource() : nullptr;
    if (!box || !region) {
        g_am.message = "No se pudo leer la posicion: entra a un mundo e intentalo de nuevo.";
        return;
    }
    int px = int(std::floor((box->lower.x + box->upper.x) / 2)), pz = int(std::floor((box->lower.z + box->upper.z) / 2));
    int y = int(std::floor(box->lower.y + .05f)) - 1;
    int ground = INT_MIN;
    for (int i = 0; i < 130 && y > -64; ++i, --y)
        if (CpSolid(AcBlockAt(region, px, y, pz))) {
            ground = y;
            break;
        }
    bool floating = false;
    if (ground == INT_MIN) {
        if (!g_am.baseMode) {
            g_am.message = "No encontre suelo solido debajo de ti. Pisa un bloque, o activa la base automatica.";
            return;
        }
        // Over the void with the automatic base on: the base goes right under the feet.
        ground = int(std::floor(box->lower.y + .05f)) - 1;
        floating = true;
    }
    int w = g_am.options.mapsX * 128, h = g_am.options.mapsZ * 128;
    std::string how = "esquina noroeste en tu bloque";
    if (g_am.originMode == 1) {
        px -= w / 2;
        pz -= h / 2;
        how = "diseno centrado en ti";
    } else if (g_am.originMode == 2) {
        px = Mapart::mapOrigin(px);
        pz = Mapart::mapOrigin(pz);
        how = "esquina alineada a la cuadricula de mapas; el mapa queda centrado en " + std::to_string(px + 64) + ", " +
              std::to_string(pz + 64);
    }
    g_am.origin[0] = px;
    g_am.origin[1] = ground + 1;
    g_am.origin[2] = pz;
    g_am.originSet = true;
    bool kept = AmProgressMatches() && (g_am.layers[0].doneCount || g_am.layers[1].doneCount);
    AmEnsureProgress();
    ++g_am.revision;
    g_am.saveRequested = true;
    g_am.message = std::string("Origen fijado (") + how + "): " + std::to_string(px) + ", " +
                   std::to_string(ground + 1) + ", " + std::to_string(pz) + "." +
                   (kept ? " Es el mismo de antes: se conserva el progreso." : "") +
                   (floating ? " Sin suelo: la base se construira bajo tus pies." : "");
    AmLog(g_am.message);
}
// What the Studio's status tab shows about the runtime.
struct AmRuntimeInfo {
    size_t inFlight = 0, skipped = 0, blocked = 0;
    bool trip = false, verifying = false, swapping = false;
    int pass = 0, stripRows = 0;
    bool hasGoal = false;
    int goalX = 0, goalZ = 0; // next stop of the route, in design cells
    std::string tripText;
};
static AmRuntimeInfo AmRuntime() {
    AmRuntimeInfo r;
    r.inFlight = g_amPending.size();
    for (auto &s : g_amSkip)
        (s.second == AM_SKIP_BLOCKED ? r.blocked : r.skipped)++;
    r.trip = g_amTrip.active;
    if (r.trip && g_amTrip.at < g_amTrip.stops.size()) {
        auto &c = g_amTrip.stops[g_amTrip.at].chest;
        r.tripText = "cofre " + std::to_string(g_amTrip.at + 1) + "/" + std::to_string(g_amTrip.stops.size()) + " en " +
                     std::to_string(c.x) + ", " + std::to_string(c.y) + ", " + std::to_string(c.z);
    }
    r.verifying = g_amVerify.active;
    r.swapping = g_amSwap.active;
    if (g_am.plan && AmProgressMatches()) {
        auto &l = AmLayerNow();
        r.pass = l.pass + 1;
        r.stripRows = 2 * l.half + 1;
        if (l.routeSet && l.slice < AmSliceCount(l)) {
            vec3_ti goal = AmSliceGoal(l, l.slice);
            r.hasGoal = true;
            r.goalX = goal.x - g_am.origin[0];
            r.goalZ = goal.z - g_am.origin[2];
        }
    }
    return r;
}
#else
static void AmOnTick(LocalPlayer *, BlockSource *, GameMode *) {}
static void AmCaptureOrigin(LocalPlayer *) {}
static void AmContainerTick(void *) {}
static void AmOnStart() {}
struct AmRuntimeInfo {
    size_t inFlight = 0, skipped = 0, blocked = 0;
    bool trip = false, verifying = false, swapping = false;
    int pass = 0, stripRows = 0;
    bool hasGoal = false;
    int goalX = 0, goalZ = 0; // next stop of the route, in design cells
    std::string tripText;
};
static AmRuntimeInfo AmRuntime() { return {}; }
#endif

static bool AmIsRunning() {
    std::lock_guard<std::recursive_mutex> lock(g_amMutex);
    return autoMapart && g_am.running;
}
// Leaving the world keeps the project (chests, progress): only the origin has to be confirmed again on return.
static void AmWorldLeft() {
    std::lock_guard<std::recursive_mutex> lock(g_amMutex);
    if (g_am.running)
        AmPause("Salida del mundo: al volver confirma el origen y reanuda (el progreso queda guardado).");
    if (g_am.originSet || g_am.bind >= 0) {
        AmLog("salida del mundo: hay que confirmar el origen al volver");
        g_am.saveRequested = true;
    }
    g_am.originSet = false;
    g_am.bind = -1;
    g_am.captureOrigin = false;
}
