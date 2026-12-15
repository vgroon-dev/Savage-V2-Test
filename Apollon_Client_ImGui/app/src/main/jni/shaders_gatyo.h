#pragma once
// Shaders: el modulo Shaders de Miu (Miu(1).dll, "Player and crystal visual
// effects") pasado a GLES.
//
// Lo que hace Miu en D3D12: dibuja los modelos de los jugadores y los
// cristales en una mascara fuera de pantalla y despues la compone sobre la
// imagen con un shader: contorno por dilatacion de 8 muestras, relleno solido,
// la imagen del modelo, humo azul (fbm), pulso, barrido de luz y halo exterior.
// El shader de composicion de aca es ese HLSL (el bloque con maskTexture /
// OutlineData) pasado a GLSL ES 3.00, con los mismos numeros.
//
// Como se hace en Android (bgfx sobre GLES; el hilo de render no sabe que
// actor esta dibujando):
//  1. El hilo del juego publica en cada tick los pies de cada objetivo: la
//     posicion anterior del tick pasado y la anterior y la actual del
//     StateVector. El frame que se dibuja cae en ese tramo.
//  2. En el hook de glDrawElementsInstanced (Chams.h), en cada dibujo de un
//     programa de actor (atributo a_indices) o de item (uniform
//     MultiplicativeTintColor) se lee u_model[0]. Su traslacion es la posicion
//     del modelo relativa al origen de render, el mismo del terreno (los dos
//     usan el mismo u_view), y worldrender saca ese origen exacto del terreno
//     en cada frame. Si cae sobre un objetivo, despues del dibujo original se
//     repite el mismo dibujo (mismo programa, uniforms, texturas y VAO) en el
//     FBO de la mascara: color = el modelo tal como se ve, alfa = cobertura.
//  3. La mascara se compone sobre el framebuffer donde se dibujaron los
//     objetivos en cuanto el juego termina con ellos: antes del primer dibujo
//     de UI o blit (programa sin u_model ni atributos de mundo), antes de la
//     mano en primera persona, antes de cambiar de framebuffer y, como ultimo
//     recurso, en eglSwapBuffers.
//  4. Todo el estado GL que se toca se guarda y se devuelve igual: bgfx lo
//     tiene cacheado y si algo queda distinto el juego dibuja mal.
//
// "A traves de paredes" apagado: la mascara usa la profundidad del juego (se
// engancha el mismo depth del FBO del mundo a un segundo FBO de la mascara).
// Si el juego dibuja en el framebuffer de la ventana o con MSAA no se puede, y
// se sigue viendo a traves de paredes (lo dice la linea de estado).

#include <unordered_map>
#include <sys/syscall.h>
#include <unistd.h>

// glBindFramebuffer original (ShadersInstall lo engancha): las llamadas propias
// van por aca para no pasar por el hook.
void (*old_glBindFramebuffer)(GLenum, GLuint) = nullptr;
static void ShBind(GLenum target, GLuint framebuffer) {
	if (old_glBindFramebuffer) old_glBindFramebuffer(target, framebuffer);
	else glBindFramebuffer(target, framebuffer);  // todavia sin hook
}

// ---------------------------------------------------------------------------
// Ajustes
// ---------------------------------------------------------------------------
// relleno: 0 solo contorno, 1 solido, 2 imagen, 3 humo azul, 4 degradado,
// 5 arcoiris, 6 holograma, 7 galaxia, 8 fuego, 9 escudo hexagonal,
// 10 brillo interno, 11 aurora, 12 cromo
int shdMode = 1;
// contorno: 0 solido, 1 arcoiris, 2 degradado, 3 neon, 4 hormigas,
// 5 electrico, 6 fuego, 7 doble, 8 cometa
int shdEdgeStyle = 0;
bool shdPlayers = true, shdCrystals = true, shdSelf = false, shdHands = true, shdUi = true, shdWalls = true;
float shdEdgeColor[4] = {1.0f, 1.0f, 1.0f, 1.0f};
float shdEdgeColor2[4] = {0.20f, 0.85f, 1.0f, 1.0f};
float shdEdgeWidth = 1.5f;
float shdEdgeSpeed = 1.0f;
// rellenos con estilo (4..12): cada uno con sus colores; opacidad, velocidad,
// densidad del patron y relieve compartidos
float shdStyleOpacity = 0.8f, shdStyleSpeed = 1.0f, shdStyleScale = 1.0f, shdShade = 0.0f;
float shdGradA[4] = {0.62f, 0.40f, 1.0f, 1.0f}, shdGradB[4] = {0.15f, 0.85f, 1.0f, 1.0f};
float shdHoloColor[4] = {0.25f, 0.90f, 1.0f, 1.0f};
float shdGalaxyA[4] = {0.60f, 0.25f, 1.0f, 1.0f}, shdGalaxyB[4] = {0.10f, 0.55f, 1.0f, 1.0f};
float shdFireA[4] = {1.0f, 0.30f, 0.03f, 1.0f}, shdFireB[4] = {1.0f, 0.85f, 0.25f, 1.0f};
float shdHexColor[4] = {0.30f, 0.80f, 1.0f, 1.0f};
float shdRimColor[4] = {0.70f, 0.45f, 1.0f, 1.0f};
float shdAuroraA[4] = {0.10f, 1.0f, 0.60f, 1.0f}, shdAuroraB[4] = {0.55f, 0.20f, 1.0f, 1.0f};
float shdChromeColor[4] = {0.85f, 0.90f, 1.0f, 1.0f};
float shdFillColor[4] = {0.62f, 0.40f, 1.0f, 1.0f};
float shdFillOpacity = 0.35f;
float shdImageColor[4] = {1.0f, 1.0f, 1.0f, 1.0f};
float shdImageOpacity = 0.85f;
float shdSmokeColor[4] = {0.35f, 0.80f, 1.0f, 1.0f};
float shdSmokeOpacity = 0.85f;
bool shdPulse = false;
float shdPulseColor[4] = {1.0f, 1.0f, 1.0f, 1.0f};
float shdPulseSpeed = 1.0f, shdPulseMin = 0.05f, shdPulseMax = 0.45f;
bool shdSweep = false;
float shdSweepSpeed = 1.0f, shdSweepOpacity = 0.7f;
bool shdGlow = false;
float shdGlowColor[4] = {0.62f, 0.40f, 1.0f, 1.0f};
float shdGlowIntensity = 2.0f, shdGlowRadius = 6.0f;

static bool ShdShowFill() { return shdMode == 1; }
static bool ShdShowImage() { return shdMode == 2; }
static bool ShdShowSmoke() { return shdMode == 3; }
static bool ShdShowGrad() { return shdMode == 4; }
static bool ShdShowHolo() { return shdMode == 6; }
static bool ShdShowGalaxy() { return shdMode == 7; }
static bool ShdShowFire() { return shdMode == 8 || shdEdgeStyle == 6; }
static bool ShdShowHex() { return shdMode == 9; }
static bool ShdShowRim() { return shdMode == 10; }
static bool ShdShowAurora() { return shdMode == 11; }
static bool ShdShowChrome() { return shdMode == 12; }
static bool ShdShowStyled() { return shdMode >= 4; }
static bool ShdShowScale() { return shdMode == 6 || shdMode == 7 || shdMode == 8 || shdMode == 9 || shdMode == 11; }
static bool ShdShowShade() { return shdMode == 1 || (shdMode >= 3 && shdMode <= 11); }
static bool ShdShowEdge1() { return shdEdgeStyle != 1 && shdEdgeStyle != 6; }
static bool ShdShowEdge2() { int s = shdEdgeStyle; return s == 2 || s == 3 || s == 4 || s == 5 || s == 7 || s == 8; }
static bool ShdShowEdgeSpeed() { return shdEdgeStyle != 0; }
static bool ShdShowPulse() { return shdPulse; }
static bool ShdShowSweep() { return shdSweep; }
static bool ShdShowGlow() { return shdGlow; }

static std::string ShadersStatus();

static const MsItem kShadersItems[] = {
	MsLabel("Relleno|Fill"),
	MsEnum("shdMode", &shdMode,
		"Solo contorno|Outline only;Sólido|Solid;Imagen|Image;Humo azul|Blue smoke;Degradado|Gradient;Arcoíris|Rainbow;Holograma|Hologram;"
		"Galaxia|Galaxy;Fuego|Fire;Escudo hexagonal|Hex shield;Brillo interno|Inner glow;Aurora|Aurora;Cromo|Chrome",
		"Relleno|Fill",
		"Cómo se ve el interior de los jugadores y los cristales. Solo contorno: sin relleno. Sólido: un color. Imagen: el modelo con su piel, también detrás de las paredes. "
		"Humo azul: humo animado. Degradado: dos colores de abajo hacia arriba con un brillo que pasa. Arcoíris: colores que se mueven. Holograma: líneas, parpadeo y cortes. "
		"Galaxia: nebulosas y estrellas que titilan. Fuego: llamas que suben por el modelo. Escudo hexagonal: celdas de energía que se encienden. "
		"Brillo interno: luz en los bordes y el centro casi transparente. Aurora: cortinas de luz. Cromo: metal que refleja el cielo.|"
		"How the inside of players and crystals looks. Outline only: no fill. Solid: one color. Image: the model with its skin, also behind walls. "
		"Blue smoke: animated smoke. Gradient: two colors from bottom to top with a passing shine. Rainbow: moving colors. Hologram: scanlines, flicker and glitches. "
		"Galaxy: nebulas and twinkling stars. Fire: flames rising through the model. Hex shield: energy cells lighting up. "
		"Inner glow: light on the edges and an almost clear center. Aurora: curtains of light. Chrome: metal reflecting the sky."),
	MsColor("shdFillColor", shdFillColor, "Color del relleno|Fill color", ShdShowFill),
	MsFloat("shdFillOpacity", &shdFillOpacity, 0.0f, 1.0f, "%.2f", "Opacidad del relleno|Fill opacity", nullptr, ShdShowFill),
	MsColor("shdImageColor", shdImageColor, "Tinte de la imagen|Image tint", ShdShowImage),
	MsFloat("shdImageOpacity", &shdImageOpacity, 0.0f, 1.0f, "%.2f", "Opacidad de la imagen|Image opacity", nullptr, ShdShowImage),
	MsColor("shdSmokeColor", shdSmokeColor, "Tinte del humo|Smoke tint", ShdShowSmoke),
	MsFloat("shdSmokeOpacity", &shdSmokeOpacity, 0.0f, 1.0f, "%.2f", "Opacidad del humo|Smoke opacity", nullptr, ShdShowSmoke),
	MsColor("shdGradA", shdGradA, "Color de abajo|Bottom color", ShdShowGrad),
	MsColor("shdGradB", shdGradB, "Color de arriba|Top color", ShdShowGrad),
	MsColor("shdHoloColor", shdHoloColor, "Color del holograma|Hologram color", ShdShowHolo),
	MsColor("shdGalaxyA", shdGalaxyA, "Nebulosa 1|Nebula 1", ShdShowGalaxy),
	MsColor("shdGalaxyB", shdGalaxyB, "Nebulosa 2|Nebula 2", ShdShowGalaxy),
	MsColor("shdFireA", shdFireA, "Color de la llama|Flame color", ShdShowFire),
	MsColor("shdFireB", shdFireB, "Centro del fuego|Fire core", ShdShowFire),
	MsColor("shdHexColor", shdHexColor, "Color del escudo|Shield color", ShdShowHex),
	MsColor("shdRimColor", shdRimColor, "Color del brillo|Glow color", ShdShowRim),
	MsColor("shdAuroraA", shdAuroraA, "Aurora abajo|Aurora bottom", ShdShowAurora),
	MsColor("shdAuroraB", shdAuroraB, "Aurora arriba|Aurora top", ShdShowAurora),
	MsColor("shdChromeColor", shdChromeColor, "Tinte del cromo|Chrome tint", ShdShowChrome),
	MsFloat("shdStyleOpacity", &shdStyleOpacity, 0.0f, 1.0f, "%.2f", "Opacidad del relleno|Fill opacity", nullptr, ShdShowStyled),
	MsFloat("shdStyleSpeed", &shdStyleSpeed, 0.0f, 4.0f, "%.1fx", "Velocidad de la animación|Animation speed", "0 = quieto.|0 = still.", ShdShowStyled),
	MsFloat("shdStyleScale", &shdStyleScale, 0.3f, 3.0f, "%.1fx", "Densidad del patrón|Pattern density",
		"Más alto, el patrón (líneas, estrellas, llamas, celdas) es más chico y se repite más. Va con el tamaño del modelo en pantalla.|"
		"Higher makes the pattern (lines, stars, flames, cells) smaller and more repeated. It follows the model's size on screen.", ShdShowScale),
	MsFloat("shdShade", &shdShade, 0.0f, 1.0f, "%.2f", "Relieve|Shading",
		"Mezcla la luz y la piel del modelo con el relleno: con más relieve se ven la forma y los detalles.|"
		"Blends the model's lighting and skin into the fill: more shading shows its shape and details.", ShdShowShade),
	MsLabel("Contorno|Outline"),
	MsEnum("shdEdgeStyle", &shdEdgeStyle,
		"Sólido|Solid;Arcoíris|Rainbow;Degradado|Gradient;Neón|Neon;Hormigas|Marching ants;Eléctrico|Electric;Fuego|Fire;Doble|Double;Cometa|Comet",
		"Estilo del contorno|Outline style",
		"Arcoíris: los colores giran alrededor del modelo. Degradado: del color del contorno (abajo) al segundo color (arriba). Neón: un tubo con el centro blanco y un halo del segundo color. "
		"Hormigas: rayas que avanzan, con el segundo color entre ellas (con opacidad 0 quedan huecos). Eléctrico: rayos que tiemblan con brillo del segundo color. "
		"Fuego: llamas que suben desde el modelo. Doble: dos líneas, la de afuera con el segundo color. Cometa: dos luces que recorren el contorno con una estela del segundo color.|"
		"Rainbow: colors spin around the model. Gradient: from the outline color (bottom) to the second color (top). Neon: a tube with a white center and a halo of the second color. "
		"Marching ants: moving dashes, with the second color between them (opacity 0 leaves gaps). Electric: trembling bolts glowing in the second color. "
		"Fire: flames rising from the model. Double: two lines, the outer one in the second color. Comet: two lights running along the outline with a trail of the second color."),
	MsColor("shdEdgeColor", shdEdgeColor, "Color del contorno|Outline color", ShdShowEdge1),
	MsColor("shdEdgeColor2", shdEdgeColor2, "Segundo color|Second color", ShdShowEdge2),
	MsFloat("shdEdgeWidth", &shdEdgeWidth, 0.0f, 6.0f, "%.1f px", "Grosor del contorno|Outline width", "0 = sin contorno.|0 = no outline."),
	MsFloat("shdEdgeSpeed", &shdEdgeSpeed, 0.0f, 4.0f, "%.1fx", "Velocidad del contorno|Outline speed", "0 = quieto.|0 = still.", ShdShowEdgeSpeed),
	MsLabel("Objetivos|Targets"),
	MsBool("shdPlayers", &shdPlayers, "Jugadores|Players"),
	MsBool("shdCrystals", &shdCrystals, "Cristales|Crystals"),
	MsBool("shdSelf", &shdSelf, "Tu jugador|Yourself", "En tercera persona, también tu propio modelo.|In third person, your own model too."),
	MsBool("shdHands", &shdHands, "Tus manos|Your hands",
		"En primera persona, tu brazo y lo que tienes en la mano, con el mismo efecto. Las manos y lo que sostienen los demás jugadores van siempre con su modelo.|"
		"In first person, your arm and what you hold, with the same effect. Other players' hands and held items always go with their model."),
	MsBool("shdUi", &shdUi, "Interfaz|Interface",
		"El joystick, los botones y los íconos de la hotbar con el mismo efecto.|The joystick, the buttons and the hotbar icons with the same effect."),
	MsBool("shdWalls", &shdWalls, "A través de paredes|Through walls",
		"Apagado, los bloques tapan el efecto. Si el juego no deja usar su profundidad, se sigue viendo a través (lo dice la línea de arriba).|"
		"When off, blocks hide the effect. If the game doesn't allow using its depth, it still shows through (the line above says so)."),
	MsLabel("Efectos|Effects"),
	MsBool("shdPulse", &shdPulse, "Pulso|Pulse", "Una luz que aparece y se apaga sobre el modelo.|A light that fades in and out over the model."),
	MsColor("shdPulseColor", shdPulseColor, "Color del pulso|Pulse color", ShdShowPulse),
	MsFloat("shdPulseSpeed", &shdPulseSpeed, 0.1f, 4.0f, "%.1f", "Pulsos por segundo|Pulses per second", nullptr, ShdShowPulse),
	MsFloat("shdPulseMin", &shdPulseMin, 0.0f, 1.0f, "%.2f", "Opacidad mínima|Minimum opacity", nullptr, ShdShowPulse),
	MsFloat("shdPulseMax", &shdPulseMax, 0.0f, 1.0f, "%.2f", "Opacidad máxima|Maximum opacity", nullptr, ShdShowPulse),
	MsBool("shdSweep", &shdSweep, "Barrido de luz|Light sweep", "Una franja de luz que baja por el modelo.|A band of light moving down the model."),
	MsFloat("shdSweepSpeed", &shdSweepSpeed, 0.1f, 4.0f, "%.1f", "Velocidad del barrido|Sweep speed", nullptr, ShdShowSweep),
	MsFloat("shdSweepOpacity", &shdSweepOpacity, 0.0f, 1.0f, "%.2f", "Brillo del barrido|Sweep brightness", nullptr, ShdShowSweep),
	MsBool("shdGlow", &shdGlow, "Brillo exterior|Outer glow", "Un halo suave por fuera del modelo y del contorno.|A soft halo outside the model and its outline."),
	MsColor("shdGlowColor", shdGlowColor, "Color del brillo|Glow color", ShdShowGlow),
	MsFloat("shdGlowIntensity", &shdGlowIntensity, 0.2f, 4.0f, "%.1f", "Intensidad del brillo|Glow intensity", nullptr, ShdShowGlow),
	MsFloat("shdGlowRadius", &shdGlowRadius, 1.0f, 16.0f, "%.0f px", "Radio del brillo|Glow radius", "Distancia por fuera del contorno.|Distance outside the outline.", ShdShowGlow),
};

