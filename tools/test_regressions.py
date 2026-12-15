#!/usr/bin/env python3
"""Host regressions using production functions with fake game/GL boundaries.
Run: python3 tools/test_regressions.py (clang++ and GLES/EGL headers required).
"""
from pathlib import Path
import re
import os
import struct
import zlib
import subprocess
import tempfile

ROOT = Path(__file__).resolve().parents[1]
JNI = ROOT / 'Apollon_Client_ImGui/app/src/main/jni'


def source(file):
    return (JNI / file).read_text()


def function(file, signature):
    text = source(file)
    start = text.index(signature)
    # Mask literals/comments so braces inside them cannot end the function.
    masked = re.sub(r'//[^\n]*|/\*[\s\S]*?\*/|"(?:\\.|[^"\\])*"|\'(?:\\.|[^\'\\])*\'',
                    lambda m: ' ' * len(m[0]), text)
    body = masked.index('{', start)
    depth = 1
    end = body + 1
    while depth:
        depth += (masked[end] == '{') - (masked[end] == '}')
        end += 1
    return text[start:end] + '\n'


COMMON = r'''
#include <cassert>
#include <algorithm>
#include <chrono>
#include <cmath>
#include <cfloat>
#include <cstdint>
#include <cstring>
#include <deque>
#include <iostream>
#include <map>
#include <mutex>
#include <string>
#include <unordered_map>
#include <vector>
#include "Includes/nlohmann/json.hpp"
template<class T> T ImClamp(T v,T a,T b) { return std::clamp(v,a,b); }
template<class T> T ImMin(T a,T b) { return std::min(a,b); }
template<class T> T ImMax(T a,T b) { return std::max(a,b); }
#define IM_ARRAYSIZE(a) (sizeof(a)/sizeof((a)[0]))
'''


def config_test():
    variables = source('variables.h')
    arrays = variables[variables.index('static const char* const kConfigKeysV4[]'):variables.index('bool loadConfig(')]
    return COMMON + r'''
#include "config_validation_gatyo.h"
using json = nlohmann::json;
json cfg, state, g_defaultCfg;
std::string input, chatClientName;
bool watermark, watermarkFps, watermarkTps, watermarkCoords, damageIndicators, espHealthBar;
int uiBgStyle, uiLayout=0;
float cgBubbleX=-1.0f, cgBubbleY=-1.0f;
float uiLiquidBackgroundOpacity=.88f, uiGlassOpacity=.88f;
std::string readFile(const std::string&) { return input; }
void storeConfig() {
    state["uiLayout"] = uiLayout;
    state["cgBubbleX"] = cgBubbleX; state["cgBubbleY"] = cgBubbleY;
    cfg = state;
}
void applyConfig() {
    if (cfg.contains("uiFavorites")) cfg["uiFavorites"].get<std::vector<std::string>>();
    state.update(cfg);
    if (cfg.contains("uiLayout")) uiLayout = cfg["uiLayout"].get<int>();
    if (cfg.contains("cgBubbleX")) cgBubbleX = cfg["cgBubbleX"].get<float>();
    if (cfg.contains("cgBubbleY")) cgBubbleY = cfg["cgBubbleY"].get<float>();
}
''' + arrays + function('variables.h', 'bool loadConfig(') + r'''
int main() {
    g_defaultCfg = {{"cfgVersion",30},{"offhand",false},{"uiLayout",2},{"uiBgStyle",0},{"cgBubbleX",-1.0},{"cgBubbleY",-1.0},
                   {"gaxFastTurbo",1.0},{"uiFavorites",json::array()},{"cgWindows",json::array({{-1.0,-1.0,false}})}};
    json out;
    for (auto bad : {"[]", "null", "{}", "{\"otherApp\":true}", "{\"cfgVersion\":25}",
                     "{\"offhand\":\"yes\"}", "{\"uiLayout\":1e30}", "{\"offhand\":true,\"uiLayout\":null}"})
        assert(!GatyoConfig::parse(bad,g_defaultCfg,out));
    assert(GatyoConfig::parse("\xef\xbb\xbf{\"offhand\":true}",g_defaultCfg,out));
    state = g_defaultCfg;
    input = R"({"offhand":true,"uiLayout":1,"gaxFastTurbo":2.0})";
    assert(loadConfig("test"));
    assert(state["offhand"] == true && state["uiLayout"] == 2 && state["gaxFastTurbo"] == 2.0);
    input = R"({"cfgVersion":25,"uiLayout":0})";
    assert(loadConfig("test"));
    assert(state["offhand"] == false && state["uiLayout"] == 2 && state["cgBubbleX"] == -1.0); // old configs adopt cards and reset old bubble position
    json previous = state;
    input = R"({"offhand":true,"uiFavorites":[42]})";
    assert(!loadConfig("test"));
    assert(state == previous); // failed conversion rolls back all changes
    uiGlassOpacity=.42f; uiLiquidBackgroundOpacity=.88f;
    input=R"({"cfgVersion":26,"uiLayout":0})";
    assert(loadConfig("test") && uiLiquidBackgroundOpacity==.42f); // v27 inherits the user's old glass opacity
    uiLiquidBackgroundOpacity=.27f;
    input=R"({"cfgVersion":26,"uiLayout":0,"uiLiquidBackgroundOpacity":0.27})";
    assert(loadConfig("test") && uiLiquidBackgroundOpacity==.27f); // explicit new key is retained
    input=R"({"cfgVersion":30,"uiLayout":1,"cgBubbleX":123.0,"cgBubbleY":45.0})";
    assert(loadConfig("test") && state["uiLayout"]==1 && state["cgBubbleX"]==123.0); // newer saved UI choices are respected
    std::cout << "config: validation, migrations, background opacity inheritance, replacement and rollback OK\n";
}
'''


