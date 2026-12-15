// Compile the production state machine against a deterministic game boundary.
#include <cassert>
#include <climits>
#include <cstdarg>
#include <deque>
#include <future>
#include <iostream>
#include <cstring>
#include <cstdio>
#include <map>
#include <mutex>
#include <tuple>
#include <chrono>
#include <algorithm>
#include <atomic>
#include <sys/stat.h>
#include <nlohmann/json.hpp> // same API as the bundled Includes/nlohmann/json.hpp
using json = nlohmann::json;
#include "automapart_core.h"
struct vec3_t {
    float x = 0, y = 0, z = 0;
};
struct vec3_ti {
    int x, y, z;
};
using GaxV3 = vec3_t;
struct GaxBox {
    vec3_t lower, upper;
};
struct Block {
    std::string id;
};
struct BlockSource {
    std::map<std::tuple<int, int, int>, Block> blocks;
};
struct GameMode {};
struct Level {};
namespace glm {
struct vec3 {
    float x, y, z;
    vec3(float a, float b, float c) : x(a), y(b), z(c) {}
};
} // namespace glm
struct Stack {
    std::string id;
    int count = 0;
};
static Stack inventory[36], chest[54], cursorStack;
struct BlockSource;
extern BlockSource *currentRegion;
struct LocalPlayer {
    vec3_t position{.5, 65.62, -1.5}, velocity;
    GaxBox box{{.2, 64, -1.8}, {.8, 65.8, -1.2}};
    int health = 20;
    Level level;
    int swings = 0;
    vec3_t *getPosition() { return &position; }
    int getHealth() { return health; }
    Level *getLevel() { return &level; }
    BlockSource *getDimensionBlockSource() { return currentRegion; }
    void swing() { ++swings; }
};
bool autoMapart = true, panic = false, inMenu = false, inHudScreen = true, autoHotbar = false,
     platform = false, basePlace = false, autoObsidian = false;