MS_REGISTER(shaders, kShadersItems, ShadersStatus);

// ---------------------------------------------------------------------------
// Objetivos (hilo del juego -> hilo de render)
// ---------------------------------------------------------------------------
enum ShKind : uint8_t { SH_KIND_PLAYER, SH_KIND_CRYSTAL, SH_KIND_SELF };

struct ShTarget {
	glm::vec3 feet[3];  // pies: anterior del tick pasado, anterior y actual
	float height = 1.8f;
	uint8_t kind = SH_KIND_PLAYER;
};

static std::atomic<bool> g_shWant{false};  // modulo encendido, en un mundo y sin panico
static std::mutex g_shMutex;
static std::vector<ShTarget> g_shPub;
static double g_shPubStamp = -100.0;
static std::atomic<int> g_shPubCount{0};
static std::unordered_map<uintptr_t, glm::vec3> g_shLastPrev;  // solo el hilo del juego

static void ShadersOnNormalTick(LocalPlayer* lp, Level* level, const std::vector<Player*>& players) {
	bool on = shaders && !panic && lp && level && GaxValid(lp);
	g_shWant = on;
	if (!on) {
		if (!g_shLastPrev.empty() || g_shPubCount.load()) {
			g_shLastPrev.clear();
			std::lock_guard<std::mutex> lock(g_shMutex);
			g_shPub.clear();
			g_shPubCount = 0;
		}
		return;
	}
	std::vector<ShTarget> out;
	std::unordered_map<uintptr_t, glm::vec3> nextPrev;
	GaxV3 me = GaxPos(lp);
	auto add = [&](Actor* a, uint8_t kind, float range) {
		if (!GaxValid(a)) return;
		// StateVectorComponent: posicion + 0, anterior + 12
		const float* sv = (const float*)a->getPosition();
		glm::vec3 cur(sv[0], sv[1], sv[2]), prev(sv[3], sv[4], sv[5]);
		if (!std::isfinite(cur.x) || !std::isfinite(cur.y) || !std::isfinite(cur.z)) return;
		if (!std::isfinite(prev.x) || !std::isfinite(prev.y) || !std::isfinite(prev.z)) prev = cur;
		float dx = cur.x - me.x, dy = cur.y - me.y, dz = cur.z - me.z;
		if (dx * dx + dy * dy + dz * dz > range * range) return;
		const GaxBox& box = GaxAABB(a);
		// los jugadores tienen la posicion a la altura de los ojos; el modelo sale de los pies
		float lift = ImClamp(cur.y - box.lower.y, 0.0f, 2.5f);
		float height = ImClamp(box.upper.y - box.lower.y, 0.3f, 4.0f);
		uintptr_t key = (uintptr_t)a;
		glm::vec3 older = prev;
		auto it = g_shLastPrev.find(key);
		if (it != g_shLastPrev.end() && glm::length(it->second - prev) < 8.0f) older = it->second;
		nextPrev[key] = prev;
		ShTarget t;
		t.feet[0] = older - glm::vec3(0.0f, lift, 0.0f);
		t.feet[1] = prev - glm::vec3(0.0f, lift, 0.0f);
		t.feet[2] = cur - glm::vec3(0.0f, lift, 0.0f);
		t.height = height;
		t.kind = kind;
		out.push_back(t);
	};
	if (shdPlayers) {
		for (Player* p : players) {
			if (!p || (Actor*)p == (Actor*)lp) continue;
			add((Actor*)p, SH_KIND_PLAYER, 160.0f);
		}
	}
	if (shdSelf) add((Actor*)lp, SH_KIND_SELF, 1000.0f);
	if (shdCrystals) {
		for (Mob* mob : level->getRuntimeActorList()) {
			if (!AcIsCrystal((Actor*)mob)) continue;
			add((Actor*)mob, SH_KIND_CRYSTAL, 96.0f);
		}
	}
	g_shLastPrev.swap(nextPrev);
	std::lock_guard<std::mutex> lock(g_shMutex);
	g_shPubCount = (int)out.size();
	g_shPub.swap(out);
	g_shPubStamp = GatyoNow();
}

// ---------------------------------------------------------------------------
// Estado del hilo de render
// ---------------------------------------------------------------------------
enum ShClass : uint8_t { SH_OTHER, SH_WORLD, SH_ACTOR, SH_ITEM };
enum ShTrigger : uint8_t { SH_TRIG_NONE, SH_TRIG_UI, SH_TRIG_HAND, SH_TRIG_FBO, SH_TRIG_SWITCH, SH_TRIG_SWAP };

struct ShProg {
	uint8_t cls = SH_OTHER;
	GLint model = -1, proj = -1, view = -1;
	GLint inst[3] = {-1, -1, -1};  // i_data1..3: variante instanciada (la posicion sale de ahi, no de u_model)
	GLint mvp = -1;                 // u_modelViewProj (sin u_proj: la proyeccion sale de aca)
	char flags[12] = {0};           // para el diagnostico: a_indices, tinte, CurrentColor, HudOpacity, ZShift, instancias, terreno
	bool terrain = false;           // ViewPositionAndTime: chunks del terreno
	bool hud = false;               // HudOpacity: elementos del HUD (botones, joystick, hotbar)
	bool instanced() const { return inst[0] >= 0 && inst[1] >= 0 && inst[2] >= 0; }
};

struct ShSession {
	bool active = false;
	int kind = 0;  // 0 mundo, 1 mano en primera persona
	GLint fbo = 0;
	GLint vp[4] = {0, 0, 0, 0};
	unsigned frame = 0;
	int draws = 0;
	bool full = false;  // el rectangulo no se pudo acotar
	float rect[4] = {0, 0, 0, 0};  // minx, miny, maxx, maxy en pixeles del framebuffer
	bool rectSet = false;
	bool occluded = false;          // usa la profundidad del juego
	// caja en pantalla de cada objetivo (uv de la mascara): los degradados y
	// patrones van pegados al modelo y escalan con su tamano
	int nBoxes = 0;
	float boxes[8][4];
	int boxTarget[8];
	bool boxExact[8];  // sale del cuerpo (raiz de la entidad), no de un item
};
static const int kShMaxBoxes = 8;

static std::atomic<int> g_shTid{0};
static std::atomic<unsigned> g_shFrame{0};
static thread_local bool g_shBusy = false;

static std::unordered_map<GLint, ShProg> g_shProgs;
static EGLContext g_shProgCtx = EGL_NO_CONTEXT;
static unsigned g_shProgFrame = 0;

static std::vector<ShTarget> g_shTargets;  // copia del frame
static unsigned g_shTargetsFrame = ~0u;
static double g_shTargetsTime = -100.0;

// origen de render del frame (worldrender, primer dibujo del terreno)
static glm::vec3 g_shCam(0.0f), g_shViewPos(0.0f);
static double g_shCamStamp = -100.0;

static ShSession g_shSess;
static const float kShHandReach = 1.5f;  // lo que el juego dibuja mas cerca de la camara es la mano en primera persona

// recursos en el contexto del juego
static EGLContext g_shCtx = EGL_NO_CONTEXT, g_shFailedCtx = EGL_NO_CONTEXT;
static GLuint g_shProgram = 0, g_shVao = 0, g_shMaskTex = 0, g_shMaskDepth = 0, g_shFboOwn = 0, g_shFboOcc = 0;
static int g_shMaskW = 0, g_shMaskH = 0;
static GLint g_shOccSrcFbo = -1, g_shOccDepthName = 0;
static GLint g_shOccDepthType = 0;
static bool g_shOccOk = false;
static GLint g_shLocMask = -1, g_shLocTexel = -1, g_shLocMap = -1, g_shLocPass = -1, g_shLocMode = -1, g_shLocEdge = -1,
			 g_shLocWidth = -1, g_shLocFill = -1, g_shLocParams = -1, g_shLocTime = -1, g_shLocHand = -1;
static GLint g_shLocEStyle = -1, g_shLocEdge2 = -1, g_shLocReach = -1, g_shLocFill2 = -1, g_shLocAnim = -1, g_shLocTiles = -1,
			 g_shLocUseTiles = -1, g_shLocBoxes = -1, g_shLocNBoxes = -1;
// mapa de bloques de 16 px (que zonas tienen modelo cerca): 0 bloque, 1 dilatado
static const int kShTile = 16;
static GLuint g_shTileProg = 0, g_shTileTex[2] = {0, 0}, g_shTileFbo[2] = {0, 0};
static int g_shTileW = 0, g_shTileH = 0;
static bool g_shTileFailed = false;
static std::atomic<bool> g_shLegacy{false};  // el shader con estilos no compilo: se usa el de la build 168
static GLint g_shTileLocSrc = -1, g_shTileLocStep = -1, g_shTileLocTexel = -1, g_shTileLocRadius = -1;

// estadisticas para la linea de estado (las lee el hilo de ImGui)
static std::atomic<int> g_shStatDraws{0}, g_shStatMatched{0}, g_shStatComposites{0}, g_shStatHand{0}, g_shStatUi{0}, g_shStatUiSeen{0};
static std::atomic<int> g_shLastTrigger{SH_TRIG_NONE};
static std::atomic<bool> g_shCompileFailed{false}, g_shOccFailed{false}, g_shNoCam{false};
static std::atomic<double> g_shLastDrawSeen{-100.0};
static int g_shAccDraws = 0, g_shAccMatched = 0, g_shAccComposites = 0, g_shAccHand = 0, g_shAccUi = 0, g_shAccUiSeen = 0;
static double g_shAccStart = 0.0;
static int g_shProbeLogs = 0;
static double g_shProbeNext = 0.0;
static float g_shProbeBest = 1e9f;
static glm::vec3 g_shProbeT(0.0f), g_shProbeW(0.0f), g_shProbeTarget(0.0f);

bool ShadersWorldWanted() {
	return g_shWant.load(std::memory_order_relaxed);
}

// worldrender_gatyo.h: primer dibujo opaco del terreno de cada frame
static float g_shWorldSx = 0.0f, g_shWorldSy = 0.0f;  // escala de la proyeccion del mundo (FOV)

void ShadersOnTerrainFrame(const glm::vec3& cam, const glm::vec3& viewPos, const float* proj) {
	g_shCam = cam;
	g_shViewPos = viewPos;
	g_shCamStamp = GatyoNow();
	if (proj) {
		g_shWorldSx = proj[0];
		g_shWorldSy = proj[5];
	}
}

static int ShTid() {
	static thread_local int tid = 0;
	if (!tid) tid = (int)syscall(SYS_gettid);
	return tid;
}

// ---------------------------------------------------------------------------
// Shader de composicion (el HLSL de Miu en GLSL ES 3.00)
// ---------------------------------------------------------------------------
static const char* kShVertex =
	"#version 300 es\n"
	"void main() {\n"
	"  vec2 p = vec2(gl_VertexID == 1 ? 3.0 : -1.0, gl_VertexID == 2 ? 3.0 : -1.0);\n"
	"  gl_Position = vec4(p, 0.0, 1.0);\n"
	"}\n";

// Pasadas: 0 relleno + contorno, 1 brillo exterior, 2 pulso, 3 barrido.
// Sin acentos adentro del GLSL: algunos drivers no aceptan UTF-8 ni en comentarios.
static const char* kShFragment = R"GLSL(#version 300 es
precision highp float;
precision highp int;
uniform sampler2D u_mask;
uniform sampler2D u_tiles;   // mapa de bloques dilatado (unidad 1)
uniform vec2 u_texel;        // 1 / tamano de la mascara
uniform vec4 u_map;          // uv = (gl_FragCoord.xy - map.xy) * map.zw
uniform int u_pass;
uniform int u_mode;          // relleno (ver shdMode)
uniform int u_estyle;        // contorno (ver shdEdgeStyle)
uniform vec4 u_edge;
uniform vec4 u_edge2;
uniform float u_width;
uniform float u_reach;       // px que mira el contorno hacia afuera
uniform vec4 u_fill;         // rgb color 1, a opacidad
uniform vec4 u_fill2;        // rgb color 2
uniform vec4 u_params;
uniform vec4 u_anim;         // x tiempo del relleno, y tiempo del contorno, z densidad, w relieve
uniform float u_time;
uniform float u_hand;
uniform int u_useTiles;
uniform vec4 u_boxes[8];     // caja de cada objetivo en uv (x0, y0, x1, y1)
uniform int u_nboxes;
out vec4 o_color;

const vec2 kDirs[8] = vec2[8](vec2(1.0, 0.0), vec2(-1.0, 0.0), vec2(0.0, 1.0), vec2(0.0, -1.0),
  vec2(0.707, 0.707), vec2(-0.707, 0.707), vec2(0.707, -0.707), vec2(-0.707, -0.707));
const float TAU = 6.2831853;

// la mano puede venir con poco alfa (el tinte del item): cobertura binaria
float cov(vec2 uv) {
  float a = clamp(textureLod(u_mask, uv, 0.0).a, 0.0, 1.0);
  return u_hand > 0.5 ? smoothstep(0.0001, 0.002, a) : a;
}
vec3 maskRgb(vec2 uv) { return textureLod(u_mask, uv, 0.0).rgb; }
float luma(vec3 c) { return dot(c, vec3(0.299, 0.587, 0.114)); }

// hash entero (PCG) de los bits del float: el de fract(p * 345.45) se quedaba
// con pocos valores distintos cuando las coordenadas crecen con el tiempo
// (ruido en cuadros en el telefono)
uint pcg(uint v) {
  uint state = v * 747796405u + 2891336453u;
  uint word = ((state >> ((state >> 28u) + 4u)) ^ state) * 277803737u;
  return (word >> 22u) ^ word;
}
float smHash(vec2 p) {
  uvec2 x = floatBitsToUint(p + 0.0);
  return float(pcg(x.x ^ pcg(x.y)) >> 8u) * (1.0 / 16777216.0);
}
float smNoise(vec2 p) {
  vec2 c = floor(p), f = fract(p);
  f = f * f * (3.0 - 2.0 * f);
  return mix(mix(smHash(c), smHash(c + vec2(1.0, 0.0)), f.x), mix(smHash(c + vec2(0.0, 1.0)), smHash(c + 1.0), f.x), f.y);
}
float smFbm(vec2 p) {
  float v = 0.0, w = 0.5;
  for (int i = 0; i < 4; i++) { v += w * smNoise(p); p = vec2(p.x * 1.78 - p.y * 0.91, p.x * 0.91 + p.y * 1.78); w *= 0.5; }
  return v;
}
vec3 hue(float h) { return clamp(abs(fract(h + vec3(0.0, 2.0, 1.0) / 3.0) * 6.0 - 3.0) - 1.0, 0.0, 1.0); }

// imageSmokeColor de Miu (con la v invertida: en GL la y crece hacia arriba)
vec3 smokeColor(vec2 uv, float t, vec3 tint) {
  vec2 res = 1.0 / u_texel;
  vec2 p = vec2(uv.x, 1.0 - uv.y) * res / max(res.y, 1.0) * 5.5;
  vec2 drift = vec2(t * 0.12, -t * 0.055);
  p += drift;
  vec2 warp = vec2(smFbm(p * 0.8), smFbm(p * 0.8 + 11.7));
  float cloud = smFbm(p + (warp - 0.5) * 1.8);
  float wisp = smFbm(p * 1.65 - drift * 0.65 + vec2(7.1, 3.4));
  float light = pow(clamp((cloud - 0.34) * 2.15 + (wisp - 0.48) * 0.38, 0.0, 1.0), 1.2);
  vec3 original = mix(vec3(0.012, 0.055, 0.09), vec3(0.16, 0.70, 0.94), light);
  original += pow(light, 4.0) * vec3(0.07, 0.15, 0.12);
  float brightness = dot(original, vec3(0.2126, 0.7152, 0.0722));
  return clamp(tint * (0.08 + brightness * 1.65), 0.0, 1.0);
}

// ---- caja del objetivo bajo el pixel (sin cajas: toda la pantalla) ----
vec4 g_box = vec4(0.0, 0.0, 1.0, 1.0);
float g_hpx = 1.0;  // alto del modelo en px
float g_ppx = 1.0;  // px por unidad de patron: el alto del modelo, con tope (de cerca no crece sin fin)
void pickBox(vec2 uv) {
  // la caja mas cercana (0 adentro); encimadas, la mas grande (la de adelante).
  // Nunca toda la pantalla si hay cajas: el patron no se corta en el modelo.
  float bestD = 1e9, bestA = -1.0;
  for (int i = 0; i < 8; i++) {
    if (i >= u_nboxes) break;
    vec4 b = u_boxes[i];
    vec2 o = max(max(b.xy - uv, uv - b.zw), vec2(0.0)) / u_texel;
    float dist = length(o);
    float area = (b.z - b.x) * (b.w - b.y);
    if (dist < bestD - 0.5 || (dist < bestD + 0.5 && area > bestA)) { bestD = dist; bestA = area; g_box = b; }
  }
  g_hpx = max((g_box.w - g_box.y) / u_texel.y, 24.0);
  g_ppx = clamp(g_hpx, 24.0, 0.6 / u_texel.y);
}
vec2 localUv(vec2 uv) { return (uv - g_box.xy) / max(g_box.zw - g_box.xy, u_texel); }
vec2 patUv(vec2 uv) { return (uv - g_box.xy) / u_texel / g_ppx; }  // 1 = alto del modelo (con tope)
float around(vec2 uv) {
  vec2 q = (uv - (g_box.xy + g_box.zw) * 0.5) / max(g_box.zw - g_box.xy, u_texel);
  return atan(q.y, q.x) / TAU + 0.5;
}

// ---- distancia en px desde afuera hasta la silueta (anillos de 8 muestras) ----
float edgeDist(vec2 uv, float c0, float reach) {
  if (c0 >= 0.5) return 0.0;
  float K = clamp(ceil(reach / 1.25), 1.0, 8.0);
  float stepR = reach / K;
  float pr = 0.0, pc = c0;
  for (int k = 1; k <= 8; k++) {
    if (float(k) > K) break;
    float r = stepR * float(k);
    float m = 0.0;
    for (int i = 0; i < 8; i++) m = max(m, cov(uv + kDirs[i] * u_texel * r));
    if (m >= 0.5) return pr + (r - pr) * clamp((0.5 - pc) / max(m - pc, 0.001), 0.0, 1.0);
    pr = r;
    pc = m;
  }
  return reach + 1.0;
}