def pop_test():
    pop = source('popcounter_gatyo.h')
    definitions = pop[pop.index('typedef std::chrono'):pop.index('void VisualsOnPop')]
    return COMMON + r'''
struct vec3_t { float x,y,z; };
namespace GatyoPop { constexpr float kTotemSoundRadius=4.0f, kSelfSoundRadius=3.0f; }
''' + definitions.replace('#if defined(__aarch64__)', '#if 1') + r'''
static void PopCounterOnPop(const std::string& name, bool, bool) { ++g_popCounts[name]; }
struct LocalPlayer { vec3_t eye{0,0,0}; vec3_t* getPosition() { return &eye; } };
bool PopTracking() { return true; }
''' + function('popcounter_gatyo.h', 'static void PopCounterOnNetPop(const std::string& name, bool self, bool allowPublic, PopTime at, bool actorEvent) {') + function('popcounter_gatyo.h', 'void PopCounterOnTick(') + r'''
int main() {
    auto t = std::chrono::steady_clock::now();
    using namespace std::chrono;
    PopCounterOnNetPop("enemy",false,true,t,true);
    PopCounterOnNetPop("enemy",false,true,t+milliseconds(20),true);
    assert(g_popCounts["enemy"] == 2); // same-source rapid pops must survive
    PopCounterOnNetPop("enemy",false,true,t+milliseconds(30),false);
    PopCounterOnNetPop("enemy",false,true,t+milliseconds(40),false);
    assert(g_popCounts["enemy"] == 2); // two sound/event pairs, one-to-one
    PopCounterOnNetPop("other",false,true,t,false);
    PopCounterOnNetPop("other",false,true,t+milliseconds(500),true);
    assert(g_popCounts["other"] == 1); // sound first, delayed exact actor
    PopSound s{};
    s.other="enemy"; s.otherDistance=.1f; s.selfDistance=5; s.nextDistance=6;
    assert(PopSoundIsOpponent(s));
    s.selfDistance=.2f; assert(!PopSoundIsOpponent(s)); // own/melee sound is ambiguous
    s.selfDistance=5; s.nextDistance=.3f; assert(!PopSoundIsOpponent(s)); // overlapping enemies
    s.nextDistance=6; s.self=true; assert(!PopSoundIsOpponent(s)); // matched own event
    s.self=false; s.selfDistance=5; s.other="fallback";
    s.at=t-milliseconds(650);
    g_popSounds.push_back(s);
    g_popSelfEvents.push_back(t-milliseconds(650));
    LocalPlayer lp;
    PopCounterOnTick(&lp);
    assert(g_popCounts["fallback"]==1); // another player's ActorEvent never disables sound fallback
    assert(g_popSounds.empty());
    g_popSelfEvents.clear();
    // own sound placed where the server had you (lagging), right next to the rival
    PopSound own{}; own.other="rival"; own.otherDistance=.5f; own.selfDistance=2.5f; own.nextDistance=FLT_MAX;
    own.at=t-milliseconds(650);
    assert(PopSoundIsOpponent(own)); // without your ActorEvent it would look like the rival's
    g_popSounds.push_back(own);
    g_popSelfEvents.push_back(t-milliseconds(640));
    PopCounterOnTick(&lp);
    assert(g_popCounts["rival"]==0); // your ActorEvent claims it
    assert(g_popSounds.empty() && g_popSelfEvents.empty());
    // both pop together: your event takes the sound nearest your trail, the rival keeps his
    PopSound mine=own, theirs=own;
    mine.selfDistance=2.0f; mine.otherDistance=.6f;
    theirs.selfDistance=3.0f; theirs.otherDistance=.1f;
    g_popSounds.push_back(theirs);
    g_popSounds.push_back(mine);
    g_popSelfEvents.push_back(t-milliseconds(640));
    PopCounterOnTick(&lp);
    assert(g_popCounts["rival"]==1);
    assert(g_popSounds.empty() && g_popSelfEvents.empty());
    std::cout << "pops: rapid events, both arrival orders, ambiguity, fallback after exact events, lagging own sound OK\n";
}
'''


