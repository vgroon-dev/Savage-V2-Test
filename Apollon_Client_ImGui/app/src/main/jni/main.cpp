#include <jni.h>
#include <android/native_activity.h>
#include <errno.h>

#include <string.h>
#include <unistd.h>
#include <stdint.h>
#include <iostream>
#include <fstream>
#include <stdio.h>
#include <sstream>
#include <vector>
#include <unordered_set>
#include <random>
#include <algorithm>
#include <ghc/filesystem.hpp>
namespace fs = ghc::filesystem;
#include "glm/glm.hpp"
#include "glm/gtc/matrix_transform.hpp"

#include <signal.h>
#include <pthread.h>
#include <codecvt>
#include <chrono>
#include <queue>
#include <mutex>
#include <atomic>
#include <android/log.h> // GATYO_PROBE

#include "ImGui/imgui_internal.h"
#include "ImGui/imgui.h"
#include "ImGui/backends/imgui_impl_android.h"
#include "ImGui/backends/imgui_impl_opengl3.h"

#include <EGL/egl.h>
#include <GLES3/gl3.h>
#define STB_IMAGE_IMPLEMENTATION
#include "stb_image.h"

#include <android/asset_manager.h>
#include <android/asset_manager_jni.h>

#include <sys/system_properties.h>

#include <string>
#include <cmath>
#include <android/keycodes.h>

//====================================
#include "ImGui/FONTS/DEFAULT.h"
#include "ProductSansRegular.h"
//=====================================
#include <Includes/Utils.h>
#include <Includes/Dobby/dobby.h>
#if defined(__aarch64__)
#include "Arm64/And64InlineHook.hpp"
#else
#include "Substrate/SubstrateHook.h"
#endif
#include "KittyMemory/MemoryPatch.h"
#include "KittyScanner/KittyScanner.hpp"
#include "ENCRYPT/obfuscate.h"
#include "ENCRYPT/oxorany.h"
#include "RGB.h"
#include "Chams.h"
#include "Includes/nlohmann/json.hpp"
#include "Includes/json.h"

typedef uint32_t _DWORD;
typedef uint64_t _QWORD;
#define __int8 char
#define __int16 short
#define __int32 int
#define __int64 long long
#define _BYTE unsigned char


using json = nlohmann::json;
int screenWidth = 0;
int screenHeight = 0;
float scaleGlobal, calcResX;
bool g_Initialized = false;
ImGuiWindow* g_window = NULL;
string GameName = oxorany("com.mojang.minecraftpe");
const char* MineLib = OBFUSCATE("libminecraftpe.so");


struct My_Patches {MemoryPatch
Font0, Font1, Font2, Font3, Font4, Font5, Font6, Font7, Font8, Font9, Font10,
NoHurtCam, NoCamDistortion, NoBoatRotation, NoCamSleep, PlaceCamera,
NoSlowDown,
LavaDrown, WaterDrown,
SlowDownTriggers,
Noclip,
AutoClickMine,
XrayCameraThird,
NoEmoteUseCooldown,
NoBlur1, NoBlur2,
FullBright,
AntiKnockBack,
NativeKeyHandler,
NoCaveVignette
;} hexPatches;


#include "offsets.h"
#include "Vector.h"
#include "hook_classes.h"
#include "variables.h"
#include "liquidglass_gatyo.h"
#include "liquidglass_profiles.h"
#include "theme_gatyo.h"
#include "lang_gatyo.h"
#include "modsettings_gatyo.h"  // tablas de ajustes de los modulos nuevos (despues del registro de modulos)
#include "hook_utils.h"
#include "draw3d_gatyo.h"
#include "menu_utils.h"
#include "render_extras.h"
#include "fly_gatyo.h"
#include "gatoaurax_gatyo.h"
#include "offhand_gatyo.h"
// Suite de cristales: logica compartida y modulos de combate. Los render del
// mundo de chams viven despues de worldrender_gatyo.h.
#include "crystal_common_gatyo.h"
#include "offhand_engines_gatyo.h"  // motores del Offhand y registro de tfails (usa la base de cristales)
#include "autocrystal_gatyo.h"
#include "autocrystalx_gatyo.h"
#include "crystalplacer_gatyo.h"
#include "placement_common_gatyo.h"  // reintentos y cajas que tapan (Platform, AutoTrap, explosivos)
#include "platform_gatyo.h"
// PacketMine, AutoTrap, AutoAnchor, AutoBed y AutoCity: base comun primero, y
// AutoCity al final porque usa el motor de PacketMine y la cama de AutoBed.
#include "explosives_gatyo.h"
#include "cpvp_common_gatyo.h"     // base de la suite cpvp (antes de AnchorAura, que la usa)
#include "packetmine_gatyo.h"
#include "directauras_gatyo.h"     // AnchorAura Directo, AutoSand y AutoAnvil Rival (antes de AnchorAura y AutoAnvil)
#include "autotrap_gatyo.h"
#include "autoanchor_gatyo.h"
#include "autobed_gatyo.h"
#include "autocity_gatyo.h"
#include "counterrotation_gatyo.h"
#include "cpvp_movement_gatyo.h"   // Phase, Clip, Step, ReverseStep, Speed y Velocity
#include "cpvp_combat_gatyo.h"     // Criticals, Hitbox, BlockReach, FastUse, Switcher y EatFix
#include "anticrystal_gatyo.h"     // AntiCrystal (despues de la base cpvp: usa CpOnGround)
#include "cpvp_defense_gatyo.h"    // FeetTrap, SelfTrap, AutoHoleFill y CrystalHelper
#include "cpvp_utility_gatyo.h"    // AutoAnvil, AutoObsidian y BasePlace
#include "cpvp_piston_gatyo.h"     // PistonAuraBlock y PistonCrystal
#include "plus999aura_gatyo.h"   // +999 Aura y el arma/clima que tambien usa GatoAuraX
#include "gaxmind_gatyo.h"       // la Mente de GatoAuraX (usa la base cpvp y Speed)
#include "cpvp_auras_gatyo.h"      // KillAura+ y CrystalAura (usan el arma de +999 y la base cpvp)
#include "autohotbar_gatyo.h"
#include "automapart_gatyo.h"
#include "viewmodel_gatyo.h"     // ViewModel y SwingSpeed
#include "telemetry_gatyo.h"     // crash reports y rendimiento (antes de NormalTick y del hook de eglSwapBuffers)


extern "C" {
    JNIEXPORT void JNICALL Java_com_mojang_minecraftpe_platforms_Platform2_init(JNIEnv* env, jclass cls);
    JNIEXPORT void JNICALL Java_com_mojang_minecraftpe_platforms_Platform2_resize(JNIEnv* env, jobject obj, jint width, jint height);
    JNIEXPORT void JNICALL Java_com_mojang_minecraftpe_platforms_Platform2_step(JNIEnv* env, jobject obj);
    JNIEXPORT void JNICALL Java_com_mojang_minecraftpe_platforms_Platform2_imgui_Shutdown(JNIEnv* env, jobject obj);
    JNIEXPORT void JNICALL Java_com_mojang_minecraftpe_platforms_Platform2_MotionEventClick(JNIEnv* env, jobject obj,jboolean down,jfloat PosX,jfloat PosY);
    JNIEXPORT jstring JNICALL Java_com_mojang_minecraftpe_platforms_Platform2_getWindowRect(JNIEnv *env, jobject thiz);
};

JNIEXPORT void JNICALL
Java_com_mojang_minecraftpe_platforms_Platform2_init(JNIEnv* env, jclass cls) {
	static EGLContext overlayContext = EGL_NO_CONTEXT;
	EGLContext current = eglGetCurrentContext();
	if (g_Initialized && current != overlayContext) {
		ImGui_ImplOpenGL3_Shutdown();
		ImGui_ImplOpenGL3_Init(oxorany("#version 100"));
	}
	overlayContext = current;

    //SetUpImGuiContext
    if(!g_Initialized) {
    IMGUI_CHECKVERSION();
    ImGui::CreateContext();
    ImGuiIO& io = ImGui::GetIO();
	
    //Set ImGui Style
    ImGui::StyleColorsDark();
	GatyoInitStyle();
	// en tactil, arrastrar sobre el contenido desplaza; la ventana solo se
	// mueve desde la barra de titulo
	io.ConfigWindowsMoveFromTitleBarOnly = true;
	// doble toque (teclado de los sliders): un dedo real nunca cae dos veces
	// en el mismo pixel, el margen de ImGui (6 px) es para el mouse
	io.MouseDoubleClickMaxDist = 40.0f;
	io.MouseDoubleClickTime = 0.35f;
 
    // Setup Platform/Renderer backends
    ImGui_ImplOpenGL3_Init(oxorany("#version 100"));

    ImFontConfig CustomFont;
    CustomFont.FontDataOwnedByAtlas = false;

	static const ImWchar ranges[] = {
        0x0020, 0x00FF, // Basic Latin + Latin Supplement
        0x0100, 0x024F, // Extended Latin
        0x0250, 0x02FF, // IPA Extensions + Spacing Modifiers (small caps: ʜ ɪ ʟ ɴ ʀ ʏ)
        0x1D00, 0x1DBF, // Phonetic Extensions (small caps: ᴀ ᴄ ᴅ ᴇ ᴍ ᴏ ᴛ ᴜ)
        0xA720, 0xA7FF, // Latin Extended-D (ꜰ ꜱ)
        0x0370, 0x03FF, // Greek
        0x0400, 0x04FF, // Cyrillic
        0x0500, 0x052F, // Cyrillic Supplement
        0x2000, 0x206F, // General Punctuation
        0x2070, 0x209F, // Superscripts and Subscripts
        0x20A0, 0x20CF, // Currency Symbols
        0x2100, 0x214F, // Letterlike Symbols
        0x2150, 0x218F, // Number Forms
        0x2190, 0x21FF, // Arrows
        0x2200, 0x22FF, // Mathematical Operators
        0x2300, 0x23FF, // Miscellaneous Technical
        0x2400, 0x243F, // Control Pictures
        0x2440, 0x245F, // Optical Character Recognition
        0x2460, 0x24FF, // Enclosed Alphanumerics
        0x2500, 0x257F, // Box Drawing
        0x2580, 0x259F, // Block Elements
        0x25A0, 0x25FF, // Geometric Shapes
        0x2600, 0x26FF, // Miscellaneous Symbols
        0x2700, 0x27BF, // Dingbats
        0x3000, 0x303F, // CJK Symbols and Punctuation
        0x3040, 0x309F, // Hiragana
        0x30A0, 0x30FF, // Katakana
        0x4E00, 0x9FFF, // CJK Unified Ideographs
        0xFF00, 0xFFEF, // Halfwidth and Fullwidth Forms
        0,
    };

    // Product Sans es la fuente del menu; la fuente anterior se mezcla debajo
    // solo para los glifos que le faltan (cirilico, simbolos de nombres, etc.).
    io.Fonts->AddFontFromMemoryTTF(ProductSansRegular, sizeof(ProductSansRegular), 30.f, &CustomFont, ranges);
    ImFontConfig fallbackFont;
    fallbackFont.FontDataOwnedByAtlas = false;
    fallbackFont.MergeMode = true;
    io.Fonts->AddFontFromMemoryTTF(const_cast<std::uint8_t*>(Custom3), sizeof(Custom3), 30.f, &fallbackFont, ranges);

	static bool loadedCfg = false;
     if (!loadedCfg){
         captureDefaultConfig();
         std::string cfgPath = oxorany("/data/data/") + GameName + oxorany("/xal/config.json");
         // copia de la ultima config buena; si la principal no se puede leer
         // se carga la copia en vez de arrancar (y guardar) con los valores por defecto
         std::string raw = readFile(cfgPath);
         if (json::accept(raw)) {
             writeFile(cfgPath + ".bak", raw);
             loadConfig(cfgPath);
         } else {
             loadConfig(cfgPath + ".bak");
         }
         // el Discord se presenta una vez aunque la presentacion estuviera oculta
         readMe = uiSkipIntro && uiDiscordShown;
         uiDiscordShown = true;
         loadedCfg = true;
     }
	g_Initialized = true;
	}
    return;
}

JNIEXPORT void JNICALL
Java_com_mojang_minecraftpe_platforms_Platform2_resize(JNIEnv* env, jobject obj, jint width, jint height) {
	if (g_Initialized) {
    screenWidth = (int) width;
    screenHeight = (int) height;
    ImGuiIO &io = ImGui::GetIO();
    io.IniFilename = NULL;
    io.DisplaySize = ImVec2((float)screenWidth, (float)screenHeight);
	static bool isLoaded = false;
	if (!isLoaded) {
		ImGuiStyle& style = ImGui::GetStyle();
	    scaleGlobal = calculateResolutionScale(screenWidth, screenHeight, 2480, 1116);
		calcResX = calculateResolutionX(screenWidth, 2480);
	    style.ScaleAllSizes(scaleGlobal * 3.5);
        io.FontGlobalScale = scaleGlobal;
		GatyoCaptureBaseStyle();
		isLoaded = true;
	}
	}
	return;
}