// ---- borde interior: x = cuanto falta de modelo alrededor (1 en la silueta,
// 0 adentro), yz = hacia donde hay modelo (para las normales del cromo) ----
vec3 innerRim(vec2 uv) {
  float R = clamp(g_hpx * 0.045, 2.0, 16.0);
  float s = 0.0;
  vec2 g = vec2(0.0);
  for (int i = 0; i < 8; i++) {
    float a = cov(uv + kDirs[i] * u_texel * R);
    float b = cov(uv + kDirs[i] * u_texel * (R * 0.5));
    s += a + b;
    g += kDirs[i] * (a * 0.6 + b * 0.4);
  }
  return vec3(clamp((1.0 - s / 16.0) * 1.7, 0.0, 1.0), g * 0.25);
}

float starLayer(vec2 p, float t, float density) {
  vec2 c = floor(p);
  float h = smHash(c);
  if (h < density) return 0.0;
  vec2 o = vec2(smHash(c + 7.31), smHash(c + 3.17)) * 0.6 + 0.2;
  float dist = length(fract(p) - o);
  float k = (h - density) / (1.0 - density);
  float size = 0.05 + 0.09 * k;
  float tw = 0.55 + 0.45 * sin(t * (1.5 + k * 4.0) + h * 61.0);
  return ((1.0 - smoothstep(0.0, size, dist)) + exp(-dist * dist * 90.0) * 0.25 * k) * tw;
}

// celda hexagonal: xy posicion dentro de la celda, zw centro (id)
vec4 hexCell(vec2 p) {
  vec2 r = vec2(1.0, 1.7320508);
  vec2 h = r * 0.5;
  vec2 a = mod(p, r) - h;
  vec2 b = mod(p - h, r) - h;
  vec2 gv = dot(a, a) < dot(b, b) ? a : b;
  return vec4(gv, p - gv);
}
float hexEdge(vec2 p) { p = abs(p); return max(dot(p, vec2(0.5, 0.8660254)), p.x); }  // 0.5 en el borde

// ---- estilos del contorno: rgb y alfa del pixel de afuera a `d` px ----
vec4 edgeStyle(vec2 uv, float d, float W) {
  float t = u_anim.y;
  float line = 1.0 - smoothstep(W - 0.6, W + 0.6, d);
  if (u_estyle == 1) {  // arcoiris que gira alrededor
    float h = around(uv) + localUv(uv).y * 0.3 - t * 0.35;
    return vec4(mix(hue(h), vec3(1.0), 0.06), line * u_edge.a);
  }
  if (u_estyle == 2) {  // degradado de abajo hacia arriba con un brillo que recorre
    float g = clamp(localUv(uv).y, 0.0, 1.0) + 0.22 * sin(TAU * (around(uv) * 2.0 - t * 0.4));
    vec4 cc = mix(u_edge, u_edge2, smoothstep(0.0, 1.0, clamp(g, 0.0, 1.0)));
    return vec4(cc.rgb, line * cc.a);
  }
  if (u_estyle == 3) {  // neon: tubo del segundo color con el centro del primero (blanco) y halo
    float tubeW = W + 0.6;
    float tube = 1.0 - smoothstep(tubeW - 0.6, tubeW + 0.6, d);
    float core = exp(-pow((d - tubeW * 0.45) / (tubeW * 0.3 + 0.35), 2.0));
    float bloomR = 2.0 + W * 1.5;
    float bloom = exp(-max(d - tubeW, 0.0) / bloomR * 2.0);
    float flick = (0.96 + 0.04 * sin(t * 37.0) * sin(t * 23.0 + 1.3)) * (smHash(vec2(floor(t * 10.0), 7.1)) < 0.03 ? 0.75 : 1.0);
    vec3 tubeCol = mix(u_edge2.rgb, u_edge.rgb, clamp(core, 0.0, 1.0) * 0.9);
    float ta = tube * u_edge2.a * flick;
    float ba = bloom * 0.85 * u_edge2.a * flick * (1.0 - ta);
    float a = ta + ba;
    return vec4((tubeCol * ta + u_edge2.rgb * 1.15 * ba) / max(a, 0.0001), clamp(a, 0.0, 1.0));
  }
  if (u_estyle == 4) {  // hormigas: rayas gruesas que avanzan, con un borde oscuro que las separa de cualquier fondo
    float Wa = W + 1.0;
    float la = 1.0 - smoothstep(Wa - 0.6, Wa + 0.6, d);
    float casing = (1.0 - smoothstep(Wa + 0.3, Wa + 1.6, d)) * (1.0 - la);
    float L = max(7.0, Wa * 3.5);
    vec2 p = (uv - g_box.xy) / u_texel;
    float f = fract((p.x + p.y) / (2.0 * L) - t * 0.9);
    float aa = 0.9 / L;
    float dash = smoothstep(0.0, aa, f) * (1.0 - smoothstep(0.5, 0.5 + aa, f));
    vec3 dashCol = mix(u_edge.rgb, vec3(1.0), 0.15);
    vec3 gapCol = u_edge2.rgb * 0.55;  // mas oscuro: contraste entre raya y hueco
    float ra = la * mix(u_edge2.a, u_edge.a, dash);
    float ca = casing * 0.6;
    float a = ra + ca * (1.0 - ra);
    vec3 col = (mix(gapCol, dashCol, dash) * ra + vec3(0.03) * ca * (1.0 - ra)) / max(a, 0.0001);
    return vec4(col, clamp(a, 0.0, 1.0));
  }
  if (u_estyle == 5) {  // electrico: halo pegado a la silueta y rayos quebrados que cambian 14 veces por segundo
    vec2 p = (uv - g_box.xy) / u_texel;
    float tq = floor(t * 14.0);
    float amp = 2.0 + W;
    float halo = exp(-d / (2.5 + W)) * 0.5;
    // fbm: el camino del rayo se quiebra en tramos cortos
    float n1 = smFbm(p * 0.07 + vec2(tq * 1.71, tq * 0.93));
    float dd = abs(d - (W * 0.6 + (n1 - 0.5) * 2.6 * amp));
    float bolt = exp(-dd * dd / (0.9 + W * 0.45));
    float n3 = smFbm(p * 0.11 + vec2(tq * 3.1, -tq * 1.7) + 11.0);
    float dd2 = abs(d - (W + (n3 - 0.5) * 4.0 * amp));
    float arc = exp(-dd2 * dd2 / (0.5 + W * 0.2)) * step(0.35, smHash(floor(p / 22.0) + vec2(tq, tq * 0.37)));
    float glow = exp(-min(dd, dd2 + 1.0) / (2.2 + W * 0.9)) * 0.9;
    float flash = smHash(vec2(tq, 3.7)) > 0.8 ? 1.25 : 0.9 + 0.1 * smHash(vec2(tq, 5.1));
    float core = max(bolt, arc * 0.9);
    vec3 col = mix(u_edge2.rgb * 1.2, mix(u_edge.rgb, vec3(1.0), 0.7), core);
    float base = max(core, halo);
    float a = base + glow * (1.0 - base);
    return vec4(clamp(col, 0.0, 1.0), clamp(a * flash, 0.0, 1.0) * u_edge.a);
  }
  if (u_estyle == 6) {  // fuego: lenguas de fuego que suben desde lo que hay abajo
    vec2 p = (uv - g_box.xy) / u_texel;
    float H = clamp(g_hpx * 0.13, 6.0, 28.0);
    vec2 q = p / H;
    float sway = (smNoise(vec2(q.x * 1.3, q.y * 0.8 - t * 1.6)) - 0.5) * 0.9;
    // distancia hacia abajo hasta el modelo (8 pasos, interpolada)
    float dv = 1000.0, pr = 0.0, pc = cov(uv);
    for (int k = 1; k <= 8; k++) {
      float r = H * float(k) / 8.0;
      float c = cov(uv - vec2(sway * r, r) * u_texel);
      if (c >= 0.5) { dv = pr + (r - pr) * clamp((0.5 - pc) / max(c - pc, 0.001), 0.0, 1.0); break; }
      pr = r;
      pc = c;
    }
    float n = smFbm(vec2(q.x * 2.4, q.y * 1.1 - t * 2.6));
    float n2 = smNoise(vec2(q.x * 6.0, q.y * 3.0 - t * 4.2));
    float heat = (1.0 - dv / H) * 1.3 + (n - 0.5) * 1.5 + (n2 - 0.5) * 0.35;
    heat = max(heat, (1.0 - smoothstep(W * 0.5, W + 1.2, d)) * 0.95);  // borde caliente alrededor de todo
    heat = clamp(heat, 0.0, 1.2);
    vec3 col = mix(u_edge.rgb * 0.45, u_edge.rgb, smoothstep(0.15, 0.45, heat));
    col = mix(col, u_edge2.rgb, smoothstep(0.5, 0.85, heat));
    col = mix(col, vec3(1.0, 0.97, 0.88), smoothstep(0.95, 1.2, heat));
    return vec4(col, smoothstep(0.12, 0.45, heat) * u_edge.a);
  }
  if (u_estyle == 7) {  // doble: linea de adentro y otra mas fina afuera que respira
    float gap = max(1.5, W * 0.9);
    float o0 = W + gap, o1 = o0 + max(0.75, W * 0.7);
    float outer = smoothstep(o0 - 0.6, o0 + 0.6, d) * (1.0 - smoothstep(o1 - 0.6, o1 + 0.6, d));
    float ia = line * u_edge.a, oa = outer * u_edge2.a * (0.7 + 0.3 * sin(t * 2.4));
    float a = ia + oa;
    return vec4((u_edge.rgb * ia + u_edge2.rgb * oa) / max(a, 0.0001), clamp(a, 0.0, 1.0));
  }
  if (u_estyle == 8) {  // cometa: dos luces con estela que recorren el contorno
    float ang = around(uv);
    float head = fract(t * 0.3);
    float k1 = fract(ang - head + 0.5) - 0.5;
    float k2 = fract(ang - head) - 0.5;
    float tail = max(k1 < 0.0 ? exp(k1 * 6.0) : exp(-k1 * 120.0), k2 < 0.0 ? exp(k2 * 6.0) : exp(-k2 * 120.0));
    float hd = max(exp(-k1 * k1 * 1500.0), exp(-k2 * k2 * 1500.0));
    float Wc = W * (1.0 + 0.9 * tail + 0.8 * hd);
    float lw = 1.0 - smoothstep(Wc - 0.6, Wc + 0.6, d);
    float halo = exp(-max(d - Wc, 0.0) / 2.0) * (hd * 0.9 + tail * 0.25);
    vec3 col = mix(mix(u_edge.rgb, u_edge2.rgb, smoothstep(0.0, 0.6, tail)), vec3(1.0), hd * 0.9);
    float la = lw * mix(0.55, 1.0, max(tail, hd));
    float a = la + halo * (1.0 - la);
    vec3 hc = mix(u_edge2.rgb, vec3(1.0), hd * 0.6);
    return vec4((col * la + hc * halo * (1.0 - la)) / max(a, 0.0001), clamp(a, 0.0, 1.0) * u_edge.a);
  }
  return vec4(u_edge.rgb, line * u_edge.a);
}

// ---- estilos del relleno: rgb y un multiplicador del alfa ----
vec4 fillStyle(vec2 uv) {
  float t = u_anim.x;
  float sc = max(u_anim.z, 0.05);
  vec2 lp = localUv(uv);
  vec2 pp = patUv(uv);
  vec3 img = maskRgb(uv);
  float lum = luma(img);
  float shade = mix(1.0, clamp(0.3 + lum * 1.4, 0.0, 1.6), u_anim.w);
  vec3 A = u_fill.rgb, B = u_fill2.rgb;
  if (u_mode == 1) return vec4(A * shade, 1.0);
  if (u_mode == 2) return vec4(img * A, 1.0);
  if (u_mode == 3) return vec4(smokeColor(uv, u_time, A) * shade, 1.0);
  vec3 rr = innerRim(uv);
  float rim = rr.x;
  if (u_mode == 4) {  // degradado
    float g = clamp(lp.y, 0.0, 1.0) + 0.10 * sin(TAU * (lp.x * 0.9 + t * 0.22));
    vec3 col = mix(A, B, smoothstep(0.0, 1.0, clamp(g, 0.0, 1.0)));
    float sh = lp.x * 0.8 + lp.y * 0.6 - (fract(t * 0.16) * 2.8 - 0.7);
    col += vec3(0.22) * exp(-sh * sh * 30.0);
    col += mix(A, B, 0.5) * rim * 0.35;
    return vec4(col * shade, 1.0);
  }
  if (u_mode == 5) {  // arcoiris suave (paleta coseno: sin los saltos del HSV)
    float h = lp.y * 0.55 + lp.x * 0.3 - t * 0.2;
    vec3 col = 0.5 + 0.5 * cos(TAU * (h + vec3(0.0, 0.33, 0.67)));
    col = mix(col, vec3(1.0), 0.08 + rim * 0.3);
    return vec4(col * shade, 1.0);
  }
  if (u_mode == 6) {  // holograma
    float pxPer = g_ppx / (70.0 * sc);
    float lines = 0.5 + 0.5 * sin((pp.y * 70.0 * sc - t * 2.5) * TAU);
    lines = mix(0.5, lines, smoothstep(2.5, 5.0, pxPer));
    float bd = lp.y - (fract(t * 0.25) * 1.5 - 0.25);
    float band = exp(-bd * bd * 160.0);
    float flicker = 0.92 + 0.08 * sin(t * 47.0) * sin(t * 13.0);
    vec3 col = A * (0.35 + 0.45 * lines) + A * rim * 1.1 + vec3(rim * rim * 0.3) + mix(A, vec3(1.0), 0.5) * band * 0.7 + A * lum * 0.35;
    return vec4(col * shade, (0.45 + 0.30 * lines + 0.55 * rim + 0.35 * band) * flicker);
  }
  if (u_mode == 7) {  // galaxia
    vec2 q = pp * 2.2 * sc + vec2(t * 0.020, t * 0.012);
    float n1 = smFbm(q * 1.6 + vec2(0.0, t * 0.03));
    float n2 = smFbm(q * 3.1 - vec2(t * 0.02, 0.0) + n1 * 1.3);
    vec3 col = vec3(0.012, 0.006, 0.035);
    col = mix(col, A * 0.8, smoothstep(0.38, 0.85, n1));
    col = mix(col, B * 0.9, smoothstep(0.48, 0.92, n2) * 0.85);
    col += mix(A, B, 0.5) * pow(clamp(n1 * n2 * 2.2 - 0.5, 0.0, 1.0), 2.0) * 0.5;
    col *= shade;
    float cellPx = g_ppx / (2.2 * sc * 9.0);
    float st = starLayer(q * 9.0, t, 0.88) * smoothstep(4.0, 8.0, cellPx)
             + starLayer(q * 19.0 + 3.7, t * 1.3, 0.92) * smoothstep(4.0, 8.0, cellPx * 9.0 / 19.0) * 0.7;
    col += vec3(1.0, 0.96, 0.9) * st + mix(A, B, 0.5) * rim * 0.45;
    return vec4(col, 1.25);  // con la opacidad por defecto (0.8) tapa la piel
  }
  if (u_mode == 8) {  // fuego: lenguas que suben por el modelo, mas calor abajo
    vec2 q = pp * vec2(3.6, 1.5) * sc;
    float n = smFbm(q + vec2(0.0, -t * 1.8));
    float n2 = smFbm(q * 2.1 + vec2(4.7, -t * 3.1));
    float heat = 0.42 + (1.0 - clamp(lp.y, 0.0, 1.0)) * 0.75 + (n - 0.5) * 1.8 + (n2 - 0.5) * 0.5 + rim * 0.15;
    heat = clamp(heat, 0.0, 1.25);
    vec3 col = mix(A * vec3(0.55, 0.25, 0.2), A * 0.8, smoothstep(0.05, 0.35, heat));
    col = mix(col, A, smoothstep(0.3, 0.55, heat));
    col = mix(col, B, smoothstep(0.55, 0.9, heat));
    col = mix(col, vec3(1.0, 0.97, 0.88), smoothstep(1.0, 1.25, heat));
    vec2 sp = vec2(pp.x * 14.0 * sc, (pp.y - t * 0.35) * 10.0 * sc);
    col += B * starLayer(sp, t * 3.0, 0.93) * smoothstep(5.0, 9.0, g_ppx / (14.0 * sc)) * 1.2;
    return vec4(col * shade, 1.25);  // uniforme: con la opacidad por defecto (0.8) tapa la piel
  }
  if (u_mode == 9) {  // escudo hexagonal
    float f = 7.0 * sc;
    vec4 h = hexCell(pp * f);
    float pxw = f / g_ppx;  // unidades de celda por px
    float line = smoothstep(0.5 - pxw * 2.2, 0.5 - pxw * 0.6, hexEdge(h.xy)) * smoothstep(3.5, 7.0, 1.0 / pxw);
    float id = smHash(h.zw + 0.37);
    float wave = smoothstep(0.7, 1.0, 0.5 + 0.5 * sin(TAU * (lp.y * 0.9 - t * 0.45) + id * 0.9));
    float tw = smoothstep(0.8, 1.0, 0.5 + 0.5 * sin(t * 1.9 + id * 40.0));
    float cell = max(wave, tw * 0.7);
    vec3 col = A * (0.16 + 0.6 * cell) + mix(A, vec3(1.0), 0.45) * line * (0.75 + 0.7 * cell) + A * rim * 0.7;
    return vec4(col * shade, 0.32 + 0.45 * cell + 0.6 * line + 0.45 * rim);
  }
  if (u_mode == 10) {  // brillo interno
    float r = pow(clamp(rim * 1.35, 0.0, 1.0), 0.75);
    vec3 col = mix(A * 0.3, A * 1.15, r) + vec3(1.0) * pow(r, 3.0) * 0.55 + A * lum * 0.2;
    return vec4(col * shade, mix(0.1, 1.0, r) * (0.85 + 0.15 * sin(t * 2.2)));
  }
  if (u_mode == 11) {  // aurora: cortinas de luz que ondulan, oscuro entre ellas
    vec2 q = pp * sc;
    float w = smFbm(vec2(q.x * 1.5 + t * 0.10, q.y * 0.6 - t * 0.04));
    float curtain = pow(0.5 + 0.5 * sin((q.x * 7.0 + w * 3.0 + t * 0.15) * TAU), 2.2);
    float rays = 0.6 + 0.4 * smNoise(vec2(q.x * 40.0 + w * 6.0, t * 0.5));
    float glow = curtain * rays;
    vec3 col = mix(A, B, smoothstep(0.1, 0.9, clamp(lp.y + (w - 0.5) * 0.6, 0.0, 1.0)));
    vec3 c = vec3(0.02, 0.04, 0.10) + col * (0.25 + 1.3 * glow) + col * rim * 0.4;
    return vec4(c * shade, 0.5 + 0.5 * glow);
  }
  if (u_mode == 12) {  // cromo liquido: un cielo reflejado en bandas que siguen el alto del modelo
    // solo campos suaves (altura en el modelo y una ondulacion lenta): las
    // normales del borde marcaban los escalones de la silueta y las texturas
    // de la piel dejaban manchas
    float wob = smNoise(pp * 2.2 + vec2(t * 0.12, -t * 0.08)) - 0.5;
    float wob2 = smNoise(pp * 5.0 + vec2(-t * 0.2, t * 0.05) + 17.0) - 0.5;
    float e = (lp.y - 0.52) * 1.2 + wob * 0.32 + wob2 * 0.06;
    vec3 sky = mix(vec3(0.42, 0.50, 0.64), vec3(0.9, 0.93, 0.98), smoothstep(0.05, 0.75, e));
    vec3 ground = mix(vec3(0.05, 0.05, 0.07), vec3(0.36, 0.34, 0.33), smoothstep(-0.9, -0.04, e));
    vec3 env = mix(ground, sky, smoothstep(-0.025, 0.025, e));
    env += vec3(0.38) * exp(-pow((e - 0.3) * 12.0, 2.0));  // franja de luz
    env += vec3(0.35) * exp(-e * e * 600.0);                 // horizonte
    // la luz de cada cara del modelo, suavizada (sin el detalle de la piel)
    vec2 o = u_texel * 3.0;
    float faceL = (luma(maskRgb(uv + o)) + luma(maskRgb(uv - o)) + luma(maskRgb(uv + vec2(o.x, -o.y))) + luma(maskRgb(uv - vec2(o.x, -o.y))) + lum) * 0.2;
    vec3 col = env * A * mix(1.0, clamp(0.6 + faceL * 0.9, 0.0, 1.15), 0.35);
    col += vec3(0.22) * smoothstep(0.3, 0.9, rim);           // brillo en la silueta
    return vec4(col, 1.25);
  }
  return vec4(A, 1.0);
}