def offhand_test():
    text = source('offhand_gatyo.h')
    fields = text[text.index('static int g_offhandDelayTicks'):text.index('// La base')]
    return COMMON + r'''
struct Stack { int item=-1, count=0; };
struct LocalPlayer { int getHealth() { return 1; } };
Stack inventory[36], current;
bool offhand=true, offhandInstantPop=true, panic=false, offhandSmart=false, offhandSurroundOnly=false;
int offhandItem=0, offhandDelay=0, swaps=0;
float offhandSwapShield=20, offhandSwapTotem=10;
bool lastEmpty=false;
void* OffhandContainer(LocalPlayer*) { return inventory; }
void* OffhandSlotItem(void*, int slot) { return &inventory[slot]; }
void* OffhandCurrent(LocalPlayer*) { return &current; }
bool OffhandIs(void* s, int item) { auto p=(Stack*)s; return p && p->item==item && p->count>0; }
int OffhandCount(void* s) { return s ? ((Stack*)s)->count : 0; }
int OffhandFindSlot(void*,int item) { for(int i=0;i<36;++i) if(OffhandIs(&inventory[i],item)) return i; return -1; }
void OffhandSwap(LocalPlayer*,void*,int,bool empty=false) { ++swaps; lastEmpty=empty; }
bool OffhandSurrounded(LocalPlayer*) { return false; }
void OhNoteLegacySend(LocalPlayer*, int, int, bool, const char*) {}
''' + fields + ''.join(function('offhand_gatyo.h', s) for s in (
        'static void OffhandBeginPending(', 'static void OhLegacyReset()',
        'static void OhLegacyOnSelfPop(', 'static void OhLegacyOnNormalTick(')) + r'''
// el motor "Original" (b157) vive con estos nombres desde la build 158
#define OffhandReset OhLegacyReset
#define OffhandOnSelfPop OhLegacyOnSelfPop
#define OffhandOnNormalTick OhLegacyOnNormalTick
int main() {
    LocalPlayer player;
    inventory[0]={0,2}; current={0,1};
    OffhandReset();
    OffhandOnSelfPop(&player);
    assert(swaps==1 && lastEmpty && g_offhandConsumed);
    for(int i=0;i<40;++i) OffhandOnNormalTick(&player);
    assert(swaps==1 && g_offhandConsumed); // ticks alone aren't ACK; old visible totem is stale
    g_offhandSentAt -= std::chrono::seconds(1);
    OffhandOnNormalTick(&player);
    assert(swaps==2 && lastEmpty); // stale old visual cannot suppress retry
    inventory[0].count=1;
    OffhandOnNormalTick(&player);
    assert(!g_offhandConsumed && g_offhandPendingSlot==-1); // partial stack movement confirms
    OffhandOnSelfPop(&player);
    assert(swaps==3);
    inventory[0].count=0;
    OffhandOnSelfPop(&player); // previous refill moved and was consumed before next tick
    assert(g_offhandConsumed);
    OffhandReset(); inventory[0]={1,1}; inventory[1]={0,1}; current={-1,0};
    OffhandBeginPending(inventory,0,1);
    OffhandOnSelfPop(&player); // shield already in flight
    inventory[0].count=0; current={1,1};
    OffhandOnNormalTick(&player);
    assert(g_offhandConsumed && g_offhandPendingItem==0 && !lastEmpty); // swap genuine shield, not a fictitious empty hand
    std::cout << "offhand: ghost visual, lag, stacked items, consecutive pops and shield ACK OK\n";
}
'''