void Patches() {
    if (inMenu) {
        hexPatches.NoHurtCam.Restore();
        hexPatches.NoCamDistortion.Restore();
        hexPatches.NoBoatRotation.Restore();
        hexPatches.NoCamSleep.Restore();
        hexPatches.PlaceCamera.Restore();
        hexPatches.SlowDownTriggers.Restore();
        hexPatches.XrayCameraThird.Restore();
    } else {
        if (noHurtCam && !panic) {
            hexPatches.NoHurtCam.Modify();
        } else {
            hexPatches.NoHurtCam.Restore();
        }
        if (noCamDist && !panic) {
            hexPatches.NoCamDistortion.Modify();
        } else {
            hexPatches.NoCamDistortion.Restore();
        }
        if (noBoatRotation && !panic) {
            hexPatches.NoBoatRotation.Modify();
        } else {
            hexPatches.NoBoatRotation.Restore();
        }
        if (noCamSleep && !panic) {
            hexPatches.NoCamSleep.Modify();
        } else {
            hexPatches.NoCamSleep.Restore();
        }
        if (placeCam && !panic) {
            hexPatches.PlaceCamera.Modify();
        } else {
            hexPatches.PlaceCamera.Restore();
        }
        if (offSlowdownTrigger && !isLANGame && !panic) {
            hexPatches.SlowDownTriggers.Modify();
        } else {
            hexPatches.SlowDownTriggers.Restore();
        }
        if (xrayCam && !panic) {
            hexPatches.XrayCameraThird.Modify();
        } else {
            hexPatches.XrayCameraThird.Restore();
        }
#if !defined(__aarch64__)
		// en arm64 Velocity engancha esa misma direccion (Actor::lerpMotion)
		if (antiKnockback && !isLANGame && !panic) {
			hexPatches.AntiKnockBack.Modify();
		} else {
			hexPatches.AntiKnockBack.Restore();
		}
#endif
	}
    
    if (fontSize == 0 && !panic) {
        hexPatches.Font0.Modify();
    }
    if (fontSize == 1 && !panic) {
        hexPatches.Font1.Modify();
    }
    if (fontSize == 2 && !panic) {
        hexPatches.Font2.Modify();
    }
    if (fontSize == 3 && !panic) {
        hexPatches.Font3.Modify();
    }
    if (fontSize == 4 && !panic) {
        hexPatches.Font4.Modify();
    }
    if (fontSize == 5 && !panic) {
        hexPatches.Font5.Modify();
    }
    if (fontSize == 6 && !panic) {
        hexPatches.Font6.Modify();
    }
    if (fontSize == 7 && !panic) {
        hexPatches.Font7.Modify();
    }
    if (fontSize == 8 && !panic) {
        hexPatches.Font8.Modify();
    }
    if (fontSize == 9 && !panic) {
        hexPatches.Font9.Modify();
    }
    if (fontSize == 10 && !panic) {
        hexPatches.Font10.Modify();
    }
    
    if (noSlowDown && !isLANGame && !panic) {
        hexPatches.NoSlowDown.Modify();
    } else {
        hexPatches.NoSlowDown.Restore();
    }
    
    if (offDrown && !panic) {
        hexPatches.LavaDrown.Modify();
        hexPatches.WaterDrown.Modify();
    } else {
        hexPatches.LavaDrown.Restore();
        hexPatches.WaterDrown.Restore();
    }
    
    if (noclip && !isLANGame && !panic) {
        hexPatches.Noclip.Modify();
    } else {
        hexPatches.Noclip.Restore();
    }
    
#if !defined(__aarch64__)
    // En arm64 esa misma direccion (GameMode::stopDestroyBlock) la engancha
    // GameMode_stopDestroy, que tambien resuelve el AutoClickMine: un parche RET
    // encima del gancho lo pisaria al restaurarse.
    if (clickAutoMine && !panic) {
        hexPatches.AutoClickMine.Modify();
    } else {
        hexPatches.AutoClickMine.Restore();
    }
#endif
	
	if (noEmoteCooldown && !panic) {
		hexPatches.NoEmoteUseCooldown.Modify();
	} else {
		hexPatches.NoEmoteUseCooldown.Restore();
	}
	
	if (noBlur && !panic) {
		hexPatches.NoBlur1.Modify();
		hexPatches.NoBlur2.Modify();
	} else {
		hexPatches.NoBlur1.Restore();
		hexPatches.NoBlur2.Restore();
	}
	if (!panic) {
		if (xrayDefault || fullBright) {
			hexPatches.FullBright.Modify();
	    } else {
		    hexPatches.FullBright.Restore();
		}
	} else hexPatches.FullBright.Restore();
	
	if (noCaveVignette && !panic) {
		hexPatches.NoCaveVignette.Modify();
	} else {
		hexPatches.NoCaveVignette.Restore();
	}
}

#include "backgrounds_gatyo.h"
#include "videobg_gatyo.h"      // video de fondo del menu (antes de gatyo_ui.h, que lo dibuja)
#include "gatyo_ui.h"
#include "automapart_ui_gatyo.h"
#include "automapart_studio_gatyo.h"
#include "commands_gatyo.h"
static bool IrisSending();
#include "chat_gatyo.h"         // usa DrawTextList (commands_gatyo.h)
#include "popcounter_gatyo.h"
#include "timer_gatyo.h"
#include "welcomer_gatyo.h"     // usa QueueSend y DrawTextList (commands_gatyo.h)
#include "visuals_gatyo.h"
#include "worldesp_gatyo.h"
#include "norender_gatyo.h"
#include "netinject_gatyo.h"
#include "fakeplayer_gatyo.h"
#include "nametags_gatyo.h"      // necesita kNpcGear del jugador falso
#include "shulkerpreview_gatyo.h" // usa los iconos y NtDrawItem de las Nametags
#include "iris_gatyo.h"
#include "hudextra_gatyo.h"      // efectos y armadura: usa NtDrawItem y el NBT de shulkerpreview
#include "worldrender_gatyo.h"
#include "crystalchams_gatyo.h"  // necesita CrystalChamsWorldActive + g_worldShared
#include "charms_gatyo.h"        // dibuja en el pase de los cristales (worldrender_gatyo.h)
#include "ambience_gatyo.h"      // Ambience y Skybox (uniforms GL, lightmap y el cielo en el pase del mundo)
#include "vfx_gatyo.h"           // GlintColor (usa AmPatchIn), TargetRing, GroundRings y OffscreenArrows
#include "shaders_gatyo.h"       // Shaders de Miu: mascara de jugadores y cristales (hooks de Chams.h y worldrender)
#include "screenbuttons_gatyo.h"
#include "panelanim_gatyo.h"     // animaciones de abrir y cerrar el panel (usa gatyo_ui.h; la usan clickgui y menu)
#include "clickgui_gatyo.h"
#include "modsettings_ui_gatyo.h"  // dibujo de las tablas de ajustes (panel y ClickGUI)
#include "cardgui_gatyo.h"         // modo Tarjetas del menu (usa el ClickGUI; DrawPanelPage esta en menu.h)
#include "menu.h"

// Guarda la config como mucho una vez por segundo y solo si cambio.
static void AutoSaveConfig() {
    static double lastSave = -10.0;
    static std::string lastDump;
    double now = ImGui::GetTime();
    if (now - lastSave < 1.0) return;
    lastSave = now;
    storeConfig();
    std::string dump = cfg.dump();
    if (dump == lastDump) return;
    writeFile(oxorany("/data/data/") + GameName + oxorany("/xal/config.json"), dump);
    lastDump = dump;
}

// Toques que llegan desde el hilo de UI de Android. Se encolan y se entregan a
// ImGui al empezar cada frame, en orden: un toque rapido (bajar y subir entre
// dos frames) ya no se pierde, porque ImGui los reparte en frames seguidos.
struct GatyoTouchEvent {
	bool down;
	float x, y;
};
static std::mutex g_touchMutex;
static std::vector<GatyoTouchEvent> g_touchEvents;
static bool g_touchDown = false;
static bool g_touchPressDelayed = false;

static void FlushTouchEvents(ImGuiIO& io) {
	std::lock_guard<std::mutex> lock(g_touchMutex);
	size_t used = 0;
	for (; used < g_touchEvents.size(); used++) {
		const GatyoTouchEvent& e = g_touchEvents[used];
		// un toque nuevo: este frame solo se mueve el cursor y se aprieta en el
		// siguiente. Algunos items de ImGui (las pestañas) solo aceptan el click
		// si el frame anterior ya estaban bajo el cursor. Se retrasa una sola
		// vez: ImGui redondea la posicion, asi que no sirve comparar con ella.
		if (e.down && !g_touchDown && !g_touchPressDelayed) {
			io.AddMousePosEvent(e.x, e.y);
			g_touchPressDelayed = true;
			break;
		}
		io.AddMousePosEvent(e.x, e.y);
		io.AddMouseButtonEvent(ImGuiMouseButton_Left, e.down);
		if (e.down && !g_touchDown) g_touchPressDelayed = false;
		g_touchDown = e.down;
	}
	g_touchEvents.erase(g_touchEvents.begin(), g_touchEvents.begin() + used);
}

JNIEXPORT void JNICALL
Java_com_mojang_minecraftpe_platforms_Platform2_step(JNIEnv* env, jobject obj) {
    if (g_Initialized) {
        g_telOverlayTid = gettid();
        TelScope telOverlay(g_telOverlay);
        TelCaptureGpu();
        removeDirectory(oxorany("/data/data/") + GameName + oxorany("/app_lib"));
        AutoSaveConfig();
        ImGuiIO& io = ImGui::GetIO();
        FlushTouchEvents(io);
        // cuadro nuevo del video de fondo, antes de que ImGui toque el estado de GL
        GatyoVideoBg::Tick(env);
        
        //Start the Dear ImGui frame
        ImGui_ImplOpenGL3_NewFrame();
        GatyoLiquid::BeginFrame();
        ImGui::NewFrame();
        
        BeginDraw();
        DrawScreenButtons();
        
        RenderNotifications();
        
        ImGui::EndFrame();
        
        ImGui::Render();
        PanelAnimInject(ImGui::GetDrawData());  // capa de la animacion del panel
        glClear(GL_COLOR_BUFFER_BIT);
        ImGui_ImplOpenGL3_RenderDrawData(ImGui::GetDrawData());
    }
}

JNIEXPORT void JNICALL Java_com_mojang_minecraftpe_platforms_Platform2_imgui_Shutdown(JNIEnv* env, jobject obj){
    if (!g_Initialized)
        return;
     // Cleanup
    GatyoLiquid::Shutdown();
    ImGui_ImplOpenGL3_Shutdown();
    ImGui_ImplAndroid_Shutdown();
    ImGui::DestroyContext();
    g_Initialized=false;
}

JNIEXPORT void JNICALL Java_com_mojang_minecraftpe_platforms_Platform2_MotionEventClick(JNIEnv* env, jobject obj,jboolean down,jfloat PosX,jfloat PosY){
	if (g_Initialized) {
	std::lock_guard<std::mutex> lock(g_touchMutex);
	// los movimientos seguidos se fusionan; bajar y subir siempre se conservan
	size_t count = g_touchEvents.size();
	if (down && count >= 2 && g_touchEvents[count - 1].down && g_touchEvents[count - 2].down) {
		g_touchEvents[count - 1] = {true, PosX, PosY};
	} else {
		g_touchEvents.push_back({(bool)down, PosX, PosY});
	}
	}
}

JNIEXPORT jstring JNICALL Java_com_mojang_minecraftpe_platforms_Platform2_getWindowRect(JNIEnv *env, jobject thiz) {
    //get drawing window
    // TODO: accomplish getWindowSizePos()
	if (g_Initialized) {
    char result[512]="0|0|0|0";
	if (!panic) {
		if(g_window){
            int x=(int)g_window->Pos.x, y=(int)g_window->Pos.y, w=(int)g_window->Size.x, h=(int)g_window->Size.y;
            PanelAnimTouchRect(g_window, &x, &y, &w, &h);  // sigue al panel mientras se anima
            sprintf(result,"%d|%d|%d|%d",x,y,w,h);
        }
	}
    return env->NewStringUTF(result);
	}
}

void *(*old_Intersects)(Mob *thiz, vec3_t *a2, vec3_t *a3);
void *Intersects(Mob *thiz, vec3_t *a2, vec3_t *a3) {
	if (panic) return old_Intersects(thiz, a2, a3);
	if (inMenu) return old_Intersects(thiz, a2, a3);
	if (thiz == localPlayer) {
		LookTrackBegin(thiz);
		if (look360) {
			if (notSaved) {
				saveAngle = *thiz->getRotation();
				saveYHeadRot = thiz->getYHeadRot();
				notSaved = false;
		    }
			thiz->setRotationX(saveAngle.x);
			thiz->setRotationY(saveAngle.y);
			thiz->setYHeadRot(saveYHeadRot);
		} else {
			notSaved = true;
		}
		
		if (!isLANGame) {
		    if (derp) {
				thiz->setYHeadRot(derpGradys);
			    thiz->setYBodyRotation(derpGradys);
		    }
		}
		
		if (fireballRotation || itemRotation || !mobList.empty() || !playerList.empty()) {
			if (rotations) {
                if (!isLANGame && !emulateNativeAttack) thiz->setYBodyRotation(auraAngle.y);
			    thiz->setYHeadRot(auraAngle.y);
                thiz->setRotationX(auraAngle.x);
            }
            if (targetLock) {
                thiz->setRotationY(auraAngle.y);
            }
		}
		CounterRotationApplyLocalRotation((LocalPlayer *)thiz);
		CpvpAurasApplyLocalRotation((LocalPlayer *)thiz);
		GatoAuraXApplyLocalRotation((LocalPlayer *)thiz);
		Plus999AuraApplyLocalRotation((LocalPlayer *)thiz);
		bool auraPitch = rotations && (fireballRotation || itemRotation || !mobList.empty() || !playerList.empty());
		LookTrackEnd(thiz, look360 || auraPitch || GatoAuraXMovesCamera() || Plus999AuraMovesCamera());
    }
    return old_Intersects(thiz, a2, a3);
}