void main() {
  vec2 uv = (gl_FragCoord.xy - u_map.xy) * u_map.zw;
  // lejos de todo modelo: una sola lectura del mapa de bloques
  if (u_useTiles == 1) {
    ivec2 ts = textureSize(u_tiles, 0);
    ivec2 tc = clamp(ivec2(uv / u_texel) / 16, ivec2(0), ts - 1);
    if (texelFetch(u_tiles, tc, 0).r < 0.5) discard;
  }
  float center = cov(uv);
  if (u_pass == 1) {
    // halo: la luz suave queda por fuera del modelo y de su contorno
    float r0 = clamp(u_width, 0.0, 6.0);
    float rim = step(0.002, center);
    if (r0 > 0.0) for (int i = 0; i < 8; i++) rim = max(rim, step(0.002, cov(uv + kDirs[i] * u_texel * r0)));
    if (rim > 0.5) discard;
    float R = max(u_params.x, 0.5);
    float halo = 0.0;
    for (int i = 0; i < 16; i++) {
      float a = float(i) * 0.39269908;
      vec2 d = vec2(cos(a), sin(a)) * u_texel;
      halo += cov(uv + d * (r0 + R)) * 0.022 + cov(uv + d * (r0 + R * 1.75)) * 0.014 + cov(uv + d * (r0 + R * 2.5)) * 0.008;
    }
    float alpha = clamp(halo * u_params.y, 0.0, 1.0) * u_edge.a;
    if (alpha <= 0.001) discard;
    o_color = vec4(u_edge.rgb, alpha);
    return;
  }
  if (u_pass == 2) {
    float pulse = 0.5 + 0.5 * sin(u_time * TAU);
    float alpha = center * mix(u_params.x, u_params.y, pulse) * u_fill.a;
    if (alpha <= 0.001) discard;
    o_color = vec4(u_fill.rgb, clamp(alpha, 0.0, 1.0));
    return;
  }
  pickBox(uv);
  if (u_pass == 3) {
    // una franja blanca angosta baja por cada modelo
    float y = 1.0 - localUv(uv).y;
    float pos = u_params.x * 1.4 - 0.2;
    float offset = (y - pos) * 17.0;
    float beam = exp(-offset * offset);
    float haloOffset = (y - pos) * 7.0;
    float halo = exp(-haloOffset * haloOffset) * 0.18;
    float strength = center * (beam + halo) * u_params.y;
    if (strength <= 0.001) discard;
    o_color = vec4(1.0, 1.0, 1.0, clamp(strength, 0.0, 1.0));
    return;
  }
  float W = u_width <= 0.0 ? 0.0 : clamp(u_width, 0.5, 6.0);
  vec4 edge = vec4(0.0);
  if (W > 0.0 && center < 0.999) {
    float d = edgeDist(uv, center, u_reach);
    if (d <= u_reach || u_estyle == 6) edge = edgeStyle(uv, d, W);
    edge.a *= 1.0 - center;
  }
  vec4 fill = vec4(0.0);
  if (u_mode != 0) {
    vec2 uvF = uv;
    if (u_mode == 6) {
      // holograma: a veces unas franjas se corren de lado
      float tq = floor(u_anim.x * 12.0);
      float row = floor(localUv(uv).y * 22.0);
      float glitch = step(0.9, smHash(vec2(tq, 1.3)));
      uvF.x += glitch * (smHash(vec2(row, tq)) - 0.5) * clamp(g_hpx * 0.08, 2.0, 14.0) * 2.0 * u_texel.x;
    }
    float cF = uvF.x == uv.x ? center : cov(uvF);
    if (cF > 0.0) {
      vec4 f = fillStyle(uvF);
      fill = vec4(f.rgb, clamp(cF * u_fill.a * f.a, 0.0, 1.0));
    }
  }
  float alpha = clamp(fill.a + edge.a, 0.0, 1.0);
  if (alpha <= 0.002) discard;
  vec3 color = (fill.rgb * fill.a + edge.rgb * edge.a) / max(fill.a + edge.a, 0.0001);
  o_color = vec4(clamp(color, 0.0, 1.0), alpha);
}
)GLSL";

// El shader de la build 168 (probado en el juego): solo si el de arriba no
// compila. Sin estilos de contorno ni rellenos nuevos (esos quedan solidos).
static const char* kShFragmentLegacy = R"GLSL(#version 300 es
precision highp float;
uniform sampler2D u_mask;
uniform vec2 u_texel;
uniform vec4 u_map;
uniform int u_pass;
uniform int u_mode;
uniform vec4 u_edge;
uniform float u_width;
uniform vec4 u_fill;
uniform vec4 u_params;
uniform float u_time;
uniform float u_hand;
out vec4 o_color;
const vec2 kDirs[8] = vec2[8](vec2(1.0, 0.0), vec2(-1.0, 0.0), vec2(0.0, 1.0), vec2(0.0, -1.0),
  vec2(0.707, 0.707), vec2(-0.707, 0.707), vec2(0.707, -0.707), vec2(-0.707, -0.707));
float cov(vec2 uv) {
  float a = clamp(texture(u_mask, uv).a, 0.0, 1.0);
  return u_hand > 0.5 ? smoothstep(0.0001, 0.002, a) : a;
}
float smHash(vec2 p) { p = fract(p * vec2(123.34, 345.45)); p += dot(p, p + 34.345); return fract(p.x * p.y); }
float smNoise(vec2 p) {
  vec2 c = floor(p), f = fract(p);
  f = f * f * (3.0 - 2.0 * f);
  return mix(mix(smHash(c), smHash(c + vec2(1.0, 0.0)), f.x), mix(smHash(c + vec2(0.0, 1.0)), smHash(c + 1.0), f.x), f.y);
}
float smFbm(vec2 p) {
  float v = 0.0, w = 0.5;
  for (int i = 0; i < 4; i++) { v += w * smNoise(p); p = vec2(p.x * 1.78 - p.y * 0.91, p.x * 0.91 + p.y * 1.78); w *= 0.5; }
  return v;
}
vec3 smokeColor(vec2 uv, float t, vec3 tint) {
  vec2 res = 1.0 / u_texel;
  vec2 p = vec2(uv.x, 1.0 - uv.y) * res / max(res.y, 1.0) * 5.5;
  vec2 drift = vec2(t * 0.12, -t * 0.055);
  p += drift;
  vec2 warp = vec2(smFbm(p * 0.8), smFbm(p * 0.8 + 11.7));
  float cloud = smFbm(p + (warp - 0.5) * 1.8);
  float wisp = smFbm(p * 1.65 - drift * 0.65 + vec2(7.1, 3.4));
  float light = pow(clamp((cloud - 0.34) * 2.15 + (wisp - 0.48) * 0.38, 0.0, 1.0), 1.2);
  vec3 original = mix(vec3(0.012, 0.055, 0.09), vec3(0.16, 0.70, 0.94), light);
  original += pow(light, 4.0) * vec3(0.07, 0.15, 0.12);
  float brightness = dot(original, vec3(0.2126, 0.7152, 0.0722));
  return clamp(tint * (0.08 + brightness * 1.65), 0.0, 1.0);
}
void main() {
  vec2 uv = (gl_FragCoord.xy - u_map.xy) * u_map.zw;
  float center = cov(uv);
  if (u_pass == 1) {
    float r0 = clamp(u_width, 0.0, 6.0);
    float rim = step(0.002, center);
    if (r0 > 0.0) for (int i = 0; i < 8; i++) rim = max(rim, step(0.002, cov(uv + kDirs[i] * u_texel * r0)));
    if (rim > 0.5) discard;
    float R = max(u_params.x, 0.5);
    float halo = 0.0;
    for (int i = 0; i < 16; i++) {
      float a = float(i) * 0.39269908;
      vec2 d = vec2(cos(a), sin(a)) * u_texel;
      halo += cov(uv + d * (r0 + R)) * 0.022 + cov(uv + d * (r0 + R * 1.75)) * 0.014 + cov(uv + d * (r0 + R * 2.5)) * 0.008;
    }
    float alpha = clamp(halo * u_params.y, 0.0, 1.0) * u_edge.a;
    if (alpha <= 0.001) discard;
    o_color = vec4(u_edge.rgb, alpha);
    return;
  }
  if (u_pass == 2) {
    float pulse = 0.5 + 0.5 * sin(u_time * 6.2831853);
    float alpha = center * mix(u_params.x, u_params.y, pulse) * u_fill.a;
    if (alpha <= 0.001) discard;
    o_color = vec4(u_fill.rgb, clamp(alpha, 0.0, 1.0));
    return;
  }
  if (u_pass == 3) {
    float y = 1.0 - uv.y;
    float offset = (y - u_params.x) * 17.0;
    float beam = exp(-offset * offset);
    float haloOffset = (y - u_params.x) * 7.0;
    float halo = exp(-haloOffset * haloOffset) * 0.18;
    float strength = center * (beam + halo) * u_params.y;
    if (strength <= 0.001) discard;
    o_color = vec4(1.0, 1.0, 1.0, clamp(strength, 0.0, 1.0));
    return;
  }
  float radius = u_width <= 0.0 ? 0.0 : clamp(u_width, 0.5, 6.0);
  float outside = 0.0;
  if (radius > 0.0 && center < 1.0) {
    for (int i = 0; i < 8; i++) outside = max(outside, cov(uv + kDirs[i] * u_texel * radius));
  }
  float edge = clamp(outside - center, 0.0, 1.0);
  float fill = center * clamp(u_fill.a, 0.0, 1.0);
  float alpha = clamp(fill + edge * u_edge.a, 0.0, 1.0);
  if (alpha <= 0.001) discard;
  vec3 interior = u_fill.rgb;
  if (u_mode == 2) interior = texture(u_mask, uv).rgb * u_fill.rgb;
  else if (u_mode == 3) interior = smokeColor(uv, u_time, u_fill.rgb);
  vec3 color = (interior * fill + u_edge.rgb * edge) / max(fill + edge, 0.0001);
  o_color = vec4(clamp(color, 0.0, 1.0), alpha);
}
)GLSL";

// Mapa de bloques: paso 0 marca los bloques de 16 px con algo de modelo,
// paso 1 los dilata `u_radius` bloques (lo que alcanzan el contorno y el brillo).
static const char* kShTileFragment = R"GLSL(#version 300 es
precision highp float;
precision highp int;
uniform sampler2D u_src;
uniform int u_step;
uniform vec2 u_texel;
uniform int u_radius;
out vec4 o_color;
void main() {
  ivec2 t = ivec2(gl_FragCoord.xy);
  float m = 0.0;
  if (u_step == 0) {
    // 8 x 8 lecturas bilineales en las esquinas: cubren los 256 px del bloque
    vec2 base = vec2(t) * 16.0 + 1.0;
    for (int y = 0; y < 8; y++)
      for (int x = 0; x < 8; x++)
        m = max(m, textureLod(u_src, (base + vec2(float(x), float(y)) * 2.0) * u_texel, 0.0).a);
    m = m > 0.0 ? 1.0 : 0.0;
  } else {
    ivec2 sz = textureSize(u_src, 0) - 1;
    for (int y = -4; y <= 4; y++)
      for (int x = -4; x <= 4; x++)
        if (max(abs(x), abs(y)) <= u_radius) m = max(m, texelFetch(u_src, clamp(t + ivec2(x, y), ivec2(0), sz), 0).r);
  }
  o_color = vec4(m, 0.0, 0.0, 1.0);
}
)GLSL";

static GLuint ShCompile(GLenum type, const char* source) {
	GLuint shader = glCreateShader(type);
	glShaderSource(shader, 1, &source, nullptr);
	glCompileShader(shader);
	GLint ok = 0;
	glGetShaderiv(shader, GL_COMPILE_STATUS, &ok);
	if (!ok) {
		char log[768] = {};
		glGetShaderInfoLog(shader, sizeof(log), nullptr, log);
		__android_log_print(ANDROID_LOG_ERROR, "Savage", "shaders: compilacion: %s", log);
		glDeleteShader(shader);
		return 0;
	}
	return shader;
}

// Compila y enlaza el programa de composicion con `fragment`; 0 si falla.
static GLuint ShLinkComposite(const char* fragment) {
	GLuint vs = ShCompile(GL_VERTEX_SHADER, kShVertex);
	GLuint fs = vs ? ShCompile(GL_FRAGMENT_SHADER, fragment) : 0;
	if (!vs || !fs) {
		if (vs) glDeleteShader(vs);
		return 0;
	}
	GLuint prog = glCreateProgram();
	glAttachShader(prog, vs);
	glAttachShader(prog, fs);
	glLinkProgram(prog);
	glDeleteShader(vs);
	glDeleteShader(fs);
	GLint ok = 0;
	glGetProgramiv(prog, GL_LINK_STATUS, &ok);
	if (!ok) {
		char log[512] = {};
		glGetProgramInfoLog(prog, sizeof(log), nullptr, log);
		__android_log_print(ANDROID_LOG_ERROR, "Savage", "shaders: link: %s", log);
		glDeleteProgram(prog);
		return 0;
	}
	return prog;
}

// Programa y VAO en el contexto actual. Si el juego recrea el contexto (al
// volver de segundo plano) los ids viejos no sirven y se vuelve a empezar.
static bool ShEnsureProgram() {
	EGLContext ctx = eglGetCurrentContext();
	if (ctx == EGL_NO_CONTEXT) return false;
	if (ctx == g_shCtx && g_shProgram) return true;
	if (ctx == g_shFailedCtx) return false;
	if (ctx != g_shCtx) {
		g_shCtx = ctx;
		g_shProgram = g_shVao = g_shMaskTex = g_shMaskDepth = g_shFboOwn = g_shFboOcc = 0;
		g_shMaskW = g_shMaskH = 0;
		g_shOccSrcFbo = -1;
		g_shOccOk = false;
		g_shSess.active = false;
		g_shTileProg = g_shTileTex[0] = g_shTileTex[1] = g_shTileFbo[0] = g_shTileFbo[1] = 0;
		g_shTileW = g_shTileH = 0;
		g_shTileFailed = false;
	}
	// si el driver no acepta el shader con los estilos, el de la build 168
	// (contorno solido y rellenos basicos) para que el modulo siga andando
	GLuint prog = ShLinkComposite(kShFragment);
	g_shLegacy = false;
	if (!prog) {
		__android_log_print(ANDROID_LOG_WARN, "Savage", "shaders: el shader con estilos no compila en este GPU, se usa el simple");
		prog = ShLinkComposite(kShFragmentLegacy);
		g_shLegacy = prog != 0;
	}
	if (!prog) {
		g_shFailedCtx = ctx;
		g_shCompileFailed = true;
		return false;
	}
	g_shProgram = prog;
	g_shLocMask = glGetUniformLocation(prog, "u_mask");
	g_shLocTexel = glGetUniformLocation(prog, "u_texel");
	g_shLocMap = glGetUniformLocation(prog, "u_map");
	g_shLocPass = glGetUniformLocation(prog, "u_pass");
	g_shLocMode = glGetUniformLocation(prog, "u_mode");
	g_shLocEdge = glGetUniformLocation(prog, "u_edge");
	g_shLocWidth = glGetUniformLocation(prog, "u_width");
	g_shLocFill = glGetUniformLocation(prog, "u_fill");
	g_shLocParams = glGetUniformLocation(prog, "u_params");
	g_shLocTime = glGetUniformLocation(prog, "u_time");
	g_shLocHand = glGetUniformLocation(prog, "u_hand");
	g_shLocEStyle = glGetUniformLocation(prog, "u_estyle");
	g_shLocEdge2 = glGetUniformLocation(prog, "u_edge2");
	g_shLocReach = glGetUniformLocation(prog, "u_reach");
	g_shLocFill2 = glGetUniformLocation(prog, "u_fill2");
	g_shLocAnim = glGetUniformLocation(prog, "u_anim");
	g_shLocTiles = glGetUniformLocation(prog, "u_tiles");
	g_shLocUseTiles = glGetUniformLocation(prog, "u_useTiles");
	g_shLocBoxes = glGetUniformLocation(prog, "u_boxes");
	if (g_shLocBoxes < 0) g_shLocBoxes = glGetUniformLocation(prog, "u_boxes[0]");
	g_shLocNBoxes = glGetUniformLocation(prog, "u_nboxes");
	glGenVertexArrays(1, &g_shVao);
	g_shCompileFailed = false;
	__android_log_print(ANDROID_LOG_INFO, "Savage", "shaders: programa listo en el contexto %p", ctx);
	return true;
}