def offhand_engine_test():
    text = source('offhand_engines_gatyo.h')
    head = text[text.index('enum OhEngine'):text.index('static int OhClassify(')]
    structs = text[text.index('// Un refill mandado'):text.index('// Linea de tiempo para los reportes')]
    return COMMON + r"""
#include <cstdarg>
struct Stack { int item=-1, count=0; };
struct LocalPlayer { int getHealth() { return 20; } };
Stack inventory[36], current;
static const int kOffhandSlots = 36;
bool offhand=true, panic=false, offhandSmart=false, offhandSurroundOnly=false, offhandPreferInv=true;
int offhandItem=0, offhandDelay=0, offhandEngine=1, offhandRetryMs=100, offhandMainhand=0;
float offhandSwapShield=20, offhandSwapTotem=10;
int swaps=0, lastSlot=-1; bool lastEmpty=false;
void* OffhandContainer(LocalPlayer*) { return inventory; }
void* OffhandSlotItem(void*, int slot) { return &inventory[slot]; }
void* OffhandCurrent(LocalPlayer*) { return &current; }
bool OffhandIs(void* s, int item) { auto p=(Stack*)s; return p && p->item==item && p->count>0; }
int OffhandCount(void* s) { return s ? ((Stack*)s)->count : 0; }
int OffhandFindSlot(void*,int item) { for(int i=0;i<36;++i) if(OffhandIs(&inventory[i],item)) return i; return -1; }
void OffhandSwap(LocalPlayer*,void*,int slot,bool empty=false) { ++swaps; lastSlot=slot; lastEmpty=empty; }
bool OffhandSurrounded(LocalPlayer*) { return false; }
void OhLegacyOnSelfPop(LocalPlayer*) {}
""" + head + r"""
static int OhClassify(void* s) { auto p=(Stack*)s; if(!p||p->count<=0) return 0; return p->item==0?1:p->item==1?2:3; }
static void OhLog(const char*, ...) {}
""" + structs + ''.join(function('offhand_engines_gatyo.h', sig) for sig in (
        'static double OhTimeoutMs()', 'static int OhServerOffhand(', 'static bool OhSlotInFlight(',
        'static bool OhSlotRecent(', 'static int OhPickSlot(', 'static void OhRecordFlight(', 'static bool OhSend(',
        'static void OhModelTick(', 'static int OhWant(')) + r"""
static void OhHoldStart(LocalPlayer*, void*, const char*) {}
static void OhSnapshot(LocalPlayer*, void*) {}
""" + ''.join(function('offhand_engines_gatyo.h', sig) for sig in (
        'static void OhOnOffhandReport(', 'void OffhandOnSelfPop(', 'static void OhEngineTick(')) + r"""
static void Tick(LocalPlayer* p) { OhModelTick(p, inventory); OhEngineTick(p, inventory); }
int main() {
    LocalPlayer p;
    for (auto& s : inventory) s = {};
    inventory[0]={0,1}; inventory[9]={0,1}; inventory[10]={0,1}; inventory[11]={0,1};
    current={0,1};
    // un pop: sale al momento desde el inventario (no la hotbar), declarando la mano vacia
    OffhandOnSelfPop(&p);
    assert(swaps==1 && lastSlot==9 && lastEmpty);
    for (int i=0;i<5;++i) Tick(&p);
    assert(swaps==1);  // esperando la confirmacion, sin duplicados
    inventory[9]={};   // el servidor lo aplico
    Tick(&p);
    assert(g_oh.flights.empty() && !g_oh.popSinceReport && swaps==1);
    // dos pops seguidos con el slot del primer refill sin actualizar (el agujero de b157)
    OffhandOnSelfPop(&p);
    assert(swaps==2 && lastSlot==10);
    OffhandOnSelfPop(&p);  // el refill 10 entro y se gasto: sale otro ya, de un slot distinto
    assert(swaps==3 && lastSlot==11 && lastEmpty);
    inventory[10]={};     // llega tarde la actualizacion del primero
    Tick(&p);
    assert(swaps==3 && g_oh.flights.size()==1 && g_oh.flights[0].slot==11);
    current={0,1}; OhOnOffhandReport(&p, 0, "test");  // mano2 vieja: totem
    current={}; OhOnOffhandReport(&p, 1, "test");     // y despues vacia: el refill 11 sigue en camino
    assert(swaps==3);
    inventory[11]={}; current={0,1};
    Tick(&p);
    assert(g_oh.flights.empty() && swaps==3);
    // vacio del servidor antes del pop: manda por el vacio y el pop no duplica
    inventory[12]={0,1}; inventory[13]={0,1};
    current={}; OhOnOffhandReport(&p, 1, "test");
    assert(swaps==4 && lastSlot==12 && g_oh.pendingEmpty==1);
    OffhandOnSelfPop(&p);
    assert(swaps==4 && g_oh.flights.size()==1);
    // sin respuesta: se reintenta al vencer, desde otro slot
    g_oh.flights[0].at -= std::chrono::seconds(2);
    Tick(&p);
    assert(swaps==5 && lastSlot==13);
    // Directo: reenvia sin esperar confirmacion
    offhandEngine=2; inventory[14]={0,1};
    g_oh.lastSend -= std::chrono::seconds(1);
    Tick(&p);
    assert(swaps==6);
    Tick(&p);
    assert(swaps==6);  // dentro de los 100 ms
    std::cout << "offhand engines: pop, ACK, double pop with stale slot, empty-before-pop, timeout retry, direct OK\n";
}
"""