LocalPlayer *localPlayer = nullptr;
void *CI = nullptr;
static int placements = 0, swaps = 0, transfers = 0, selected = 0, chestOpens = 0;
static bool rejectPlacement = false, chestOpen = false;
static int rejectSwaps = 0; // the next N swaps are refused by the "server"
BlockSource *currentRegion;
static int aims = 0, aimClears = 0, tickAdvances = 0;
static bool entityInCell = false;
static bool voidWorld = false;  // no implicit stone floor at y=63
int stbi_info(const char *, int *, int *, int *) { return 0; }
unsigned char *stbi_load(const char *, int *, int *, int *, int) { return nullptr; }
void stbi_image_free(void *) {}
uintptr_t OffhandBase() { return 0; }
void *OffhandContainer(LocalPlayer *) { return inventory; }
void *OffhandSlotItem(void *p, int i) { return &((Stack *)p)[i]; }
int AcStackCount(void *s) { return s ? ((Stack *)s)->count : 0; }
const char *AcItemName(void *s) { return s && ((Stack *)s)->count ? ((Stack *)s)->id.c_str() : ""; }
bool AcBlockIs(Block *b, const char *id) { return b && b->id == id; }
Block *AcBlockAt(BlockSource *r, const vec3_ti &p) {
    static Block air{"air"}, stone{"stone"};
    auto it = r->blocks.find({p.x, p.y, p.z});
    return it != r->blocks.end() ? &it->second : (p.y == 63 && !voidWorld) ? &stone : &air;
}
Block *AcBlockAt(BlockSource *r, int x, int y, int z) { return AcBlockAt(r, {x, y, z}); }
bool AcIsAir(Block *b) { return !b || b->id == "air"; }
bool ExIsLiquid(Block *b) { return b && (b->id == "water" || b->id == "lava"); }
bool ExIsInteractive(Block *b) { return b && b->id == "chest"; }
bool CpPassable(Block *b) { return b && (b->id == "short_grass" || b->id == "snow_layer"); }
bool CpSolid(Block *b) { return b && !AcIsAir(b) && !ExIsLiquid(b) && !CpPassable(b); }
const char *ExBlockName(Block *b) { return b ? b->id.c_str() : ""; }
glm::vec3 ExCenterOf(const vec3_ti &c) { return {c.x + .5f, c.y + .5f, c.z + .5f}; }
void AcAimAt(const GaxV3 &, const glm::vec3 &) { ++aims; }
void AcAimClear() { ++aimClears; }
unsigned AcAdvanceTick() { return ++tickAdvances; }
void StCollectBlockers(Level *, float, float, float, float, float, float) {}
bool StCellFree(int, int, int) { return !entityInCell; }
uint64_t AcPackCell(int x, int y, int z) {
    return (uint64_t(uint32_t(x) & 0x3ffffff) << 38) | (uint64_t(uint32_t(z) & 0x3ffffff) << 12) |
           (uint32_t(y) & 0xfff);
}
GaxBox *CpAABB(LocalPlayer *p) { return &p->box; }
vec3_t *CpVel(LocalPlayer *p) { return &p->velocity; }
bool CpOnGround(LocalPlayer *, BlockSource *) { return true; }
void BypassFlyClipVelocity(LocalPlayer *, float &, float &, float &) {}
bool ExSameCell(const vec3_ti &a, const vec3_ti &b) { return a.x == b.x && a.y == b.y && a.z == b.z; }
float ExDistToBlock(const GaxV3 &p, const vec3_ti &b) {
    return std::sqrt(std::pow(p.x - std::clamp(p.x, float(b.x), float(b.x + 1)), 2) +
                     std::pow(p.y - std::clamp(p.y, float(b.y), float(b.y + 1)), 2) +
                     std::pow(p.z - std::clamp(p.z, float(b.z), float(b.z + 1)), 2));
}
unsigned char ExFaceToward(const GaxV3 &, const vec3_ti &) { return 1; }
// Same neighbour order and face numbers as CpPlaceAnchor: above, below, z+1, z-1, x+1, x-1.
static const int kDirs[6][4] = {{0, 1, 0, 0}, {0, -1, 0, 1}, {0, 0, 1, 2}, {0, 0, -1, 3}, {1, 0, 0, 4}, {-1, 0, 0, 5}};
static const int kFaceStep[6][3] = {{0, -1, 0}, {0, 1, 0}, {0, 0, -1}, {0, 0, 1}, {-1, 0, 0}, {1, 0, 0}};
bool CpPlaceAnchor(BlockSource *r, const vec3_ti &p, bool, vec3_ti &clicked, unsigned char &face) {
    for (auto &d : kDirs) {
        vec3_ti n{p.x + d[0], p.y + d[1], p.z + d[2]};
        Block *b = AcBlockAt(r, n);
        if (AcIsAir(b) || ExIsLiquid(b) || ExIsInteractive(b))
            continue;
        clicked = n;
        face = (unsigned char)d[3];
        return true;
    }
    return false;
}
// Placing predicts the block and spends one item of the held stack, like the client does.
void ExBuildAt(GameMode *, const vec3_ti &clicked, unsigned char face) {
    if (AcBlockIs(AcBlockAt(currentRegion, clicked), "chest")) {
        ++chestOpens;
        chestOpen = true;
        inHudScreen = false;
        return;
    }
    ++placements;
    assert(inventory[selected].count > 0);
    std::string id = inventory[selected].id;
    if (--inventory[selected].count == 0)
        inventory[selected] = {};
    if (!rejectPlacement)
        currentRegion->blocks[{clicked.x + kFaceStep[face][0], clicked.y + kFaceStep[face][1],
                               clicked.z + kFaceStep[face][2]}] = {id};
}
int AcClientSlot(LocalPlayer *) { return selected; }
void AcWriteClientSlot(LocalPlayer *, int n) { selected = n; }
static int equips = 0;
void AcSendMobEquipment(LocalPlayer *, void *, int) { ++equips; }
void AhSwap(LocalPlayer *, void *, int a, int b) {
    ++swaps;
    if (rejectSwaps > 0) {
        --rejectSwaps;
        return;
    }
    std::swap(inventory[a], inventory[b]);
}
void *MockGet(void *, const std::string &collection, int slot) {
    if (collection == "cursor_items")
        return &cursorStack;
    return &chest[slot];
}
// Shift-click: the chest stack goes to the first free inventory slot.
void MockTransfer(void *, int, const std::string &, int slot) {
    ++transfers;
    for (auto &s : inventory)
        if (!s.count) {
            s = chest[slot];
            break;
        }
    chest[slot] = {};
}
template <class F> F OffhandFn(uintptr_t p) {
    return reinterpret_cast<F>(p == 0x5F1FA3C ? reinterpret_cast<uintptr_t>(&MockGet)
                                              : reinterpret_cast<uintptr_t>(&MockTransfer));
}
// Storage and file-picker boundary of the project file.
static std::string g_dir;
std::string GatyoDir() { return g_dir; }
void EnsureGatyoDirs() { mkdir(g_dir.c_str(), 0755); }
std::string readFile(const std::string &path) {
    FILE *f = fopen(path.c_str(), "rb");
    if (!f)
        return "";
    std::string s;
    char buf[4096];
    size_t n;
    while ((n = fread(buf, 1, sizeof(buf), f)) > 0)
        s.append(buf, n);
    fclose(f);
    return s;
}
bool writeFile(const std::string &path, const std::string &data) {
    FILE *f = fopen(path.c_str(), "wb");
    if (!f)
        return false;
    bool ok = fwrite(data.data(), 1, data.size(), f) == data.size();
    return fclose(f) == 0 && ok;
}
bool FileExists(const std::string &path) {
    struct stat st;
    return stat(path.c_str(), &st) == 0;
}
bool ImageFileValid(const std::string &) { return false; }
typedef unsigned char stbi_uc;
int stbi_info_from_memory(const stbi_uc *, int, int *, int *, int *) { return 1; }
enum { FILE_MAPART_PROJECT_EXPORT = 100, FILE_MAPART_PROJECT_IMPORT };
enum { NOTIFY_ON, NOTIFY_ERROR };
static int requests = 0;
void RequestFile(int, bool, const char *, const std::string &, const std::string &) { ++requests; }
std::string FileTempPath(const char *name) { return g_dir + "/.tmp_" + name; }
void Notify(const char *, int) {}
#define __aarch64__ 1
#include "automapart_gatyo.h"
#include "automapart_project_gatyo.h"
#undef __aarch64__