// Mascara (color RGBA8 + profundidad propia) del tamano del viewport del juego.
static bool ShEnsureMask(int w, int h) {
	if (w <= 0 || h <= 0 || w > 8192 || h > 8192) return false;
	if (g_shMaskTex && g_shFboOwn && w == g_shMaskW && h == g_shMaskH) return true;
	GLint prevTex = 0, prevRb = 0, prevDraw = 0, prevUnpack = 0;
	glGetIntegerv(GL_TEXTURE_BINDING_2D, &prevTex);
	glGetIntegerv(GL_RENDERBUFFER_BINDING, &prevRb);
	glGetIntegerv(GL_DRAW_FRAMEBUFFER_BINDING, &prevDraw);
	glGetIntegerv(GL_PIXEL_UNPACK_BUFFER_BINDING, &prevUnpack);
	if (prevUnpack) glBindBuffer(GL_PIXEL_UNPACK_BUFFER, 0);

	if (!g_shMaskTex) glGenTextures(1, &g_shMaskTex);
	glBindTexture(GL_TEXTURE_2D, g_shMaskTex);
	glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, w, h, 0, GL_RGBA, GL_UNSIGNED_BYTE, nullptr);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
	if (!g_shMaskDepth) glGenRenderbuffers(1, &g_shMaskDepth);
	glBindRenderbuffer(GL_RENDERBUFFER, g_shMaskDepth);
	glRenderbufferStorage(GL_RENDERBUFFER, GL_DEPTH_COMPONENT24, w, h);
	if (!g_shFboOwn) glGenFramebuffers(1, &g_shFboOwn);
	ShBind(GL_DRAW_FRAMEBUFFER, g_shFboOwn);
	glFramebufferTexture2D(GL_DRAW_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, g_shMaskTex, 0);
	glFramebufferRenderbuffer(GL_DRAW_FRAMEBUFFER, GL_DEPTH_ATTACHMENT, GL_RENDERBUFFER, g_shMaskDepth);
	GLenum status = glCheckFramebufferStatus(GL_DRAW_FRAMEBUFFER);

	ShBind(GL_DRAW_FRAMEBUFFER, prevDraw);
	glBindRenderbuffer(GL_RENDERBUFFER, prevRb);
	glBindTexture(GL_TEXTURE_2D, prevTex);
	if (prevUnpack) glBindBuffer(GL_PIXEL_UNPACK_BUFFER, prevUnpack);
	g_shOccSrcFbo = -1;  // el FBO con la profundidad del juego se vuelve a armar
	if (status != GL_FRAMEBUFFER_COMPLETE) {
		__android_log_print(ANDROID_LOG_ERROR, "Savage", "shaders: mascara %dx%d incompleta 0x%x", w, h, status);
		g_shMaskW = g_shMaskH = 0;
		return false;
	}
	g_shMaskW = w;
	g_shMaskH = h;
	__android_log_print(ANDROID_LOG_INFO, "Savage", "shaders: mascara %dx%d", w, h);
	return true;
}

// Programa y texturas del mapa de bloques (una por cada 16 x 16 px de la
// mascara). Si algo falla en este contexto se compone igual, sin el descarte.
// Se llama con la unidad 0 activa y su textura y el FBO ya guardados.
static bool ShEnsureTiles() {
	if (g_shTileFailed || !g_shMaskW || !g_shMaskH) return false;
	if (!g_shTileProg) {
		GLuint vs = ShCompile(GL_VERTEX_SHADER, kShVertex);
		GLuint fs = vs ? ShCompile(GL_FRAGMENT_SHADER, kShTileFragment) : 0;
		if (!vs || !fs) {
			if (vs) glDeleteShader(vs);
			g_shTileFailed = true;
			return false;
		}
		GLuint prog = glCreateProgram();
		glAttachShader(prog, vs);
		glAttachShader(prog, fs);
		glLinkProgram(prog);
		glDeleteShader(vs);
		glDeleteShader(fs);
		GLint ok = 0;
		glGetProgramiv(prog, GL_LINK_STATUS, &ok);
		if (!ok) {
			__android_log_print(ANDROID_LOG_ERROR, "Savage", "shaders: link del mapa de bloques fallo");
			glDeleteProgram(prog);
			g_shTileFailed = true;
			return false;
		}
		g_shTileProg = prog;
		g_shTileLocSrc = glGetUniformLocation(prog, "u_src");
		g_shTileLocStep = glGetUniformLocation(prog, "u_step");
		g_shTileLocTexel = glGetUniformLocation(prog, "u_texel");
		g_shTileLocRadius = glGetUniformLocation(prog, "u_radius");
	}
	int tw = (g_shMaskW + kShTile - 1) / kShTile, th = (g_shMaskH + kShTile - 1) / kShTile;
	if (tw == g_shTileW && th == g_shTileH && g_shTileFbo[1]) return true;
	GLint prevUnpack = 0;
	glGetIntegerv(GL_PIXEL_UNPACK_BUFFER_BINDING, &prevUnpack);
	if (prevUnpack) glBindBuffer(GL_PIXEL_UNPACK_BUFFER, 0);
	bool ok = true;
	for (int i = 0; i < 2; i++) {
		if (!g_shTileTex[i]) glGenTextures(1, &g_shTileTex[i]);
		glBindTexture(GL_TEXTURE_2D, g_shTileTex[i]);
		glTexImage2D(GL_TEXTURE_2D, 0, GL_R8, tw, th, 0, GL_RED, GL_UNSIGNED_BYTE, nullptr);
		glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
		glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
		glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
		glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
		if (!g_shTileFbo[i]) glGenFramebuffers(1, &g_shTileFbo[i]);
		ShBind(GL_DRAW_FRAMEBUFFER, g_shTileFbo[i]);
		glFramebufferTexture2D(GL_DRAW_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, g_shTileTex[i], 0);
		if (glCheckFramebufferStatus(GL_DRAW_FRAMEBUFFER) != GL_FRAMEBUFFER_COMPLETE) ok = false;
	}
	if (prevUnpack) glBindBuffer(GL_PIXEL_UNPACK_BUFFER, prevUnpack);
	if (!ok) {
		__android_log_print(ANDROID_LOG_ERROR, "Savage", "shaders: mapa de bloques %dx%d incompleto, se compone sin descarte", tw, th);
		g_shTileFailed = true;
		return false;
	}
	g_shTileW = tw;
	g_shTileH = th;
	return true;
}

// Segundo FBO de la mascara con la profundidad del FBO del juego, para que los
// bloques tapen el efecto. Se llama con el FBO del juego puesto.
static bool ShEnsureOccluded(GLint srcFbo) {
	if (srcFbo == 0) {
		g_shOccFailed = true;  // framebuffer de la ventana: su profundidad no se comparte
		return false;
	}
	GLint type = GL_NONE, name = 0;
	glGetFramebufferAttachmentParameteriv(GL_DRAW_FRAMEBUFFER, GL_DEPTH_ATTACHMENT, GL_FRAMEBUFFER_ATTACHMENT_OBJECT_TYPE, &type);
	if (type == GL_TEXTURE || type == GL_RENDERBUFFER)
		glGetFramebufferAttachmentParameteriv(GL_DRAW_FRAMEBUFFER, GL_DEPTH_ATTACHMENT, GL_FRAMEBUFFER_ATTACHMENT_OBJECT_NAME, &name);
	if ((type != GL_TEXTURE && type != GL_RENDERBUFFER) || !name) {
		g_shOccFailed = true;
		return false;
	}
	if (srcFbo == g_shOccSrcFbo && name == g_shOccDepthName && type == g_shOccDepthType) return g_shOccOk;
	g_shOccSrcFbo = srcFbo;
	g_shOccDepthName = name;
	g_shOccDepthType = type;
	g_shOccOk = false;
	GLint level = 0, stencilName = 0, stencilType = GL_NONE;
	if (type == GL_TEXTURE)
		glGetFramebufferAttachmentParameteriv(GL_DRAW_FRAMEBUFFER, GL_DEPTH_ATTACHMENT, GL_FRAMEBUFFER_ATTACHMENT_TEXTURE_LEVEL, &level);
	glGetFramebufferAttachmentParameteriv(GL_DRAW_FRAMEBUFFER, GL_STENCIL_ATTACHMENT, GL_FRAMEBUFFER_ATTACHMENT_OBJECT_TYPE, &stencilType);
	if (stencilType == type)
		glGetFramebufferAttachmentParameteriv(GL_DRAW_FRAMEBUFFER, GL_STENCIL_ATTACHMENT, GL_FRAMEBUFFER_ATTACHMENT_OBJECT_NAME, &stencilName);
	GLenum point = stencilName == name ? GL_DEPTH_STENCIL_ATTACHMENT : GL_DEPTH_ATTACHMENT;

	if (!g_shFboOcc) glGenFramebuffers(1, &g_shFboOcc);
	ShBind(GL_DRAW_FRAMEBUFFER, g_shFboOcc);
	glFramebufferTexture2D(GL_DRAW_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, g_shMaskTex, 0);
	// sin restos de un depth anterior en el otro punto
	glFramebufferRenderbuffer(GL_DRAW_FRAMEBUFFER, GL_DEPTH_STENCIL_ATTACHMENT, GL_RENDERBUFFER, 0);
	if (type == GL_TEXTURE) glFramebufferTexture2D(GL_DRAW_FRAMEBUFFER, point, GL_TEXTURE_2D, name, level);
	else glFramebufferRenderbuffer(GL_DRAW_FRAMEBUFFER, point, GL_RENDERBUFFER, name);
	GLenum status = glCheckFramebufferStatus(GL_DRAW_FRAMEBUFFER);
	while (glGetError() != GL_NO_ERROR) {}  // una textura multisample o un array dejan error: no es del juego
	ShBind(GL_DRAW_FRAMEBUFFER, srcFbo);
	g_shOccOk = status == GL_FRAMEBUFFER_COMPLETE;
	g_shOccFailed = !g_shOccOk;
	__android_log_print(ANDROID_LOG_INFO, "Savage", "shaders: profundidad del juego fbo %d %s %d nivel %d -> %s (0x%x)", srcFbo,
		type == GL_TEXTURE ? "textura" : "renderbuffer", name, level, g_shOccOk ? "ok" : "no sirve", status);
	return g_shOccOk;
}

// ---------------------------------------------------------------------------
// Clasificacion de los programas del juego
// ---------------------------------------------------------------------------
static const ShProg& ShProgramInfo(GLint program) {
	EGLContext ctx = eglGetCurrentContext();
	unsigned frame = g_shFrame.load();
	// los ids de programa se reusan si el juego recarga los shaders
	if (ctx != g_shProgCtx || frame - g_shProgFrame > 1800u || g_shProgs.size() > 4096) {
		g_shProgs.clear();
		g_shProgCtx = ctx;
		g_shProgFrame = frame;
	}
	auto it = g_shProgs.find(program);
	if (it != g_shProgs.end()) return it->second;
	ShProg p;
	p.model = glGetUniformLocation(program, "u_model");
	if (p.model < 0) p.model = glGetUniformLocation(program, "u_model[0]");
	p.proj = glGetUniformLocation(program, "u_proj");
	p.view = glGetUniformLocation(program, "u_view");
	bool indices = old_glGetAttribLocation(program, "a_indices") >= 0;
	// items en la mano (ItemInHand*) y bloques o modelos de item (MeshFallback*)
	bool tint = glGetUniformLocation(program, "MultiplicativeTintColor") >= 0;
	bool current = glGetUniformLocation(program, "CurrentColor") >= 0;
	bool hud = glGetUniformLocation(program, "HudOpacity") >= 0;
	bool zshift = glGetUniformLocation(program, "ZShiftValue") >= 0;
	bool item = tint || current || hud || zshift;
	p.mvp = glGetUniformLocation(program, "u_modelViewProj");
	p.inst[0] = old_glGetAttribLocation(program, "i_data1");
	p.inst[1] = old_glGetAttribLocation(program, "i_data2");
	p.inst[2] = old_glGetAttribLocation(program, "i_data3");
	bool instanced = p.inst[0] >= 0;
	bool placed = p.model >= 0 || p.instanced();  // se puede saber donde esta
	bool viewProj = glGetUniformLocation(program, "u_viewProj") >= 0;
	bool viewPos = glGetUniformLocation(program, "ViewPositionAndTime") >= 0;
	p.terrain = viewPos;
	p.hud = hud;
	snprintf(p.flags, sizeof(p.flags), "%c%c%c%c%c%c%c", indices ? 'a' : '-', tint ? 't' : '-', current ? 'c' : '-', hud ? 'h' : '-',
		zshift ? 'z' : '-', instanced ? 'i' : '-', viewPos ? 'v' : '-');
	if (placed && indices) p.cls = SH_ACTOR;
	else if (placed && item && !viewPos) p.cls = SH_ITEM;
	else if (p.model >= 0 || indices || item || instanced || p.view >= 0 || viewProj || viewPos) p.cls = SH_WORLD;
	else p.cls = SH_OTHER;  // UI, Gameface, blits y post-proceso
	return g_shProgs.emplace(program, p).first->second;
}

// ---------------------------------------------------------------------------
// Posicion de un dibujo instanciado
// ---------------------------------------------------------------------------
// En las variantes instanciadas la matriz del modelo viene por instancia en
// i_data1..3 (filas de una 3x4) desde un vertex buffer, no en u_model. GLES no
// deja leer un buffer sin mapearlo (y mapear frena la GPU), asi que se guarda
// una copia de lo que el juego sube con glBufferSubData a los buffers que se
// vieron como fuente de instancias. bgfx sube el buffer transitorio entero al
// principio de cada frame, antes de los dibujos: desde el segundo frame en que
// aparece un buffer su copia esta al dia.
static std::unordered_map<GLuint, std::vector<uint8_t>> g_shShadow;  // solo el hilo de render
static std::atomic<int> g_shShadowCount{0};
static const size_t kShShadowMax = 48u << 20;  // por buffer

static void ShShadowWrite(GLenum target, GLintptr offset, GLsizeiptr size, const void* data, bool whole) {
	if (target != GL_ARRAY_BUFFER || size <= 0 || offset < 0) return;
	GLint bound = 0;
	glGetIntegerv(GL_ARRAY_BUFFER_BINDING, &bound);
	auto it = g_shShadow.find((GLuint)bound);
	if (it == g_shShadow.end()) return;
	size_t end = (size_t)offset + (size_t)size;
	if (end > kShShadowMax) {
		it->second.clear();
		return;
	}
	if (whole) it->second.assign(end, 0);
	else if (it->second.size() < end) it->second.resize(end, 0);
	if (data) memcpy(it->second.data() + offset, data, (size_t)size);
}

void (*old_glBufferSubData)(GLenum, GLintptr, GLsizeiptr, const void*) = nullptr;
static void new_glBufferSubData(GLenum target, GLintptr offset, GLsizeiptr size, const void* data) {
	if (g_shShadowCount.load(std::memory_order_relaxed) > 0 && ShTid() == g_shTid.load(std::memory_order_relaxed))
		ShShadowWrite(target, offset, size, data, false);
	old_glBufferSubData(target, offset, size, data);
}

void (*old_glBufferData)(GLenum, GLsizeiptr, const void*, GLenum) = nullptr;
static void new_glBufferData(GLenum target, GLsizeiptr size, const void* data, GLenum usage) {
	if (g_shShadowCount.load(std::memory_order_relaxed) > 0 && ShTid() == g_shTid.load(std::memory_order_relaxed))
		ShShadowWrite(target, 0, size, data, true);
	old_glBufferData(target, size, data, usage);
}

static int g_shInstUnknown = 0;  // dibujos instanciados sin copia de su buffer (estadistica)

// Traslacion de la instancia 0 del dibujo actual. false si todavia no se puede.
static bool ShInstanceOrigin(const ShProg& pi, glm::vec3& T) {
	float rows[3][4];
	for (int k = 0; k < 3; k++) {
		GLuint loc = (GLuint)pi.inst[k];
		GLint enabled = 0;
		glGetVertexAttribiv(loc, GL_VERTEX_ATTRIB_ARRAY_ENABLED, &enabled);
		if (!enabled) {
			glGetVertexAttribfv(loc, GL_CURRENT_VERTEX_ATTRIB, rows[k]);
			continue;
		}
		GLint buffer = 0, type = 0, size = 0, normalized = 0, integer = 0;
		glGetVertexAttribiv(loc, GL_VERTEX_ATTRIB_ARRAY_BUFFER_BINDING, &buffer);
		glGetVertexAttribiv(loc, GL_VERTEX_ATTRIB_ARRAY_TYPE, &type);
		glGetVertexAttribiv(loc, GL_VERTEX_ATTRIB_ARRAY_SIZE, &size);
		glGetVertexAttribiv(loc, GL_VERTEX_ATTRIB_ARRAY_NORMALIZED, &normalized);
		glGetVertexAttribiv(loc, GL_VERTEX_ATTRIB_ARRAY_INTEGER, &integer);
		if (!buffer || type != GL_FLOAT || size != 4 || normalized || integer) return false;
		void* pointer = nullptr;
		glGetVertexAttribPointerv(loc, GL_VERTEX_ATTRIB_ARRAY_POINTER, &pointer);
		size_t offset = (size_t)(uintptr_t)pointer;
		auto it = g_shShadow.find((GLuint)buffer);
		if (it == g_shShadow.end()) {
			// se empieza a copiar desde la proxima subida
			if (g_shShadow.size() < 16) {
				g_shShadow.emplace((GLuint)buffer, std::vector<uint8_t>());
				g_shShadowCount = (int)g_shShadow.size();
				__android_log_print(ANDROID_LOG_INFO, "Savage", "shaders: buffer de instancias %d (desde el proximo frame se copia)", buffer);
			}
			g_shInstUnknown++;
			return false;
		}
		if (offset + 16 > it->second.size()) {
			g_shInstUnknown++;
			return false;
		}
		memcpy(rows[k], it->second.data() + offset, 16);
	}
	T = glm::vec3(rows[0][3], rows[1][3], rows[2][3]);
	return true;
}