def fly_test():
    return COMMON + r'''
struct V { float x,y,z; };
using vec3_t = V;
struct GaxBox { V lower,upper; };
struct BlockSource {} region;
struct LocalPlayer { BlockSource* getDimensionBlockSource() { return &region; } };
GaxBox playerBox{{.2f,.01f,.2f},{.8f,1.81f,.8f}};
float wallX=1, floorY=0, ceilingY=3;
GaxBox* CpAABB(LocalPlayer*) { return &playerBox; }
bool CpBoxFree(BlockSource*, const GaxBox& b) {
    // Wall at x=1, floor at y=0, ceiling at y=3.
    return b.upper.x<=wallX && b.lower.y>=floorY && b.upper.y<=ceilingY;
}
struct FlyInput { bool moving; float dirX,dirZ; bool up,down; };
V position{.5f,1.63f,.5f}, written;
V* FlyStateVector(LocalPlayer*) { return &position; }
void FlySetVelocity(LocalPlayer*,float x,float y,float z) { written={x,y,z}; }
bool g_bypassPhase=false;
std::chrono::steady_clock::time_point g_bypassPhaseStart;
float bfInitialH=2.42f,bfFinalH=2.18f,bfInitialV=1.62f,bfFinalV=1.42f;
float bfInitBypH=1.1585f,bfFinalBypH=1.09f,bfInitBypV=1.086f,bfFinalBypV=1.05f;
float bfGlide=-.1266f,bfReleaseDelay=.09f,bfOnlyShift=3,bfDescentSpeed=4.2997f,bfDescentHorizontal=1.43f;
// This focused unit test covers the speed state machine; world scanning is a separate game boundary.
bool BypassFlyNearBlocks(LocalPlayer*, const vec3_t&) { return false; }
''' + function('cpvp_common_gatyo.h','static void BypassFlyClipVelocity(') + function('fly_gatyo.h','static void TickBypassFly(') + r'''
int main() {
    LocalPlayer player;
    float x=3,y=0,z=0;
    BypassFlyClipVelocity(&player,x,y,z); assert(x>=0 && x<=.2f);
    x=0; y=-4; z=0;
    BypassFlyClipVelocity(&player,x,y,z); assert(y>-.02f);
    x=0; y=4; z=0;
    BypassFlyClipVelocity(&player,x,y,z); assert(y>0 && y<=1.2f);
    x=4; y=0; z=2;
    BypassFlyClipVelocity(&player,x,y,z); assert(x<=.2f && z>1.9f); // slide along wall
    x=NAN; y=0; z=0;
    BypassFlyClipVelocity(&player,x,y,z); assert(x==0);
    x=0; y=0; z=2.42f;
    BypassFlyClipVelocity(&player,x,y,z); assert(z==2.42f); // full configured speed beside wall/above floor
    wallX=3.31f; x=2.42f; y=z=0;
    BypassFlyClipVelocity(&player,x,y,z);
    assert(x>2 && x<2.42f); // obstacle in lookahead: gentle braking before actual impact
    wallX=1;
    FlyInput input{true,0,1,false,false};
    TickBypassFly(&player,input); assert(written.z==bfInitialH);
    input.up=true;
    TickBypassFly(&player,input);
    assert(written.z==bfInitBypH && written.y>.42f && g_bypassPhase); // bypass ascent survives proximity
    wallX=100; floorY=-100; ceilingY=100;
    x=2.42f; y=-4.2997f; z=-1.43f;
    BypassFlyClipVelocity(&player,x,y,z);
    assert(x==2.42f && y==-4.2997f && z==-1.43f); // unchanged speeds with clear path
    position.x=position.z=-.5f;
    playerBox={{-.8f,.01f,-.8f},{-.2f,1.81f,-.2f}}; wallX=0; floorY=0;
    g_bypassPhase=false;
    input.up=false;
    TickBypassFly(&player,input); assert(written.z>2); // same behavior at negative coordinates
    std::cout << "fly: collision braking, anticipatory margin, full parallel/open speeds and bypass ascent OK\n";
}
'''