static LocalPlayer player;
static BlockSource region;
static GameMode gm;
static uintptr_t chestController = 0xFEC9E80;
static bool solidAt(int x, int y, int z) { return CpSolid(AcBlockAt(&region, x, y, z)); }
// One game tick: the module, the chest screen (Java closes it when asked), simple walking physics and 50 ms.
static void tick() {
    AmOnTick(&player, &region, &gm);
    if (chestOpen) {
        AmContainerTick(&chestController);
        if (g_amCloseScreen.exchange(false)) {
            chestOpen = false;
            inHudScreen = true;
        }
    }
    float vx = player.velocity.x, vz = player.velocity.z;
    if (vx || vz) {
        float nx = player.position.x + vx, nz = player.position.z + vz;
        int feet = int(std::floor(player.box.lower.y + .1f));
        int cx = int(std::floor(nx)), cz = int(std::floor(nz));
        bool moved = true;
        if (solidAt(cx, feet, cz)) {
            if (player.velocity.y > 0 && !solidAt(cx, feet + 1, cz) && !solidAt(cx, feet + 2, cz))
                ++feet;
            else
                moved = false;
        }
        if (moved) {
            while (feet > -60 && !solidAt(cx, feet - 1, cz))
                --feet;
            float dy = float(feet) - player.box.lower.y;
            player.position = {nx, player.position.y + dy, nz};
            player.box = {{nx - .3f, float(feet), nz - .3f}, {nx + .3f, float(feet) + 1.8f, nz + .3f}};
        }
    }
    player.velocity.y = 0;
    g_amClockOffset += .05;
}
static void ticks(int n) {
    for (int i = 0; i < n && g_am.running; ++i)
        tick();
}
static void place(float x, float z, int feet = 64) {
    player.position = {x, feet + 1.62f, z};
    player.box = {{x - .3f, float(feet), z - .3f}, {x + .3f, feet + 1.8f, z + .3f}};
    player.velocity = {};
}
static void setPlan(int w, int h, uint16_t block = 16) {
    auto plan = std::make_shared<Mapart::Plan>();
    plan->w = w;
    plan->h = h;
    plan->blocks.assign(size_t(w) * h, block);
    plan->counts.assign(Mapart::palette().size(), 0);
    plan->counts[block] = w * h;
    plan->preview.assign(size_t(w) * h * 4, 255);
    plan->original = plan->preview;
    g_am.planHash = Mapart::planHash(plan->blocks, w, h);
    g_am.plan = plan;
    AmResetProgress();
}
static void init() {
    AmResetRuntime(&player);
    for (auto &s : inventory)
        s = {};
    for (auto &s : chest)
        s = {};
    cursorStack = {};
    region.blocks.clear();
    g_am = AmState{};
    g_am.origin[0] = 0;
    g_am.origin[1] = 64;
    g_am.origin[2] = 0;
    setPlan(4, 1);
    g_am.originSet = true;
    g_am.dirty = false;
    g_am.running = true;
    g_am.revision = 1;
    g_am.movement = 0;
    g_am.walk = false;
    g_am.autosave = false;
    g_amRegion = &region;
    g_amPlanRevision = 1;
    g_amLastInventory = AmNow();
    g_amQuiesceUntil = 0;
    placements = swaps = transfers = chestOpens = rejectSwaps = 0;
    rejectPlacement = chestOpen = false;
    inHudScreen = true;
    aims = aimClears = tickAdvances = equips = 0;
    entityInCell = false;
    voidWorld = false;
    player.swings = 0;
    place(.5f, -1.5f);
    selected = 0;
    g_amLog.clear();
    g_amChestUseSeen = false;
    g_am.reopenStudio = false;
    AmOnStart();
}
static size_t artDone() { return g_am.layers[1].doneCount; }
static bool logHas(const std::string &s) {
    for (auto &l : g_amLog)
        if (l.find(s) != std::string::npos)
            return true;
    return false;
}