// KillAura: arma segun el contexto justo antes del golpe (tridente con lluvia
// sobre el rival o con el rival en el agua; si no, la mejor espada o hacha).
// Normal y Silencioso vuelven al slot de antes despues de pegar.
// Con el ataque nativo el golpe sale en ClientInstance::onTick, asi que
// la vuelta se hace alli.
static AuraSkyCache g_kaSky;
static bool g_kaSwitched = false;      // ya se cambio en este tick
static int g_kaRestoreSlot = -1;       // slot anterior a este ataque
static bool g_kaRestorePending = false;

static void KillAuraSwitchBefore(LocalPlayer *lp, BlockSource *region, Actor *target) {
	if (kaSwitchMode == 0 || g_kaSwitched || !target) return;
	g_kaSwitched = true;
	int slot = AuraContextSlot(lp, region, target, kaRainMode, kaAutoTrident, g_kaSky);
	g_kaRestoreSlot = AuraSwitchTo(lp, slot, kaSwitchMode);
}

static void KillAuraSwitchAfter(LocalPlayer *lp) {
	if (!g_kaSwitched) return;
	g_kaSwitched = false;
	if (g_kaRestoreSlot < 0) return;
	if (doHandleAttack) {
		g_kaRestorePending = true;
		return;
	}
	AuraSwitchRestore(lp, g_kaRestoreSlot);
	g_kaRestoreSlot = -1;
}

void *(*old_NormalTick)(LocalPlayer *thiz);
void *NormalTick(LocalPlayer *thiz) {
	if (panic) { AmWorldLeft(); IrisOnTick(thiz); return old_NormalTick(thiz); }
	TelScope telTick(g_telTick);
	localPlayer = NULL;
	if (inMenu) {
		AmWorldLeft();
		IrisWorldLeft();
		isLoaded = true;
		return TelGameCall([&] { return old_NormalTick(thiz); });
	}
	
	//inMemoryFunction = format("Instance: %llX", thiz);
	
	if (isLoaded) {
		thiz->displayClientMessage(T(S_WelcomeChat), "");
		isLoaded = false;
	}
	
	localPlayer = thiz;
	IrisOnTick(thiz);
	FlushSendQueue();
	MoveInputUpdate(thiz);
	OffhandOnNormalTick(thiz);
	PopCounterOnTick(thiz);
	WelcomerOnNormalTick(thiz);
	if (!AmIsRunning()) AutoHotbarOnNormalTick(thiz);
	AmCaptureOrigin(thiz);
	ShulkerPreviewOnNormalTick(thiz);
	HudExtraOnNormalTick(thiz);
	vec2_t *playerRot = thiz->getRotation();
	vec3_t *playerPos = thiz->getPosition();
	globalPlayerRot = *playerRot;
	globalPlayerPos = *playerPos;
	Level *myLevel = thiz->getLevel();
	GameMode *myGameMode = thiz->getGameMode();
	BlockSource *myBlockSource = thiz->getDimensionBlockSource();

	if (myBlockSource && xrayDefault) {
    std::lock_guard<std::mutex> oreLock(g_oreMutex);
    for (int i = renderOresESP.size() - 1; i >= 0; i--) {
        vec3_t orePosition = {(float)renderOresESP[i].orePos.x, (float)renderOresESP[i].orePos.y, (float)renderOresESP[i].orePos.z};
        vec3_t camPos = {CameraPos.x, CameraPos.y, CameraPos.z};
        float distanceToBlock = distanceTo(&camPos, &orePosition);
        
        if (distanceToBlock > 32.0f) {
            renderOresESP.erase(renderOresESP.begin() + i);
            removedCount++;
            continue;
        }
        
        // ПРОВЕРКА НА AIR БЛОК
        Block *currentBlock = myBlockSource->getBlock(renderOresESP[i].orePos);
        if (!allowToXrayRender(renderOresESP[i].oreName) || currentBlock->isAir()) {
            renderOresESP.erase(renderOresESP.begin() + i);
            removedCount++;
			continue;
        }
    }
    
    if (removedCount >= 32) {
        rebuildChunkGeometry = true;
        removedCount = 0;
    }
} else {
    std::lock_guard<std::mutex> oreLock(g_oreMutex);
    renderOresESP.clear();
}
	
	if (showPosition) {
	    playerPosX = playerPos->x;
	    playerPosY = playerPos->y;
	    playerPosY = playerPosY - 1.62;
	    playerPosZ = playerPos->z;
	}
	
	if (thiz->getHealth() == 0) {
		AmOnTick(thiz, myBlockSource, myGameMode);
		if (PopTracking()) PopCounterOnDeath(thiz->getName(), true);
		VisualsOnSelfDeath();
		if (deathPosition) {
			vec3_t *deathPos = thiz->getPosition();
	        playerDeathPosX = deathPos->x;
	        playerDeathPosY = deathPos->y;
	        playerDeathPosY = playerDeathPosY - 1.62;
	        playerDeathPosZ = deathPos->z;
		}
		return TelGameCall([&] { return old_NormalTick(thiz); });
	}
	
	if (damageFly) {
		myGameMode->attack(thiz, true);
		myGameMode->attack(thiz, true);
		thiz->swing();
	}
	
	if (!isLANGame) {
		#if defined(__ARM_ARCH_7A__)
		LocalPlayer *EntityAccess = (LocalPlayer *)((char *)thiz + 4);
		#else
		LocalPlayer *EntityAccess = (LocalPlayer *)((char *)thiz + 8);
		#endif
	    if (strafe) {
			EntityAccess->setOnGround(1, true);
			EntityAccess->setIsJumping(0, true);
		}
		if (noJumpDelay) EntityAccess->setNoJumpDelay(1, 0);
		if (alwaysSprinting) thiz->setSprinting(true);
	    if (ladderFly) thiz->setClimbing(true);
		if (creativeFly) {
			thiz->getAbilities()->getLayer(2)->setAbility(10, true);
			activatedCreativeFly = true;
		} else if (activatedCreativeFly && !creativeFly) {
			if (thiz->isAttackableGamemode()) thiz->getAbilities()->getLayer(2)->setAbility(10, false);
			activatedCreativeFly = false;
		}
		if (forceCreativeFly) {
			thiz->getAbilities()->getLayer(2)->setAbility(9, true);
			activatedForceCreativeFly = true;
		} else if (activatedForceCreativeFly && !forceCreativeFly) {
			if (thiz->isAttackableGamemode()) thiz->getAbilities()->getLayer(2)->setAbility(9, false);
			activatedCreativeFly = false;
		}
		FlyOnNormalTick(thiz);
	} else thiz->initializeMaxAutoStep(0.5625);
	CpvpMovementOnNormalTick(thiz, myBlockSource);  // Step, ReverseStep, Speed, Phase y Clip
	
	std::vector<Mob*> actors = myLevel->getRuntimeActorList();
	std::vector<EntityStruct> entities;  // para los visuales (perlas, etc.)
	entities.reserve(actors.size());
	nearestMob = NULL;
	fireballRotation = false;
	itemRotation = false;
	mobList.clear();
	
	for (Mob *object : actors) {
		if (object != thiz) {
			if (antiInvis) object->setInvisible(false);
			vec3_t *targetPos = object->getPosition();
			vec2_t *targetHitBox = object->getAABBDim();
			vec2_t calcTargetHitBox = *targetHitBox;
			float distanceToActor = mobDistanceTo(playerPos, targetPos, calcTargetHitBox.y);
			
			int ActorId = object->getEntityTypeId();
			entities.push_back({(uintptr_t)object, ActorId, *targetPos, calcTargetHitBox});
			if (distanceToActor <= 10 && ActorId == 4194389) {
			    if (antiFireball) {
					if (rotations) {
                        vec3_t calcObjPos = *targetPos;
                        auraAngle = globalPlayerPos.CalcPlayerAngle(calcObjPos);
						fireballRotation = true;
				    }
					myGameMode->attack(object, true);
			        if (swing) thiz->swing();
				}
				continue;
			} else if (distanceToActor <= 7 && ActorId == 64) {
			    if (killItems) {
					if (rotations) {
                        vec3_t calcObjPos = *targetPos;
                        auraAngle = globalPlayerPos.CalcPlayerAngle(calcObjPos);
						itemRotation = true;
				    }
				    myGameMode->attack(object, true);
			        if (swing) thiz->swing();
			    }
				continue;
			} else {
				if (mobAura) {
				    if (distanceToActor <= mobAuraRange && object->getHealth() != 0 && MobDetected(ActorId)) mobList.push_back(object);
                }
			}
		}
	}
	
	nearestTarget = NULL;
	nearestKillTarget = NULL;
	nearFriendList.clear();
	playerList.clear();
	nearPlayerList.clear();
	nearPlayer.clear();
	std::vector<Player*> nearPlayers;
	
    myLevel->getGameplayUserManager()->forEachActivePlayer([&](Player& objectt) {
        nearPlayers.push_back(&objectt);
		return true;
    }, true);

	for (Player *objectt : nearPlayers) {
		 if (objectt == thiz) continue;
		vec2_t* AABB = objectt->getAABBDim();
		const std::string PlayerName = objectt->getName();
		const std::string PlayerNameTag = objectt->getNameTag();
		vec2_t Hitbox = *AABB;
		bool fakeNpc = FakePlayerIsNpc(objectt);  // jugador falso: real en el cliente, vida simulada
				
        if (antiBot && !fakeNpc) {
            if (PlayerName.length() <= 1) continue;
			if (PlayerNameTag.length() <= 1) continue;
            if (!AABB) continue;
            if (Hitbox.y < 0.05f || Hitbox.x < 0.05f || Hitbox.y > 2.1f || Hitbox.x > 10.9f) continue;
        }
		
			bool isFriend = false;
			bool isBotList = false;

			for (std::string currentPlayer : botList) {
				if (currentPlayer == PlayerName) {
				    isBotList = true;
					break;
				}
			}
			
			if (!isBotList) {
				for (std::string currentPlayer : friendList) {
				    if (currentPlayer == PlayerName) {
					    if (playerNear) nearFriendList.push_back(PlayerName);
				        isFriend = true;
						break;
				    }
			    }
			}
			
			bool isAttackable = objectt->isAttackableGamemode();
			if (!isFriend && !isBotList) {
				nearPlayer.push_back(PlayerName);  // la caja la agranda Hitbox (cpvp_combat_gatyo.h)
			}
					
			int targetHealth = fakeNpc ? FakePlayerHealth() : objectt->getHealth();
			if (PopTracking() && targetHealth <= 0) PopCounterOnDeath(PlayerName, false);
			vec3_t* targetPos = objectt->getPosition();
			
            nearPlayerList.push_back({PlayerName, PlayerNameTag, *targetPos, Hitbox, targetHealth, fakeNpc ? FakePlayerHurtTime() : objectt->getHurtTime(), objectt->getPlatform(), !isAttackable, isFriend, isBotList});
            auto pops = g_popCounts.find(PlayerName);
            if (pops != g_popCounts.end()) nearPlayerList.back().pops = pops->second;
            vec2_t* targetRot = objectt->getRotation();
            nearPlayerList.back().yaw = fakeNpc ? g_fakeYaw.load() : (targetRot ? targetRot->y : 0.0f);

            if (killAura) {
				float distanceTo = hackDistanceTo(playerPos, targetPos);
				if (distanceTo <= rotationsRange) {
                    if (isAttackable && !isFriend && !isBotList && targetHealth != 0) {
                        if (rotations || targetLock) {
                            if (distanceTo <= rotationsRange) {
                                playerList.push_back(objectt);
                            }
                        } else {
                            if (distanceTo <= killRange) {
                                playerList.push_back(objectt);
                            }
                        }
                    }
			    }
            }
	}
	
	FakePlayerOnNormalTick(thiz, myBlockSource, entities);
	NametagsOnNormalTick(thiz, nearPlayers);
	VisualsOnNormalTick(thiz, myBlockSource, nearPlayers, entities);
	VfxOnNormalTick(thiz, myBlockSource, nearPlayers);  // despues de Visuals: usa el nombre del ultimo golpeado
	ShadersOnNormalTick(thiz, myLevel, nearPlayers);
	WorldEspOnNormalTick(thiz, myBlockSource, entities);
	{
		// copia para el overlay (ver WorldSnapshot en variables.h)
		std::lock_guard<std::mutex> lock(g_worldMutex);
		g_worldShared.players = nearPlayerList;
		g_worldShared.entities.swap(entities);
		g_worldShared.nearCount = (int)nearPlayer.size();
		g_worldShared.friendCount = (int)nearFriendList.size();
	}

		if (!mobList.empty()) {
			switch (auraType) {
				case 0: {
					if (rotations || targetLock) {
						vec3_t *objPos = mobList[0]->getPosition();
						vec2_t *hitBox = mobList[0]->getAABBDim();
                        vec3_t calcObjPos = *objPos;
						vec2_t calcHitBox = *hitBox;
                        auraAngle = globalPlayerPos.CalcMobAngle(calcObjPos, calcHitBox.y);
					}
					bool canHurt = true;
					if (hurtCheck) canHurt = mobList[0]->canBeHurted();
					if (canMobAuraDamage && canHurt) {
						myGameMode->attack(mobList[0], true);
                        if (swing) thiz->swing();
                        canMobAuraDamage = false;
                    }
				break;
				}
				case 1: {
					float nearestMobDistance = 9999;
                    for (Mob *potentialTarget : mobList) {
						if (potentialTarget != NULL) {
							vec2_t *potentialHitBox = potentialTarget->getAABBDim();
							vec2_t calcPotentialHitBox = *potentialHitBox;
							float potentialDistance = mobDistanceTo(playerPos, potentialTarget->getPosition(), calcPotentialHitBox.y);
                            if (potentialDistance < nearestMobDistance && potentialDistance <= mobAuraRange) {
                                nearestMobDistance = potentialDistance;
                                nearestMob = potentialTarget;
                            }
						}
                    }
					if (nearestMob != NULL) {
						//inMemoryFunction = nearestMob->getNameTag();
						//nearActorId = nearestMob->getEntityTypeId();
						if (rotations || targetLock) {
							vec3_t* objPos = nearestMob->getPosition();
							vec2_t *hitBox = nearestMob->getAABBDim();
                            vec3_t calcObjPos = *objPos;
							vec2_t calcHitBox = *hitBox;
                            auraAngle = globalPlayerPos.CalcMobAngle(calcObjPos, calcHitBox.y);
						}
						bool canHurt = true;
						if (hurtCheck) canHurt = nearestMob->canBeHurted();
                        if (canMobAuraDamage && canHurt) {
                            myGameMode->attack(nearestMob, true);
                            if (swing) thiz->swing();
                            canMobAuraDamage = false;
                        }
					}
                break;
                }
				case 2: {
					float nearestMobDistance = 9999;
                    for (Mob *potentialTarget : mobList) {
						if (potentialTarget != NULL) {
							vec2_t *potentialHitBox = potentialTarget->getAABBDim();
							vec2_t calcPotentialHitBox = *potentialHitBox;
							float potentialDistance = mobDistanceTo(playerPos, potentialTarget->getPosition(), calcPotentialHitBox.y);
                            if (potentialDistance < nearestMobDistance && potentialDistance <= mobAuraRange) {
                                nearestMobDistance = potentialDistance;
                                nearestMob = potentialTarget;
                            }
						}
                    }
					if (nearestMob != NULL) {
						if (rotations || targetLock) {
							vec3_t* objPos = nearestMob->getPosition();
							vec2_t *hitBox = nearestMob->getAABBDim();
                            vec3_t calcObjPos = *objPos;
							vec2_t calcHitBox = *hitBox;
                            auraAngle = globalPlayerPos.CalcMobAngle(calcObjPos, calcHitBox.y);
						}
					    for (Mob*actors : mobList) {
						    if (maxMobAuraTick > currentMobTick) {
						        currentMobTick = currentMobTick + 1;
					        } else {
								bool canHurt = true;
						        if (hurtCheck) canHurt = actors->canBeHurted();
								if (canHurt) {
									myGameMode->attack(actors, true);
					                if (swing) thiz->swing();
						            currentMobTick = 1;
								}
						    }
					    }
					}
				break;
				}
			}
		}

    if (!playerList.empty()) {
        switch (auraType) {
			case 0: {
				vec3_t* objPos = playerList[0]->getPosition();
				if (rotations || targetLock) {
                    vec3_t calcObjPos = *objPos;
                    auraAngle = globalPlayerPos.CalcPlayerAngle(calcObjPos);
				}
				if (hackDistanceTo(playerPos, objPos) <= killRange) {
					bool canHurt = true;
					if (hurtCheck) canHurt = playerList[0]->canBeHurted();
					if (canKillAuraDamage && canHurt) {
						KillAuraSwitchBefore(thiz, myBlockSource, playerList[0]);
						if (!emulateNativeAttack) {
                            myGameMode->attack(playerList[0], true);
						} else {
							doHandleAttack = true;
						}
                        if (swing) thiz->swing();
                        canKillAuraDamage = false;
                    }
				}
			break;
			}
            case 1: {
                float nearestDistance = 9999;
                for (Player *potentialTarget : playerList) {
					if (potentialTarget != NULL) {
						float potentialDistance = hackDistanceTo(playerPos, potentialTarget->getPosition());
                        if (potentialDistance < nearestDistance && potentialDistance <= rotationsRange) {
                            nearestDistance = potentialDistance;
                            nearestTarget = potentialTarget;
							if (potentialDistance <= killRange) {
								nearestKillTarget = potentialTarget;
							}
                        }
					}
                }
				if (nearestTarget != NULL) {
					//inMemoryFunction = std::to_string(*(int *)((uint64_t)nearestTarget + 0x47C));
					if (rotations || targetLock) {
                        vec3_t* objPos = nearestTarget->getPosition();
                        vec3_t calcObjPos = *objPos;
                        auraAngle = globalPlayerPos.CalcPlayerAngle(calcObjPos);
					}
					if (nearestKillTarget != NULL) {
						bool canHurt = true;
					    if (hurtCheck) canHurt = nearestTarget->canBeHurted();
						if (canKillAuraDamage && canHurt) {
							KillAuraSwitchBefore(thiz, myBlockSource, nearestTarget);
						    if (!emulateNativeAttack) {
                                myGameMode->attack(nearestTarget, true);
						    } else {
							    doHandleAttack = true;
						    }
                            if (swing) thiz->swing();
                            canKillAuraDamage = false;
                        }
					}
				}
            break;
			}
            case 2: {
				float nearestDistance = 9999;
                for (Player *potentialTarget : playerList) {
					if (potentialTarget != NULL) {
						float potentialDistance = hackDistanceTo(playerPos, potentialTarget->getPosition());
                        if (potentialDistance < nearestDistance && potentialDistance <= rotationsRange) {
                            nearestDistance = potentialDistance;
                            nearestTarget = potentialTarget;
							if (potentialDistance <= killRange) {
								nearestKillTarget = potentialTarget;
							}
                        }
					}
                }
				if (nearestTarget != NULL) {
					if (rotations || targetLock) {
                        vec3_t* objPos = nearestTarget->getPosition();
                        vec3_t calcObjPos = *objPos;
                        auraAngle = globalPlayerPos.CalcPlayerAngle(calcObjPos);
					}
				    if (nearestKillTarget != NULL) {
						for (Player *actors : playerList) {
							if (maxKillTick > currentKillTick) {
                                currentKillTick = currentKillTick + 1;
                            } else {
								bool canHurt = true;
						        if (hurtCheck) canHurt = actors->canBeHurted();
								if (canHurt) {
									KillAuraSwitchBefore(thiz, myBlockSource, nearestTarget);
							        myGameMode->attack(actors, true);
                                    if (swing) thiz->swing();
							        currentKillTick = 1;
								}
						    }
						}
                    }
				}
            break;
			}
        }
    }
	KillAuraSwitchAfter(thiz);
	GatoAuraXOnNormalTick(thiz, myLevel, myGameMode, myBlockSource);
	Plus999AuraOnNormalTick(thiz, myLevel, myGameMode, myBlockSource);
	// Suite de cristales: el toque del usuario solo registra la intencion en
	// el puente de useItemOn; aqui es donde realmente se coloca y se rompe.
	AutoCrystalOnNormalTick(thiz, myLevel, myGameMode);
	AutoCrystalXOnNormalTick(thiz, myLevel, myGameMode);
	CrystalPlacerOnNormalTick(thiz, myLevel, myGameMode);
	CpvpDefenseOnNormalTick(thiz, myLevel, myGameMode, myBlockSource);  // FeetTrap, SelfTrap, AutoHoleFill, CrystalHelper
	CpvpUtilityOnNormalTick(thiz, myLevel, myGameMode, myBlockSource);  // AutoAnvil, AutoObsidian, BasePlace
	CpvpPistonOnNormalTick(thiz, myLevel, myGameMode, myBlockSource);   // PistonAuraBlock, PistonCrystal
	CpvpAurasOnNormalTick(thiz, myLevel, myGameMode, myBlockSource);    // KillAura+, CrystalAura
	PlatformOnNormalTick(thiz, myLevel, myGameMode);
	AmOnTick(thiz, myBlockSource, myGameMode);
	// PacketMine va antes que AutoCity: asi AutoCity ve el bloque ya roto en el mismo tick
	PacketMineOnNormalTick(thiz, myLevel, myGameMode);
	AutoTrapOnNormalTick(thiz, myLevel, myGameMode);
	AutoAnchorOnNormalTick(thiz, myLevel, myGameMode);
	DirectAurasOnNormalTick(thiz, myLevel, myGameMode);  // AutoSand y AutoAnvil (Rival)
	AutoBedOnNormalTick(thiz, myLevel, myGameMode);
	AutoCityOnNormalTick(thiz, myLevel, myGameMode);
	CounterRotationOnNormalTick(thiz, myLevel);
	AmbienceOnNormalTick(thiz);  // Dimension del cliente (hora) y si es el Overworld (Skybox)
	CpvpCombatOnNormalTick(thiz, myLevel, myGameMode);
	CrystalChamsOnNormalTick(thiz, myLevel);
	CharmsOnNormalTick(thiz);
	MoveInputRecord(thiz);
    return TelGameCall([&] { return old_NormalTick(thiz); });
}