// ---------------------------------------------------------------------------
// Coincidencia de un dibujo con un objetivo
// ---------------------------------------------------------------------------
static float ShSegDist(const glm::vec2& p, const glm::vec2& a, const glm::vec2& b) {
	glm::vec2 ab = b - a;
	float len2 = glm::dot(ab, ab);
	float t = len2 > 1e-6f ? ImClamp(glm::dot(p - a, ab) / len2, 0.0f, 1.0f) : 0.0f;
	return glm::length(p - (a + ab * t));
}

// Indice del objetivo bajo la traslacion T (espacio de render) o -1.
static int ShMatch(const glm::vec3& T, bool item, float& bestOut) {
	glm::vec3 w = (T - g_shViewPos) + g_shCam;
	float fromCam = glm::length(T - g_shViewPos);
	glm::vec2 p(w.x, w.z);
	// los items que se sostienen se mueven con el brazo; los modelos de actor
	// van en la raiz de la entidad salvo los items con modelo propio (totem, escudo)
	float tol = item ? 1.25f : 0.9f;
	int best = -1;
	float bestD = 1e9f;
	for (size_t i = 0; i < g_shTargets.size(); i++) {
		const ShTarget& t = g_shTargets[i];
		// tu modelo solo existe en tercera persona; pegado a la camara es la mano
		if (t.kind == SH_KIND_SELF && fromCam < kShHandReach) continue;
		float lo = ImMin(t.feet[0].y, ImMin(t.feet[1].y, t.feet[2].y)) - 0.75f;
		float hi = ImMax(t.feet[0].y, ImMax(t.feet[1].y, t.feet[2].y)) + t.height + 0.5f;
		float d = ImMin(ShSegDist(p, glm::vec2(t.feet[0].x, t.feet[0].z), glm::vec2(t.feet[1].x, t.feet[1].z)),
						ShSegDist(p, glm::vec2(t.feet[1].x, t.feet[1].z), glm::vec2(t.feet[2].x, t.feet[2].z)));
		if (w.y < lo || w.y > hi) d += 100.0f;
		if (d < bestD) {
			bestD = d;
			if (d < tol) best = (int)i;
			if (d < g_shProbeBest) {
				g_shProbeBest = d;
				g_shProbeT = T;
				g_shProbeW = w;
				g_shProbeTarget = t.feet[2];
			}
		}
	}
	bestOut = bestD;
	return best;
}

// Rectangulo de trabajo de la sesion y caja del objetivo `hit` (los
// degradados y patrones van pegados a ella).
//
// El origen del modelo (T) no esta en los pies: en el telefono, un jugador al
// mismo nivel que la camara tiene T.y = -0.21, igual que tu brazo en primera
// persona (cerca de los ojos). Por eso lo vertical sale de los pies del
// objetivo (entre el tick anterior y el actual, donde lo interpola el juego)
// y de T solo lo horizontal.
static void ShGrowRect(ShSession& s, GLint program, const ShProg& pi, const glm::vec3& T, bool item, int hit) {
	if (pi.proj < 0 || pi.view < 0) {
		s.full = true;
		return;
	}
	float proj[16], view[16];
	glGetUniformfv(program, pi.proj, proj);
	glGetUniformfv(program, pi.view, view);
	glm::mat4 vp = glm::make_mat4(proj) * glm::make_mat4(view);
	auto toPx = [&](const glm::vec3& c, float& x, float& y) {
		glm::vec4 clip = vp * glm::vec4(c, 1.0f);
		if (!(clip.w > 0.05f) || !std::isfinite(clip.x) || !std::isfinite(clip.y)) return false;
		x = s.vp[0] + (clip.x / clip.w * 0.5f + 0.5f) * s.vp[2];
		y = s.vp[1] + (clip.y / clip.w * 0.5f + 0.5f) * s.vp[3];
		return true;
	};
	// rectangulo en pantalla de una caja del espacio de render; false si cruza la camara
	auto project = [&](const glm::vec3& lo, const glm::vec3& hi, float* r) {
		r[0] = r[1] = 1e9f;
		r[2] = r[3] = -1e9f;
		for (int k = 0; k < 8; k++) {
			glm::vec3 c((k & 1) ? hi.x : lo.x, (k & 2) ? hi.y : lo.y, (k & 4) ? hi.z : lo.z);
			float x, y;
			if (!toPx(c, x, y)) return false;
			r[0] = ImMin(r[0], x);
			r[1] = ImMin(r[1], y);
			r[2] = ImMax(r[2], x);
			r[3] = ImMax(r[3], y);
		}
		return true;
	};
	auto growRect = [&](const float* r) {
		if (!s.rectSet) {
			memcpy(s.rect, r, sizeof(s.rect));
			s.rectSet = true;
			return;
		}
		s.rect[0] = ImMin(s.rect[0], r[0]);
		s.rect[1] = ImMin(s.rect[1], r[1]);
		s.rect[2] = ImMax(s.rect[2], r[2]);
		s.rect[3] = ImMax(s.rect[3], r[3]);
	};
	const ShTarget* t = (hit >= 0 && hit < (int)g_shTargets.size()) ? &g_shTargets[hit] : nullptr;
	float feetLo = 0.0f, feetHi = 0.0f;
	if (t) {
		float dy = g_shViewPos.y - g_shCam.y;  // mundo -> render
		feetLo = ImMin(t->feet[1].y, t->feet[2].y) + dy;
		feetHi = ImMax(t->feet[1].y, t->feet[2].y) + dy;
	}
	if (!s.full) {
		float r = item ? 1.4f : 1.3f, px[4];
		bool ok = true;
		// el cuerpo entero del objetivo, de los pies a arriba de la cabeza
		if (t) ok = project(glm::vec3(T.x - r, feetLo - 0.5f, T.z - r), glm::vec3(T.x + r, feetHi + t->height + 0.8f, T.z + r), px);
		if (ok && t) growRect(px);
		// y el dibujo mismo, por si sobresale (un item lejos del cuerpo)
		if (ok) ok = project(T - glm::vec3(r, 2.0f, r), T + glm::vec3(r, t ? 2.0f : 3.2f, r), px);
		if (ok) growRect(px);
		if (!ok) s.full = true;
	}
	// caja del objetivo: la del cuerpo (centrada en T) gana a la de un item
	if (s.kind != 0 || !t || g_shMaskW <= 0 || g_shMaskH <= 0) return;
	bool exact = !item;
	int slot = -1;
	for (int i = 0; i < s.nBoxes; i++)
		if (s.boxTarget[i] == hit) {
			slot = i;
			break;
		}
	if (slot >= 0 && (s.boxExact[slot] || !exact)) return;
	if (slot < 0 && s.nBoxes >= kShMaxBoxes) return;
	glm::vec2 cxz = exact ? glm::vec2(T.x, T.z) : glm::vec2(t->feet[2].x - g_shCam.x + g_shViewPos.x, t->feet[2].z - g_shCam.z + g_shViewPos.z);
	float hw = t->kind == SH_KIND_CRYSTAL ? 0.75f : 0.5f;
	float b[4];
	if (!project(glm::vec3(cxz.x - hw, feetLo, cxz.y - hw), glm::vec3(cxz.x + hw, feetHi + t->height, cxz.y + hw), b)) {
		// pegado a la camara (la caja la cruza): toda la pantalla. Sin caja, sus
		// pixeles tomarian la de otro jugador lejos y el patron se agrandaria mal
		b[0] = (float)s.vp[0];
		b[1] = (float)s.vp[1];
		b[2] = (float)(s.vp[0] + s.vp[2]);
		b[3] = (float)(s.vp[1] + s.vp[3]);
	}
	if (slot < 0) slot = s.nBoxes++;
	s.boxTarget[slot] = hit;
	s.boxExact[slot] = exact;
	s.boxes[slot][0] = b[0] / (float)g_shMaskW;
	s.boxes[slot][1] = b[1] / (float)g_shMaskH;
	s.boxes[slot][2] = b[2] / (float)g_shMaskW;
	s.boxes[slot][3] = b[3] / (float)g_shMaskH;
}

// ---------------------------------------------------------------------------
// Composicion
// ---------------------------------------------------------------------------
static float ShEdgeW() { return shdEdgeWidth <= 0.0f ? 0.0f : ImClamp(shdEdgeWidth, 0.5f, 6.0f); }

// Hasta donde mira el contorno hacia afuera (px), segun el estilo.
static float ShEdgeReach(float W) {
	if (W <= 0.0f) return 0.0f;
	float r;
	switch (shdEdgeStyle) {
		case 3: r = W * 3.8f + 4.5f; break;  // halo del neon
		case 4: r = W + 3.0f; break;         // rayas mas gruesas y su borde oscuro
		case 5: r = W * 5.1f + 9.5f; break;  // el rayo tiembla hacia afuera
		case 6: r = W + 2.0f; break;         // las llamas se buscan aparte (hacia abajo)
		case 7: r = W + ImMax(1.5f, W * 0.9f) + ImMax(0.75f, W * 0.7f) + 1.0f; break;
		case 8: r = W * 2.7f + 8.0f; break;  // la cabeza del cometa y su halo
		default: r = W + 1.0f; break;
	}
	return ImMin(r, 24.0f);
}

// Lo mas lejos que dibuja alguna pasada por fuera del modelo (px).
static float ShPassPad(float W, float reach) {
	float pad = reach;
	if (W > 0.0f && shdEdgeStyle == 6) pad = ImMax(pad, 30.0f);  // llamas: hasta 28 px arriba
	if (shdGlow) pad = ImMax(pad, ImClamp(shdEdgeWidth, 0.0f, 6.0f) + ImMax(shdGlowRadius, 0.5f) * 2.5f);
	return pad + 4.0f;
}

// Colores del relleno: a = color 1 + opacidad, b = color 2. Devuelve el modo.
static int ShFillUniforms(float* a, float* b) {
	static const float kWhite[4] = {1.0f, 1.0f, 1.0f, 1.0f};
	int mode = ImClamp(shdMode, 0, 12);
	const float* c1 = nullptr;
	const float* c2 = nullptr;
	float op = shdStyleOpacity;
	switch (mode) {
		case 1: c1 = shdFillColor; op = shdFillOpacity; break;
		case 2: c1 = shdImageColor; op = shdImageOpacity; break;
		case 3: c1 = shdSmokeColor; op = shdSmokeOpacity; break;
		case 4: c1 = shdGradA; c2 = shdGradB; break;
		case 5: c1 = kWhite; break;
		case 6: c1 = shdHoloColor; break;
		case 7: c1 = shdGalaxyA; c2 = shdGalaxyB; break;
		case 8: c1 = shdFireA; c2 = shdFireB; break;
		case 9: c1 = shdHexColor; break;
		case 10: c1 = shdRimColor; break;
		case 11: c1 = shdAuroraA; c2 = shdAuroraB; break;
		case 12: c1 = shdChromeColor; break;
		default: break;
	}
	if (!c1) {
		for (int i = 0; i < 4; i++) a[i] = b[i] = 0.0f;
		return 0;
	}
	if (!c2) c2 = c1;
	for (int i = 0; i < 3; i++) {
		a[i] = c1[i];
		b[i] = c2[i];
	}
	a[3] = op * (c1 == c2 ? c1[3] : 0.5f * (c1[3] + c2[3]));
	b[3] = c2[3];
	return mode;
}

// Colores del contorno: el fuego usa los del fuego; arcoiris y fuego no tienen
// el selector del color del contorno, asi que van opacos.
static void ShEdgeUniforms(float* a, float* b) {
	const float* c1 = shdEdgeColor;
	const float* c2 = shdEdgeColor2;
	if (shdEdgeStyle == 6) {
		c1 = shdFireA;
		c2 = shdFireB;
	}
	for (int i = 0; i < 4; i++) {
		a[i] = c1[i];
		b[i] = c2[i];
	}
	if (shdEdgeStyle == 1) a[3] = 1.0f;
}

static void ShSetCommon(const float* map, float texelW, float texelH, bool hand) {
	glUniform1i(g_shLocMask, 0);
	glUniform2f(g_shLocTexel, texelW, texelH);
	glUniform4f(g_shLocMap, map[0], map[1], map[2], map[3]);
	glUniform1f(g_shLocHand, hand ? 1.0f : 0.0f);
}

// Pasadas de la mascara sobre el framebuffer puesto (todo el estado ya esta
// preparado: programa, VAO, texturas, mezcla y recorte).
static void ShDrawPasses(const ShSession& s, const float* map, bool tiles) {
	bool hand = s.kind == 1;
	double now = GatyoNow();
	ShSetCommon(map, 1.0f / (float)g_shMaskW, 1.0f / (float)g_shMaskH, hand);
	glUniform1i(g_shLocTiles, 1);
	glUniform1i(g_shLocUseTiles, tiles ? 1 : 0);
	int nb = ImClamp(s.nBoxes, 0, kShMaxBoxes);
	if (nb > 0) glUniform4fv(g_shLocBoxes, nb, &s.boxes[0][0]);
	glUniform1i(g_shLocNBoxes, nb);
	float W = ShEdgeW();
	glUniform1f(g_shLocReach, ShEdgeReach(W));
	// brillo exterior (detras del contorno)
	if (shdGlow) {
		glUniform1i(g_shLocPass, 1);
		glUniform4f(g_shLocEdge, shdGlowColor[0], shdGlowColor[1], shdGlowColor[2], shdGlowColor[3]);
		glUniform1f(g_shLocWidth, shdEdgeWidth);
		glUniform4f(g_shLocParams, shdGlowRadius, shdGlowIntensity, 0.0f, 0.0f);
		glDrawArrays(GL_TRIANGLES, 0, 3);
	}
	// relleno y contorno
	float fill[4], fill2[4], e1[4], e2[4];
	int mode = ShFillUniforms(fill, fill2);
	ShEdgeUniforms(e1, e2);
	if (fill[3] > 0.001f || W > 0.0f) {
		glUniform1i(g_shLocPass, 0);
		glUniform1i(g_shLocMode, mode);
		glUniform1i(g_shLocEStyle, ImClamp(shdEdgeStyle, 0, 8));
		glUniform4fv(g_shLocEdge, 1, e1);
		glUniform4fv(g_shLocEdge2, 1, e2);
		glUniform1f(g_shLocWidth, W);
		glUniform4fv(g_shLocFill, 1, fill);
		glUniform4fv(g_shLocFill2, 1, fill2);
		glUniform1f(g_shLocTime, (float)fmod(now, 3600.0));
		// periodo de 1000 s: los sin() y el ruido no reciben numeros enormes
		glUniform4f(g_shLocAnim, (float)fmod(now * shdStyleSpeed, 1000.0), (float)fmod(now * shdEdgeSpeed, 1000.0), shdStyleScale, shdShade);
		glDrawArrays(GL_TRIANGLES, 0, 3);
	}
	if (shdPulse) {
		glUniform1i(g_shLocPass, 2);
		glUniform4f(g_shLocFill, shdPulseColor[0], shdPulseColor[1], shdPulseColor[2], shdPulseColor[3]);
		glUniform4f(g_shLocParams, shdPulseMin, shdPulseMax, 0.0f, 0.0f);
		glUniform1f(g_shLocTime, (float)fmod(now * shdPulseSpeed, 1.0));
		glDrawArrays(GL_TRIANGLES, 0, 3);
	}
	if (shdSweep) {
		glUniform1i(g_shLocPass, 3);
		glUniform4f(g_shLocParams, (float)fmod(now * 0.28 * shdSweepSpeed, 1.0), shdSweepOpacity, 0.0f, 0.0f);
		glDrawArrays(GL_TRIANGLES, 0, 3);
	}
}