def queue_test():
    text=source('commands_gatyo.h')
    fields=text[text.index('static std::mutex g_sendMutex'):text.index('// Desde cualquier hilo.')]
    return COMMON + r'''
void* CI=(void*)1;
void* localPlayer=(void*)2;
bool inMenu=false, senderReady=true;
std::vector<std::string> delivered;
bool SendChatNow(const std::string& text) { if (!senderReady) return false; delivered.push_back(text); return true; }
bool RunCommandNow(const std::string& text) { return SendChatNow(text); }
''' + fields + ''.join(function('commands_gatyo.h',f) for f in ('void QueueSend(', 'void ClearSendQueue()', 'void FlushSendQueue()')).replace('#if defined(__aarch64__)','#if 1') + r'''
int main() {
    for(int i=0;i<32;++i) QueueSend(std::to_string(i));
    senderReady=false; FlushSendQueue(); assert(g_sendQueue.size()==32);
    senderReady=true; localPlayer=nullptr; FlushSendQueue(); assert(g_sendQueue.size()==32);
    localPlayer=(void*)2; FlushSendQueue(); assert(g_sendQueue.size()==31);
    FlushSendQueue(); assert(g_sendQueue.size()==31); // rate limit
    for(int i=1;i<32;++i) { g_sendNext={}; FlushSendQueue(); }
    assert(g_sendQueue.empty() && delivered.size()==32);
    for(int i=0;i<32;++i) assert(delivered[i]==std::to_string(i));
    QueueSend("queued"); ClearSendQueue(); assert(g_sendQueue.empty());
    std::cout << "chat: burst queue, unavailable sender/player, pacing and world reset OK\n";
}
'''