void *(*old_PlayerAuthInputPacket)(void *a1, void *a2);
void *PlayerAuthInputPacket(void *a1, void *a2) {
	if (panic) return old_PlayerAuthInputPacket(a1, a2);
	MoveInputOnAuthPacket(a1);
	if (!inMenu) {
		if (!isLANGame) {
		if (derp) {
		    if (derpGradys < 360) {
			    derpGradys = derpGradys + 30;
		    } else {
			    derpGradys = 0;
		    }
			#if defined(__ARM_ARCH_7A__)
			*(float *)((int)a1 + 36) = derpGradys;
			#else
			*(float *)((__int64)a1 + 48) = derpGradys;
			#endif
		}
		if (rotations) {
			if (fireballRotation || itemRotation || !mobList.empty() || !playerList.empty()) {
				#if defined(__ARM_ARCH_7A__)
				*(float *)((int)a1 + 36) = auraAngle.y;
				#else
				*(float *)((__int64)a1 + 48) = auraAngle.y;
				#endif
			}
		}
		GatoAuraXSpoofPacket(a1);
		CpvpAurasSpoofPacket(a1);
		Plus999AuraSpoofPacket(a1);
		}
		// Suite de cristales: primero la rotacion que pidio AutoCrystal
		// (CrystalApplySpoof) y despues AntiCrystal muta el resto del paquete.
		CrystalApplySpoof(a1);
		AntiCrystalOnAuthInput(a1);
		CriticalsOnAuthInput(a1);
		CrystalNoteSent(a1);  // la rotacion final del paquete (PistonCrystal la confirma)
	}
	uint64_t authBits[2];
	FlyFilterAuthBits(a1, authBits);
	void *result = old_PlayerAuthInputPacket(a1, a2);
	FlyRestoreAuthBits(a1, authBits);
	return result;
}

void *(*old_ClientInstance_onTick)(ClientInstance *thiz, void *a2, void *a3);
void *ClientInstance_onTick(ClientInstance *thiz, void *a2, void *a3) {
	CI = thiz;
	g_tickCount++;
	std::string currentScreenName = thiz->getScreenName();
	//inMemoryFunction = currentScreenName;
	if (currentScreenName == oxorany("hud_screen")) {
		inHudScreen = true;
		inMenu = false;
	} else {
		inHudScreen = false;
	}
	if (currentScreenName == oxorany("chat_screen")) {
		inChatScreen = true;
	} else {
		inChatScreen = false;
	}
	if (currentScreenName == oxorany("/hbui/index.html")) {
		manageWorldsScreen = true;
	} else {
		manageWorldsScreen = false;
	}
	NoRenderOnClientTick(thiz);
	TimerOnClientTick(thiz);  // tambien con panico o en el menu: ahi devuelve los relojes a 20 TPS
	if (panic) return old_ClientInstance_onTick(thiz, a2, a3);
	
	if (onFunctionSound) {
		thiz->playUI(oxorany("random.pop"), 0.2, 2);
		onFunctionSound = false;
	}
	if (offFunctionSound) {
		thiz->playUI(oxorany("random.pop2"), 0.2, 2);
		offFunctionSound = false;
	}
	if (errorFunctionSound) {
		thiz->playUI(oxorany("random.break"), 0.2, 2);
		errorFunctionSound = false;
	}
	if (inMenu) return old_ClientInstance_onTick(thiz, a2, a3);
	
	LevelRenderer *thisLevel = thiz->getLevelRenderer();
	//inMemoryFunction = format((void *)thiz);
	//inMemoryFunction = format((void *)thisLevel->getLevelRendererPlayer());
	
	if (rebuildChunkGeometry) {
		thisLevel->rebuildAllRenderChunkGeometry();
		rebuildChunkGeometry = false;
	}

	if (doHandleAttack) {
		thiz->handleDestoryOrAttackButtonPress();
		doHandleAttack = false;
	}
	// KillAura con el ataque nativo: el golpe ya salio
	if (g_kaRestorePending) {
		if (localPlayer) AuraSwitchRestore(localPlayer, g_kaRestoreSlot);
		g_kaRestorePending = false;
		g_kaRestoreSlot = -1;
	}
	
	if (autoClicker) {
		if (canClick) {
			thiz->handleDestoryOrAttackButtonPress();
			canClick = false;
		}
	}
    return old_ClientInstance_onTick(thiz, a2, a3);
}

void *(*old_HudPlayerRenderer_update)(void *a1, void *a2, void *a3, void *a4, void *a5, void *a6, void *a7, void *a8, void *a9, void *a10);
void *HudPlayerRenderer_update(void *a1, void *a2, void *a3, void *a4, void *a5, void *a6, void *a7, void *a8, void *a9, void *a10) {
	if (!panic) {
		if (showPaperdoll) {
			#if defined(__ARM_ARCH_7A__)
			*(float *)((int)a1 + 8) = 0.3;
			#else
			*(float *)((__int64)a1 + 12) = 0.3;
			#endif
		}
	}
    return old_HudPlayerRenderer_update(a1, a2, a3, a4, a5, a6, a7, a8, a9, a10);
}