// Compone la sesion abierta. Sin `dstW` va sobre el framebuffer de la sesion,
// con el mismo viewport; con `dstW` (fin de frame) va sobre el framebuffer
// puesto, estirando la mascara a ese tamano.
static void ShComposite(int trigger, int dstW = 0, int dstH = 0) {
	ShSession& s = g_shSess;
	if (!s.active) return;
	s.active = false;
	if (s.draws <= 0 || !g_shProgram || !g_shMaskTex || g_shBusy) return;
	if (s.fbo != 0 && !glIsFramebuffer(s.fbo)) return;
	g_shBusy = true;

	// rectangulo de trabajo
	float pad = ShPassPad(ShEdgeW(), ShEdgeReach(ShEdgeW()));
	int x0 = s.vp[0], y0 = s.vp[1], x1 = s.vp[0] + s.vp[2], y1 = s.vp[1] + s.vp[3];
	bool stretch = dstW > 0 && dstH > 0;
	if (!s.full && !stretch) {
		x0 = ImMax(x0, (int)floorf(s.rect[0] - pad));
		y0 = ImMax(y0, (int)floorf(s.rect[1] - pad));
		x1 = ImMin(x1, (int)ceilf(s.rect[2] + pad));
		y1 = ImMin(y1, (int)ceilf(s.rect[3] + pad));
	}
	if (stretch) {
		x0 = 0;
		y0 = 0;
		x1 = dstW;
		y1 = dstH;
	}
	if (x1 <= x0 || y1 <= y0) {
		g_shBusy = false;
		return;
	}

	GLint prevProgram = 0, prevVao = 0, prevActive = 0, prevTex = 0, prevSampler = 0, prevTex1 = 0, prevSampler1 = 0, prevDraw = 0, prevArray = 0;
	GLint viewport[4], scissorBox[4], srcRgb, dstRgb, srcA, dstA, eqRgb, eqA, depthFunc;
	GLboolean blend, depthTest, depthMask, cull, stencil, scissor, a2c, colorMask[4];
	glGetIntegerv(GL_CURRENT_PROGRAM, &prevProgram);
	glGetIntegerv(GL_VERTEX_ARRAY_BINDING, &prevVao);
	glGetIntegerv(GL_ARRAY_BUFFER_BINDING, &prevArray);
	glGetIntegerv(GL_ACTIVE_TEXTURE, &prevActive);
	glActiveTexture(GL_TEXTURE1);
	glGetIntegerv(GL_TEXTURE_BINDING_2D, &prevTex1);
	glGetIntegerv(GL_SAMPLER_BINDING, &prevSampler1);
	glActiveTexture(GL_TEXTURE0);
	glGetIntegerv(GL_TEXTURE_BINDING_2D, &prevTex);
	glGetIntegerv(GL_SAMPLER_BINDING, &prevSampler);
	glGetIntegerv(GL_DRAW_FRAMEBUFFER_BINDING, &prevDraw);
	glGetIntegerv(GL_VIEWPORT, viewport);
	glGetIntegerv(GL_SCISSOR_BOX, scissorBox);
	glGetIntegerv(GL_BLEND_SRC_RGB, &srcRgb);
	glGetIntegerv(GL_BLEND_DST_RGB, &dstRgb);
	glGetIntegerv(GL_BLEND_SRC_ALPHA, &srcA);
	glGetIntegerv(GL_BLEND_DST_ALPHA, &dstA);
	glGetIntegerv(GL_BLEND_EQUATION_RGB, &eqRgb);
	glGetIntegerv(GL_BLEND_EQUATION_ALPHA, &eqA);
	glGetIntegerv(GL_DEPTH_FUNC, &depthFunc);
	glGetBooleanv(GL_DEPTH_WRITEMASK, &depthMask);
	glGetBooleanv(GL_COLOR_WRITEMASK, colorMask);
	blend = glIsEnabled(GL_BLEND);
	depthTest = glIsEnabled(GL_DEPTH_TEST);
	cull = glIsEnabled(GL_CULL_FACE);
	stencil = glIsEnabled(GL_STENCIL_TEST);
	scissor = glIsEnabled(GL_SCISSOR_TEST);
	a2c = glIsEnabled(GL_SAMPLE_ALPHA_TO_COVERAGE);

	glDisable(GL_DEPTH_TEST);
	glDepthMask(GL_FALSE);
	glDisable(GL_CULL_FACE);
	glDisable(GL_STENCIL_TEST);
	glDisable(GL_SAMPLE_ALPHA_TO_COVERAGE);
	glColorMask(GL_TRUE, GL_TRUE, GL_TRUE, GL_TRUE);
	glEnable(GL_SCISSOR_TEST);
	glBindVertexArray(g_shVao);
	glBindSampler(0, 0);

	// mapa de bloques: lo que queda lejos de todo modelo se descarta con una
	// sola lectura (la capa de mano e interfaz cubre la pantalla entera)
	bool tiles = ShEnsureTiles();
	if (tiles) {
		int n = ImClamp((int)ceilf(pad / (float)kShTile), 1, 4);
		int mx0 = stretch ? 0 : x0, my0 = stretch ? 0 : y0, mx1 = stretch ? g_shMaskW : x1, my1 = stretch ? g_shMaskH : y1;
		int cx0 = ImMax(0, mx0 / kShTile - 1), cy0 = ImMax(0, my0 / kShTile - 1);
		int cx1 = ImMin(g_shTileW, (mx1 + kShTile - 1) / kShTile + 1), cy1 = ImMin(g_shTileH, (my1 + kShTile - 1) / kShTile + 1);
		int bx0 = ImMax(0, cx0 - n), by0 = ImMax(0, cy0 - n), bx1 = ImMin(g_shTileW, cx1 + n), by1 = ImMin(g_shTileH, cy1 + n);
		glDisable(GL_BLEND);
		glViewport(0, 0, g_shTileW, g_shTileH);
		glUseProgram(g_shTileProg);
		glUniform1i(g_shTileLocSrc, 0);
		glUniform2f(g_shTileLocTexel, 1.0f / (float)g_shMaskW, 1.0f / (float)g_shMaskH);
		glUniform1i(g_shTileLocRadius, n);
		ShBind(GL_DRAW_FRAMEBUFFER, g_shTileFbo[0]);
		glScissor(bx0, by0, ImMax(bx1 - bx0, 0), ImMax(by1 - by0, 0));
		glBindTexture(GL_TEXTURE_2D, g_shMaskTex);
		glUniform1i(g_shTileLocStep, 0);
		glDrawArrays(GL_TRIANGLES, 0, 3);
		ShBind(GL_DRAW_FRAMEBUFFER, g_shTileFbo[1]);
		glScissor(cx0, cy0, ImMax(cx1 - cx0, 0), ImMax(cy1 - cy0, 0));
		glBindTexture(GL_TEXTURE_2D, g_shTileTex[0]);
		glUniform1i(g_shTileLocStep, 1);
		glDrawArrays(GL_TRIANGLES, 0, 3);
		glActiveTexture(GL_TEXTURE1);
		glBindTexture(GL_TEXTURE_2D, g_shTileTex[1]);
		glBindSampler(1, 0);
		glActiveTexture(GL_TEXTURE0);
	}

	ShBind(GL_DRAW_FRAMEBUFFER, stretch ? prevDraw : s.fbo);
	if (stretch) glViewport(0, 0, dstW, dstH);
	else glViewport(s.vp[0], s.vp[1], s.vp[2], s.vp[3]);
	glScissor(x0, y0, x1 - x0, y1 - y0);
	glEnable(GL_BLEND);
	glBlendEquationSeparate(GL_FUNC_ADD, GL_FUNC_ADD);
	// el alfa del destino queda igual: el juego puede componer este buffer despues
	glBlendFuncSeparate(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA, GL_ZERO, GL_ONE);
	glUseProgram(g_shProgram);
	glBindTexture(GL_TEXTURE_2D, g_shMaskTex);

	float map[4];
	if (stretch) {
		map[0] = 0.0f;
		map[1] = 0.0f;
		map[2] = 1.0f / (float)dstW;
		map[3] = 1.0f / (float)dstH;
	} else {
		map[0] = 0.0f;
		map[1] = 0.0f;
		map[2] = 1.0f / (float)g_shMaskW;
		map[3] = 1.0f / (float)g_shMaskH;
	}
	ShDrawPasses(s, map, tiles);

	glUseProgram(prevProgram);
	glBindVertexArray(prevVao);
	glBindBuffer(GL_ARRAY_BUFFER, prevArray);
	glBindTexture(GL_TEXTURE_2D, prevTex);
	glBindSampler(0, prevSampler);
	glActiveTexture(GL_TEXTURE1);
	glBindTexture(GL_TEXTURE_2D, prevTex1);
	glBindSampler(1, prevSampler1);
	glActiveTexture(prevActive);
	ShBind(GL_DRAW_FRAMEBUFFER, prevDraw);
	glViewport(viewport[0], viewport[1], viewport[2], viewport[3]);
	glScissor(scissorBox[0], scissorBox[1], scissorBox[2], scissorBox[3]);
	if (!scissor) glDisable(GL_SCISSOR_TEST);
	glDepthFunc(depthFunc);
	glDepthMask(depthMask);
	glColorMask(colorMask[0], colorMask[1], colorMask[2], colorMask[3]);
	glBlendEquationSeparate(eqRgb, eqA);
	glBlendFuncSeparate(srcRgb, dstRgb, srcA, dstA);
	if (!blend) glDisable(GL_BLEND);
	if (depthTest) glEnable(GL_DEPTH_TEST);
	if (cull) glEnable(GL_CULL_FACE);
	if (stencil) glEnable(GL_STENCIL_TEST);
	if (a2c) glEnable(GL_SAMPLE_ALPHA_TO_COVERAGE);

	g_shAccComposites++;
	g_shLastTrigger = trigger;
	static int logs = 0;
	if (logs < 4) {
		logs++;
		__android_log_print(ANDROID_LOG_INFO, "Savage", "shaders: composicion #%d (%s) fbo %d vp %d,%d %dx%d dibujos %d rect %d,%d-%d,%d%s%s",
			logs, trigger == SH_TRIG_UI ? "UI" : trigger == SH_TRIG_HAND ? "mano" : trigger == SH_TRIG_FBO ? "framebuffer" :
			trigger == SH_TRIG_SWITCH ? "cambio" : "fin de frame", s.fbo, s.vp[0], s.vp[1], s.vp[2], s.vp[3], s.draws, x0, y0, x1, y1,
			s.kind ? " (mano)" : "", tiles ? "" : " sin mapa de bloques");
	}
	g_shBusy = false;
}

// ---------------------------------------------------------------------------
// Copia de un dibujo del juego en la mascara
// ---------------------------------------------------------------------------
static GLenum ShMaskDepthFunc(GLint gameFunc, bool gameTest, bool occluded, bool reversed) {
	if (occluded && !gameTest) return GL_ALWAYS;  // el juego no lo tapa con nada
	switch (gameFunc) {
		case GL_LESS: return GL_LEQUAL;
		case GL_GREATER: return GL_GEQUAL;
		case GL_LEQUAL: case GL_GEQUAL: case GL_ALWAYS: return gameFunc;
		case GL_EQUAL: return occluded ? GL_EQUAL : (reversed ? GL_GEQUAL : GL_LEQUAL);
		default: return reversed ? GL_GEQUAL : GL_LEQUAL;
	}
}

static void ShMaskDraw(ShSession& s, bool start, unsigned mode, int count, unsigned type, const void* indices, int instancecount) {
	GLint drawFbo = 0, depthFunc = GL_LESS, srcRgb = 0, dstRgb = 0, srcA = 0, dstA = 0;
	GLboolean colorMask[4], depthMask = GL_TRUE;
	glGetIntegerv(GL_DRAW_FRAMEBUFFER_BINDING, &drawFbo);
	glGetBooleanv(GL_COLOR_WRITEMASK, colorMask);
	glGetBooleanv(GL_DEPTH_WRITEMASK, &depthMask);
	glGetIntegerv(GL_DEPTH_FUNC, &depthFunc);
	GLboolean depthTest = glIsEnabled(GL_DEPTH_TEST), stencil = glIsEnabled(GL_STENCIL_TEST), blend = glIsEnabled(GL_BLEND);
	if (blend) {
		glGetIntegerv(GL_BLEND_SRC_RGB, &srcRgb);
		glGetIntegerv(GL_BLEND_DST_RGB, &dstRgb);
		glGetIntegerv(GL_BLEND_SRC_ALPHA, &srcA);
		glGetIntegerv(GL_BLEND_DST_ALPHA, &dstA);
	}
	bool reversed = depthFunc == GL_GREATER || depthFunc == GL_GEQUAL;

	if (start) {
		// profundidad del juego (con el FBO del juego todavia puesto)
		s.occluded = !shdWalls && s.kind == 0 && ShEnsureOccluded(drawFbo);
		if (shdWalls || s.kind != 0) g_shOccFailed = false;
		GLfloat clearColor[4], clearDepth = 1.0f;
		glGetFloatv(GL_COLOR_CLEAR_VALUE, clearColor);
		glGetFloatv(GL_DEPTH_CLEAR_VALUE, &clearDepth);
		GLboolean scissor = glIsEnabled(GL_SCISSOR_TEST);
		ShBind(GL_DRAW_FRAMEBUFFER, g_shFboOwn);
		if (scissor) glDisable(GL_SCISSOR_TEST);
		glColorMask(GL_TRUE, GL_TRUE, GL_TRUE, GL_TRUE);
		glDepthMask(GL_TRUE);
		glClearColor(0.0f, 0.0f, 0.0f, 0.0f);
		glClearDepthf(reversed ? 0.0f : 1.0f);
		glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
		glClearColor(clearColor[0], clearColor[1], clearColor[2], clearColor[3]);
		glClearDepthf(clearDepth);
		if (scissor) glEnable(GL_SCISSOR_TEST);
	}

	ShBind(GL_DRAW_FRAMEBUFFER, s.occluded ? g_shFboOcc : g_shFboOwn);
	glColorMask(GL_TRUE, GL_TRUE, GL_TRUE, GL_TRUE);
	glEnable(GL_DEPTH_TEST);
	glDepthFunc(ShMaskDepthFunc(depthFunc, depthTest, s.occluded, reversed));
	// con la profundidad del juego no se escribe: es la del mundo
	glDepthMask(s.occluded ? GL_FALSE : GL_TRUE);
	if (stencil) glDisable(GL_STENCIL_TEST);
	// la cobertura se acumula aunque el juego no escriba alfa
	if (blend) glBlendFuncSeparate(srcRgb, dstRgb, GL_ONE, GL_ONE_MINUS_SRC_ALPHA);
	old_glDrawElementsInstanced(mode, count, type, indices, instancecount);

	ShBind(GL_DRAW_FRAMEBUFFER, drawFbo);
	glColorMask(colorMask[0], colorMask[1], colorMask[2], colorMask[3]);
	glDepthMask(depthMask);
	glDepthFunc(depthFunc);
	if (!depthTest) glDisable(GL_DEPTH_TEST);
	if (stencil) glEnable(GL_STENCIL_TEST);
	if (blend) glBlendFuncSeparate(srcRgb, dstRgb, srcA, dstA);
}

// ---------------------------------------------------------------------------
// Hooks (hilo de render del juego)
// ---------------------------------------------------------------------------
static void ShPublishStats(double now) {
	if (now - g_shAccStart < 1.0) return;
	float secs = (float)(now - g_shAccStart);
	g_shStatDraws = (int)(g_shAccDraws / secs);
	g_shStatMatched = (int)(g_shAccMatched / secs);
	g_shStatComposites = (int)(g_shAccComposites / secs);
	g_shStatHand = (int)(g_shAccHand / secs);
	g_shStatUi = (int)(g_shAccUi / secs);
	g_shStatUiSeen = (int)(g_shAccUiSeen / secs);
	// GATYO_PROBE: hay objetivos y dibujos de entidades pero ninguno coincide
	if (g_shAccDraws > 0 && g_shAccMatched == 0 && !g_shTargets.empty() && g_shProbeLogs < 8 && now > g_shProbeNext) {
		g_shProbeLogs++;
		g_shProbeNext = now + 4.0;
		__android_log_print(ANDROID_LOG_WARN, "Savage",
			"shaders: sin coincidencias (%d objetivos, %d dibujos) mejor %.2f T %.2f %.2f %.2f -> %.2f %.2f %.2f objetivo %.2f %.2f %.2f cam %.2f %.2f %.2f (hace %.1fs)",
			(int)g_shTargets.size(), g_shAccDraws, g_shProbeBest, g_shProbeT.x, g_shProbeT.y, g_shProbeT.z, g_shProbeW.x, g_shProbeW.y,
			g_shProbeW.z, g_shProbeTarget.x, g_shProbeTarget.y, g_shProbeTarget.z, g_shCam.x, g_shCam.y, g_shCam.z, now - g_shCamStamp);
	}
	g_shProbeBest = 1e9f;
	g_shAccDraws = g_shAccMatched = g_shAccComposites = g_shAccHand = g_shAccUi = g_shAccUiSeen = 0;
	g_shAccStart = now;
}

// Proyeccion del dibujo: 0 desconocida, 1 perspectiva, 2 ortografica (la
// interfaz). sx/sy = escala de la proyeccion (el FOV), solo con u_proj.
static int ShProjKind(GLint program, const ShProg& pi, float& sx, float& sy) {
	float m[16];
	if (pi.proj >= 0) glGetUniformfv(program, pi.proj, m);
	else if (pi.mvp >= 0) glGetUniformfv(program, pi.mvp, m);
	else return 0;
	sx = pi.proj >= 0 ? m[0] : 0.0f;
	sy = pi.proj >= 0 ? m[5] : 0.0f;
	bool ortho = fabsf(m[3]) < 1e-5f && fabsf(m[7]) < 1e-5f && fabsf(m[11]) < 1e-5f && fabsf(m[15] - 1.0f) < 1e-4f;
	return ortho ? 2 : 1;
}

// Diagnostico: todos los dibujos de un frame a logcat, en orden (lo pide el
// boton del panel o sale solo una vez a los 8 s de tener el modulo andando).
static std::atomic<bool> g_shDumpRequest{false};
static std::atomic<int> g_shDumpDoneLines{-1};
static int g_shDumpPhase = 0;  // 0 nada, 1 espera el proximo frame, 2 volcando
static int g_shDumpLines = 0;
static double g_shAutoDumpAt = -1.0;

void ShadersRequestDump() {
	g_shDumpRequest = true;
}

static void ShDumpDraw(GLint program, const ShProg* pi, unsigned mode, int count, int instancecount, const char* call) {
	if (g_shDumpLines >= 700) return;
	g_shDumpLines++;
	GLint fbo = 0;
	glGetIntegerv(GL_DRAW_FRAMEBUFFER_BINDING, &fbo);
	int depth = glIsEnabled(GL_DEPTH_TEST), blend = glIsEnabled(GL_BLEND);
	if (!pi) {
		__android_log_print(ANDROID_LOG_INFO, "Savage", "shaders: dump %d %s prog %d fbo %d n %d x%d depth %d blend %d", g_shDumpLines, call, program, fbo,
			count, instancecount, depth, blend);
		return;
	}
	static const char* kCls[] = {"OTRO", "MUNDO", "ACTOR", "ITEM"};
	char pos[80] = "sin posicion";
	if (pi->model >= 0) {
		float m[16];
		glGetUniformfv(program, pi->model, m);
		glm::vec3 T(m[12], m[13], m[14]);
		snprintf(pos, sizeof(pos), "T %.2f %.2f %.2f |%.2f|", T.x, T.y, T.z, glm::length(T - g_shViewPos));
	}
	float sx = 0.0f, sy = 0.0f;
	int pk = ShProjKind(program, *pi, sx, sy);
	__android_log_print(ANDROID_LOG_INFO, "Savage", "shaders: dump %d %s prog %d %s %s fbo %d modo %u n %d x%d %s proj %s %.3f %.3f depth %d blend %d", g_shDumpLines,
		call, program, kCls[pi->cls], pi->flags, fbo, mode, count, instancecount, pos, pk == 2 ? "orto" : pk == 1 ? "persp" : "-", sx, sy, depth, blend);
}

