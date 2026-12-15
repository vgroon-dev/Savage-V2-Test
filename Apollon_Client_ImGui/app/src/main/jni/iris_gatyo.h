#pragma once
#include "iris_core.h"
#include "iris_nbt.h"
#include "iris_bindings.h"
#include "vtable_patch_gatyo.h"

static std::recursive_mutex g_irisMutex;
static std::atomic<int> g_irisAction{0}; // UI -> game: 1 restart, 2 stop, 3 status
static std::atomic<bool> g_irisClipboardRequest{false}, g_irisClipboardWaiting{false};
static std::atomic<bool> g_irisClipboardFresh{false};

#if defined(__aarch64__)
namespace GatyoIris {
static bool abiReady = false;
static unsigned receiveHooks = 0;
static bool sendHooks = false;
static std::string installError;
static thread_local bool ownSend = false;
struct OwnSend { bool old = ownSend; OwnSend() { ownSend = true; } ~OwnSend() { ownSend = old; } };
template<class T> static T fn(uintptr_t address) { return (T)(OffhandBase() + address); }
template<class T> static T& field(void* p, size_t offset) { return *reinterpret_cast<T*>(static_cast<char*>(p) + offset); }
static void destroy(void* p, int slot = 1) { if (p) (*(void (***)(void*))p)[slot](p); }
struct TagDelete { void operator()(void* p) const { destroy(p); } };
using Tag = std::unique_ptr<void, TagDelete>;
static void* allocate(size_t size) {
    void* p = fn<void* (*)(size_t)>(GatyoIrisBindings::Allocate)(size);
    if (!p) throw std::bad_alloc();
    memset(p, 0, size); return p;
}
static Tag buildTag(const Nbt& tree) {
    static const uintptr_t vtables[] = {0,0x10208C10,0x10208F90,0x10208EB0,0x10208DD0,0x10208D60,0,0x10208BA0,0x10209000,0x10208F20,0x10208C80};
    Tag tag(allocate(40));
    field<uintptr_t>(tag.get(), 0) = OffhandBase() + vtables[tree.type];
    if (tree.type == 10) {
        fn<void (*)(void*)>(GatyoIrisBindings::NewCompound)(tag.get());
        for (size_t i = 0; i < tree.children.size(); ++i) {
            auto child = buildTag(tree.children[i]);
            // CompoundTag::put(string by value, Tag&&) moves fields from the
            // tag into its native variant. Its moved-from shell still owns itself.
            fn<void (*)(void*, std::string, void*)>(GatyoIrisBindings::PutTag)(tag.get(), tree.keys[i], child.get());
        }
    } else if (tree.type == 9) {
        fn<void (*)(void*)>(GatyoIrisBindings::NewList)(tag.get());
        for (auto& value : tree.children) {
            auto child = buildTag(value);
            fn<void (*)(void*, Tag)>(GatyoIrisBindings::ListAdd)(tag.get(), std::move(child));
        }
    } else if (tree.type == 8) {
        new (static_cast<char*>(tag.get()) + 8) std::string(tree.text);
    } else if (tree.type == 7) {
        // Native ByteArrayTag stores vector<byte>: begin, end, capacity.
        const size_t size = tree.bytes.size();
        if (size) {
            char* bytes = static_cast<char*>(allocate(size)); memcpy(bytes, tree.bytes.data(), size);
            field<void*>(tag.get(), 8) = bytes; field<void*>(tag.get(), 16) = bytes + size; field<void*>(tag.get(), 24) = bytes + size;
        }
    } else if (tree.type == 5) field<float>(tag.get(), 8) = tree.number;
    else if (tree.type == 4) field<int64_t>(tag.get(), 8) = tree.integer;
    else if (tree.type == 3) field<int32_t>(tag.get(), 8) = int32_t(tree.integer);
    else if (tree.type == 2) field<int16_t>(tag.get(), 8) = int16_t(tree.integer);
    else if (tree.type == 1) field<uint8_t>(tag.get(), 8) = uint8_t(tree.integer);
    return tag;
}
struct Native {
    struct Stack {
        alignas(16) uint8_t bytes[152];
        explicit Stack(void* source) { fn<void (*)(void*, void*)>(GatyoIrisBindings::StackCopy)(bytes, source); }
        ~Stack() { fn<void (*)(void*)>(GatyoIrisBindings::StackDestroy)(bytes); }
        Stack(const Stack&) = delete;
        Stack& operator=(const Stack&) = delete;
        void* get() { return bytes; }
        void count(int count) { field<uint8_t>(bytes, 0x22) = uint8_t(count); }
    };
    LocalPlayer* player = nullptr;
    std::vector<std::string> messages;
    vec3_ti nextWindow{};
    void* container() { return player ? OffhandContainer(player) : nullptr; }
    void* at(int slot) { return OffhandSlotItem(container(), slot); }
    void* empty() { return (void*)(OffhandBase() + GatyoInventory::ItemStackEmpty); }
    bool valid(void* stack) { return stack && AcStackCount(stack) > 0 && CpStackValid(stack); }
    int count(void* stack) { return valid(stack) ? AcStackCount(stack) : 0; }
    int selected() { return AcClientSlot(player); }
    bool same(void* a, void* b) {
        if (!valid(a) || !valid(b)) return false;
        void* ai = field<void*>(a, 8); void* bi = field<void*>(b, 8);
        if (!ai || !bi || *(void**)ai != *(void**)bi || field<int16_t>(a, 0x20) != field<int16_t>(b, 0x20) || field<void*>(a, 0x18) != field<void*>(b, 0x18)) return false;
        void* x = field<void*>(a, 0x10); void* y = field<void*>(b, 0x10);
        return x == y || (x && y && fn<bool (*)(void*, void*)>(GatyoIrisBindings::TagEquals)(x, y));
    }
    int maxStack(void* sample) {
        // The native setter clamps to Item::getMaxStackSize, including custom
        // items and stacks of 1/16. Only an owned copy is changed.
        Stack probe(sample);
        fn<void (*)(void*, uint8_t)>(GatyoIrisBindings::StackSetCount)(probe.get(), 255);
        return std::max(1, int(field<uint8_t>(probe.get(), 0x22)));
    }
    void* sender() {
        if (!CI) return nullptr;
        return (*(void* (***)(void*))CI)[GatyoSend::kClientPacketSender / 8](CI);
    }
    bool ready() { return abiReady && receiveHooks == 63 && sendHooks; }
    std::string compatibilityError() { return installError; }
    bool available() { return player && container() && sender() && !inMenu && !panic; }
    void message(const std::string& text, bool notify, bool debug) {
        if (notify && messages.size() < 64) messages.push_back("Iris: " + text);
        if (debug) __android_log_print(ANDROID_LOG_INFO, "Savage", "Iris: %s", text.c_str());
    }
    void flushMessages() {
        auto pending = std::move(messages); messages.clear();
        for (auto& text : pending) if (player) player->displayClientMessage(text, "");
    }
    bool close(uint8_t id, uint8_t type) {
        void* out = sender(); if (!out) return false;
        NetPacket packet = NetCreate(GatyoIrisBindings::CreateClose); if (!packet) return false;
        field<uint8_t>(packet.get(), 44) = id; field<uint8_t>(packet.get(), 45) = type;
        field<bool>(packet.get(), 46) = false;
        OwnSend own;
        (*(void (***)(void*, void*))out)[3](out, packet.get()); return true;
    }
    bool trigger(int mode) {
        if (mode == 2) return close(0xFF, 0xF7);
        void* out = sender(); if (!out) return false;
        OwnSend own;
        if (mode == 1) return SendChatNow("eg");
        NetPacket packet = NetCreate(GatyoIrisBindings::CreateCommand); if (!packet) return false;
        field<std::string>(packet.get(), 48) = "/eg";
        (*(void (***)(void*, void*))out)[3](out, packet.get()); return true;
    }
    bool send(int from, void* before, void* after, uint8_t destination, int slot, void* destBefore, void* destAfter, bool initialClose, bool drop = false) {
        if (!available() || !ready()) return false;
        struct Action {
            alignas(16) uint8_t bytes[GatyoInventory::kActionSize];
            Action(uint8_t container, int slot, void* from, void* to) { OffhandBuildAction(bytes, container, slot, from, to); }
            ~Action() { fn<void (*)(void*)>(GatyoIrisBindings::DestroyAction)(bytes); }
        } a(0, from, before, after), b(destination, slot, destBefore, destAfter);
        if (drop) { field<int32_t>(b.bytes, 0) = 2; field<uint32_t>(b.bytes, 8) = 1; }
        struct Transaction {
            alignas(16) uint8_t bytes[64]{};
            Transaction() { field<float>(bytes, 32) = 1.f; }
            ~Transaction() { fn<void (*)(void*)>(GatyoIrisBindings::DestroyTransaction)(bytes); }
        } tx;
        auto add = fn<void (*)(void*, void*)>(GatyoIrisBindings::AddAction);
        add(tx.bytes, a.bytes); add(tx.bytes, b.bytes);
        if (irisSettings.debug) __android_log_print(ANDROID_LOG_INFO, "Savage", "Iris tx %d: %d -> %d, destino %u:%d = %d", from, count(before), count(after), unsigned(destination), slot, count(destAfter));
        OwnSend own;
        if (initialClose && !close(0xFF, 0xF7)) return false;
        fn<void (*)(void*, void*)>(GatyoIrisBindings::SendTransaction)(player, tx.bytes);
        return true;
    }
    void set(int slot, void* item) {
        void* inv = container();
        (*(void (***)(void*, int, void*))inv)[13](inv, slot, item);
    }
    bool findWindow(bool grindstone) {
        auto* region = player->getDimensionBlockSource();
        auto* pos = player->getPosition(); if (!region || !pos) return false;
        int cx = int(floorf(pos->x)), cy = int(floorf(pos->y)), cz = int(floorf(pos->z));
        float nearest = 31.f; bool found = false;
        for (int x = -5; x <= 5; ++x) for (int z = -5; z <= 5; ++z) for (int y = -3; y <= 3; ++y) {
            vec3_ti p = {cx + x, cy + y, cz + z};
            const char* name = ExBlockName(region->getBlock(p));
            if (!strstr(name, grindstone ? "grindstone" : "enchant")) continue;
            float dx = p.x - pos->x, dy = p.y - pos->y, dz = p.z - pos->z, distance = dx*dx + dy*dy + dz*dz;
            if (distance < nearest) { nearest = distance; nextWindow = p; found = true; }
        }
        return found;
    }
    void openWindow() {
        if (auto* gm = player->getGameMode()) fn<bool (*)(void*, const vec3_ti&, uint8_t, bool)>(GatyoIrisBindings::BuildBlock)(gm, nextWindow, 1, false);
    }
    bool applyClipboard(Stack& stack, std::string& error) {
        if (g_irisClipboardWaiting.load()) { error = "Esperando lectura del portapapeles de Android."; return false; }
        try {
            std::string text; { std::lock_guard<std::mutex> lock(g_textMutex); text = irisNbtText; }
            g_irisClipboardFresh.store(false);
            auto parsed = parseNbt(text);
            auto tag = buildTag(parsed);
            fn<void (*)(void*, Tag)>(GatyoIrisBindings::StackSetUserData)(stack.get(), std::move(tag));
            return true;
        } catch (const std::exception& e) { error = e.what(); return false; }
    }
    bool clipboardAvailable() {
        if (irisManualNbt || g_irisClipboardFresh.load()) return !g_irisClipboardWaiting.load();
        if (!g_irisClipboardWaiting.exchange(true)) g_irisClipboardRequest.store(true);
        return false;
    }
};
static Native native;
static Session<Native> session(native, irisSettings);
static std::deque<std::string> commands;
static bool localCommand(const std::string& text) {
    if (text != ".iris" && text.rfind(".iris ", 0) != 0) return false;
    if (commands.size() < 32) commands.push_back(text);
    return true;
}
static void printStatus() {
    native.message(session.status() + " | encantadora " + std::to_string(session.enchant.id) + " | afiladora " + std::to_string(session.grindstone.id), true, false);
    native.message("cantidad " + std::to_string(irisSettings.amount) + " | aparcado " + std::to_string(session.parked) + " | base " + std::to_string(session.baseline) + " | esperado " + std::to_string(session.expected) + " | tirados " + std::to_string(session.dropped), true, false);
    native.message(std::string("ABI ") + (abiReady ? "lista" : "incompatible") + " | hooks " + std::to_string(receiveHooks) + "/63 | salida " + (sendHooks ? "lista" : "incompleta"), true, false);
    if (!session.condition.empty()) native.message(session.condition, true, false);
    if (!installError.empty() && installError != session.condition) native.message(installError, true, false);
}
using Send = void (*)(void*, void*);
static Send oldSend = nullptr, oldSendServer = nullptr;
static bool filterSend(void* packet) {
    if (!packet || ownSend || panic) return false;
    uintptr_t vt = *(uintptr_t*)packet - OffhandBase();
    if (vt == 0x1022DE00 && field<uint8_t>(packet, 44) == 1 && localCommand(field<std::string>(packet, 72))) return true;
    return vt == 0x102507C0 && session.suppressClose(field<uint8_t>(packet, 44));
}
static void sendHook(void* out, void* packet) { std::lock_guard<std::recursive_mutex> lock(g_irisMutex); if (!filterSend(packet)) oldSend(out, packet); }
static void sendServerHook(void* out, void* packet) { std::lock_guard<std::recursive_mutex> lock(g_irisMutex); if (!filterSend(packet)) oldSendServer(out, packet); }
struct Receive { uintptr_t vtable; NetHandleFn original = nullptr; };
static Receive receivers[] = {{0x10200AD8}, {0x10200BF8}, {0x10200DA8}, {0x101FD0E8}, {0x10201338}, {0x101FF518}};
static void receiveHook(void* self, void* source, void* callback, void* sharedPacket) {
    uintptr_t vt = *(uintptr_t*)self - OffhandBase() - 16;
    for (size_t i = 0; i < 6; ++i) if (receivers[i].vtable == vt) {
        bool cancel = false;
        {
            std::lock_guard<std::recursive_mutex> lock(g_irisMutex);
            void* packet = sharedPacket ? *(void**)sharedPacket : nullptr;
            if (packet && !panic && session.active && session.nativeReady) {
                if (i == 3 || i == 4) { session.worldLeft(); native.player = nullptr; }
                else if (i == 1) session.onClose(field<uint8_t>(packet, 44));
                else if (i == 2) session.onInventory(field<uint8_t>(packet, 44));
                else if (i == 5) cancel = session.suppressText(field<std::string>(packet, 72));
                else if (i == 0 && native.player) {
                    auto* region = native.player->getDimensionBlockSource();
                    vec3_ti pos = field<vec3_ti>(packet, 52);
                    const char* name = region ? ExBlockName(region->getBlock(pos)) : "";
                    if (strstr(name, "enchant") || strstr(name, "grindstone")) session.onOpen(field<uint8_t>(packet, 48), field<uint8_t>(packet, 49), strstr(name, "grindstone") != nullptr);
                }
            }
        }
        if (!cancel) receivers[i].original(self, source, callback, sharedPacket);
        return;
    }
}
static bool patch(uintptr_t address, void* replacement, void** original) {
    std::string error;
    if (GatyoVtable::replace(OffhandBase() + address, replacement, original, &error)) return true;
    std::ostringstream detail;
    detail << "Hook Iris +0x" << std::hex << address << ": " << error;
    installError = detail.str();
    __android_log_print(ANDROID_LOG_ERROR, "Savage", "%s", installError.c_str());
    return false;
}
}
static bool IrisSending() { return GatyoIris::ownSend; }
static void IrisInstall() {
    using namespace GatyoIris;
    auto fail = [](const char* phase, uintptr_t address) {
        std::ostringstream detail; detail << phase << " +0x" << std::hex << address;
        installError = detail.str();
        __android_log_print(ANDROID_LOG_ERROR, "Savage", "%s", installError.c_str());
    };
    for (auto& check : GatyoIrisBindings::checks) if (memcmp((void*)(OffhandBase() + check.address), check.bytes, 24)) {
        fail("Firma Iris incompatible en", check.address); return;
    }
    // Vtable references are relocated; validate these separately from text bytes.
    const uintptr_t handlers[] = {0x9C63A30,0x9C63B48,0x9C63C38,0x9C54B6C,0x9C646D0};
    for (size_t i = 0; i < 5; ++i) if (*(uintptr_t*)(OffhandBase() + receivers[i].vtable + 32) != OffhandBase() + handlers[i]) {
        fail("Dispatcher Iris incompatible en", receivers[i].vtable + 32); return;
    }
    if (*(uintptr_t*)(OffhandBase() + 0x102079E8 + 24) != OffhandBase() + 0x9C871D4 ||
        *(uintptr_t*)(OffhandBase() + 0x102079E8 + 40) != OffhandBase() + 0x9C874C4) {
        fail("Emisor Iris incompatible en", 0x102079E8); return;
    }
    abiReady = true;
    for (size_t i = 0; i < 6; ++i) if (patch(receivers[i].vtable + 32, (void*)receiveHook, (void**)&receivers[i].original)) receiveHooks |= 1u << i;
    bool a = patch(0x102079E8 + 24, (void*)sendHook, (void**)&oldSend);
    bool b = patch(0x102079E8 + 40, (void*)sendServerHook, (void**)&oldSendServer);
    sendHooks = a && b;
    if (receiveHooks == 63 && sendHooks) installError.clear();
    __android_log_print(ANDROID_LOG_INFO, "Savage", "Iris install: ABI %s, hooks %u/63, send %s", abiReady ? "OK" : "FAIL", receiveHooks, sendHooks ? "OK" : "FAIL");
}
static void IrisWorldLeft() {
    std::lock_guard<std::recursive_mutex> lock(g_irisMutex);
    GatyoIris::session.worldLeft(); GatyoIris::native.player = nullptr;
    GatyoIris::native.messages.clear(); GatyoIris::commands.clear();
    g_irisClipboardFresh.store(false);
}
static void IrisOnTick(LocalPlayer* player) {
    using namespace GatyoIris;
    std::lock_guard<std::recursive_mutex> lock(g_irisMutex);
    native.player = player;
    int action = g_irisAction.exchange(0);
    if (action == 2 || panic) { iris = false; session.stop(); }
    else if (action == 1) { iris = true; session.start(); }
    if (iris != session.active) { if (iris) session.start(); else session.stop(); }
    while (!commands.empty()) {
        std::string command = std::move(commands.front()); commands.pop_front();
        std::istringstream stream(command); std::string name, argument, extra; stream >> name >> argument >> extra;
        if (argument == "status" && extra.empty()) printStatus();
        else if (argument == "stop" && extra.empty()) { iris = false; session.stop(); }
        else if (argument == "help" && extra.empty()) native.message(".iris [0-500] | .iris status | .iris stop", true, false);
        else {
            int amount = 27;
            try {
                size_t used = 0;
                if (!argument.empty()) { amount = std::stoi(argument, &used); if (used != argument.size()) throw std::invalid_argument("cantidad"); }
                if (!extra.empty() || amount < 0 || amount > 500) throw std::invalid_argument("cantidad");
                irisSettings.amount = amount; iris = true; session.start();
            } catch (const std::exception&) { native.message("Uso: .iris [0-500] | status | stop | help", true, false); }
        }
    }
    if (action == 3) printStatus();
    session.tick(); native.flushMessages();
}
#else
static bool IrisSending() { return false; }
static void IrisInstall() {}
static void IrisWorldLeft() {}
static void IrisOnTick(LocalPlayer*) {}
#endif

