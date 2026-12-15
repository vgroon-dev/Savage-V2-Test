#include "iris_core.h"
#include "iris_nbt.h"
#include <cassert>
#include <iostream>
#include <vector>

using GatyoIris::Session;
using GatyoIris::Settings;
using GatyoIris::State;
struct Item { int id = 0, quantity = 0, limit = 64, nbt = 0; };
struct FakeNative {
    struct Stack {
        Item item;
        explicit Stack(void* p) : item(*static_cast<Item*>(p)) {}
        void* get() { return &item; }
        void count(int count) { item.quantity = count; }
    };
    struct Tx { int from, container, slot; Item before, after, destBefore, destAfter; bool drop; };
    std::array<Item,36> items{};
    Item emptyItem;
    int selectedSlot = 0, outputNbt = 1, opened = 0;
    bool compatible = true, connected = true, sendOk = true, found = false, clipboard = true;
    std::vector<Tx> txs;
    std::vector<int> order;
    std::vector<std::pair<int,int>> closes;
    std::vector<std::string> messages;
    void* at(int slot) { return &items[slot]; }
    int count(void* p) { return static_cast<Item*>(p)->quantity; }
    bool valid(void* p) { return p && static_cast<Item*>(p)->id && count(p); }
    bool same(void* a, void* b) { return valid(a) && valid(b) && static_cast<Item*>(a)->id == static_cast<Item*>(b)->id && static_cast<Item*>(a)->nbt == static_cast<Item*>(b)->nbt; }
    int maxStack(void* p) { return static_cast<Item*>(p)->limit; }
    int selected() { return selectedSlot; }
    void* empty() { return &emptyItem; }
    bool available() { return connected; }
    bool ready() { return compatible; }
    std::string compatibilityError() { return "test: ABI incompatible"; }
    void message(const std::string& text, bool, bool) { messages.push_back(text); }
    void close(uint8_t id, uint8_t type) { closes.push_back({id,type}); }
    bool trigger(int mode) { order.push_back(mode); return true; }
    bool findWindow(bool) { return found; }
    void openWindow() { ++opened; }
    bool applyClipboard(Stack& stack, std::string&) { stack.item.nbt = outputNbt; return true; }
    bool clipboardAvailable() { return clipboard; }
    void set(int slot, void* item) { items[slot] = *static_cast<Item*>(item); }
    bool send(int from, void* before, void* after, uint8_t container, int slot, void* db, void* da, bool initialClose, bool drop = false) {
        if (!sendOk) return false;
        if (initialClose) trigger(2);
        order.push_back(9);
        txs.push_back({from,container,slot,*static_cast<Item*>(before),*static_cast<Item*>(after),*static_cast<Item*>(db),*static_cast<Item*>(da),drop});
        return true;
    }
};
struct Fixture {
    FakeNative n; Settings s; Session<FakeNative> run{n,s};
    void windows() { run.onOpen(1,3,false); run.onOpen(2,26,true); }
    void start(int size = 64) { n.items[0] = {1,size,64,0}; run.start(); windows(); run.tick(); }
    void expire() { for (int i = 0; i < 60; ++i) run.tick(); }
};
static void model() {
    for (int original = 1; original <= 64; ++original) for (int q = 1; q <= original; ++q) {
        IrisModel::Inventory inv; inv.empty.fill(true); inv.empty[0] = false; inv.count[0] = original;
        inv.park(0,q); assert(inv.total() == original+q);
        for (int count : inv.count) assert(count >= 0 && count <= 64);
    }
    IrisModel::Inventory full; full.empty.fill(false); full.count.fill(64);
    assert(full.capacity()==0); full.park(0,27); assert(full.total()==2304);
    full.count[4]=5; assert(full.source(4)==4 && full.source(-1)==0);
}
static void lifecycle() {
    Fixture f; f.start();
    assert(f.run.state==State::AwaitResult && f.run.baseline==64 && f.run.expected==27);
    assert(f.n.order==std::vector<int>({2,9,2}));
    assert(f.n.txs.size()==1 && f.n.txs[0].container==124 && f.n.txs[0].slot==16);
    assert(f.n.txs[0].before.quantity==64 && f.n.txs[0].after.quantity==37 && f.n.txs[0].destAfter.quantity==27);
    assert(f.n.items[0].quantity==64); // predictions never create live inventory
    assert(f.run.suppressClose(1) && f.run.suppressClose(2) && !f.run.suppressClose(3) && !f.run.suppressClose(255));
    f.n.items[1] = {1,27,64,0}; f.run.tick();
    assert(f.run.cycles==1 && f.run.gainTotal==27 && f.run.state==State::Limit);
    f.expire(); assert(f.n.txs.size()==1);
    f.run.stop(); assert(f.n.closes.size()==2 && !f.run.active && !f.run.suppressClose(1));
    Fixture small; small.start(10);
    assert(small.n.txs.size()==2 && small.n.txs[0].after.quantity==0);
    assert(small.n.txs[1].before.quantity==20 && small.n.txs[1].after.quantity==3);
    assert(small.n.items[0].quantity==10 && small.run.expected==27);
    Fixture zero; zero.s.amount=0; zero.start(16); assert(zero.run.parked==16 && zero.run.expected==16);
    Fixture noSpace; noSpace.n.items.fill({1,64,64,0}); noSpace.start();
    assert(noSpace.run.state==State::Pending && noSpace.n.txs.empty());
    Fixture wrong; wrong.n.compatible=false; wrong.start(); wrong.expire();
    assert(wrong.n.txs.empty() && !wrong.run.nativeReady);
    Fixture failed; failed.n.sendOk=false; failed.start();
    assert(failed.run.state==State::Pending && failed.run.cycles==0);
}
static void receiveAndRecovery() {
    Fixture f; f.start(); f.run.onInventory(4); f.run.tick(); assert(f.run.cycles==0);
    f.run.onInventory(0); f.run.tick(); f.run.tick(); assert(f.run.cycles==0);
    f.run.tick(); assert(f.run.cycles==1 && f.run.gainTotal==0);
    Fixture retry; retry.s.maxCycles=0; retry.start();
    for (int i=0;i<190 && retry.run.windowsReady();++i) retry.run.tick();
    assert(retry.run.cycles==3 && retry.run.state==State::Acquire && !retry.run.windowsReady());
    assert(retry.n.closes.size()==2);
    Fixture left; left.start(); left.run.worldLeft(); left.expire();
    assert(!left.run.windowsReady() && left.n.closes.empty() && left.n.txs.size()==1);
    Fixture server; server.start(); server.run.onClose(1); server.expire();
    assert(!server.run.enchant.registered);
    Fixture unknown; unknown.s.trigger=0; unknown.start();
    assert(unknown.run.suppressText("commands.generic.unknown") && unknown.run.suppressText("Unknown command /eg"));
    assert(!unknown.run.suppressText("hello") && unknown.n.order==std::vector<int>({9,0}));
    for(int i=0;i<40;++i) unknown.run.tick(); assert(!unknown.run.suppressText("Unknown command"));
    Fixture chat; chat.s.trigger=1; chat.start(); assert(chat.n.order==std::vector<int>({9,1}));
    Fixture open; open.run.start(); open.n.found=true;
    for(int i=0;i<150;++i) open.run.tick(); assert(open.n.opened==5);
    open.run.onOpen(4,3,false); open.run.onOpen(5,26,true); open.n.items[0]={1,1,64,0}; open.run.tick();
    assert(!open.n.txs.empty()); // manual acquisition unblocks exhausted auto open
}
static void clipboardAndDrops() {
    Fixture f; f.s.clipboardNBT=true; f.s.amount=27; f.start(10);
    assert(f.n.txs.size()==1 && f.run.baseline==10 && f.run.expected==10);
    assert(f.n.txs[0].destAfter.nbt==1 && f.n.txs[0].before.nbt==0);
    f.n.items[0]={1,10,64,1}; f.run.onInventory(0); f.run.tick(); f.run.tick(); f.run.tick();
    assert(f.run.gainTotal==0); // conversion alone is not duplication
    Fixture success; success.s.clipboardNBT=true; success.start(10);
    success.n.items[0]={1,20,64,1}; success.run.tick(); assert(success.run.gainTotal==10);
    Fixture waiting; waiting.s.clipboardNBT=true; waiting.n.clipboard=false; waiting.start(10);
    assert(waiting.n.txs.empty()); waiting.n.clipboard=true; waiting.run.tick(); assert(waiting.n.txs.size()==1);
    Fixture drop; drop.s.dropDupes=true; drop.s.maxCycles=2; drop.s.cycleDelay=2; drop.start();
    drop.n.items[1]={1,27,64,0}; drop.run.tick(); assert(drop.n.txs.size()==1); // no immediate end-of-cycle drop
    drop.run.tick(); drop.run.tick(); assert(drop.run.dropped==27 && drop.n.items[1].quantity==0);
    assert(drop.n.txs[1].drop && drop.n.txs[1].destAfter.quantity==27);
    Fixture restore; restore.s.dropDupes=true; restore.s.maxCycles=2; restore.s.cycleDelay=1; restore.start();
    restore.n.items[0].quantity=37; restore.n.items[1]={1,54,64,0}; restore.run.tick(); restore.run.tick();
    assert(restore.n.items[0].quantity==64 && restore.n.items[1].quantity==0 && restore.run.dropped==27);
    Fixture keep; keep.s.clipboardNBT=true; keep.s.dropDupes=true; keep.s.maxCycles=2; keep.s.cycleDelay=1; keep.start(10);
    keep.n.items[0]={1,20,64,1}; keep.run.tick(); keep.run.tick();
    assert(keep.run.dropped==10 && keep.n.items[0].quantity==10); // keep converted baseline, drop only gain
    Fixture identical; identical.s.clipboardNBT=true; identical.n.outputNbt=0; identical.start(10);
    assert(identical.run.baseline==10 && identical.run.expected==10 && identical.n.txs.size()==1);
}
static const GatyoIris::Nbt& child(const GatyoIris::Nbt& tag,const std::string& name) {
    for(size_t i=0;i<tag.keys.size();++i) if(tag.keys[i]==name) return tag.children[i];
    throw std::runtime_error("missing field");
}
static void nbt() {
    using GatyoIris::parseNbt;
    auto tag=parseNbt(R"({"display":{"Name":"Gato"},"Items":[{"Name":"minecraft:stone","Count":64},{"Name":"minecraft:dirt"}],"lvl":4,"f":"2.5f","long":"9L","bytes":"base64:AQID","omit":null,"bool":true})");
    assert(child(child(tag,"display"),"Name").text=="Gato");
    auto& items=child(tag,"Items"); assert(child(items.children[1],"Slot").integer==1);
    assert(child(items.children[0],"Count").type==1 && child(tag,"lvl").type==2);
    assert(child(tag,"f").type==5 && child(tag,"f").number==2.5f && child(tag,"long").type==4);
    assert(child(tag,"bytes").bytes==std::vector<uint8_t>({1,2,3}) && child(tag,"bool").type==1);
    for(auto invalid : {"[]","null",R"({"id":"minecraft:stone"})",R"({"a":[null]})",R"({"a":[1,"a"]})",R"({"a":"base64:?"})",R"({"a":"base64:A"})"}) {
        bool rejected=false; try { parseNbt(invalid); } catch(const std::exception&) { rejected=true; } assert(rejected);
    }
    std::string deep(70,'['); deep+="0"; deep+=std::string(70,']');
    bool rejected=false; try {parseNbt(deep);} catch(const std::exception&) {rejected=true;} assert(rejected);
    auto explicitSlots=parseNbt(R"({"Items":[{"Slot":3},{}]})");
    assert(child(explicitSlots,"Items").children[1].keys.empty());
    assert(child(parseNbt(R"({"Name":"Gato 🐱"})"),"Name").text=="Gato 🐱");
}
int main() { model(); lifecycle(); receiveAndRecovery(); clipboardAndDrops(); nbt(); std::cout << "Iris: model, packet sequence, lifecycle, recovery, observed gains, drops and NBT OK\n"; }