int main() {
    localPlayer = &player;
    currentRegion = &region;
    {
        const char *tmp = getenv("TMPDIR");
        std::string tmpl = std::string(tmp && *tmp ? tmp : "/tmp") + "/gatyo-mapart-project.XXXXXX";
        std::vector<char> buf(tmpl.begin(), tmpl.end());
        buf.push_back('\0');
        assert(mkdtemp(buf.data()));
        g_dir = buf.data();
    }

    // Everything in reach goes out in one tick (up to the per-tick cap) and is confirmed after half a second.
    init();
    inventory[0] = {"white_concrete", 64};
    tick();
    assert(placements == 4 && g_amPending.size() == 4 && artDone() == 0);
    ticks(10);
    assert(artDone() == 4);
    ticks(40);
    assert(!g_am.running && g_am.phase == AM_DONE && g_am.layers[1].complete);
    // The per-tick cap holds the rest for the next tick.
    init();
    g_am.perTick = 2;
    inventory[0] = {"white_concrete", 64};
    tick();
    assert(placements == 2);
    tick();
    assert(placements == 4);
    // A single block is never spent twice: the second cell waits for more material.
    init();
    inventory[0] = {"white_concrete", 1};
    tick();
    assert(placements == 1);

    // Rejected placements are retried, then left for a retry pass, then reported (no endless loop).
    init();
    rejectPlacement = true;
    inventory[0] = {"white_concrete", 64};
    ticks(800);
    assert(!g_am.running && g_am.message.find("no se pudieron colocar") != std::string::npos);
    assert(placements >= 12 && placements <= 4 * 3 * 2 + 4);

    // A different block in a cell is never overwritten; the rest is built and the cell is reported at the end.
    init();
    inventory[0] = {"white_concrete", 64};
    region.blocks[{1, 64, 0}] = {"diamond_block"};
    ticks(100);
    assert((!g_am.running && placements == 3 && region.blocks[{1, 64, 0}].id == "diamond_block"));
    assert(g_am.message.find("ocupadas") != std::string::npos);
    // Many occupied cells: the origin is probably wrong, so it stops at once.
    init();
    setPlan(8, 8);
    inventory[0] = {"white_concrete", 64};
    for (int x = 0; x < 8; ++x)
        for (int z = 0; z < 8; ++z)
            region.blocks[{x, 64, z}] = {"dirt"};
    place(4.5f, 4.5f, 65);
    tick();
    assert(!g_am.running && placements == 0 && g_am.message.find("origen") != std::string::npos);

    // Material only in the main inventory: brought to a hotbar slot in the background, then placed.
    init();
    inventory[10] = {"white_concrete", 64};
    tick();
    assert(swaps == 1 && g_amSwap.active && placements == 0);
    ticks(3);
    assert(!g_amSwap.active && placements == 4);
    // The reported bug: the swap is not confirmed (server refused it). It is retried instead of pausing.
    init();
    inventory[10] = {"white_concrete", 64};
    rejectSwaps = 2;
    ticks(200);
    assert(swaps == 3 && placements == 4 && logHas("se reintenta"));
    // Four refusals in a row do pause, with a clear message.
    init();
    inventory[10] = {"white_concrete", 64};
    rejectSwaps = 100;
    ticks(400);
    assert(!g_am.running && swaps == 4 && g_am.message.find("hotbar") != std::string::npos);
    // The whole hotbar is filled for the base, so it does not stop for every stack.
    init();
    AmSetBaseMode(true);
    g_am.baseBlock = "cobblestone";
    voidWorld = true;
    region.blocks[{0, 63, -2}] = {"stone"};
    for (int i = 9; i < 25; ++i)
        inventory[i] = {"cobblestone", 64};
    inventory[0] = {"diamond_sword", 1};
    rejectPlacement = true; // keep the base from finishing: only the hotbar is looked at here
    ticks(40);
    int filled = 0;
    for (int s = 0; s < 9; ++s)
        filled += inventory[s].id == "cobblestone";
    assert(filled == 9 && inventory[0].id == "cobblestone");
    // Only the allowed hotbar slots are touched.
    init();
    inventory[10] = {"white_concrete", 64};
    inventory[11] = {"white_concrete", 64};
    g_am.hotbarMask = 1 << 4;
    inventory[0] = {"diamond_sword", 1};
    ticks(10);
    assert(inventory[0].id == "diamond_sword" && inventory[4].id == "white_concrete");

    // Out of material: one trip brings it from the registered chest and the build goes on.
    init();
    g_am.chests[16] = {true, 1, 64, -2};
    region.blocks[{1, 64, -2}] = {"chest"};
    chest[0] = {"black_concrete", 64};
    chest[1] = {"white_concrete", 64};
    tick();
    assert(g_amTrip.active && chestOpens == 1 && !inHudScreen);
    ticks(80);
    assert(transfers == 1 && chest[0].id == "black_concrete" && placements == 4 && !g_amTrip.active);
    assert(!g_am.running && g_am.phase == AM_DONE);
    // One trip refills every material that is short, from every chest that has it.
    init();
    {
        auto plan = std::const_pointer_cast<Mapart::Plan>(g_am.plan);
        plan->blocks = {16, 31, 16, 31};
        g_am.planHash = Mapart::planHash(plan->blocks, 4, 1);
        AmResetProgress();
    }
    g_am.chests[16] = {true, 1, 64, -2};
    g_am.chests[31] = {true, 2, 64, -2};
    region.blocks[{1, 64, -2}] = {"chest"};
    region.blocks[{2, 64, -2}] = {"chest"};
    chest[0] = {"white_concrete", 64};
    chest[1] = {"black_concrete", 64};
    ticks(200);
    assert(g_am.tripTotal == 1 && chestOpens == 2 && placements == 4 && g_am.phase == AM_DONE);
    // Several containers for one material (a chest and a shulker box): the first runs out, the trip goes on to the next.
    init();
    setPlan(20, 10);
    g_am.chests[16] = {true, 1, 64, -2};
    g_am.moreChests[16].push_back({true, 2, 64, -2});
    region.blocks[{1, 64, -2}] = {"chest"};
    region.blocks[{2, 64, -2}] = {"white_shulker_box"};
    chest[0] = {"white_concrete", 64};
    chest[1] = {"white_concrete", 64};
    ticks(40);
    assert(g_am.tripTotal == 1);
    // (the mock chest is shared by both containers: what matters is both were visited and it asked for 4 stacks)
    assert(logHas("viaje a 2 contenedor"));
    assert(AmChestsFor(16).size() == 2);
    assert(AmChestBlock(&region.blocks[{2, 64, -2}]) && !AmChestBlock(&region.blocks[{0, 64, 0}]));
    // Binding a second container keeps the first and the same one twice is not added again.
    init();
    g_am.bind = 16;
    AmBindChest(1, 64, -2);
    g_am.bind = 16;
    AmBindChest(5, 64, 5);
    g_am.bind = 16;
    AmBindChest(5, 64, 5);
    assert(g_am.chests[16].x == 1 && g_am.moreChests[16].size() == 1 && AmChestsFor(16).size() == 2);
    // A chest screen whose close request the Java side swallowed is asked to close again.
    init();
    g_am.chests[16] = {true, 1, 64, -2};
    region.blocks[{1, 64, -2}] = {"chest"};
    chest[1] = {"white_concrete", 64};
    for (int i = 0; i < 30 && !g_amCloseIssued; ++i) {
        AmOnTick(&player, &region, &gm);
        if (chestOpen)
            AmContainerTick(&chestController);
        g_amClockOffset += .05;
    }
    assert(g_amCloseIssued && g_amCloseScreen.exchange(false)); // first request "lost" by the Java poll
    for (int i = 0; i < 30; ++i) {
        AmContainerTick(&chestController);
        g_amClockOffset += .05;
    }
    assert(g_amCloseScreen.load());
    // An empty chest says so.
    init();
    g_am.chests[16] = {true, 1, 64, -2};
    region.blocks[{1, 64, -2}] = {"chest"};
    ticks(200);
    assert(!g_am.running && g_am.message.find("no tiene") != std::string::npos);
    // A full inventory pauses before touching any chest.
    init();
    g_am.chests[16] = {true, 1, 64, -2};
    for (auto &s : inventory)
        s = {"dirt", 64};
    tick();
    assert(!g_am.running && transfers == 0 && chestOpens == 0 && g_am.message.find("lleno") != std::string::npos);
    // No chest and no material: it names what is missing.
    init();
    ticks(60);
    assert(!g_am.running && g_am.message.find("Faltan materiales: white_concrete x4") != std::string::npos);

    // Changing worlds asks to confirm the origin again and keeps the chests (the project is kept).
    init();
    g_am.chests[16] = {true, 1, 64, -2};
    BlockSource other;
    AmOnTick(&player, &other, &gm);
    assert(!g_am.running && !g_am.originSet && g_am.chests[16].set);
    g_amRegion = &region;

    // Path search rejects unsupported ground and lava.
    init();
    region.blocks[{0, 63, 0}] = {"lava"};
    assert((!AmStand(&region, {0, 64, 0})));
    region.blocks[{0, 63, 0}] = {"air"};
    assert((!AmStand(&region, {0, 64, 0})));
    // A* goes around a wall to a chest behind it instead of walking into the wall (the old search went straight).
    init();
    g_am.movement = 1;
    g_am.walk = true;
    for (int x = -10; x <= 10; ++x)
        if (x != 8)
            for (int y = 64; y <= 66; ++y)
                region.blocks[{x, y, 3}] = {"stone"};
    place(.5f, .5f);
    vec3_ti target{0, 64, 6};
    int r = 0;
    for (int i = 0; i < 400 && r != 1 && g_am.running; ++i) {
        r = AmMoveTo(&player, &region, target, AM_GOAL_CHEST, 3.5f, AmNow());
        float vx = player.velocity.x, vz = player.velocity.z;
        player.position.x += vx;
        player.position.z += vz;
        player.box.lower.x += vx;
        player.box.upper.x += vx;
        player.box.lower.z += vz;
        player.box.upper.z += vz;
        assert(!solidAt(int(std::floor(player.position.x)), 64, int(std::floor(player.position.z))));
        g_amClockOffset += .05;
    }
    assert(r == 1 && player.position.z > 3);
    // Over the void with nothing to stand on there is no way: it says so.
    init();
    g_am.movement = 1;
    g_am.walk = true;
    voidWorld = true;
    place(.5f, .5f);
    for (int i = 0; i < 5; ++i)
        r = AmMoveTo(&player, &region, {20, 64, 20}, AM_GOAL_CELL, .7f, AmNow());
    assert(r == -1);

    // Flight ascends before crossing the structure, hovers during waits, and stops on reset.
    init();
    g_am.movement = 2;
    g_am.flySpeed = .4f;
    g_am.cruiseHeight = 2.f;
    g_amProgressAt = 0;
    AmFlyTo(&player, {20, 64, 0});
    assert(g_amFlying && player.velocity.y > 0 && player.velocity.x == 0);
    player.box.lower.y = 66;
    player.position.y = 67.62f;
    AmFlyTo(&player, {20, 64, 0});
    assert(player.velocity.x > 0 && player.velocity.x <= .4f);
    player.box.lower.y = 65;
    AmHover(&player);
    assert(player.velocity.y > 0);
    AmResetRuntime(&player);
    assert(!g_amFlying && player.velocity.y == 0);
    // AirPlace targets the requested cell via the upper face of the cell below it.
    vec3_ti click;
    unsigned char face = 0;
    region.blocks[{0, 63, 0}] = {"air"};
    g_am.placement = 0;
    assert((!AmPlacementAnchor(&region, {0, 64, 0}, click, face)));
    g_am.placement = 1;
    assert((AmPlacementAnchor(&region, {0, 64, 0}, click, face)));
    assert(click.x == 0 && click.y == 63 && click.z == 0 && face == 1);

    // Replaceable plants and snow layers are built over.
    init();
    inventory[0] = {"white_concrete", 64};
    region.blocks[{0, 64, 0}] = {"short_grass"};
    tick();
    assert((placements == 4 && region.blocks[{0, 64, 0}].id == "white_concrete"));
    // Placements announce the hand once per tick, then swing and aim at the last cell; the hand is restored.
    init();
    inventory[3] = {"white_concrete", 64};
    tick();
    assert(placements == 4 && equips == 2 && selected == 0 && player.swings == 1 && aims == 1 && tickAdvances >= 1);
    // Pausing drops the aim so no stale rotation keeps being written into packets.
    int clears = aimClears;
    g_am.running = false;
    tick();
    assert(aimClears > clears);
    // An entity inside the cell: skipped, and retried by the next pass instead of burning attempts.
    init();
    inventory[0] = {"white_concrete", 64};
    entityInCell = true;
    tick();
    assert(g_am.running && placements == 0 && g_am.deferredTotal == 4 && g_amFails.empty());
    entityInCell = false;
    ticks(100);
    assert(placements == 4 && g_am.phase == AM_DONE);
    // Manual movement: everything in reach is built where the player stands; nothing walks.
    init();
    setPlan(16, 16);
    inventory[0] = {"white_concrete", 64};
    inventory[1] = {"white_concrete", 64};
    place(8.5f, 8.5f, 64);
    region.blocks[{8, 63, 8}] = {"stone"};
    ticks(30);
    assert(placements > 20 && player.velocity.x == 0 && player.velocity.z == 0);
    assert(g_am.message.find("Movimiento manual") != std::string::npos || g_am.phase == AM_PLACING);

    // ---- Strip route (walking): a 32x32 art layer on a stone floor, from the nearest corner ----
    init();
    setPlan(32, 32);
    g_am.movement = 1;
    g_am.walk = true;
    for (int i = 0; i < 36; ++i)
        inventory[i] = {"white_concrete", 64};
    place(30.5f, 33.5f); // just south of the south-east corner
    int startTicks = tickAdvances;
    ticks(6000);
    int used = tickAdvances - startTicks;
    for (int x = 0; x < 32; ++x)
        for (int z = 0; z < 32; ++z)
            assert((region.blocks[{x, 64, z}].id == "white_concrete"));
    assert(g_am.phase == AM_DONE && artDone() == 1024 && g_am.layers[1].flipX && g_am.layers[1].flipZ);
    std::cout << "  ruta en franjas 32x32: " << used << " ticks (" << used / 20.0 << " s simulados), "
              << g_am.layers[1].pass + 1 << " pasada(s)\n";
    assert(used < 2600);
    // Resuming walks to where the work is; finished cells are not visited.
    init();
    setPlan(32, 4);
    g_am.movement = 1;
    g_am.walk = true;
    for (int x = 0; x < 28; ++x)
        for (int z = 0; z < 4; ++z)
            region.blocks[{x, 64, z}] = {"white_concrete"};
    inventory[0] = {"white_concrete", 64};
    place(.5f, 5.5f);
    ticks(1500);
    assert(g_am.phase == AM_DONE && placements == 16);

    // Verification finds a block the world took back after it was confirmed, and repairs it.
    init();
    setPlan(8, 8);
    g_am.movement = 1;
    g_am.walk = true;
    for (int i = 0; i < 4; ++i)
        inventory[i] = {"white_concrete", 64};
    place(-1.5f, -1.5f);
    for (int i = 0; i < 4000 && g_am.running && !g_amVerify.active; ++i)
        tick();
    assert(g_amVerify.active && artDone() == 64);
    region.blocks.erase({0, 64, 0});
    ticks(2000);
    assert((g_am.phase == AM_DONE && region.blocks[{0, 64, 0}].id == "white_concrete" && logHas("verificacion: falta")));

    // Origin capture: floor Y comes from the first solid block under the feet, not the AABB value.
    init();
    assert(g_am.originMode == 2); // the grid is the default: the game snaps new maps to it
    g_am.originMode = 0;
    g_am.captureOrigin = true;
    player.box = {{.2f, 63.9999f, -1.8f}, {.8f, 65.7999f, -1.2f}};
    AmCaptureOrigin(&player);
    assert(g_am.originSet && g_am.origin[0] == 0 && g_am.origin[1] == 64 && g_am.origin[2] == -2);
    g_am.originMode = 1;
    g_am.captureOrigin = true;
    AmCaptureOrigin(&player);
    assert(g_am.origin[0] == -64 && g_am.origin[1] == 64 && g_am.origin[2] == -66);
    g_am.originMode = 2;
    g_am.captureOrigin = true;
    AmCaptureOrigin(&player);
    assert(g_am.origin[0] == -64 && g_am.origin[2] == -64);
    // Capturing the same origin again keeps the progress; another origin starts over.
    AmMarkDone(1, 2);
    g_am.captureOrigin = true;
    AmCaptureOrigin(&player);
    assert(g_am.layers[1].doneCount == 1 && g_am.message.find("conserva") != std::string::npos);
    g_am.originMode = 0;
    g_am.captureOrigin = true;
    AmCaptureOrigin(&player);
    assert(g_am.layers[1].doneCount == 0);
    // Mid-air with nothing solid below: the origin is refused instead of guessed.
    init();
    g_am.originSet = false;
    g_am.captureOrigin = true;
    player.box = {{.2f, 300, -1.8f}, {.8f, 301.8f, -1.2f}};
    AmCaptureOrigin(&player);
    assert(!g_am.originSet && !g_am.captureOrigin);
    // The event log is bounded and records pauses.
    init();
    for (int i = 0; i < 100; ++i)
        AmLog("evento " + std::to_string(i));
    assert(g_amLog.size() == 64 && g_amLog.back().find("evento 99") != std::string::npos);
    g_am.running = true;
    AmPause("prueba");
    assert(g_am.phase == AM_PAUSED && g_amLog.back().find("pausa: prueba") != std::string::npos && g_am.saveRequested);

    // ---- Automatic base ----
    auto basePlan = [&](int w, int h) {
        setPlan(w, h);
        AmSetBaseMode(true);
        g_am.baseBlock = "cobblestone";
    };
    // The base goes first (Y-1, chosen block), and the map follows without stopping.
    init();
    basePlan(4, 1);
    for (int x = 0; x < 4; ++x) {
        region.blocks[{x, 63, 0}] = {"air"};
        region.blocks[{x, 62, 0}] = {"stone"};
    }
    inventory[0] = {"cobblestone", 64};
    inventory[1] = {"white_concrete", 64};
    tick();
    assert(g_am.layer == 0 && placements == 4);
    ticks(200);
    assert(!g_am.running && g_am.phase == AM_DONE && g_am.layer == 1);
    for (int x = 0; x < 4; ++x)
        assert((region.blocks[{x, 63, 0}].id == "cobblestone" && region.blocks[{x, 64, 0}].id == "white_concrete"));
    assert(placements == 8);
    // Ground that is already solid is respected: nothing is placed for the base.
    init();
    basePlan(4, 1);
    inventory[1] = {"white_concrete", 64};
    ticks(3);
    assert(g_am.layer == 1);
    ticks(100);
    assert(placements == 4 && g_am.phase == AM_DONE);
    // No ground at all and no AirPlace: it says so instead of looping.
    init();
    basePlan(4, 1);
    g_am.movement = 1;
    g_am.walk = true;
    voidWorld = true;
    inventory[0] = {"cobblestone", 64};
    ticks(400);
    assert(!g_am.running && placements == 0 && g_am.message.find("apoyo") != std::string::npos);
    // AirPlace builds the base out of thin air.
    g_am.placement = 1;
    AmOnStart();
    g_am.running = true;
    AmResetRuntime(&player);
    g_amQuiesceUntil = 0;
    tick();
    assert(placements == 4);
    // Block ids: sanitised, and falling / screen-opening / partial blocks are refused as a floor.
    assert(AmSanitizeId("minecraft:Cobblestone") == "cobblestone");
    assert(AmBaseOk("stone") && AmBaseOk("sandstone") && AmBaseOk("bedrock") && AmBaseOk("glass") &&
           AmBaseOk("white_concrete"));
    for (const char *bad : {"", "sand", "red_sand", "gravel", "white_concrete_powder", "oak_slab", "stone_stairs", "bed",
                            "red_bed", "cobblestone_wall", "chest", "water", "anvil"})
        assert(!AmBaseOk(bad));
    // The base block shares the chest of the map material with the same id, until it gets its own.
    init();
    g_am.baseBlock = "white_concrete";
    g_am.chests[16] = {true, 5, 64, 5};
    assert(AmChestFor(AmBaseMaterial()).set && AmChestFor(AmBaseMaterial()).x == 5);
    g_am.chests[AmBaseMaterial()] = {true, 9, 64, 9};
    assert(AmChestFor(AmBaseMaterial()).x == 9);
    AmSetBaseMode(true);
    assert(g_am.layer == 0);
    AmSetBaseMode(false);
    assert(g_am.layer == 1);
    // A trip for the base brings several stacks in one go and closes.
    init();
    basePlan(4, 1);
    for (int x = 0; x < 4; ++x) {
        region.blocks[{x, 63, 0}] = {"air"};
        region.blocks[{x, 62, 0}] = {"stone"};
    }
    g_am.refillStacks = 2;
    g_am.chests[AmBaseMaterial()] = {true, 1, 64, -2};
    region.blocks[{1, 64, -2}] = {"chest"};
    chest[0] = {"cobblestone", 64};
    chest[1] = {"cobblestone", 64};
    chest[2] = {"cobblestone", 64};
    chest[3] = {"black_concrete", 64};
    inventory[20] = {"white_concrete", 64};
    tick();
    assert(g_amTrip.active && g_amTrip.stops.size() == 1 && g_amTrip.shop[0].want == 1);
    // (4 cells need a single stack: it never takes more than the layer still needs.)
    ticks(30);
    assert(transfers == 1 && chest[1].id == "cobblestone" && chest[3].id == "black_concrete");
    ticks(300);
    assert(g_am.phase == AM_DONE);
    // Inventory counts and the list of what the game reports refresh with the module off and no build running.
    init();
    autoMapart = false;
    g_am.running = false;
    AmSetBaseMode(true);
    g_am.baseBlock = "obsidian";
    inventory[3] = {"obsidian", 40};
    inventory[5] = {"obsidian", 24};
    inventory[7] = {"diamond_sword", 1};
    g_amLastInventory = 0;
    AmOnTick(&player, &region, &gm);
    assert(g_am.inventory[AmBaseMaterial()] == 64);
    // Position for the grid indicator is recorded the same way (module off), and goes stale.
    assert(g_amPosX == .5f && g_amPosZ == -1.5f && AmNow() - g_amPosAt < 1.);
    assert(g_am.invItems.size() == 2 && g_am.invItems[0].first == "diamond_sword" && g_am.invItems[1].first == "obsidian" &&
           g_am.invItems[1].second == 64);
    autoMapart = true;
    // Registering a chest: the touch binds it, logs the touches and asks for the Studio back.
    init();
    g_am.running = false;
    AmSetBaseMode(true);
    g_am.bind = AmBaseMaterial();
    Block grass{"short_grass"}, barrel{"chest"};
    vec3_ti touched{5, 64, 5};
    AmOnUse(&touched, &grass);
    assert(g_am.bind == AmBaseMaterial() && !g_am.chests[AmBaseMaterial()].set);
    assert(g_amLog.back().find("toque en short_grass 5,64,5") != std::string::npos);
    g_amChestUseSeen = false;
    AmOnUse(&touched, &barrel);
    assert(g_am.bind == -1 && g_am.reopenStudio && g_amChestUseSeen && g_am.saveRequested);
    assert(g_am.chests[AmBaseMaterial()].set && g_am.chests[AmBaseMaterial()].x == 5);
    // The hook never reported a chest but the chest screen is open next to the player: take that chest.
    init();
    g_am.running = false;
    g_amChestUseSeen = false;
    g_am.bind = AmBaseMaterial();
    g_amEye = {.5f, 65.62f, -1.5f};
    region.blocks[{1, 64, -2}] = {"chest"};
    region.blocks[{4, 64, -2}] = {"chest"};
    uintptr_t openChest = 0xFEC9E80, inventoryScreen = 0x777;
    AmContainerTick(&inventoryScreen);
    assert(g_am.bind == AmBaseMaterial());
    AmContainerTick(&openChest);
    assert(g_am.bind == -1 && g_am.chests[AmBaseMaterial()].set && g_am.chests[AmBaseMaterial()].x == 1 &&
           g_am.chests[AmBaseMaterial()].z == -2);
    // Once the hook has reported a chest, the screen alone is never enough to bind.
    init();
    g_am.running = false;
    g_amChestUseSeen = true;
    g_amLastTouchAt = -100;
    g_am.bind = AmBaseMaterial();
    region.blocks[{1, 64, -2}] = {"chest"};
    AmContainerTick(&openChest);
    assert(g_am.bind == AmBaseMaterial());
    g_amChestUseSeen = false;

    // ---- Base over the void: grows from the block under the player, like the Platform module ----
    auto voidSetup = [&](float px, float pz, bool block) {
        init();
        voidWorld = true;
        basePlan(16, 16);
        g_am.baseBlock = "obsidian";
        g_am.movement = 1;
        g_am.walk = true;
        for (int i = 0; i < 6; ++i)
            inventory[i] = {"obsidian", 64};
        place(px, pz);
        if (block)
            region.blocks[{int(std::floor(px)), 63, int(std::floor(pz))}] = {"stone"};
    };
    auto baseDone = [&] {
        for (int x = 0; x < 16; ++x)
            for (int z = 0; z < 16; ++z)
                if (!CpSolid(AcBlockAt(&region, x, 63, z)))
                    return false;
        return true;
    };
    auto runBase = [&](int n) {
        for (int i = 0; i < n && g_am.running && g_am.layer == 0; ++i)
            tick();
    };
    // One block under the feet, nothing but void around: the base spreads from it and is walked on.
    voidSetup(5.5f, 5.5f, true);
    runBase(6000);
    assert(g_am.running && g_am.layer == 1 && baseDone());
    for (int x = 0; x < 16; ++x)
        for (int z = 0; z < 16; ++z)
            assert((region.blocks[{x, 63, z}].id == (x == 5 && z == 5 ? "stone" : "obsidian")));
    // Hovering over the void with nothing to lean on: it says what is missing instead of "no safe path".
    voidSetup(12.5f, 12.5f, false);
    runBase(2000);
    assert(!g_am.running && placements == 0 && g_am.message.find("apoyo") != std::string::npos);
    // ... and with AirPlace the base is built out of thin air and walked on.
    voidSetup(12.5f, 12.5f, false);
    g_am.placement = 1;
    runBase(6000);
    assert(g_am.running && g_am.layer == 1 && baseDone());
    voidWorld = false;

    // ---- Project file: everything round-trips (settings, design, progress, chests) ----
    init();
    setPlan(8, 4);
    {
        auto plan = std::const_pointer_cast<Mapart::Plan>(g_am.plan);
        for (size_t i = 0; i < plan->blocks.size(); ++i)
            plan->blocks[i] = uint16_t(i % 5 + 16);
        g_am.planHash = Mapart::planHash(plan->blocks, 8, 4);
        AmResetProgress();
    }
    g_am.origin[0] = -192;
    g_am.origin[1] = 70;
    g_am.origin[2] = 64;
    AmResetProgress();
    AmSetBaseMode(true);
    g_am.baseBlock = "obsidian";
    g_am.layers[0].complete = true;
    AmSelectLayer();
    AmMarkDone(1, 3);
    AmMarkDone(1, 17);
    g_am.layers[1].flipX = true;
    g_am.layers[1].routeSet = true;
    g_am.layers[1].half = 3;
    g_am.reach = 4.5f;
    g_am.perTick = 9;
    g_am.hotbarMask = 0x0F;
    g_am.refillStacks = 12;
    g_am.chests[20] = {true, 10, 64, 12};
    g_am.moreChests[20].push_back({true, 11, 65, 13});
    g_am.chests[AmBaseMaterial()] = {true, -3, 64, 7};
    g_am.imageName = "gato.png";
    g_am.sentTotal = 1234;
    g_am.buildSeconds = 99;
    json saved = AmProjectJson(false);
    std::string text = saved.dump();
    g_am = AmState{};
    AmApplyProject(json::parse(text), false);
    assert(g_am.plan && g_am.plan->w == 8 && g_am.plan->h == 4 && g_am.plan->blocks[7] == 18);
    assert(g_am.origin[0] == -192 && g_am.origin[1] == 70 && g_am.origin[2] == 64 && !g_am.originSet);
    assert(AmProgressMatches() && g_am.layers[1].doneCount == 2 && g_am.layers[1].done[17] && g_am.layers[1].flipX);
    assert(g_am.layers[0].complete && g_am.layer == 1 && g_am.baseMode && g_am.baseBlock == "obsidian");
    assert(g_am.reach == 4.5f && g_am.perTick == 9 && g_am.hotbarMask == 0x0F && g_am.refillStacks == 12);
    assert(g_am.moreChests[20].size() == 1 && g_am.moreChests[20][0].y == 65);
    assert(g_am.chests[20].set && g_am.chests[20].z == 12 && g_am.chests[AmBaseMaterial()].x == -3);
    assert(g_am.imageName == "gato.png" && g_am.sentTotal == 1234 && g_am.buildSeconds == 99);
    assert(AmDoneSteps() == 32 + 2);
    // A damaged design is refused instead of loading garbage.
    json broken = json::parse(text);
    broken["plan"]["hash"] = 12345;
    bool refused = false;
    try {
        AmApplyProject(broken, false);
    } catch (const std::exception &) {
        refused = true;
    }
    assert(refused && g_am.layers[1].doneCount == 2);
    // Version 1 files (settings at the top level, no design) still load.
    json v1 = {{"version", 1}, {"mapsX", 2}, {"mapsZ", 1}, {"origin", {1, 64, 2}}, {"chests", json::array()},
               {"imageName", "viejo.png"}, {"walk", true}, {"budget", 4}, {"hotbar", 8}};
    AmApplyProject(v1, false);
    assert(g_am.options.mapsX == 2 && g_am.origin[2] == 2 && !g_am.plan && g_am.dirty && g_am.budget == 4 &&
           g_am.hotbarMask == 0x1FF);
    // The file on disk: saved, loaded back at "startup", previous copy kept as .bak.
    g_am = AmState{};
    AmApplyProject(json::parse(text), false);
    remove(AmProjectPath().c_str());
    remove((AmProjectPath() + ".bak").c_str());
    assert(AmWriteProject(true) && FileExists(AmProjectPath()));
    assert(AmWriteProject(true) && FileExists(AmProjectPath() + ".bak"));
    g_am = AmState{};
    AmLoadProject(true);
    assert(g_am.plan && g_am.layers[1].doneCount == 2 && g_am.chests[20].set);
    // Export carries the image; import writes it back next to the project.
    writeFile(AmImagePath(), "PNGDATA");
    json exported = AmProjectJson(true);
    assert(Mapart::base64Decode(exported["image"].get<std::string>()) == "PNGDATA");
    remove(AmImagePath().c_str());
    writeFile(FileTempPath("imp.json"), exported.dump());
    AmImportProjectFile(FileTempPath("imp.json"));
    assert(readFile(AmImagePath()) == "PNGDATA" && g_am.layers[1].doneCount == 2);

    std::cout << "AutoMapart runtime: batch placement in reach, per-tick cap, stack accounting, bounded retries, "
                 "occupied cells, hotbar refill with retries and full-hotbar fill, chest trips (multi-material, "
                 "empty, full inventory), world change, A* around walls, Fly, AirPlace, strip route, resume, "
                 "verification repair, origin modes and kept progress, automatic base (order, existing ground, "
                 "void growth, AirPlace, trip), chest registration, project save/load/export/import OK\n";
}