void *(*old_InLanGame1)(void *a1, void *a2, void *a3, void *a4, void *a5, void *a6, void *a7, void *a8, void *a9, void *a10);
void *InLanGame1(void *a1, void *a2, void *a3, void *a4, void *a5, void *a6, void *a7, void *a8, void *a9, void *a10) {
	if (!inMenu) isLANGame = true;
    return old_InLanGame1(a1, a2, a3, a4, a5, a6, a7, a8, a9, a10);
}

void *(*old_InLanGame2)(void *a1, void *a2, void *a3, void *a4, void *a5, void *a6, void *a7, void *a8, void *a9, void *a10);
void *InLanGame2(void *a1, void *a2, void *a3, void *a4, void *a5, void *a6, void *a7, void *a8, void *a9, void *a10) {
	if (!inMenu) isLANGame = true;
    return old_InLanGame2(a1, a2, a3, a4, a5, a6, a7, a8, a9, a10);
}

void **(*old_InMainMenu)(void **a1, void **a2, void **a3, void **a4, void **a5, void **a6, void **a7, void **a8, void **a9, void **a10);
void **InMainMenu(void **a1, void **a2, void **a3, void **a4, void **a5, void **a6, void **a7, void **a8, void **a9, void **a10) {
	AmWorldLeft();
	GaxMindWorldLeft();
	inMenu = true;
	isLANGame = false;
	nearestTarget = NULL;
	nearestKillTarget = NULL;
	nearestMob = NULL;
	localPlayer = NULL;
	fireballRotation = false;
	itemRotation = false;
	playerList.clear();
	nearPlayerList.clear();
	nearPlayer.clear();
	nearFriendList.clear();
	mobList.clear();
	{
		std::lock_guard<std::mutex> oreLock(g_oreMutex);
		renderOresESP.clear();
	}
	PopCounterReset();
	OffhandReset();
	TimerReset();
	WelcomerReset();
	HudExtraReset();
	g_kaSwitched = g_kaRestorePending = false;
	g_kaRestoreSlot = -1;
	FlyAuthReset();
	VisualsReset();
	CharmsReset();
	VfxReset();
	NametagsReset();
	AutoHotbarReset();
	WorldEspReset();
	AutoCityReset();
	FakePlayerReset();
	CounterRotationReset();
	CpvpMovementReset();
	CpvpCombatReset();
	CpvpDefenseReset();
	CpvpAurasReset();
	NetResetContext();
	IrisWorldLeft();
	ClearSendQueue();
    return old_InMainMenu(a1, a2, a3, a4, a5, a6, a7, a8, a9, a10);
}

int (*old_LevelRendererCamera_FogState)(void *a1);
int LevelRendererCamera_FogState(void *a1) {
	if (!panic) {
		if (fogState != 0) return fogState - 1;
	}
    return old_LevelRendererCamera_FogState(a1);
}

float (*old_PlayerFov)(void *a1, void *a2, void *a3, void *a4);
float PlayerFov(void *a1, void *a2, void *a3, void *a4) {
	if (!panic) {
		if (customFov) return globalPlayerFov = customFovValue;
		if (enableFov) return globalPlayerFov =  old_PlayerFov(a1, a2, a3, a4) + fov;
	}
	return globalPlayerFov = old_PlayerFov(a1, a2, a3, a4);
}

void (*old_DropItemTime)(void *a1);
void DropItemTime(void *a1) {
	if (panic) return old_DropItemTime(a1);
	if (fastDrop) {
	    #if defined(__ARM_ARCH_7A__)
		float currentTime = *(float *)((int)a1 + 436);
	    if (currentTime < 35) *(float *)((int)a1 + 436) = 35;
		#else
		float currentTime = *(float *)((__int64)a1 + 692);
	    if (currentTime < 35) *(float *)((__int64)a1 + 692) = 35;
		#endif
	}
    return old_DropItemTime(a1);
}