static void DrawIrisSettings(float width) {
    std::lock_guard<std::recursive_mutex> settingsLock(g_irisMutex);
    ImGui::PushID("iris_settings");
    ImGui::PushItemWidth(width);
    ImGui::TextWrapped("%s", uiLang == 0 ? "Pon el objeto en la mano. Abre la encantadora, cierra su pantalla y abre la afiladora." : "Hold the source item. Open the enchanting table, close its screen, then open the grindstone.");
    auto label = [](const char* es, const char* en) { return uiLang == 0 ? es : en; };
    if (ImGui::Button(label("Iniciar / reiniciar", "Start / restart"), ImVec2(width, 0))) { iris = true; g_irisAction.store(1); }
    if (ImGui::Button(label("Detener y cerrar", "Stop and close"), ImVec2(width, 0))) { iris = false; g_irisAction.store(2); }
    if (ImGui::Button(label("Estado en chat", "Status in chat"), ImVec2(width, 0))) g_irisAction.store(3);
#if defined(__aarch64__)
    { std::lock_guard<std::recursive_mutex> lock(g_irisMutex);
      ImGui::TextWrapped("%s", GatyoIris::session.status().c_str());
      if (!GatyoIris::session.condition.empty()) ImGui::TextWrapped("%s", GatyoIris::session.condition.c_str()); }
#else
    ImGui::TextWrapped("%s", label("Iris requiere Android arm64.", "Iris requires Android arm64."));
#endif
    auto& s = irisSettings;
    ImGui::Combo(label("Disparo", "Trigger"), &s.trigger, uiLang == 0 ? "Comando\0Chat\0Silencioso\0" : "Command\0Chat\0Silent\0");
    ImGui::SliderInt(label("Cantidad (0 = pila)", "Amount (0 = stack)"), &s.amount, 0, 500);
    ImGui::SliderInt(label("Maximo de ciclos (0 = sin limite)", "Max cycles (0 = unlimited)"), &s.maxCycles, 0, 1000);
    ImGui::SliderInt(label("Espera entre ciclos", "Cycle delay"), &s.cycleDelay, 0, 40);
    ImGui::Checkbox(label("Notificar", "Notify"), &s.notify);
    ImGui::Checkbox(label("Abrir automaticamente", "Auto open"), &s.autoOpen);
    ImGui::Checkbox(label("Ocultar comando desconocido", "Hide unknown command"), &s.hideUnknown);
    ImGui::Checkbox(label("Tirar excedentes", "Drop extras"), &s.dropDupes);
    ImGui::Checkbox(label("NBT del portapapeles", "Clipboard NBT"), &s.clipboardNBT);
    if (s.clipboardNBT) {
        ImGui::Checkbox(label("Usar JSON editado", "Use edited JSON"), &irisManualNbt);
        if (ImGui::Button(label("Leer portapapeles", "Read clipboard"), ImVec2(width, 0))) { g_irisClipboardWaiting.store(true); g_irisClipboardRequest.store(true); }
        if (ImGui::Button(label("Editar JSON NBT", "Edit NBT JSON"), ImVec2(width, 0))) { irisManualNbt = true; RequestTextInput("Iris NBT (JSON)", &irisNbtText); }
    }
    ImGui::Checkbox(label("Depuracion", "Debug"), &s.debug);
    ImGui::PopItemWidth(); ImGui::PopID();
}

extern "C" JNIEXPORT jboolean JNICALL Java_com_mojang_minecraftpe_platforms_Platform2_pollIrisClipboard(JNIEnv*, jclass) {
    return g_irisClipboardRequest.exchange(false);
}
extern "C" JNIEXPORT void JNICALL Java_com_mojang_minecraftpe_platforms_Platform2_submitIrisClipboard(JNIEnv* env, jclass, jbyteArray value) {
    std::string text;
    if (value) {
        jsize size = env->GetArrayLength(value);
        if (size <= 4 * 1024 * 1024) {
            text.resize(size);
            env->GetByteArrayRegion(value, 0, size, reinterpret_cast<jbyte*>(text.data()));
        }
    }
    { std::lock_guard<std::mutex> lock(g_textMutex); irisNbtText = std::move(text); }
    g_irisClipboardFresh.store(true); g_irisClipboardWaiting.store(false);
}