def image_test():
    def png(channels,kind):
        def chunk(name,data):
            return struct.pack('>I',len(data))+name+data+struct.pack('>I',zlib.crc32(name+data))
        row=bytes([60,120,180,240][:channels])*3
        return b'\x89PNG\r\n\x1a\n'+chunk(b'IHDR',struct.pack('>IIBBBBB',3,2,8,kind,0,0,0))+chunk(b'IDAT',zlib.compress((b'\0'+row)*2))+chunk(b'IEND',b'')
    fixtures=''
    for i,(channels,kind) in enumerate(((1,0),(2,4),(3,2),(4,6))):
        fixtures+='const unsigned char fixture%d[]={%s};\n'%(i,','.join(map(str,png(channels,kind))))
    return COMMON + r'''
#include <GLES3/gl3.h>
#define STB_IMAGE_IMPLEMENTATION
#include "stb_image.h"
std::map<GLenum,GLint> state;
GLenum error=GL_NO_ERROR, uploadedFormat=0;
bool fail=false;
extern "C" {
void glGetIntegerv(GLenum p,GLint* v) { *v=p==GL_MAX_TEXTURE_SIZE?4096:state[p]; }
void glBindBuffer(GLenum,GLuint p) { state[GL_PIXEL_UNPACK_BUFFER_BINDING]=p; }
void glPixelStorei(GLenum p,GLint v) { state[p]=v; }
void glGenTextures(GLsizei,GLuint* p) { *p=99; }
void glBindTexture(GLenum,GLuint p) { state[GL_TEXTURE_BINDING_2D]=p; }
void glTexParameteri(GLenum,GLenum,GLint) {}
void glDeleteTextures(GLsizei,const GLuint*) {}
GLenum glGetError() { auto e=error; error=GL_NO_ERROR; return e; }
void glTexImage2D(GLenum,GLint,GLint,GLsizei w,GLsizei h,GLint,GLenum format,GLenum,const void* pixels) {
    assert(w==3 && h==2 && pixels && state[GL_PIXEL_UNPACK_BUFFER_BINDING]==0);
    assert(state[GL_UNPACK_ROW_LENGTH]==0 && state[GL_UNPACK_SKIP_ROWS]==0 && state[GL_UNPACK_SKIP_PIXELS]==0);
    uploadedFormat=format;
    if(fail) error=GL_OUT_OF_MEMORY;
}
}
''' + fixtures + function('menu_utils.h','GLuint CreateTextureFromMemoryPNG(') + r'''
int main() {
    state={{GL_TEXTURE_BINDING_2D,12},{GL_UNPACK_ALIGNMENT,8},{GL_UNPACK_ROW_LENGTH,20},
           {GL_UNPACK_SKIP_ROWS,2},{GL_UNPACK_SKIP_PIXELS,3},{GL_PIXEL_UNPACK_BUFFER_BINDING,7}};
    auto before=state;
    const unsigned char* data[]={fixture0,fixture1,fixture2,fixture3};
    int sizes[]={sizeof(fixture0),sizeof(fixture1),sizeof(fixture2),sizeof(fixture3)};
    for(int i=0;i<4;++i) {
        assert(CreateTextureFromMemoryPNG(data[i],sizes[i])!=0);
        assert(uploadedFormat==GL_RGBA && state==before);
    }
    fail=true; assert(CreateTextureFromMemoryPNG(fixture2,sizeof(fixture2))==0); assert(state==before);
    assert(CreateTextureFromMemoryPNG((const unsigned char*)"invalid",7)==0);
    std::cout << "images: grey, grey+alpha, RGB, RGBA, GPU failure and unpack state OK\n";
}
'''


def switch_test():
    return COMMON + r'''
struct LocalPlayer {};
int client=0,server=0, originalGlobal=-1;
void* CI=nullptr;
constexpr int AC_SW_NORMAL=1, kAcHotbarSlots=9;
int AcClientSlot(LocalPlayer*) { return client; }
void AcSlotsBegin(LocalPlayer*) { originalGlobal=client; }
int ExSwitchTo(LocalPlayer*,void*,int,int slot) { client=server=slot; return slot; }
void AcWriteClientSlot(LocalPlayer*,int slot) { client=slot; }
void AcSendMobEquipment(LocalPlayer*,void*,int slot) { server=slot; }
''' + function('plus999aura_gatyo.h','static int AuraSwitchTo(LocalPlayer* lp,') + function('plus999aura_gatyo.h','static void AuraSwitchRestore(LocalPlayer* lp,') + r'''
int main() {
    LocalPlayer lp;
    for (int mode: {1,2}) {
        client=server=0;
        int restore=AuraSwitchTo(&lp,4,mode);
        assert(restore==0 && client==4 && server==4);
        originalGlobal=7; // another module ran before the native attack completed
        AuraSwitchRestore(&lp,restore);
        assert(client==0 && server==0);
        assert(AuraSwitchTo(&lp,0,mode)==-1);
        assert(AuraSwitchTo(&lp,-1,mode)==-1);
    }
    std::cout << "switch: Normal/Silent restore slot zero despite intervening modules OK\n";
}
'''