// Desde new_glDrawElementsInstanced (Chams.h), despues de WorldRenderOnDraw.
// true = el dibujo ya se hizo (el original y su copia en la mascara).
bool ShadersOnDraw(unsigned mode, int count, unsigned type, const void* indices, int instancecount) {
	if (g_shBusy) return false;
	if (!g_shWant.load(std::memory_order_relaxed)) {
		if (g_shSess.active) g_shSess.active = false;  // se apago con algo abierto: se descarta
		return false;
	}
	int tid = ShTid();
	g_shTid = tid;
	GLint program = 0;
	glGetIntegerv(GL_CURRENT_PROGRAM, &program);
	if (!program) return false;
	const ShProg& pi = ShProgramInfo(program);
	if (g_shDumpPhase == 2) ShDumpDraw(program, &pi, mode, count, instancecount, "elems");
	if (pi.cls == SH_OTHER) {
		if (g_shSess.active) ShComposite(SH_TRIG_UI);
		return false;
	}
	// Programas "de mundo" que igual interesan:
	//  - HUD sin posicion (HudOpacity, sin u_model): botones, joystick, hotbar;
	//  - modelos sin marcas de item (solo u_model, perspectiva, opacos, no
	//    terreno): asi dibuja el juego lo que se sostiene en la mano.
	bool hudOnly = pi.cls == SH_WORLD && pi.hud && pi.model < 0;
	bool plain = pi.cls == SH_WORLD && !pi.terrain && !pi.hud && pi.model >= 0 && pi.proj >= 0 && !pi.instanced();
	if (pi.cls == SH_WORLD && !hudOnly && !plain) return false;

	double now = GatyoNow();
	g_shLastDrawSeen = now;
	unsigned frame = g_shFrame.load();
	// una copia por frame (o cada 30 ms si eglSwapBuffers no llega a contar)
	if (frame != g_shTargetsFrame || now - g_shTargetsTime > 0.03) {
		g_shTargetsFrame = frame;
		g_shTargetsTime = now;
		std::lock_guard<std::mutex> lock(g_shMutex);
		if (now - g_shPubStamp < 0.5) g_shTargets = g_shPub;
		else g_shTargets.clear();
	}
	ShPublishStats(now);
	g_shAccDraws++;
	if (mode != GL_TRIANGLES || instancecount != 1) return false;

	// la interfaz va con proyeccion ortografica; la mano en primera persona
	// pegada a la camara (o con un FOV propio, si el juego le pone otro)
	float psx = 0.0f, psy = 0.0f;
	int projKind = ShProjKind(program, pi, psx, psy);
	bool ortho = projKind == 2;
	if (hudOnly && !ortho) return false;
	if (plain && (projKind != 1 || glIsEnabled(GL_BLEND))) return false;  // nubes, selecciones y brillos son transparentes

	bool item = pi.cls == SH_ITEM || plain;
	glm::vec3 T(0.0f);
	float bestD = 1e9f;
	int kind = 0;
	int hitTarget = -1;  // objetivo del dibujo (para su caja en pantalla)
	if (ortho) {
		// interfaz: no hace falta la camara ni la posicion
		g_shAccUiSeen++;
		static int uiLogs = 0;
		if (uiLogs < 4) {
			uiLogs++;
			__android_log_print(ANDROID_LOG_INFO, "Savage", "shaders: interfaz (programa %d %s, opcion %s)", program, pi.flags, shdUi ? "encendida" : "APAGADA");
		}
		if (g_shSess.active && g_shSess.kind == 0) ShComposite(SH_TRIG_HAND);
		if (!shdUi) return false;
		kind = 1;  // mano e interfaz van en la misma capa (una sola composicion)
		g_shAccUi++;
	} else {
		// sin el origen del terreno en el ultimo segundo no se puede ubicar nada
		bool camOk = now - g_shCamStamp < 1.0;
		g_shNoCam = !camOk;
		if (!camOk) return false;
		if (pi.instanced()) {
			if (!ShInstanceOrigin(pi, T)) return false;
		} else {
			float model[16];
			glGetUniformfv(program, pi.model, model);
			T = glm::vec3(model[12], model[13], model[14]);
		}
		if (!std::isfinite(T.x) || !std::isfinite(T.y) || !std::isfinite(T.z)) return false;
		float fromCam = glm::length(T - g_shViewPos);
		bool handView = projKind == 1 && pi.proj >= 0 && g_shWorldSy != 0.0f && fabsf(psy / g_shWorldSy - 1.0f) > 0.04f && fromCam < 3.0f;
		int hit = (g_shTargets.empty() || handView) ? -1 : ShMatch(T, item, bestD);
		hitTarget = hit;
		// GATYO_PROBE: dibujos cerca de un objetivo que no entraron (para ver que falta)
		if (hit < 0 && bestD < 3.0f) {
			static int missLogs = 0;
			if (missLogs < 12) {
				missLogs++;
				__android_log_print(ANDROID_LOG_INFO, "Savage", "shaders: cerca pero afuera: %.2f bloques (%s%s, programa %d %s)", bestD,
					item ? "item" : "actor", pi.instanced() ? ", instanciado" : "", program, pi.flags);
			}
		}
		if (hit < 0) {
			// la mano en primera persona: lo del mundo se compone antes, asi queda encima
			if (!handView && fromCam >= kShHandReach) return false;
			// un modelo sin marcas justo en el origen es una malla del mundo con
			// matriz identidad, no algo en la mano (el item medido estaba a 1.07)
			if (plain && fromCam < 0.3f) return false;
			// GATYO_PROBE: que llega pegado a la camara (para ajustar kShHandReach)
			static int nearLogs = 0;
			if (nearLogs < 8) {
				nearLogs++;
				__android_log_print(ANDROID_LOG_INFO, "Savage", "shaders: mano: %.2f bloques (%s%s, programa %d %s, FOV %.3f/%.3f)", fromCam,
					plain ? "modelo" : item ? "item" : "actor", pi.instanced() ? ", instanciado" : "", program, pi.flags, psy, g_shWorldSy);
			}
			if (g_shSess.active && g_shSess.kind == 0) ShComposite(SH_TRIG_HAND);
			if (!shdHands) return false;
			kind = 1;
			g_shAccHand++;
		}
	}
	GLboolean colorMask[4];
	glGetBooleanv(GL_COLOR_WRITEMASK, colorMask);
	if (!colorMask[0] && !colorMask[1] && !colorMask[2]) return false;  // prepase de profundidad

	GLint fbo = 0, vp[4] = {0, 0, 0, 0};
	glGetIntegerv(GL_DRAW_FRAMEBUFFER_BINDING, &fbo);
	glGetIntegerv(GL_VIEWPORT, vp);
	ShSession& s = g_shSess;
	if (s.active && (s.kind != kind || s.fbo != fbo || memcmp(s.vp, vp, sizeof(vp)) != 0 || s.frame != frame)) ShComposite(SH_TRIG_SWITCH);

	// primero el dibujo del juego, tal cual
	old_glDrawElementsInstanced(mode, count, type, indices, instancecount);
	g_shBusy = true;
	bool ready = ShEnsureProgram() && ShEnsureMask(vp[0] + vp[2], vp[1] + vp[3]);
	if (ready) {
		bool start = !s.active;
		if (start) {
			s.active = true;
			s.kind = kind;
			s.fbo = fbo;
			memcpy(s.vp, vp, sizeof(vp));
			s.frame = frame;
			s.draws = 0;
			s.full = kind == 1;
			s.occluded = false;
			s.nBoxes = 0;
			s.rectSet = false;
		}
		ShMaskDraw(s, start, mode, count, type, indices, instancecount);
		ShGrowRect(s, program, pi, T, item, hitTarget);
		s.draws++;
		g_shAccMatched++;
		static bool logged = false;
		if (!logged) {
			logged = true;
			__android_log_print(ANDROID_LOG_INFO, "Savage", "shaders: primer dibujo marcado: T %.2f %.2f %.2f distancia %.2f fbo %d vp %dx%d %s",
				T.x, T.y, T.z, bestD, fbo, vp[2], vp[3], item ? "item" : "actor");
		}
		// GATYO_PROBE: los primeros items y dibujos instanciados que entran
		static int itemLogs = 0;
		if ((item || pi.instanced()) && itemLogs < 6) {
			itemLogs++;
			__android_log_print(ANDROID_LOG_INFO, "Savage", "shaders: marcado %s%s a %.2f bloques del objetivo (programa %d)%s", item ? "item" : "actor",
				pi.instanced() ? " instanciado" : "", bestD, program, kind ? " [mano]" : "");
		}
	}
	g_shBusy = false;
	return true;
}

// Desde el hook de glDrawArraysInstanced: la UI sin indices tambien cierra la mascara.
static void ShadersOnDrawArrays(GLenum mode, GLsizei count, GLsizei instancecount) {
	if (ShTid() != g_shTid.load(std::memory_order_relaxed) || g_shBusy) return;
	if (!g_shSess.active && g_shDumpPhase != 2) return;
	GLint program = 0;
	glGetIntegerv(GL_CURRENT_PROGRAM, &program);
	if (!program) return;
	const ShProg& pi = ShProgramInfo(program);
	if (g_shDumpPhase == 2) ShDumpDraw(program, &pi, mode, count, instancecount, "arrays");
	if (g_shSess.active && pi.cls == SH_OTHER) ShComposite(SH_TRIG_UI);
}

static void new_glBindFramebuffer(GLenum target, GLuint framebuffer) {
	if (ShTid() == g_shTid.load(std::memory_order_relaxed) && g_shSess.active && !g_shBusy &&
		(target == GL_FRAMEBUFFER || target == GL_DRAW_FRAMEBUFFER) && (GLint)framebuffer != g_shSess.fbo) {
		ShComposite(SH_TRIG_FBO);
	}
	old_glBindFramebuffer(target, framebuffer);
}

void (*old_glDrawArraysInstanced)(GLenum, GLint, GLsizei, GLsizei) = nullptr;
static void new_glDrawArraysInstanced(GLenum mode, GLint first, GLsizei count, GLsizei instancecount) {
	if (!panic) ShadersOnDrawArrays(mode, count, instancecount);
	old_glDrawArraysInstanced(mode, first, count, instancecount);
}

// Desde new_eglSwapBuffers (worldrender_gatyo.h).
void ShadersOnSwap(EGLDisplay display, EGLSurface surface) {
	if (ShTid() != g_shTid.load()) return;
	if (g_shSess.active) {
		GLint draw = 0;
		glGetIntegerv(GL_DRAW_FRAMEBUFFER_BINDING, &draw);
		if (draw == g_shSess.fbo) {
			ShComposite(SH_TRIG_SWAP);
		} else {
			// el mundo ya se copio a la ventana: se compone encima, estirado
			EGLint w = 0, h = 0;
			eglQuerySurface(display, surface, EGL_WIDTH, &w);
			eglQuerySurface(display, surface, EGL_HEIGHT, &h);
			if (draw == 0 && w > 0 && h > 0) ShComposite(SH_TRIG_SWAP, w, h);
			else g_shSess.active = false;
		}
	}
	// diagnostico: el pedido arranca en el frame siguiente y dura uno entero
	double now = GatyoNow();
	if (g_shWant.load() && now - g_shCamStamp < 1.0) {
		if (g_shAutoDumpAt < 0.0) g_shAutoDumpAt = now + 8.0;
		else if (g_shAutoDumpAt > 0.0 && now > g_shAutoDumpAt) {
			g_shAutoDumpAt = 0.0;  // una sola vez
			g_shDumpRequest = true;
		}
	}
	if (g_shDumpPhase == 2) {
		g_shDumpPhase = 0;
		g_shDumpDoneLines = g_shDumpLines;
		__android_log_print(ANDROID_LOG_INFO, "Savage", "shaders: dump fin (%d dibujos)", g_shDumpLines);
	} else if (g_shDumpPhase == 1) {
		g_shDumpPhase = 2;
		g_shDumpLines = 0;
		__android_log_print(ANDROID_LOG_INFO, "Savage", "shaders: dump inicio (camara %.2f %.2f %.2f, FOV del mundo %.3f %.3f)", g_shCam.x, g_shCam.y, g_shCam.z,
			g_shWorldSx, g_shWorldSy);
	}
	if (g_shDumpPhase == 0 && g_shDumpRequest.exchange(false)) g_shDumpPhase = 1;
	g_shFrame++;
}

// Instalado desde hack_thread (main.cpp), despues de RenderHook.
void ShadersInstall() {
	void* bind = dlsym(handle, OBFUSCATE("glBindFramebuffer"));
	if (!bind) bind = dlsym(RTLD_DEFAULT, "glBindFramebuffer");
	bool bindOk = bind && DobbyHook(bind, (void*)new_glBindFramebuffer, (void**)&old_glBindFramebuffer) == 0 && old_glBindFramebuffer;
	void* arrays = dlsym(handle, OBFUSCATE("glDrawArraysInstanced"));
	if (!arrays) arrays = dlsym(RTLD_DEFAULT, "glDrawArraysInstanced");
	bool arraysOk = arrays && DobbyHook(arrays, (void*)new_glDrawArraysInstanced, (void**)&old_glDrawArraysInstanced) == 0 && old_glDrawArraysInstanced;
	// sin el hook de glBindFramebuffer las llamadas propias van directo (y el
	// cambio de framebuffer no compone: quedan la UI y el fin de frame)
	if (!bindOk) old_glBindFramebuffer = nullptr;
	if (!arraysOk) old_glDrawArraysInstanced = nullptr;
	// copias de los buffers de instancias (posicion de los dibujos instanciados)
	void* sub = dlsym(handle, OBFUSCATE("glBufferSubData"));
	if (!sub) sub = dlsym(RTLD_DEFAULT, "glBufferSubData");
	bool subOk = sub && DobbyHook(sub, (void*)new_glBufferSubData, (void**)&old_glBufferSubData) == 0 && old_glBufferSubData;
	void* data = dlsym(handle, OBFUSCATE("glBufferData"));
	if (!data) data = dlsym(RTLD_DEFAULT, "glBufferData");
	bool dataOk = data && DobbyHook(data, (void*)new_glBufferData, (void**)&old_glBufferData) == 0 && old_glBufferData;
	__android_log_print(ANDROID_LOG_INFO, "Savage", "shaders: hooks glBindFramebuffer %s, glDrawArraysInstanced %s, glBufferSubData %s, glBufferData %s",
		bindOk ? "ok" : "FALLO", arraysOk ? "ok" : "FALLO", subOk ? "ok" : "FALLO", dataOk ? "ok" : "FALLO");
}

// ---------------------------------------------------------------------------
// Linea de estado (hilo de ImGui)
// ---------------------------------------------------------------------------
static std::string ShadersStatus() {
	bool en = uiLang == 1;
	if (g_shCompileFailed.load()) return en ? "The shader didn't compile in the game's GL context (see logcat Savage)." :
											  "El shader no compiló en el contexto GL del juego (mira logcat Savage).";
	if (!g_visuals.inWorld) return en ? "Waiting for a world." : "Esperando un mundo.";
	double now = GatyoNow();
	if (now - g_shLastDrawSeen.load() > 2.0) return en ? "No entity draws from the game yet." : "Todavía no llegan dibujos de entidades del juego.";
	if (g_shNoCam.load()) return en ? "Waiting for the terrain to locate the camera." : "Esperando el terreno para ubicar la cámara.";
	char buf[256];
	int trig = g_shLastTrigger.load();
	const char* where = trig == SH_TRIG_UI ? (en ? "before the UI" : "antes de la UI") :
						trig == SH_TRIG_HAND ? (en ? "before the hand" : "antes de la mano") :
						trig == SH_TRIG_FBO ? (en ? "on framebuffer change" : "al cambiar de framebuffer") :
						trig == SH_TRIG_SWITCH ? (en ? "on pass change" : "al cambiar de pase") :
						trig == SH_TRIG_SWAP ? (en ? "at frame end (may cover the HUD)" : "al final del frame (puede tapar el HUD)") : "-";
	snprintf(buf, sizeof(buf), en ? "Targets %d · marked draws %d/s · hands %d/s · interface %d/s · composites %d/s (%s)" :
									"Objetivos %d · dibujos marcados %d/s · manos %d/s · interfaz %d/s · capas %d/s (%s)",
		g_shPubCount.load(), g_shStatMatched.load(), g_shStatHand.load(), g_shStatUi.load(), g_shStatComposites.load(), where);
	std::string out = buf;
	if (g_shPubCount.load() > 0 && g_shStatMatched.load() == 0)
		out += en ? "\nNo draw matches a target (logcat: \"shaders: sin coincidencias\")." : "\nNingún dibujo coincide con un objetivo (logcat: \"shaders: sin coincidencias\").";
	if (!shdUi && g_shStatUiSeen.load() > 0)
		out += en ? "\nThe interface is detected but the Interface option is off." : "\nLa interfaz se detecta, pero la opción Interfaz está apagada.";
	if (g_shDumpDoneLines.load() >= 0) {
		char d[96];
		snprintf(d, sizeof(d), en ? "\nFrame diagnosis saved to logcat (%d draws)." : "\nDiagnóstico del frame guardado en logcat (%d dibujos).",
			g_shDumpDoneLines.load());
		out += d;
	}
	if (g_shLegacy.load())
		out += en ? "\nThis GPU didn't accept the styled shader: basic outline and fills only (logcat: \"shaders: compilacion\")." :
					"\nEste GPU no aceptó el shader con estilos: solo contorno sólido y rellenos básicos (logcat: \"shaders: compilacion\").";
	if (!shdWalls && g_shOccFailed.load())
		out += en ? "\nThe game's depth can't be shared here: it still shows through walls." :
					"\nNo se puede usar la profundidad del juego: se sigue viendo a través de paredes.";
	return out;
}
