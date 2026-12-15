#pragma once
#include "iris_model.h"
#include <cstdint>
#include <memory>
#include <string>

// Gato Client 9887d1d (Iris.cpp). This engine never edits the live inventory
// during a burst: giveBack is only the PC algorithm's prediction.
namespace GatyoIris {
struct Settings {
    bool notify = true, autoOpen = true, hideUnknown = true, dropDupes = false;
    bool clipboardNBT = false, debug = false;
    int trigger = 2, amount = 27, maxCycles = 1, cycleDelay = 0;
    void clamp() {
        trigger = std::clamp(trigger, 0, 2); amount = std::clamp(amount, 0, 500);
        maxCycles = std::clamp(maxCycles, 0, 1000); cycleDelay = std::clamp(cycleDelay, 0, 40);
    }
};
enum class State { Acquire, Ready, AwaitResult, Delay, Pending, Limit };
struct Window { uint8_t id = 0xFF, type = 0; bool registered = false; };

// Native supplies owned Stack copies, packet sends and game-thread inventory
// access. Keeping the state machine independent permits real lifecycle tests.
template<class Native> class Session {
    using Stack = typename Native::Stack;
    Native& n;
    Settings& s;
    bool fingerprintClipboard = false, inventorySeen = false, recover = false, openingBlocked = false;
    int waitTicks = 0, openWait = 0, openAttempts = 0, unknownTicks = 0, clipboardKeep = 0;
    std::array<int, 36> original{};
    std::unique_ptr<Stack> fingerprint;
    void message(const std::string& text) { n.message(text, s.notify, s.debug); }
    void pending(const std::string& reason) {
        state = State::Pending; waitTicks = 20;
        if (condition != reason) { condition = reason; message(reason); }
    }
    int count(void* sample) {
        int total = 0;
        for (int i = 0; i < 36; ++i) if (n.same(n.at(i), sample)) total += n.count(n.at(i));
        return total;
    }
    IrisModel::Inventory snapshot(void* sample) {
        IrisModel::Inventory model;
        model.limit = n.maxStack(sample);
        for (int i = 0; i < 36; ++i) {
            void* item = n.at(i);
            model.empty[i] = !n.valid(item);
            if (n.same(item, sample)) model.count[i] = n.count(item);
        }
        return model;
    }
    int selectSource() {
        const int selected = n.selected();
        if (selected < 0 || selected >= 36) return -1;
        void* hand = n.at(selected);
        if (fingerprint) {
            if (n.same(hand, fingerprint->get())) return selected;
            int best = -1, size = 0;
            for (int i = 0; i < 36; ++i) {
                void* item = n.at(i);
                if (n.same(item, fingerprint->get()) && n.count(item) > size) { best = i; size = n.count(item); }
            }
            if (best >= 0) return best;
            if (!n.valid(hand)) return -1;
            fingerprint.reset(); fingerprintClipboard = false;
        }
        return n.valid(hand) ? selected : -1;
    }
    bool park(int slot, Stack& before, Stack& after, Stack& output, int q) {
        return n.send(slot, before.get(), n.count(before.get()) == q ? n.empty() : after.get(),
                      124, 16, n.empty(), output.get(), false);
    }
    int normalBurst() {
        if (fingerprintClipboard) { fingerprint.reset(); fingerprintClipboard = false; clipboardKeep = 0; }
        int preferred = selectSource();
        if (preferred < 0) { pending("Pon el objeto en la mano."); return 0; }
        void* source = n.at(preferred);
        const int requested = s.amount > 0 ? s.amount : n.count(source);
        Stack sample(source);
        if (!fingerprint || !n.same(fingerprint->get(), sample.get())) {
            fingerprint = std::make_unique<Stack>(sample.get()); original = snapshot(sample.get()).count;
        }
        auto model = snapshot(sample.get());
        if (model.capacity() <= 0) { pending("Inventario lleno: deja espacio para la devolucion."); return 0; }
        if (requested > model.capacity()) message("La devolucion estimada supera el espacio libre; pueden caer objetos.");
        baseline = model.total();
        if (s.trigger == 2 && !n.trigger(s.trigger)) { pending("No se pudo enviar el disparo."); return 0; }
        int remaining = requested, sent = 0;
        for (int op = 0; op < 64 && remaining > 0; ++op) {
            int slot = model.source(preferred);
            if (slot < 0) break;
            int q = std::min({remaining, model.count[slot], model.limit});
            Stack before(sample.get()), after(sample.get()), output(sample.get());
            before.count(model.count[slot]); after.count(model.count[slot] - q); output.count(q);
            if (!park(slot, before, after, output, q)) break;
            n.trigger(s.trigger); model.park(slot, q); remaining -= q; sent += q;
        }
        if (!sent) { pending("No se pudo enviar la transaccion de aparcado."); return 0; }
        parked = sent; expected = model.total() - baseline;
        return sent;
    }
    int clipboardBurst() {
        int preferred = selectSource();
        if (preferred < 0) { pending("Pon el objeto origen en la mano."); return 0; }
        Stack source(n.at(preferred)), output(source.get()); output.count(1);
        std::string error;
        if (!n.applyClipboard(output, error)) { pending("NBT: " + error); return 0; }
        bool identical = n.same(source.get(), output.get());
        int initial = count(output.get());
        if (!fingerprintClipboard || !fingerprint || !n.same(fingerprint->get(), output.get())) clipboardKeep = initial;
        fingerprint = std::make_unique<Stack>(output.get()); fingerprintClipboard = true;
        auto model = snapshot(output.get());
        IrisModel::ClipboardCapacity capacity{model.capacity()};
        int remaining = s.amount > 0 ? s.amount : n.count(source.get()), sent = 0;
        for (int step = 0; step < 36 && remaining > 0; ++step) {
            int slot = (preferred + step) % 36;
            void* live = n.at(slot);
            if (!n.same(live, source.get())) continue;
            int q = std::min({remaining, n.count(live), model.limit});
            Stack before(live), after(live), payload(output.get());
            int size = n.count(live);
            after.count(size - q); payload.count(q);
            // In clipboard mode PC sends the initial close only after preparing
            // the first transaction; the native adapter preserves that order.
            if (!n.send(slot, before.get(), size == q ? n.empty() : after.get(), 124, 16,
                        n.empty(), payload.get(), !sent && s.trigger == 2)) break;
            n.trigger(s.trigger); capacity.park(q, identical, size == q, model.limit);
            sent += q; remaining -= q;
        }
        if (!sent) { pending("No se pudo enviar el objeto con NBT del portapapeles."); return 0; }
        baseline = initial + (identical ? 0 : sent);
        expected = std::max(1, capacity.returned - sent); parked = sent;
        if (!identical) clipboardKeep = std::max(clipboardKeep, initial + sent);
        return sent;
    }
    bool moveOrDrop(int from, int to, int quantity) {
        void* src = n.at(from);
        if (!n.valid(src) || quantity <= 0 || quantity > n.count(src)) return false;
        Stack before(src), after(src), payload(src);
        after.count(n.count(src) - quantity); payload.count(quantity);
        void* remainder = n.count(src) == quantity ? n.empty() : after.get();
        if (to < 0) {
            if (!n.send(from, before.get(), remainder, 0xFF, 0, n.empty(), payload.get(), false, true)) return false;
            n.set(from, remainder); dropped += quantity; return true;
        }
        void* dst = n.at(to);
        bool has = n.valid(dst);
        if (has && !n.same(src, dst)) return false;
        int destCount = has ? n.count(dst) : 0;
        if (destCount + quantity > n.maxStack(src)) return false;
        Stack destBefore(has ? dst : n.empty()), destAfter(src); destAfter.count(destCount + quantity);
        if (!n.send(from, before.get(), remainder, 0, to, destBefore.get(), destAfter.get(), false)) return false;
        n.set(from, remainder); n.set(to, destAfter.get()); return true;
    }
    void dropExtras() {
        if (!fingerprint) return;
        if (fingerprintClipboard) {
            int extra = std::max(0, count(fingerprint->get()) - clipboardKeep);
            for (int i = 35; i >= 0 && extra > 0; --i) {
                if (!n.same(n.at(i), fingerprint->get())) continue;
                int q = std::min(extra, n.count(n.at(i)));
                if (moveOrDrop(i, -1, q)) extra -= q;
            }
            return;
        }
        auto counts = snapshot(fingerprint->get()).count;
        for (int to = 0; to < 36; ++to) for (int from = 0; from < 36 && counts[to] < original[to]; ++from) {
            int q = std::min(original[to] - counts[to], counts[from] - original[from]);
            if (q > 0 && from != to && moveOrDrop(from, to, q)) { counts[from] -= q; counts[to] += q; }
        }
        for (int i = 0; i < 36; ++i) if (counts[i] > original[i]) moveOrDrop(i, -1, counts[i] - original[i]);
    }
    void startBurst() {
        if (s.clipboardNBT && !n.clipboardAvailable()) return;
        if (s.dropDupes) dropExtras();
        if ((s.clipboardNBT ? clipboardBurst() : normalBurst()) > 0) {
            state = State::AwaitResult; waitTicks = 60; unknownTicks = 40;
            inventorySeen = false; condition.clear();
        }
    }
    void finishCycle(int delta) {
        ++cycles; int gain = std::max(0, delta); gainTotal += gain;
        if (gain > 0 && gain >= expected) {
            failures = 0; condition.clear(); message("Ciclo " + std::to_string(cycles) + ": ganancia observada +" + std::to_string(gain) + ".");
        } else {
            if (failures++ == 0) message("Ciclo sin ganancia completa (cambio " + std::to_string(delta) + ", esperado " + std::to_string(expected) + ").");
            if (failures >= 3) { message("Tres resultados insuficientes: recuperando ventanas."); recover = true; return; }
        }
        if (s.maxCycles > 0 && cycles >= s.maxCycles) {
            state = State::Limit; message("Limite de ciclos alcanzado. Reinicia Iris o detenlo para cerrar.");
        } else { waitTicks = s.cycleDelay; state = waitTicks > 0 ? State::Delay : State::Ready; }
    }
    void tryOpen() {
        if (!s.autoOpen || openingBlocked) return;
        if (openWait > 0) { --openWait; return; }
        openWait = 20;
        if (!n.findWindow(enchant.registered)) {
            const std::string reason = enchant.registered ? "Acercate a una afiladora (grindstone)." : "Acercate a una mesa de encantamientos.";
            if (condition != reason) { condition = reason; message(reason); }
            return;
        }
        if (++openAttempts > 5) { openingBlocked = true; message("Abre manualmente la encantadora y luego la afiladora."); return; }
        n.openWindow();
    }
    void closeWindows() {
        for (auto w : {enchant, grindstone}) if (w.registered && static_cast<int8_t>(w.id) >= 0) n.close(w.id, w.type);
    }
public:
    bool active = false, nativeReady = false;
    State state = State::Acquire;
    Window enchant, grindstone;
    int cycles = 0, gainTotal = 0, dropped = 0, failures = 0, baseline = 0, parked = 0, expected = 0;
    std::string condition;
    Session(Native& native, Settings& settings) : n(native), s(settings) {}
    bool windowsReady() const { return enchant.registered && grindstone.registered; }
    void resetRuntime() {
        enchant = {}; grindstone = {}; state = State::Acquire;
        waitTicks = openWait = openAttempts = unknownTicks = 0;
        inventorySeen = recover = openingBlocked = fingerprintClipboard = false;
        baseline = parked = expected = clipboardKeep = 0;
        fingerprint.reset(); original.fill(0); condition.clear();
    }
    void start() {
        if (active) stop();
        resetRuntime(); cycles = gainTotal = dropped = failures = 0; s.clamp(); active = true;
        nativeReady = n.ready();
        if (!nativeReady) {
            condition = n.compatibilityError();
            if (condition.empty()) condition = "Iris requiere Bedrock 1.21.111 arm64 y sus hooks compatibles.";
            message(condition); return;
        }
        message("Listo. Pon el objeto en la mano y registra la encantadora y la afiladora.");
    }
    void stop() { if (nativeReady) closeWindows(); resetRuntime(); active = false; }
    void worldLeft() { resetRuntime(); } // never send stale IDs into another connection
    void onOpen(uint8_t id, uint8_t type, bool isGrindstone) {
        if (!active || !nativeReady) return;
        auto& w = isGrindstone ? grindstone : enchant;
        w = {id, type, true}; openAttempts = 0; openWait = 4; openingBlocked = false; condition.clear();
        message(isGrindstone ? "Afiladora registrada." : "Encantadora registrada; cierra su pantalla y abre la afiladora.");
        if (windowsReady() && (state == State::Acquire || state == State::Delay)) state = State::Ready;
    }
    void onClose(uint8_t id) {
        if (id == 0xFF) return;
        bool changed = false;
        for (auto* w : {&enchant, &grindstone}) if (w->registered && w->id == id) { *w = {}; changed = true; }
        if (changed) {
            openWait = 4; openAttempts = 0; openingBlocked = false;
            if (state == State::Ready || state == State::Delay) state = State::Acquire;
        }
    }
    bool suppressClose(uint8_t id) const {
        return active && nativeReady && ((enchant.registered && id == enchant.id) || (grindstone.registered && id == grindstone.id));
    }
    void onInventory(uint8_t id) { if (!id) inventorySeen = true; }
    bool suppressText(const std::string& text) const {
        return active && nativeReady && s.hideUnknown && s.trigger == 0 && unknownTicks > 0 &&
            (text.find("commands.generic.unknown") != std::string::npos || text.find("Unknown command") != std::string::npos);
    }
    void tick() {
        if (!active || !nativeReady || !n.available()) return;
        s.clamp(); if (unknownTicks > 0) --unknownTicks;
        try {
            switch (state) {
            case State::Acquire: if (windowsReady()) { state = State::Ready; startBurst(); } else tryOpen(); break;
            case State::Ready: startBurst(); break;
            case State::AwaitResult: {
                int delta = fingerprint ? count(fingerprint->get()) - baseline : -baseline;
                if (delta >= expected) finishCycle(delta);
                else { if (inventorySeen && waitTicks > 3) waitTicks = 3; if (--waitTicks <= 0) finishCycle(delta); }
                if (!recover && state == State::Ready) startBurst();
                break;
            }
            case State::Delay: if (waitTicks <= 0 || --waitTicks <= 0) startBurst(); break;
            case State::Pending: if (waitTicks > 0) --waitTicks; if (waitTicks <= 0) state = windowsReady() ? State::Ready : State::Acquire; break;
            case State::Limit: if (s.maxCycles <= 0 || cycles < s.maxCycles) state = windowsReady() ? State::Ready : State::Acquire; break;
            }
            if (recover) {
                closeWindows(); enchant = {}; grindstone = {}; recover = false; openingBlocked = false;
                openAttempts = 0; openWait = 4; failures = 0; state = State::Acquire;
            }
        } catch (const std::exception& e) { pending(std::string("Error local: ") + e.what()); }
    }
    std::string status() const {
        const char* names[] = {"Ventanas", "Listo", "Esperando", "Pausa", "Pendiente", "Limite"};
        return std::string(active ? names[int(state)] : "Detenido") + " | " + std::to_string(cycles) + " | +" + std::to_string(gainTotal);
    }
};
}