def sky_test():
    return COMMON + r'''
#include <GLES3/gl3.h>
#include <EGL/egl.h>
#include "glm/glm.hpp"
#include "glm/gtc/type_ptr.hpp"
std::map<GLenum,GLint> state;
std::map<GLenum,bool> enabled;
bool resourcesOK=true, uploaded=true;
GLuint g_sbProgram=99,g_sbVao=77,g_sbTex[6]={1,2,3,4,5,6};
GLint g_sbLocMvp=1,g_sbLocTex=2,g_sbLocFar=3;
GLint g_sbLocTurns=4,g_sbLocBright=5,g_sbLocSat=6;
int sbTopTurns=0,sbBottomTurns=0;
float sbRotation=0.0f,sbBrightness=1.0f,sbSaturation=1.0f;
bool SkyboxDrawsSky() { return true; }
bool SbEnsureResources() { glBindVertexArray(g_sbVao); glBindBuffer(GL_ARRAY_BUFFER,88); return resourcesOK; }
bool SbUpload() { glPixelStorei(GL_UNPACK_ALIGNMENT,4); return uploaded; }
extern "C" {
EGLContext eglGetCurrentContext() { return (EGLContext)1; }
void glGetIntegerv(GLenum p,GLint* v) { *v=state[p]; }
void glGetBooleanv(GLenum p,GLboolean* v) { *v=state[p]; }
void glGetFloatv(GLenum,GLfloat* v) { *v=1; }
GLboolean glIsEnabled(GLenum p) { return enabled[p]; }
void glActiveTexture(GLenum p) { state[GL_ACTIVE_TEXTURE]=p; }
void glBindVertexArray(GLuint p) { state[GL_VERTEX_ARRAY_BINDING]=p; }
void glBindBuffer(GLenum t,GLuint p) { state[t==GL_ARRAY_BUFFER?GL_ARRAY_BUFFER_BINDING:GL_PIXEL_UNPACK_BUFFER_BINDING]=p; }
void glPixelStorei(GLenum p,GLint v) { state[p]=v; }
void glUseProgram(GLuint p) { state[GL_CURRENT_PROGRAM]=p; }
void glBindTexture(GLenum,GLuint p) { state[GL_TEXTURE_BINDING_2D]=p; }
void glBindSampler(GLuint,GLuint p) { state[GL_SAMPLER_BINDING]=p; }
void glDepthFunc(GLenum p) { state[GL_DEPTH_FUNC]=p; }
void glDepthMask(GLboolean p) { state[GL_DEPTH_WRITEMASK]=p; }
void glEnable(GLenum p) { enabled[p]=true; }
void glDisable(GLenum p) { enabled[p]=false; }
void glUniformMatrix4fv(GLint,GLsizei,GLboolean,const GLfloat*) {}
void glUniform1i(GLint,GLint) {}
void glUniform1f(GLint,GLfloat) {}
void glDrawArrays(GLenum,GLint,GLsizei) {}
}
''' + function('ambience_gatyo.h','void SkyboxDrawWorld(const float* proj, const float* view) {') + r'''
int main() {
    state={{GL_CURRENT_PROGRAM,12},{GL_VERTEX_ARRAY_BINDING,13},{GL_ARRAY_BUFFER_BINDING,14},
           {GL_ACTIVE_TEXTURE,GL_TEXTURE0+3},{GL_TEXTURE_BINDING_2D,15},{GL_SAMPLER_BINDING,16},
           {GL_DEPTH_FUNC,GL_LESS},{GL_DEPTH_WRITEMASK,GL_TRUE},{GL_PIXEL_UNPACK_BUFFER_BINDING,17},
           {GL_UNPACK_ALIGNMENT,8},{GL_UNPACK_ROW_LENGTH,100},{GL_UNPACK_SKIP_ROWS,2},{GL_UNPACK_SKIP_PIXELS,3}};
    enabled={{GL_BLEND,true},{GL_CULL_FACE,true},{GL_DEPTH_TEST,false}};
    auto before=state; auto caps=enabled;
    glm::mat4 identity(1);
    for (int scenario=0;scenario<3;++scenario) {
        resourcesOK=scenario!=1; uploaded=scenario!=2;
        SkyboxDrawWorld(glm::value_ptr(identity),glm::value_ptr(identity));
        assert(state==before && enabled==caps);
    }
    std::cout << "skybox: original terrain VAO/VBO, unpack PBO and GL state restored on success/failure OK\n";
}
'''


with tempfile.TemporaryDirectory(prefix='gatyo-regressions-') as directory:
    for name, generate in [('config',config_test),('pops',pop_test),('offhand',offhand_test),('offhand_engines',offhand_engine_test),('fly',fly_test),('switch',switch_test),('chat',queue_test),('images',image_test),('skybox',sky_test)]:
        cpp = Path(directory) / (name+'.cpp')
        binary = Path(directory) / name
        cpp.write_text(generate())
        subprocess.run(['clang++','-std=c++17','-O0','-g','-fsanitize=address,undefined',
                        '-I'+str(JNI),'-I'+str(JNI/'Includes'),str(cpp),'-o',str(binary)],check=True)
        subprocess.run([str(binary)],check=True,env={**os.environ,"ASAN_OPTIONS":"detect_leaks=0"})