void (*old_Gravity)(...);
#if defined(__ARM_ARCH_7A__)
void Gravity(void *a1, void *a2, void *a3, int a4, void *a5, void *a6) {
#else
void Gravity(void *a1, void *a2, void *a3, __int64 a4, void *a5, void *a6) {
#endif
    if (panic) return old_Gravity(a1, a2, a3, a4, a5, a6);
    MoveInputOnGravity((void*)a4);
    // Con la gravedad por defecto (-0.08) y sin FastFall no se toca nada: antes
    // se reescribia la velocidad de todos los mobs cada tick (mine - 0.08f + 0.08
    // en double no vuelve exacto a mine).
    bool customGravity = fabsf(gravityValue + 0.08f) > 1e-4f;
    if (!isLANGame && (customGravity || fastFall)) {
		float mine = *(float *)(a4 + 28);
	    if (customGravity) *(float *)(a4 + 28) = mine + (gravityValue + 0.08f);
		if (fastFall) {
			if (mine < 0) *(float *)(a4 + 28) = -99;
		}
	}
    return old_Gravity(a1, a2, a3, a4, a5, a6);
}

int (*old_AppPlatform_getMaxPlayers)(void *thiz);
int AppPlatform_getMaxPlayers(void *thiz) {
	if (!panic) return myMaxPlayers;
    return old_AppPlatform_getMaxPlayers(thiz);
}

bool (*old_Entitlement_UnlockMarket)(void *a1, void *a2);
bool Entitlement_UnlockMarket(void *a1, void *a2) {
	if (!panic) {
		if (unlockMarket && !manageWorldsScreen) return true;
	}
    return old_Entitlement_UnlockMarket(a1, a2);
}

#if defined(__aarch64__)
// Puente rapido de useItemOn en ARM64 1.21.111: el segundo registro es el
// ItemStack del toque, a3 el BlockPos, a4 la cara y a6 el Block objetivo. La
// suite de cristales escucha aqui el toque (solo intencion; la accion real
// sale del NormalTick) y despues pasa el puente original con sus 7 registros.
// OJO: los argumentos son void*, no int: los primeros son punteros de 64 bits
// (this de GameMode y el ItemStack del toque). Con int se truncaban a 32 bits
// al volver a pasarlos a la original (x0=0x39f4d0 en el crash del shulker).
int (*old_GameMode_FastBridge)(void *a1, void *a2, int *a3, void *a4, void *a5, void *a6, void *a7);
int GameMode_FastBridge(void *a1, void *a2, int *a3, void *a4, void *a5, void *a6, void *a7) {
	if (panic) return old_GameMode_FastBridge(a1, a2, a3, a4, a5, a6, a7);
	AmOnUse((const vec3_ti*)a3, (Block*)a6);
	AcNoteItemUse(a2);
	AcPlacerOnUseItemOn(a1, a2, (const vec3_ti *)a3, (int)((uintptr_t)a4 & 0xFF));  // a4: cara (uint8 en w3)
	if (fastBridge) {
		old_GameMode_FastBridge(a1, a2, a3, a4, a5, a6, a7);
		return 0;
	}
	return old_GameMode_FastBridge(a1, a2, a3, a4, a5, a6, a7);
}
#else
int (*old_GameMode_FastBridge)(int a1, int a2, int *a3, int a4, int a5, int a6);
int GameMode_FastBridge(int a1, int a2, int *a3, int a4, int a5, int a6) {
	if (panic) return old_GameMode_FastBridge(a1, a2, a3, a4, a5, a6);
	if (fastBridge) {
		old_GameMode_FastBridge(a1, a2, a3, a4, a5, a6);
		return 0;
	}
	return old_GameMode_FastBridge(a1, a2, a3, a4, a5, a6);
}
#endif

float (*old_GameMode_BlockReach)(void *a1, void *a2, void *a3);
float GameMode_BlockReach(void *a1, void *a2, void *a3) {
	if (!panic) {
		if (blockReach) return blockReachValue;
	}
    return old_GameMode_BlockReach(a1, a2, a3);
}

#if defined(__aarch64__)
// Minado de GameMode en 1.21.111 arm64 (vtable: 2 startDestroyBlock, 4
// continueDestroyBlock, 5 stopDestroyBlock). PacketMine anota el inicio y,
// mientras tiene el bloque, el juego no avanza ni aborta el minado por su
// cuenta. stopDestroyBlock tambien resuelve el AutoClickMine, que antes era un
// parche RET en esa misma direccion.
bool (*old_GameMode_startDestroy)(void *gm, const vec3_ti *pos, unsigned char face, bool *destroyed);
bool GameMode_startDestroy(void *gm, const vec3_ti *pos, unsigned char face, bool *destroyed) {
	if (!panic && pos) PacketMineOnStart(gm, *pos, face);
	return old_GameMode_startDestroy(gm, pos, face, destroyed);
}

bool (*old_GameMode_continueDestroy)(void *gm, const vec3_ti *pos, unsigned char face, const void *playerPos, bool *destroyed);
bool GameMode_continueDestroy(void *gm, const vec3_ti *pos, unsigned char face, const void *playerPos, bool *destroyed) {
	if (!panic && pos && PacketMineOwns(gm, pos)) {
		if (destroyed) *destroyed = false;
		return true;
	}
	return old_GameMode_continueDestroy(gm, pos, face, playerPos, destroyed);
}

void (*old_GameMode_stopDestroy)(void *gm);
void GameMode_stopDestroy(void *gm) {
	if (!panic) {
		if (clickAutoMine) return;                // lo que hacia el parche RET
		if (PacketMineOwns(gm, nullptr)) return;  // soltar el dedo no cancela el minado de PacketMine
	}
	old_GameMode_stopDestroy(gm);
}
#endif

// setupFog(this, ScreenContext&, float a): en arm64 el alpha del frame llega en
// s0 (0x7C00450 FMOV S8, S0). Tiene que estar en la firma: lo que corre antes
// del original (copias de vectores con NEON, cuentas en float) pisaba s0 y la
// niebla y el cielo salian con un alpha basura (cielo de colores con las
// Nametags y jugadores cerca). a3 sigue para no perder x2/r2.
void *(*old_LevelRendererPlayer_setupFog)(void *a1, void *a2, void *a3, float alpha);
void *LevelRendererPlayer_setupFog(void *a1, void *a2, void *a3, float alpha) {
	if (panic) return old_LevelRendererPlayer_setupFog(a1, a2, a3, alpha);
	NametagsOnFrame();
	VfxOnFrame();
	SkyboxOnFrame();
	if (antiBlind) {
		#if defined(__ARM_ARCH_7A__)
		*(bool *)((int)a1 + 1682) = true;
		#else
		*(bool *)((__int64)a1 + 2450) = true;
		#endif
	}
    return old_LevelRendererPlayer_setupFog(a1, a2, a3, alpha);
}

void (*old_SpeedHack)(void *a1, void *a2, void *a3, void *a4, void *a5, void *a6, void *a7, void *a8, void *a9, void *a10, void *a11, void *a12, void *a13);
void SpeedHack(void *a1, void *a2, void *a3, void *a4, void *a5, void *a6, void *a7, void *a8, void *a9, void *a10, void *a11, void *a12, void *a13) {
	if (panic) return old_SpeedHack(a1, a2, a3, a4, a5, a6, a7, a8, a9, a10, a11, a12, a13);
	if (!isLANGame) {
	    for (int i = 0; i < speedValue - 1; ++i) {
		    old_SpeedHack(a1, a2, a3, a4, a5, a6, a7, a8, a9, a10, a11, a12, a13);
        }
	}
    return old_SpeedHack(a1, a2, a3, a4, a5, a6, a7, a8, a9, a10, a11, a12, a13);
}

float (*old_JumpHack)(void *a1, void *a2, void *a3, void *a4, void *a5, void *a6);
float JumpHack(void *a1, void *a2, void *a3, void *a4, void *a5, void *a6) {
	// La original no siempre da 0.42: con su bandera da 0.2 y si el mob tiene
	// JumpControl le pregunta a el (1.21.111, 0x9D8D7F0). Antes se devolvia
	// 0.42 fijo, incluso en panico y con el Salto en 1: el salto no era el
	// vanilla y el servidor lo corregia. Ahora solo se suma el extra.
	float power = old_JumpHack(a1, a2, a3, a4, a5, a6);
	if (panic || isLANGame || jumpValue == 1) return power;
	return power + (jumpValue - 1) / 10;
}

void (*old_WaterSpeed)(void *a1, void *a2, void *a3, void *a4, void *a5, void *a6);
void WaterSpeed(void *a1, void *a2, void *a3, void *a4, void *a5, void *a6) {
	if (panic) return old_WaterSpeed(a1, a2, a3, a4, a5, a6);
	if (!isLANGame) {
	    for (int i = 0; i < waterSpeedValue - 1; ++i) {
		    old_WaterSpeed(a1, a2, a3, a4, a5, a6);
        }
	}
    return old_WaterSpeed(a1, a2, a3, a4, a5, a6);
}

void (*old_LavaSpeed)(void *a1, void *a2, void *a3, void *a4, void *a5, void *a6);
void LavaSpeed(void *a1, void *a2, void *a3, void *a4, void *a5, void *a6) {
	if (panic) return old_LavaSpeed(a1, a2, a3, a4, a5, a6);
	if (!isLANGame) {
	    for (int i = 0; i < lavaSpeedValue - 1; ++i) {
		    old_LavaSpeed(a1, a2, a3, a4, a5, a6);
        }
	}
    return old_LavaSpeed(a1, a2, a3, a4, a5, a6);
}


#if defined(__ARM_ARCH_7A__)
int *(*old_WasInWater)(_DWORD *a1, int a2);
int *WasInWater(_DWORD *a1, int a2) {
	if (panic) return old_WasInWater(a1, a2);
	if (!isLANGame) {
	    if (!inMenu && offWaterTrigger) {
		    *(_DWORD *)(a1[7] + 4 * ((((unsigned int)(a1[8] - a1[7]) >> 2) - 1) & a2)) = -1;
	    }
	}
	return old_WasInWater(a1, a2);
}

int *(*old_ActorHeadInWater)(_DWORD *a1, int a2);
int *ActorHeadInWater(_DWORD *a1, int a2) {
	if (panic) return old_ActorHeadInWater(a1, a2);
	if (!isLANGame) {
	    if (!inMenu && offWaterTrigger) {
		    *(_DWORD *)(a1[7] + 4 * ((((unsigned int)(a1[8] - a1[7]) >> 2) - 1) & a2)) = -1;
	    }
	}
	return old_ActorHeadInWater(a1, a2);
}

int *(*old_WaterSplashEffect)(_DWORD *a1, int a2);
int *WaterSplashEffect(_DWORD *a1, int a2) {
	if (panic) return old_WaterSplashEffect(a1, a2);
	if (!isLANGame) {
	    if (!inMenu && offWaterTrigger) {
		    *(_DWORD *)(a1[7] + 4 * ((((unsigned int)(a1[8] - a1[7]) >> 2) - 1) & a2)) = -1;
	    }
	}
	return old_WaterSplashEffect(a1, a2);
}


#else


__int64 (*old_WasInWater)(_QWORD *a1, int a2);
__int64 WasInWater(_QWORD *a1, int a2) {
	if (panic) return old_WasInWater(a1, a2);
	if (!isLANGame) {
	    if (!inMenu && offWaterTrigger) {
		    *(_QWORD *)(a1[7] + 8LL * (((unsigned int)((unsigned __int64)(a1[8] - a1[7]) >> 3) - 1) & a2)) = -1;
	    }
	}
	return old_WasInWater(a1, a2);
}

__int64 (*old_ActorHeadInWater)(_QWORD *a1, int a2);
__int64 ActorHeadInWater(_QWORD *a1, int a2) {
	if (panic) return old_ActorHeadInWater(a1, a2);
	if (!isLANGame) {
	    if (!inMenu && offWaterTrigger) {
		    *(_QWORD *)(a1[7] + 8LL * (((unsigned int)((unsigned __int64)(a1[8] - a1[7]) >> 3) - 1) & a2)) = -1;
	    }
	}
	return old_ActorHeadInWater(a1, a2);
}

__int64 (*old_WaterSplashEffect)(_QWORD *a1, int a2);
__int64 WaterSplashEffect(_QWORD *a1, int a2) {
	if (panic) return old_WaterSplashEffect(a1, a2);
	if (!isLANGame) {
	    if (!inMenu && offWaterTrigger) {
		    *(_QWORD *)(a1[7] + 8LL * (((unsigned int)((unsigned __int64)(a1[8] - a1[7]) >> 3) - 1) & a2)) = -1;
	    }
	}
	return old_WaterSplashEffect(a1, a2);
}
#endif

bool canDamageGeyser = true;
void (*old_TitleMessage_setSubtitle)(void *, std::string, void *);
void TitleMessage_setSubtitle(void *a1, std::string a2, void *a3) {
	if (canDamageGeyser) {
		if (useGeyserCooldown) {
		     if (a2 == oxorany("§8˙˙˙˙˙˙˙˙§7˙˙") || a2 == oxorany("§8˙˙˙˙˙˙˙˙˙§7˙") || a2 == oxorany("§8˙˙˙˙˙˙˙˙˙˙§7")) {
		        canKillAuraDamage = true;
		        canMobAuraDamage = true;
		        canDamageGeyser = false;
	        }
		}
	} else {
		canDamageGeyser = true;
	}
	return old_TitleMessage_setSubtitle(a1, a2, a3);
}

unsigned __int8 (*old_Block_getRenderLayer)(Block *thiz, void *a2, const vec3_ti &blockPos);
unsigned __int8 Block_getRenderLayer(Block *thiz, void *a2, const vec3_ti &blockPos) {
    if (inMenu) return old_Block_getRenderLayer(thiz, a2, blockPos);
	if (xrayDefault && !panic) {
    BlockType *v5 = thiz->getBlockTypeClassCustom();
    if (!v5) return old_Block_getRenderLayer(thiz, a2, blockPos);

    #if defined(__ARM_ARCH_7A__)
    const std::string *blockName = (const std::string *)((char *)v5 + 4);
    #else
    const std::string *blockName = (const std::string *)((char *)v5 + 8);
    #endif

    if (!blockName || blockName->empty()) return old_Block_getRenderLayer(thiz, a2, blockPos);

    std::string blockView = *blockName;
    vec3_t orePosition = {(float)blockPos.x, (float)blockPos.y, (float)blockPos.z};
    vec3_t camPos = {CameraPos.x, CameraPos.y, CameraPos.z};
    float distanceToBlock = distanceTo(&camPos, &orePosition);
    
    if (allowToXrayRender(blockView)) {
        if (distanceToBlock <= 32.0f) {
            // lo llaman los hilos que arman los chunks
            std::lock_guard<std::mutex> oreLock(g_oreMutex);
            bool alreadyExists = false;
            for (XrayOres existingOre : renderOresESP) {
                if (existingOre.orePos.x == blockPos.x && 
                    existingOre.orePos.y == blockPos.y && 
                    existingOre.orePos.z == blockPos.z) {
                    alreadyExists = true;
                    break;
                }
            }
            
            if (!alreadyExists) {
                renderOresESP.push_back({blockView, blockPos, {(float)blockPos.x, (float)blockPos.y, (float)blockPos.z}, GetOreColor(blockView)});
            }
        } 
    }
	}
    return old_Block_getRenderLayer(thiz, a2, blockPos);
}

void (*old_BaseActorRenderer_renderText)(void *a1, void *a2, void *a3, void *a4, void *a5, void *a6);
void BaseActorRenderer_renderText(void *a1, void *a2, void *a3, void *a4, void *a5, void *a6) {
	if (panic) return old_BaseActorRenderer_renderText(a1, a2, a3, a4, a5, a6);
	if (esp && espNametag && inHudScreen) {
		std::string currentNameTag = *static_cast<std::string*>(a3);
	    for (PlayerStruct player : nearPlayerList) {
			if (player.isBot) continue;
			if (currentNameTag.find(player.nickname) != std::string::npos || currentNameTag == player.nameTag) {
				return;
			}
	    }
	}
    return old_BaseActorRenderer_renderText(a1, a2, a3, a4, a5, a6);
}



#include "hotkeys.h"
#include "crashdump_gatyo.h"



pthread_t cheatThread;
bool isHackLoaded = false;
void *hack_thread(void *) {
    if (!isHackLoaded) {
    ProcMap mineMap;
    do {
        mineMap = KittyMemory::getLibraryMap(MineLib);
		handle = dlopen(OBFUSCATE("libminecraftpe.so"), RTLD_LAZY);
    } while (!mineMap.isValid());
	
	RenderHook();
	CrashDumpInit();
	TelemetryInit();
	WorldRenderInstall();
	ShadersInstall();
	AmbienceInstall();
	NetInstall();
	IrisInstall();
	
	#if defined(__aarch64__)

    DobbyHook(reinterpret_cast<void*>((const void*(*)(...))dlsym(handle, OBFUSCATE("Java_com_mojang_minecraftpe_MainActivity_nativeKeyHandler"))), reinterpret_cast<void*>(new_Java_com_mojang_minecraftpe_MainActivity_nativeKeyHandler), reinterpret_cast<void**>(&old_Java_com_mojang_minecraftpe_MainActivity_nativeKeyHandler));
	hexPatches.NativeKeyHandler = MemoryPatch::createWithHex(MineLib, Offsets64::NativeKeyHandler, "C0 03 5F D6");
	hexPatches.NativeKeyHandler.Modify();
	
	A64HookFunction((void *)getAbsoluteAddress(MineLib, Offsets64::NoNametags), (void *) BaseActorRenderer_renderText, (void **) &old_BaseActorRenderer_renderText);
	
	hexPatches.NoCaveVignette = MemoryPatch::createWithHex(MineLib, Offsets64::VignetteRenderer, "C0 03 5F D6");
	
	// Velocity: el empuje se escala en el hook (antes era un parche RET)
	A64HookFunction((void *)getAbsoluteAddress(MineLib, Offsets64::LerpMotion), (void *) ActorLerpMotion, (void **) &old_ActorLerpMotion);
	
	hexPatches.FullBright = MemoryPatch::createWithHex(MineLib, Offsets64::FullBright, "88 56 A8 52 00 01 27 1E C0 03 5F D6");//return 999.0f
	A64HookFunction((void *)getAbsoluteAddress(MineLib, Offsets64::Block_getRenderLayer), (void *) Block_getRenderLayer, (void **) &old_Block_getRenderLayer);
	
    A64HookFunction((void *)getAbsoluteAddress(MineLib, Offsets64::ClientInstanceOnTick), (void *) ClientInstance_onTick, (void **) &old_ClientInstance_onTick);
	
    A64HookFunction((void *)getAbsoluteAddress(MineLib, Offsets64::Subtitle), (void *) TitleMessage_setSubtitle, (void **) &old_TitleMessage_setSubtitle);
	
    A64HookFunction((void *)getAbsoluteAddress(MineLib, Offsets64::ShowPaperdoll), (void *) HudPlayerRenderer_update, (void **) &old_HudPlayerRenderer_update);
	
    A64HookFunction((void *)getAbsoluteAddress(MineLib, Offsets64::SetupFog), (void *) LevelRendererPlayer_setupFog, (void **) &old_LevelRendererPlayer_setupFog);
	
    A64HookFunction((void *)getAbsoluteAddress(MineLib, Offsets64::GetMaxPlayers), (void *) AppPlatform_getMaxPlayers, (void **) &old_AppPlatform_getMaxPlayers);
	
    A64HookFunction((void *)getAbsoluteAddress(MineLib, Offsets64::UnlockMarket), (void *) Entitlement_UnlockMarket, (void **) &old_Entitlement_UnlockMarket);
	
	A64HookFunction((void *)getAbsoluteAddress(MineLib, Offsets64::InMainMenu), (void *) InMainMenu, (void **) &old_InMainMenu);
	A64HookFunction((void *)getAbsoluteAddress(MineLib, Offsets64::InLanGame1), (void *) InLanGame1, (void **) &old_InLanGame1);
	A64HookFunction((void *)getAbsoluteAddress(MineLib, Offsets64::InLanGame2), (void *) InLanGame2, (void **) &old_InLanGame2);
	
	A64HookFunction((void *)getAbsoluteAddress(MineLib, Offsets64::Fov), (void *) PlayerFov, (void **) &old_PlayerFov);

	A64HookFunction((void *)getAbsoluteAddress(MineLib, Offsets64::FogState), (void *) LevelRendererCamera_FogState, (void **) &old_LevelRendererCamera_FogState);

	hexPatches.Font0 = MemoryPatch::createWithHex(MineLib, Offsets64::Font, "00 00 00 3F");//0
	hexPatches.Font1 = MemoryPatch::createWithHex(MineLib, Offsets64::Font, "9A 99 19 3F");//1
	hexPatches.Font2 = MemoryPatch::createWithHex(MineLib, Offsets64::Font, "33 33 33 3F");//2
	hexPatches.Font3 = MemoryPatch::createWithHex(MineLib, Offsets64::Font, "CD CC 4C 3F");//3
	hexPatches.Font4 = MemoryPatch::createWithHex(MineLib, Offsets64::Font, "66 66 66 3F");//4
	hexPatches.Font5 = MemoryPatch::createWithHex(MineLib, Offsets64::Font, "00 00 80 3F");//5
	hexPatches.Font6 = MemoryPatch::createWithHex(MineLib, Offsets64::Font, "CD CC 8C 3F");//6
	hexPatches.Font7 = MemoryPatch::createWithHex(MineLib, Offsets64::Font, "9A 99 99 3F");//7
	hexPatches.Font8 = MemoryPatch::createWithHex(MineLib, Offsets64::Font, "66 66 A6 3F");//8
	hexPatches.Font9 = MemoryPatch::createWithHex(MineLib, Offsets64::Font, "33 33 B3 3F");//9
	hexPatches.Font10 = MemoryPatch::createWithHex(MineLib, Offsets64::Font, "00 00 C0 3F");//10
	
	A64HookFunction((void *)getAbsoluteAddress(MineLib, Offsets64::FastDrop), (void *) DropItemTime, (void **) &old_DropItemTime);
	
	hexPatches.NoHurtCam = MemoryPatch::createWithHex(MineLib, Offsets64::NoHurtCam, "C0 03 5F D6");
	
	hexPatches.NoCamDistortion = MemoryPatch::createWithHex(MineLib, Offsets64::NoCamDistortion, "C0 03 5F D6");
	
	hexPatches.NoBoatRotation = MemoryPatch::createWithHex(MineLib, Offsets64::NoBoatRotation, "C0 03 5F D6");
	
	hexPatches.NoCamSleep = MemoryPatch::createWithHex(MineLib, Offsets64::NoCamSleep, "C0 03 5F D6");
	
	hexPatches.PlaceCamera = MemoryPatch::createWithHex(MineLib, Offsets64::PlaceCamera, "C0 03 5F D6");
	
	A64HookFunction((void *)getAbsoluteAddress(MineLib, Offsets64::SpeedHack), (void *) SpeedHack, (void **) &old_SpeedHack);
	
	A64HookFunction((void *)getAbsoluteAddress(MineLib, Offsets64::NormalTick), (void*) NormalTick, (void**) &old_NormalTick);
	A64HookFunction((void *)getAbsoluteAddress(MineLib, Offsets64::Intersects), (void*) Intersects, (void**) &old_Intersects);
	A64HookFunction((void *)getAbsoluteAddress(MineLib, Offsets64::PlayerAuthInput), (void *) PlayerAuthInputPacket, (void **) &old_PlayerAuthInputPacket);
	A64HookFunction((void *)getAbsoluteAddress(MineLib, GatyoChat::TextPacketWrite), (void *) TextPacketWrite, (void **) &old_TextPacketWrite);
	A64HookFunction((void *)getAbsoluteAddress(MineLib, GatyoPop::HandleActorEvent), (void *) HandleActorEvent, (void **) &old_HandleActorEvent);
	A64HookFunction((void *)getAbsoluteAddress(MineLib, GatyoPop::HandleLevelEvent), (void *) HandleLevelEvent, (void **) &old_HandleLevelEvent);
	WelcomerInstallHooks();
	OffhandInstallHooks();  // InventoryContent/InventorySlot/MobEquipment de la segunda mano
	A64HookFunction((void *)getAbsoluteAddress(MineLib, Offsets64::Attack), (void *) GameMode_attack, (void **) &old_GameMode_attack);
	A64HookFunction((void *)getAbsoluteAddress(MineLib, Offsets64::HandleDestroyOrAttack), (void *) HandleDestroyOrAttack, (void **) &old_HandleDestroyOrAttack);
	
	A64HookFunction((void *)getAbsoluteAddress(MineLib, Offsets64::WaterTrigger1), (void *) WasInWater, (void **) &old_WasInWater);
	A64HookFunction((void *)getAbsoluteAddress(MineLib, Offsets64::WaterTrigger2), (void *) ActorHeadInWater, (void **) &old_ActorHeadInWater);
	A64HookFunction((void *)getAbsoluteAddress(MineLib, Offsets64::WaterTrigger3), (void *) WaterSplashEffect, (void **) &old_WaterSplashEffect);
	
	hexPatches.SlowDownTriggers = MemoryPatch::createWithHex(MineLib, Offsets64::SlowDownTriggers, "C0 03 5F D6");
	
	A64HookFunction((void *)getAbsoluteAddress(MineLib, Offsets64::JumpHack), (void *) JumpHack, (void **) &old_JumpHack);
	
	A64HookFunction((void *)getAbsoluteAddress(MineLib, Offsets64::WaterSpeed), (void *) WaterSpeed, (void **) &old_WaterSpeed);
	
	A64HookFunction((void *)getAbsoluteAddress(MineLib, Offsets64::LavaSpeed), (void *) LavaSpeed, (void **) &old_LavaSpeed);
	
	hexPatches.NoSlowDown = MemoryPatch::createWithHex(MineLib, Offsets64::NoSlowDown, "C0 03 5F D6");
	
	hexPatches.WaterDrown = MemoryPatch::createWithHex(MineLib, Offsets64::WaterDrown, "C0 03 5F D6");
	
	hexPatches.LavaDrown = MemoryPatch::createWithHex(MineLib, Offsets64::LavaDrown, "C0 03 5F D6");
	
	A64HookFunction((void *)getAbsoluteAddress(MineLib, Offsets64::Gravity), (void *) Gravity, (void **) &old_Gravity);
	
	hexPatches.Noclip = MemoryPatch::createWithHex(MineLib, Offsets64::Noclip, "C0 03 5F D6");
	
	hexPatches.AutoClickMine = MemoryPatch::createWithHex(MineLib, Offsets64::AutoClickMine, "C0 03 5F D6");
	
	A64HookFunction((void *)getAbsoluteAddress(MineLib, Offsets64::FastBridge), (void *) GameMode_FastBridge, (void **) &old_GameMode_FastBridge);
	
	A64HookFunction((void *)getAbsoluteAddress(MineLib, Offsets64::BlockReach), (void *) GameMode_BlockReach, (void **) &old_GameMode_BlockReach);
	// FastUse y EatFix: el uso de items del jugador
	A64HookFunction((void *)getAbsoluteAddress(MineLib, Cp::GameModeUseItem), (void *) GameMode_useItem, (void **) &old_GameMode_useItem);
	A64HookFunction((void *)getAbsoluteAddress(MineLib, Cp::GameModeReleaseUsingItem), (void *) GameMode_releaseUsingItem, (void **) &old_GameMode_releaseUsingItem);
	A64HookFunction((void *)getAbsoluteAddress(MineLib, Ex::GameModeStartDestroy), (void *) GameMode_startDestroy, (void **) &old_GameMode_startDestroy);
	A64HookFunction((void *)getAbsoluteAddress(MineLib, Ex::GameModeContinueDestroy), (void *) GameMode_continueDestroy, (void **) &old_GameMode_continueDestroy);
	A64HookFunction((void *)getAbsoluteAddress(MineLib, Offsets64::AutoClickMine), (void *) GameMode_stopDestroy, (void **) &old_GameMode_stopDestroy);
	ViewModelInstallHooks();
	ShulkerPreviewInstallHooks();
	
	hexPatches.XrayCameraThird = MemoryPatch::createWithHex(MineLib, Offsets64::XrayCameraThird, "C0 03 5F D6");
	
	hexPatches.NoEmoteUseCooldown = MemoryPatch::createWithHex(MineLib, Offsets64::IsEmoting, "00 00 80 D2 C0 03 5F D6");
	
	hexPatches.NoBlur1 = MemoryPatch::createWithHex(MineLib, Offsets64::NoBlur1, "C0 03 5F D6");
	hexPatches.NoBlur2 = MemoryPatch::createWithHex(MineLib, Offsets64::NoBlur2, "C0 03 5F D6");

#elif defined(__ARM_ARCH_7A__)

    DobbyHook(reinterpret_cast<void*>((const void*(*)(...))dlsym(handle, OBFUSCATE("Java_com_mojang_minecraftpe_MainActivity_nativeKeyHandler"))), reinterpret_cast<void*>(new_Java_com_mojang_minecraftpe_MainActivity_nativeKeyHandler), reinterpret_cast<void**>(&old_Java_com_mojang_minecraftpe_MainActivity_nativeKeyHandler));
	hexPatches.NativeKeyHandler = MemoryPatch::createWithHex(MineLib, Offsets::NativeKeyHandler, "70 47");
	hexPatches.NativeKeyHandler.Modify();
	
	MSHookThumb((void *)getAbsoluteAddress(MineLib, Offsets::NoNametags), (void *) BaseActorRenderer_renderText, (void **) &old_BaseActorRenderer_renderText);
	
	hexPatches.NoCaveVignette = MemoryPatch::createWithHex(MineLib, Offsets::VignetteRenderer, "70 47");
	
	hexPatches.AntiKnockBack = MemoryPatch::createWithHex(MineLib, Offsets::LerpMotion, "70 47");
	
	hexPatches.FullBright = MemoryPatch::createWithHex(MineLib, Offsets::FullBright, "00 20 C4 F2 B4 20 70 47");//return 90.0f
	MSHookThumb((void *)getAbsoluteAddress(MineLib, Offsets::Block_getRenderLayer), (void *) Block_getRenderLayer, (void **) &old_Block_getRenderLayer);
	
    MSHookThumb((void *)getAbsoluteAddress(MineLib, Offsets::ClientInstanceOnTick), (void *) ClientInstance_onTick, (void **) &old_ClientInstance_onTick);
	
    MSHookThumb((void *)getAbsoluteAddress(MineLib, Offsets::Subtitle), (void *) TitleMessage_setSubtitle, (void **) &old_TitleMessage_setSubtitle);
	
    MSHookThumb((void *)getAbsoluteAddress(MineLib, Offsets::ShowPaperdoll), (void *) HudPlayerRenderer_update, (void **) &old_HudPlayerRenderer_update);
	
    MSHookThumb((void *)getAbsoluteAddress(MineLib, Offsets::SetupFog), (void *) LevelRendererPlayer_setupFog, (void **) &old_LevelRendererPlayer_setupFog);
	
    MSHookThumb((void *)getAbsoluteAddress(MineLib, Offsets::GetMaxPlayers), (void *) AppPlatform_getMaxPlayers, (void **) &old_AppPlatform_getMaxPlayers);
	
	MSHookThumb((void *)getAbsoluteAddress(MineLib, Offsets::UnlockMarket), (void *) Entitlement_UnlockMarket, (void **) &old_Entitlement_UnlockMarket);
	
	MSHookThumb((void *)getAbsoluteAddress(MineLib, Offsets::InMainMenu), (void *) InMainMenu, (void **) &old_InMainMenu);
	MSHookThumb((void *)getAbsoluteAddress(MineLib, Offsets::InLanGame1), (void *) InLanGame1, (void **) &old_InLanGame1);
	MSHookThumb((void *)getAbsoluteAddress(MineLib, Offsets::InLanGame2), (void *) InLanGame2, (void **) &old_InLanGame2);
	
	MSHookThumb((void *)getAbsoluteAddress(MineLib, Offsets::Fov), (void *) PlayerFov, (void **) &old_PlayerFov);

	MSHookThumb((void *)getAbsoluteAddress(MineLib, Offsets::FogState), (void *) LevelRendererCamera_FogState, (void **) &old_LevelRendererCamera_FogState);

	hexPatches.Font0 = MemoryPatch::createWithHex(MineLib, Offsets::Font, "00 00 00 3F");//0
	hexPatches.Font1 = MemoryPatch::createWithHex(MineLib, Offsets::Font, "9A 99 19 3F");//1
	hexPatches.Font2 = MemoryPatch::createWithHex(MineLib, Offsets::Font, "33 33 33 3F");//2
	hexPatches.Font3 = MemoryPatch::createWithHex(MineLib, Offsets::Font, "CD CC 4C 3F");//3
	hexPatches.Font4 = MemoryPatch::createWithHex(MineLib, Offsets::Font, "66 66 66 3F");//4
	hexPatches.Font5 = MemoryPatch::createWithHex(MineLib, Offsets::Font, "00 00 80 3F");//5
	hexPatches.Font6 = MemoryPatch::createWithHex(MineLib, Offsets::Font, "CD CC 8C 3F");//6
	hexPatches.Font7 = MemoryPatch::createWithHex(MineLib, Offsets::Font, "9A 99 99 3F");//7
	hexPatches.Font8 = MemoryPatch::createWithHex(MineLib, Offsets::Font, "66 66 A6 3F");//8
	hexPatches.Font9 = MemoryPatch::createWithHex(MineLib, Offsets::Font, "33 33 B3 3F");//9
	hexPatches.Font10 = MemoryPatch::createWithHex(MineLib, Offsets::Font, "00 00 C0 3F");//10
	
	MSHookThumb((void *)getAbsoluteAddress(MineLib, Offsets::FastDrop), (void *) DropItemTime, (void **) &old_DropItemTime);
	
	hexPatches.NoHurtCam = MemoryPatch::createWithHex(MineLib, Offsets::NoHurtCam, "70 47");
	
	hexPatches.NoCamDistortion = MemoryPatch::createWithHex(MineLib, Offsets::NoCamDistortion, "70 47");
	
	hexPatches.NoBoatRotation = MemoryPatch::createWithHex(MineLib, Offsets::NoBoatRotation, "70 47");
	
	hexPatches.NoCamSleep = MemoryPatch::createWithHex(MineLib, Offsets::NoCamSleep, "70 47");
	
	hexPatches.PlaceCamera = MemoryPatch::createWithHex(MineLib, Offsets::PlaceCamera, "70 47");
	
	MSHookThumb((void *)getAbsoluteAddress(MineLib, Offsets::SpeedHack), (void *) SpeedHack, (void **) &old_SpeedHack);
	
	MSHookThumb((void *)getAbsoluteAddress(MineLib, Offsets::NormalTick), (void *) NormalTick, (void **) &old_NormalTick);
	MSHookThumb((void *)getAbsoluteAddress(MineLib, Offsets::Intersects), (void*) Intersects, (void**) &old_Intersects);
	MSHookThumb((void *)getAbsoluteAddress(MineLib, Offsets::PlayerAuthInput), (void*) PlayerAuthInputPacket, (void**) &old_PlayerAuthInputPacket);
	
	MSHookThumb((void *)getAbsoluteAddress(MineLib, Offsets::WaterTrigger1), (void *) WasInWater, (void **) &old_WasInWater);
	MSHookThumb((void *)getAbsoluteAddress(MineLib, Offsets::WaterTrigger2), (void *) ActorHeadInWater, (void **) &old_ActorHeadInWater);
	MSHookThumb((void *)getAbsoluteAddress(MineLib, Offsets::WaterTrigger3), (void *) WaterSplashEffect, (void **) &old_WaterSplashEffect);
	
	hexPatches.SlowDownTriggers = MemoryPatch::createWithHex(MineLib, Offsets::SlowDownTriggers, "70 47");
	
	MSHookThumb((void *)getAbsoluteAddress(MineLib, Offsets::JumpHack), (void *) JumpHack, (void **) &old_JumpHack);
	
	MSHookThumb((void *)getAbsoluteAddress(MineLib, Offsets::WaterSpeed), (void *) WaterSpeed, (void **) &old_WaterSpeed);
	
	MSHookThumb((void *)getAbsoluteAddress(MineLib, Offsets::LavaSpeed), (void *) LavaSpeed, (void **) &old_LavaSpeed);
	
	hexPatches.NoSlowDown = MemoryPatch::createWithHex(MineLib, Offsets::NoSlowDown, "70 47");
	
	hexPatches.WaterDrown = MemoryPatch::createWithHex(MineLib, Offsets::WaterDrown, "70 47");
	
	hexPatches.LavaDrown = MemoryPatch::createWithHex(MineLib, Offsets::LavaDrown, "70 47");
	
	MSHookThumb((void *)getAbsoluteAddress(MineLib, Offsets::Gravity), (void *) Gravity, (void **) &old_Gravity);
	
	hexPatches.Noclip = MemoryPatch::createWithHex(MineLib, Offsets::Noclip, "70 47");
	
	hexPatches.AutoClickMine = MemoryPatch::createWithHex(MineLib, Offsets::AutoClickMine, "70 47");
	
	MSHookThumb((void *)getAbsoluteAddress(MineLib, Offsets::FastBridge), (void *) GameMode_FastBridge, (void **) &old_GameMode_FastBridge);
	
	MSHookThumb((void *)getAbsoluteAddress(MineLib, Offsets::BlockReach), (void *) GameMode_BlockReach, (void **) &old_GameMode_BlockReach);
	
	hexPatches.XrayCameraThird = MemoryPatch::createWithHex(MineLib, Offsets::XrayCameraThird, "70 47");
	
	hexPatches.NoEmoteUseCooldown = MemoryPatch::createWithHex(MineLib, Offsets::IsEmoting, "00 20 70 47");
	
	hexPatches.NoBlur1 = MemoryPatch::createWithHex(MineLib, Offsets::NoBlur1, "70 47");
	hexPatches.NoBlur2 = MemoryPatch::createWithHex(MineLib, Offsets::NoBlur2, "70 47");
	
#else

    MSHookX86_64(reinterpret_cast<void*>((const void*(*)(...))dlsym(handle, OBFUSCATE("Java_com_mojang_minecraftpe_MainActivity_nativeKeyHandler"))), reinterpret_cast<void*>(new_Java_com_mojang_minecraftpe_MainActivity_nativeKeyHandler), reinterpret_cast<void**>(&old_Java_com_mojang_minecraftpe_MainActivity_nativeKeyHandler));
	hexPatches.NativeKeyHandler = MemoryPatch::createWithHex(MineLib, Offsets86_64::NativeKeyHandler, "C3");
	hexPatches.NativeKeyHandler.Modify();
	
	hexPatches.AntiKnockBack = MemoryPatch::createWithHex(MineLib, Offsets86_64::LerpMotion, "C3");
	
	hexPatches.FullBright = MemoryPatch::createWithHex(MineLib, Offsets86_64::FullBright, "B8 00 D0 77 44 66 0F 6E C0 C3");//return 999.0f
	hexPatches.SmoothLight = MemoryPatch::createWithHex(MineLib, Offsets86_64::SmoothLight, "31 C0 C3");//return 0
	MSHookX86_64((void *)getAbsoluteAddress(MineLib, Offsets86_64::Block_getRenderLayer), (void *) Block_getRenderLayer, (void **) &old_Block_getRenderLayer);
	
    MSHookX86_64((void *)getAbsoluteAddress(MineLib, Offsets86_64::ClientInstanceOnTick), (void *) ClientInstance_onTick, (void **) &old_ClientInstance_onTick);

    MSHookX86_64((void *)getAbsoluteAddress(MineLib, Offsets86_64::Subtitle), (void *) TitleMessage_setSubtitle, (void **) &old_TitleMessage_setSubtitle);
	
    MSHookX86_64((void *)getAbsoluteAddress(MineLib, Offsets86_64::ShowPaperdoll), (void *) HudPlayerRenderer_update, (void **) &old_HudPlayerRenderer_update);
	
    MSHookX86_64((void *)getAbsoluteAddress(MineLib, Offsets86_64::SetupFog), (void *) LevelRendererPlayer_setupFog, (void **) &old_LevelRendererPlayer_setupFog);
	
    MSHookX86_64((void *)getAbsoluteAddress(MineLib, Offsets86_64::GetMaxPlayers), (void *) AppPlatform_getMaxPlayers, (void **) &old_AppPlatform_getMaxPlayers);
	
    MSHookX86_64((void *)getAbsoluteAddress(MineLib, Offsets86_64::UnlockMarket), (void *) Entitlement_UnlockMarket, (void **) &old_Entitlement_UnlockMarket);
	
	MSHookX86_64((void *)getAbsoluteAddress(MineLib, Offsets86_64::InMainMenu), (void *) InMainMenu, (void **) &old_InMainMenu);
	MSHookX86_64((void *)getAbsoluteAddress(MineLib, Offsets86_64::InGame), (void *) InGame, (void **) &old_InGame);
	MSHookX86_64((void *)getAbsoluteAddress(MineLib, Offsets86_64::InLanGame1), (void *) InLanGame1, (void **) &old_InLanGame1);
	MSHookX86_64((void *)getAbsoluteAddress(MineLib, Offsets86_64::InLanGame2), (void *) InLanGame2, (void **) &old_InLanGame2);
	
	MSHookX86_64((void *)getAbsoluteAddress(MineLib, Offsets86_64::Fov), (void *) PlayerFov, (void **) &old_PlayerFov);

	MSHookX86_64((void *)getAbsoluteAddress(MineLib, Offsets86_64::FogState), (void *) LevelRendererCamera_FogState, (void **) &old_LevelRendererCamera_FogState);

	hexPatches.Font0 = MemoryPatch::createWithHex(MineLib, Offsets86_64::Font, "00 00 00 3F");//0
	hexPatches.Font1 = MemoryPatch::createWithHex(MineLib, Offsets86_64::Font, "9A 99 19 3F");//1
	hexPatches.Font2 = MemoryPatch::createWithHex(MineLib, Offsets86_64::Font, "33 33 33 3F");//2
	hexPatches.Font3 = MemoryPatch::createWithHex(MineLib, Offsets86_64::Font, "CD CC 4C 3F");//3
	hexPatches.Font4 = MemoryPatch::createWithHex(MineLib, Offsets86_64::Font, "66 66 66 3F");//4
	hexPatches.Font5 = MemoryPatch::createWithHex(MineLib, Offsets86_64::Font, "00 00 80 3F");//5
	hexPatches.Font6 = MemoryPatch::createWithHex(MineLib, Offsets86_64::Font, "CD CC 8C 3F");//6
	hexPatches.Font7 = MemoryPatch::createWithHex(MineLib, Offsets86_64::Font, "9A 99 99 3F");//7
	hexPatches.Font8 = MemoryPatch::createWithHex(MineLib, Offsets86_64::Font, "66 66 A6 3F");//8
	hexPatches.Font9 = MemoryPatch::createWithHex(MineLib, Offsets86_64::Font, "33 33 B3 3F");//9
	hexPatches.Font10 = MemoryPatch::createWithHex(MineLib, Offsets86_64::Font, "00 00 C0 3F");//10
	
	MSHookX86_64((void *)getAbsoluteAddress(MineLib, Offsets86_64::FastDrop), (void *) DropItemTime, (void **) &old_DropItemTime);
	
	hexPatches.NoHurtCam = MemoryPatch::createWithHex(MineLib, Offsets86_64::NoHurtCam, "C3");
	
	hexPatches.NoCamDistortion = MemoryPatch::createWithHex(MineLib, Offsets86_64::NoCamDistortion, "C3");
	
	hexPatches.NoBoatRotation = MemoryPatch::createWithHex(MineLib, Offsets86_64::NoBoatRotation, "C3");
	
	hexPatches.NoCamSleep = MemoryPatch::createWithHex(MineLib, Offsets86_64::NoCamSleep, "C3");
	
	hexPatches.PlaceCamera = MemoryPatch::createWithHex(MineLib, Offsets86_64::PlaceCamera, "C3");
	
	MSHookX86_64((void *)getAbsoluteAddress(MineLib, Offsets86_64::SpeedHack), (void *) SpeedHack, (void **) &old_SpeedHack);
	
	MSHookX86_64((void *)getAbsoluteAddress(MineLib, Offsets86_64::NormalTick), (void*) NormalTick, (void**) &old_NormalTick);
	MSHookX86_64((void *)getAbsoluteAddress(MineLib, Offsets86_64::Intersects), (void*) Intersects, (void**) &old_Intersects);
	MSHookX86_64((void *)getAbsoluteAddress(MineLib, Offsets86_64::PlayerAuthInput), (void *) PlayerAuthInputPacket, (void **) &old_PlayerAuthInputPacket);
	
	MSHookX86_64((void *)getAbsoluteAddress(MineLib, Offsets86_64::WaterTrigger1), (void *) WasInWater, (void **) &old_WasInWater);
	MSHookX86_64((void *)getAbsoluteAddress(MineLib, Offsets86_64::WaterTrigger2), (void *) ActorHeadInWater, (void **) &old_ActorHeadInWater);
	MSHookX86_64((void *)getAbsoluteAddress(MineLib, Offsets86_64::WaterTrigger3), (void *) WaterSplashEffect, (void **) &old_WaterSplashEffect);
	
	hexPatches.SlowDownTriggers = MemoryPatch::createWithHex(MineLib, Offsets86_64::SlowDownTriggers, "C3");
	
	MSHookX86_64((void *)getAbsoluteAddress(MineLib, Offsets86_64::JumpHack), (void *) JumpHack, (void **) &old_JumpHack);
	
	MSHookX86_64((void *)getAbsoluteAddress(MineLib, Offsets86_64::ElytraSpeed), (void *) ElytraSpeed, (void **) &old_ElytraSpeed);
	
	MSHookX86_64((void *)getAbsoluteAddress(MineLib, Offsets86_64::WaterSpeed), (void *) WaterSpeed, (void **) &old_WaterSpeed);
	
	MSHookX86_64((void *)getAbsoluteAddress(MineLib, Offsets86_64::LavaSpeed), (void *) LavaSpeed, (void **) &old_LavaSpeed);
	
	hexPatches.NoSlowDown = MemoryPatch::createWithHex(MineLib, Offsets86_64::NoSlowDown, "C3");
	
	hexPatches.WaterDrown = MemoryPatch::createWithHex(MineLib, Offsets86_64::WaterDrown, "C3");
	
	hexPatches.LavaDrown = MemoryPatch::createWithHex(MineLib, Offsets86_64::LavaDrown, "C3");
	
	MSHookX86_64((void *)getAbsoluteAddress(MineLib, Offsets86_64::BoatSpeed), (void *) BoatSpeed, (void **) &old_BoatSpeed);
	
	MSHookX86_64((void *)getAbsoluteAddress(MineLib, Offsets86_64::Gravity), (void *) Gravity, (void **) &old_Gravity);
	
	hexPatches.Noclip = MemoryPatch::createWithHex(MineLib, Offsets86_64::Noclip, "C3");
	
	hexPatches.AutoClickMine = MemoryPatch::createWithHex(MineLib, Offsets86_64::AutoClickMine, "C3");
	
	MSHookX86_64((void *)getAbsoluteAddress(MineLib, Offsets86_64::FastBridge), (void *) GameMode_FastBridge, (void **) &old_GameMode_FastBridge);
	
	MSHookX86_64((void *)getAbsoluteAddress(MineLib, Offsets86_64::BlockReach), (void *) GameMode_BlockReach, (void **) &old_GameMode_BlockReach);
	
	hexPatches.XrayCameraThird = MemoryPatch::createWithHex(MineLib, Offsets86_64::XrayCameraThird, "C3");
	
	hexPatches.NoEmoteUseCooldown = MemoryPatch::createWithHex(MineLib, Offsets86_64::IsEmoting, "48 C7 C0 00 00 00 00 C3");
	
	hexPatches.NoBlur1 = MemoryPatch::createWithHex(MineLib, Offsets86_64::NoBlur1, "C3");
	hexPatches.NoBlur2 = MemoryPatch::createWithHex(MineLib, Offsets86_64::NoBlur2, "C3");
	
#endif
	
    isHackLoaded = true;
    return NULL;
	} else {
		pthread_kill(cheatThread, SIGUSR1);
	}
}

JNIEXPORT jint JNICALL
JNI_OnLoad(JavaVM *vm, void *reserved) {
    JNIEnv *env;
    vm->GetEnv((void **) &env, JNI_VERSION_1_6);
    g_telVm = vm;  // telemetria: HTTP por JNI desde su hilo

    // Create a new thread so it does not block the main thread, means the game would not freeze
    pthread_create(&cheatThread, NULL, hack_thread, NULL);

    return JNI_VERSION_1_6;
}



JNIEXPORT void JNICALL
JNI_OnUnload(JavaVM *vm, void *reserved) {}


extern "C" JNIEXPORT jint JNICALL
Java_com_mojang_minecraftpe_platforms_Platform2_getGlassCaptureRate(JNIEnv*, jclass) {
    return GatyoLiquid::captureRate.load();
}

extern "C" JNIEXPORT void JNICALL
Java_com_mojang_minecraftpe_platforms_Platform2_submitGlassBackdrop(JNIEnv* env, jclass, jobject buffer,
        jint width, jint height, jint stride, jint x, jint y, jint viewWidth, jint viewHeight) {
    if (!buffer || width < 1 || height < 1 || width > 1920 || height > 1920 || stride < width*4 || stride > 16384) return;
    const auto* pixels = (const unsigned char*)env->GetDirectBufferAddress(buffer);
    const jlong capacity = env->GetDirectBufferCapacity(buffer);
    if (!pixels || capacity < jlong(stride)*height) return;
    // Bitmap row padding is not part of the RGBA image consumed by GLES.
    if (stride == width*4) {
        GatyoLiquid::SubmitBackdrop(pixels,size_t(capacity),width,height,ImVec4(x,y,viewWidth,viewHeight));
    } else {
        std::vector<unsigned char> packed(size_t(width)*height*4);
        for (int row=0; row<height; ++row) memcpy(packed.data()+size_t(row)*width*4,pixels+size_t(row)*stride,size_t(width)*4);
        GatyoLiquid::SubmitBackdrop(packed.data(),packed.size(),width,height,ImVec4(x,y,viewWidth,viewHeight));
    }
}
