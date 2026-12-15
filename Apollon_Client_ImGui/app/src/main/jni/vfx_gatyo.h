#pragma once
// Efectos visuales (pestaña Efectos de Visuales):
//
//   GlintColor       el brillo de los encantamientos con el color de la paleta,
//                    en arcoiris o con un color fijo.
//   TargetRing       un anillo animado alrededor del jugador con el que peleas
//                    (halo que sube y baja, orbita de luces o circulo en el piso).
//   GroundRings      anillos que se abren en el suelo al saltar, al caer y al
//                    golpear.
//   OffscreenArrows  flechas alrededor de la mira hacia los jugadores que no
//                    estan en pantalla.
//
// Brillo: todos los shaders de glint del juego (Entity, ActorGlint,
// ItemInHand*Glint y UIGlint en assets/renderer/materials) suman
// (GlintColor * textura)^2 al color. Antes de cada dibujo (Chams.h) se
// reescribe el uniform GlintColor del programa actual, como hace Ambience con
// los del cielo (AmPatchIn). El color sale de la paleta, que usa el reloj de
// ImGui, asi que se calcula una vez por frame en el hilo de ImGui y el render
// del juego lo lee empaquetado. Para que brille igual que el vanilla, el color
// nuevo se pasa por la raiz cuadrada (el shader lo eleva al cuadrado) y se
// escala por el canal mas fuerte del original. Un GlintColor en cero (item sin
// encantar) no se toca. El programa de la UI es el unico sin TileLightColor.
//
// Anillos y flechas: mismo contrato de hilos que visuals_gatyo.h. El juego
// arma los datos en NormalTick (VfxOnNormalTick) y los publica con g_vfxMutex;
// el overlay dibuja desde la copia, sin tocar punteros del juego. La posicion
// del objetivo se lee ademas en cada frame del juego (VfxOnFrame, desde
// setupFog), como las Nametags, para que el anillo no quede un tick atras del
// cuerpo. Las lineas son cintas con el borde desvanecido (VfxRibbon): sin
// solapes en las uniones, asi el brillo no hace cuentas en cada segmento.
//
// Profundidad: los anillos se arman como una malla en pixeles de pantalla con
// la profundidad de cada vertice (VfxMesh). Con "Profundidad" la dibuja el
// pase del mundo del juego (VfxDrawWorld, desde WrFlushChams, despues del
// terreno opaco): los bloques la tapan y las partes solidas escriben
// profundidad, asi un jugador que el juego dibuja despues queda detras de lo
// que el anillo tiene adelante y tapa lo que tiene atras. Sin ese pase (o con
// la opcion apagada) el overlay dibuja la misma malla encima de todo. Las
// flechas son del HUD y siguen en el overlay.

#include <unordered_map>
#include <unordered_set>

// ---------------------------------------------------------------------------
// Ajustes
// ---------------------------------------------------------------------------
int glintMode = 0;  // 0 paleta, 1 arcoiris, 2 color fijo
float glintTint[4] = {1.0f, 0.3f, 0.55f, 1.0f};
float glintSpeed = 1.0f;
float glintIntensity = 1.0f;
bool glintUi = true;

int trStyle = 0;      // 0 halo, 1 orbita, 2 suelo
int trColorMode = 0;  // 0 paleta, 1 vida, 2 color fijo
float trColor[4] = {0.66f, 0.33f, 0.97f, 1.0f};
float trSpeed = 1.0f, trSize = 1.0f, trThickness = 1.5f, trRange = 8.0f;
bool trGlow = true, trHitFlash = true, trOnlyFighting = true, trDepth = true;

int grStyle = 0;      // 0 anillo, 1 onda doble, 2 disco
int grColorMode = 0;  // 0 paleta, 1 arcoiris, 2 color fijo
float grColor[4] = {0.49f, 0.83f, 0.99f, 1.0f};
float grRadius = 1.2f, grDuration = 0.8f, grThickness = 2.0f;
bool grJump = true, grLand = true, grHit = true, grOthers = false, grDepth = true;

int arStyle = 0;      // 0 flecha, 1 chevron, 2 punto
int arColorMode = 0;  // 0 vida, 1 distancia, 2 paleta, 3 color fijo
float arColor[4] = {1.0f, 1.0f, 1.0f, 1.0f};
float arRadius = 150.0f, arSize = 1.0f, arRange = 96.0f;
bool arOnlyOffscreen = true, arFriends = true, arDistance = true;

static bool GlShowFixed() { return glintMode == 2; }
static bool GlShowSpeed() { return glintMode == 1; }
static bool TrShowFixed() { return trColorMode == 2; }
static bool TrShowRange() { return !trOnlyFighting; }
static bool GrShowFixed() { return grColorMode == 2; }
static bool ArShowFixed() { return arColorMode == 3; }

static const MsItem kGlintItems[] = {
	MsEnum("glintMode", &glintMode, "Paleta|Palette;Arcoíris|Rainbow;Color fijo|Fixed color", "Color|Color",
		"Paleta usa el color de la paleta compartida, con su flow o su RGB.|Palette uses the shared palette color, with its flow or RGB."),
	MsColor("glintTint", glintTint, "Color del brillo|Glint color", GlShowFixed),
	MsFloat("glintSpeed", &glintSpeed, 0.1f, 4.0f, "%.1f", "Velocidad|Speed",
		"1 = una vuelta del arcoíris cada 4 segundos.|1 = one rainbow cycle every 4 seconds.", GlShowSpeed),
	MsFloat("glintIntensity", &glintIntensity, 0.2f, 3.0f, "%.2f", "Intensidad|Intensity",
		"1 = tan fuerte como el brillo normal.|1 = as strong as the normal glint."),
	MsBool("glintUi", &glintUi, "También en el inventario|Also in the inventory",
		"Cambia también el brillo de los items de la hotbar y los menús.|Also changes the glint of items in the hotbar and menus."),
};

static const MsItem kTargetRingItems[] = {
	MsEnum("trStyle", &trStyle, "Halo;Órbita|Orbit;Suelo|Ground", "Estilo|Style",
		"Halo: un anillo sube y baja por el cuerpo con una estela. Órbita: tres luces giran alrededor. Suelo: un círculo que gira a sus pies.|Halo: a ring slides up and down the body with a trail. Orbit: three lights circle around. Ground: a spinning circle at their feet."),
	MsEnum("trColorMode", &trColorMode, "Paleta|Palette;Vida|Health;Color fijo|Fixed color", "Color|Color"),
	MsColor("trColor", trColor, "Color del anillo|Ring color", TrShowFixed),
	MsFloat("trSpeed", &trSpeed, 0.2f, 3.0f, "%.1f", "Velocidad|Speed"),
	MsFloat("trSize", &trSize, 0.5f, 2.0f, "%.2f", "Tamaño|Size"),
	MsFloat("trThickness", &trThickness, 0.5f, 5.0f, "%.1f", "Grosor|Thickness"),
	MsBool("trGlow", &trGlow, "Brillo|Glow", "Un halo suave alrededor de las líneas.|A soft halo around the lines."),
	MsBool("trHitFlash", &trHitFlash, "Destello al golpear|Flash on hit",
		"Se pone rojo y se agranda un poco cuando el objetivo recibe daño.|Turns red and grows a little when the target takes damage."),
	MsBool("trOnlyFighting", &trOnlyFighting, "Solo al pelear|Only while fighting",
		"Solo marca al jugador que golpeaste en los últimos 6 segundos, también con las auras.|Only marks the player you hit in the last 6 seconds, auras included."),
	MsFloat("trRange", &trRange, 3.0f, 30.0f, "%.0f", "Alcance|Range",
		"Si no estás peleando, marca al rival más cercano dentro de esta distancia.|When you're not fighting, marks the closest rival within this distance.", TrShowRange),
	MsBool("trDepth", &trDepth, "Profundidad|Depth",
		"Los bloques y el jugador lo tapan: la parte de atrás queda detrás del cuerpo. Apagado se dibuja siempre encima.|Blocks and the player hide it: the back part goes behind the body. When off it's always drawn on top."),
};

static const MsItem kGroundRingItems[] = {
	MsEnum("grStyle", &grStyle, "Anillo|Ring;Onda doble|Double wave;Disco|Disc", "Estilo|Style"),
	MsEnum("grColorMode", &grColorMode, "Paleta|Palette;Arcoíris|Rainbow;Color fijo|Fixed color", "Color|Color"),
	MsColor("grColor", grColor, "Color de los anillos|Ring color", GrShowFixed),
	MsFloat("grRadius", &grRadius, 0.4f, 3.0f, "%.1f", "Radio|Radius"),
	MsFloat("grDuration", &grDuration, 0.3f, 2.0f, "%.1f", "Duración|Duration"),
	MsFloat("grThickness", &grThickness, 0.5f, 5.0f, "%.1f", "Grosor|Thickness"),
	MsBool("grJump", &grJump, "Al saltar|On jump"),
	MsBool("grLand", &grLand, "Al caer|On landing",
		"Solo después de estar al menos 6 ticks en el aire.|Only after at least 6 ticks in the air."),
	MsBool("grHit", &grHit, "Al golpear|On hit", "Un anillo a los pies del jugador que golpeas.|A ring at the feet of the player you hit."),
	MsBool("grOthers", &grOthers, "Saltos de otros|Others' jumps", "También cuando saltan los jugadores cercanos.|Also when nearby players jump."),
	MsBool("grDepth", &grDepth, "Profundidad|Depth",
		"Los bloques y los jugadores los tapan. Apagado se dibujan siempre encima.|Blocks and players hide them. When off they're always drawn on top."),
};

static const MsItem kArrowItems[] = {
	MsEnum("arStyle", &arStyle, "Flecha|Arrow;Chevrón|Chevron;Punto|Dot", "Estilo|Style"),
	MsEnum("arColorMode", &arColorMode, "Vida|Health;Distancia|Distance;Paleta|Palette;Color fijo|Fixed color", "Color|Color",
		"Distancia: rojo cerca, verde lejos. Los amigos van siempre con su color.|Distance: red when close, green when far. Friends always use their color."),
	MsColor("arColor", arColor, "Color de las flechas|Arrow color", ArShowFixed),
	MsFloat("arRadius", &arRadius, 40.0f, 400.0f, "%.0f", "Separación de la mira|Distance from crosshair"),
	MsFloat("arSize", &arSize, 0.5f, 3.0f, "%.2f", "Tamaño|Size"),
	MsFloat("arRange", &arRange, 10.0f, 256.0f, "%.0f", "Alcance|Range",
		"Los jugadores más lejos que esto no tienen flecha.|Players farther than this get no arrow."),
	MsBool("arOnlyOffscreen", &arOnlyOffscreen, "Solo fuera de pantalla|Only off-screen",
		"Apagado, también tienen flecha los jugadores que estás viendo.|When off, players you can see also get an arrow."),
	MsBool("arFriends", &arFriends, "Amigos|Friends", "Muestra también a tus amigos, con su color.|Also shows your friends, in their color."),
	MsBool("arDistance", &arDistance, "Mostrar distancia|Show distance"),
};

MS_REGISTER(glintColor, kGlintItems);
MS_REGISTER(targetRing, kTargetRingItems);
MS_REGISTER(groundRings, kGroundRingItems);
MS_REGISTER(offscreenArrows, kArrowItems);

// ---------------------------------------------------------------------------
// GlintColor (render del juego, antes de cada dibujo)
// ---------------------------------------------------------------------------
static std::atomic<uint32_t> g_glPacked{0xFFFFFFFFu};  // color del frame en RGBA8 (lo escribe ImGui)
static std::atomic<bool> g_glWant{false};

struct GlProgram {
	GLint glint = -1;
	bool ui = false;
};
static thread_local std::unordered_map<GLint, GlProgram> g_glPrograms;
static thread_local std::unordered_map<uint64_t, AmCached> g_glCache;
static thread_local EGLContext g_glContext = EGL_NO_CONTEXT;
static thread_local bool g_glWasOn = false;
static thread_local double g_glRestoreUntil = 0.0;

// Al apagarse sigue un par de segundos devolviendo los valores originales y
// despues no toca nada.
void GlintOnDraw() {
	bool want = g_glWant.load(std::memory_order_relaxed);
	if (!want) {
		if (g_glWasOn) {
			g_glWasOn = false;
			g_glRestoreUntil = GatyoNow() + 2.0;
		}
		if (g_glCache.empty()) return;
		if (GatyoNow() > g_glRestoreUntil) {
			g_glCache.clear();
			return;
		}
	}
	g_glWasOn = want;
	EGLContext ctx = eglGetCurrentContext();
	if (ctx == EGL_NO_CONTEXT) return;
	if (ctx != g_glContext) {
		g_glContext = ctx;
		g_glPrograms.clear();
		g_glCache.clear();
	}
	GLint program = 0;
	glGetIntegerv(GL_CURRENT_PROGRAM, &program);
	if (!program) return;
	auto it = g_glPrograms.find(program);
	if (it == g_glPrograms.end()) {
		GlProgram p;
		p.glint = glGetUniformLocation(program, "GlintColor");
		if (p.glint >= 0) p.ui = glGetUniformLocation(program, "TileLightColor") < 0;
		if (g_glPrograms.size() > 512) g_glPrograms.clear();
		it = g_glPrograms.emplace(program, p).first;
	}
	const GlProgram& p = it->second;
	if (p.glint < 0) return;
	bool apply = want && (glintUi || !p.ui);
	ImVec4 col = ImGui::ColorConvertU32ToFloat4(g_glPacked.load(std::memory_order_relaxed));
	float gain = sqrtf(ImClamp(glintIntensity, 0.0f, 4.0f));
	AmPatchIn(g_glCache, program, p.glint, [&](float* c) {
		if (!apply) return false;
		float peak = ImMax(c[0], ImMax(c[1], c[2]));
		if (peak < 1e-3f) return false;  // sin encantar
		float k = peak * gain;
		c[0] = sqrtf(col.x) * k;
		c[1] = sqrtf(col.y) * k;
		c[2] = sqrtf(col.z) * k;
		return true;
	});
}

// ---------------------------------------------------------------------------
// Paleta para el render del juego
// ---------------------------------------------------------------------------
// GatyoVisualColor usa el reloj y el frame de ImGui: solo sirve en su hilo. El
// hilo de ImGui copia lo que hace falta una vez por frame y el pase del mundo
// colorea con la copia (los mismos colores que el overlay).
struct VfxPalette {
	int mode = 0;
	ImVec4 accent = ImVec4(1, 1, 1, 1), flowA = ImVec4(1, 1, 1, 1), flowB = ImVec4(1, 1, 1, 1);
	float anim = 0.0f, speed = 1.0f, length = 260.0f;
};
static std::mutex g_vfxPalMutex;
static VfxPalette g_vfxPal;  // con g_vfxPalMutex

// Solo hilo de ImGui.
static VfxPalette VfxPaletteNow() {
	VfxPalette p;
	p.mode = visualColorMode;
	p.accent = GatyoRgb(uiAccent);
	p.flowA = GatyoRgb(flowColorA);
	p.flowB = GatyoRgb(flowColorB);
	p.anim = GatyoAnimTime();
	p.speed = flowSpeed;
	p.length = GatyoFlowLength();
	return p;
}

// Lo mismo que GatyoVisualColor (GatyoFlowAt / GatyoRainbowAt), con la copia.
static ImVec4 VfxPaletteAt(const VfxPalette& p, ImVec2 pos) {
	if (p.mode == 1) {
		float t = fmodf((pos.x + pos.y * 0.35f) / p.length + p.anim * p.speed * 0.35f, 2.0f);
		if (t < 0.0f) t += 2.0f;
		if (t > 1.0f) t = 2.0f - t;
		t = t * t * (3.0f - 2.0f * t);
		return GatyoMix(p.flowA, p.flowB, t);
	}
	if (p.mode == 2) {
		float hue = fmodf(p.anim * 0.12f * p.speed + (pos.x + pos.y * 0.35f) / (p.length * 4.0f), 1.0f);
		if (hue < 0.0f) hue += 1.0f;
		ImVec4 c(0, 0, 0, 1);
		ImGui::ColorConvertHSVtoRGB(hue, 0.62f, 1.0f, c.x, c.y, c.z);
		return c;
	}
	return p.accent;
}

// Hilo de ImGui, una vez por frame (tambien con un menu del juego abierto: el
// brillo de la UI se ve en el inventario).
void VfxOnOverlayFrame() {
	{
		VfxPalette pal = VfxPaletteNow();
		std::lock_guard<std::mutex> lock(g_vfxPalMutex);
		g_vfxPal = pal;
	}
	bool on = glintColor && !panic;
	if (on) {
		ImVec4 c;
		switch (glintMode) {
			case 1: {
				float hue = fmodf((float)ImGui::GetTime() * glintSpeed * 0.25f, 1.0f);
				c = ImVec4(0, 0, 0, 1);
				ImGui::ColorConvertHSVtoRGB(hue, 0.75f, 1.0f, c.x, c.y, c.z);
				break;
			}
			case 2: c = ImVec4(glintTint[0], glintTint[1], glintTint[2], 1.0f); break;
			default: c = GatyoVisualColor(ImVec2(screenWidth * 0.5f, screenHeight * 0.5f)); break;
		}
		c.w = 1.0f;
		g_glPacked.store(ImGui::ColorConvertFloat4ToU32(c), std::memory_order_relaxed);
	}
	g_glWant.store(on, std::memory_order_relaxed);
}

// ---------------------------------------------------------------------------
// Datos del juego (NormalTick) para los anillos
// ---------------------------------------------------------------------------
enum VfxRingKind { VFX_RING_JUMP, VFX_RING_LAND, VFX_RING_HIT };
static const int kVfxMaxRings = 24;
static const double kVfxRingMaxLife = 2.5;  // mas que la duracion maxima (2 s) y la segunda onda
static const float kVfxEyeHeight = 1.62f;

struct VfxRing {
	glm::vec3 feet;
	double start;
	int kind;
};

struct VfxTarget {
	bool valid = false;
	uintptr_t actor = 0;  // 0: sin actor (jugador falso virtual); nunca se desreferencia en el overlay
	std::string name;
	glm::vec3 eye = glm::vec3(0.0f), prevEye = glm::vec3(0.0f);
	float width = 0.6f, height = 1.8f;
	int health = 20, hurtTime = 0;
};

// Posicion del objetivo en un frame del juego (setupFog) con la camara de ese
// frame. Se guardan los ultimos: el pase del mundo usa el de su camara.
struct VfxFrameRec {
	uintptr_t actor = 0;
	glm::vec3 eye = glm::vec3(0.0f), cam = glm::vec3(0.0f);
	double stamp = -100.0;
};
static const int kVfxFrameRecs = 4;

static std::mutex g_vfxMutex;
static VfxTarget g_vfxTarget;  // con g_vfxMutex
static double g_vfxTargetStamp = 0.0;
static std::vector<VfxRing> g_vfxRings;
static VfxFrameRec g_vfxFrames[kVfxFrameRecs];  // con g_vfxMutex
static int g_vfxFrameNext = 0;

// Hasta cuando hay algo para dibujar (anillos vivos u objetivo mas su fundido)
// y desde cuando: sin nada, el pase del mundo no toca el estado GL.
static std::atomic<double> g_vfxBusyUntil{0.0};
static std::atomic<double> g_vfxBusyFrom{0.0};

static void VfxMarkBusy(double now, double until) {
	double cur = g_vfxBusyUntil.load();
	if (cur < now) g_vfxBusyFrom = now;
	while (until > cur && !g_vfxBusyUntil.compare_exchange_weak(cur, until)) {}
}

// Solo hilo del juego.
static bool g_vfxWasGround = true;
static int g_vfxAirTicks = 0;
static bool g_vfxHasFeet = false;
static glm::vec3 g_vfxLastFeet(0.0f);
static double g_vfxLastHitRing = -100.0;
static std::unordered_map<std::string, glm::vec2> g_vfxOthersY;  // x: altura del tick anterior, y: lo que subio
static std::string g_vfxTargetName;
static glm::vec3 g_vfxTargetEye(0.0f);

static void VfxPushRing(glm::vec3 feet, int kind) {
	if (!groundRings || panic) return;
	double now = GatyoNow();
	std::lock_guard<std::mutex> lock(g_vfxMutex);
	g_vfxRings.erase(std::remove_if(g_vfxRings.begin(), g_vfxRings.end(), [now](const VfxRing& r) {
		return now - r.start >= kVfxRingMaxLife;
	}), g_vfxRings.end());
	if ((int)g_vfxRings.size() >= kVfxMaxRings) g_vfxRings.erase(g_vfxRings.begin());
	g_vfxRings.push_back({feet, now, kind});
	VfxMarkBusy(now, now + kVfxRingMaxLife);
}

void VfxReset() {
	g_vfxWasGround = true;
	g_vfxAirTicks = 0;
	g_vfxHasFeet = false;
	g_vfxOthersY.clear();
	g_vfxTargetName.clear();
	std::lock_guard<std::mutex> lock(g_vfxMutex);
	g_vfxTarget = VfxTarget();
	g_vfxRings.clear();
	for (VfxFrameRec& r : g_vfxFrames) r = VfxFrameRec();
}

// Golpe del jugador local (GameMode::attack en visuals_gatyo.h, sin cristales).
void VfxOnAttack(Actor* target) {
	if (!groundRings || !grHit || panic || !target || target == (Actor*)localPlayer) return;
	if (target->getEntityTypeId() != kCharmsTypePlayer) return;
	vec3_t* pos = target->getPosition();
	if (!pos) return;
	// las auras y el toque pueden llamar a attack dos veces por golpe
	double now = GatyoNow();
	if (now - g_vfxLastHitRing < 0.15) return;
	g_vfxLastHitRing = now;
	VfxPushRing(glm::vec3(pos->x, pos->y - kVfxEyeHeight, pos->z), VFX_RING_HIT);
}

// Golpe al jugador falso virtual (no pasa por GameMode::attack).
void VfxOnFakeHit(const vec3_t& feet) {
	if (!groundRings || !grHit || panic) return;
	double now = GatyoNow();
	if (now - g_vfxLastHitRing < 0.15) return;
	g_vfxLastHitRing = now;
	VfxPushRing(glm::vec3(feet.x, feet.y, feet.z), VFX_RING_HIT);
}

// Desde NormalTick, despues de VisualsOnNormalTick (que resuelve el nombre del
// ultimo golpeado) y con nearPlayerList ya armada.
void VfxOnNormalTick(LocalPlayer* lp, BlockSource* region, const std::vector<Player*>& players) {
	if (!lp || panic) return;
	vec3_t* pos = lp->getPosition();
	if (!pos) return;
	glm::vec3 feet(pos->x, pos->y - kVfxEyeHeight, pos->z);
	double now = GatyoNow();

	if (groundRings) {
		// el salto ya lo movio cuando llega este tick: el anillo va donde estaba
		bool ground = CpOnGround(lp, region);
		vec3_t* vel = CpVel(lp);
		float vy = vel ? vel->y : 0.0f;
		bool teleported = !g_vfxHasFeet || glm::length(feet - g_vfxLastFeet) > 4.0f;
		if (!teleported) {
			if (grJump && g_vfxWasGround && !ground && vy > 0.2f) VfxPushRing(g_vfxLastFeet, VFX_RING_JUMP);
			if (grLand && !g_vfxWasGround && ground && g_vfxAirTicks >= 6) VfxPushRing(feet, VFX_RING_LAND);
		}
		g_vfxAirTicks = ground ? 0 : g_vfxAirTicks + 1;
		g_vfxWasGround = ground;

		// saltos de los demas: el primer tick de un salto sube unos 0,42
		if (grOthers) {
			std::unordered_map<std::string, glm::vec2> next;
			next.reserve(nearPlayerList.size());
			for (const PlayerStruct& p : nearPlayerList) {
				if (p.isBot) continue;
				auto it = g_vfxOthersY.find(p.nickname);
				float dy = it != g_vfxOthersY.end() ? p.position.y - it->second.x : 0.0f;
				if (it != g_vfxOthersY.end() && fabsf(it->second.y) < 0.005f && dy > 0.3f && dy < 0.6f)
					VfxPushRing(glm::vec3(p.position.x, it->second.x - kVfxEyeHeight, p.position.z), VFX_RING_JUMP);
				next[p.nickname] = glm::vec2(p.position.y, dy);
			}
			g_vfxOthersY.swap(next);
		} else if (!g_vfxOthersY.empty()) {
			g_vfxOthersY.clear();
		}
	}
	g_vfxLastFeet = feet;
	g_vfxHasFeet = true;

	// objetivo: el golpeado hace poco gana; sin pelear, el rival mas cercano
	VfxTarget t;
	if (targetRing) {
		bool fighting = now - g_lastAttackedTime.load() <= 6.0;
		const PlayerStruct* best = nullptr;
		float bestDistance = trRange;
		for (const PlayerStruct& p : nearPlayerList) {
			if (p.isBot || p.isFriend || p.health <= 0) continue;
			if (fighting && !g_lastAttackedName.empty() && p.nickname == g_lastAttackedName) {
				best = &p;
				break;
			}
			if (trOnlyFighting) continue;
			float d = glm::length(glm::vec3(p.position.x, p.position.y - kVfxEyeHeight, p.position.z) - feet);
			if (d < bestDistance) {
				best = &p;
				bestDistance = d;
			}
		}
		if (best) {
			t.valid = true;
			t.name = best->nickname;
			t.eye = glm::vec3(best->position.x, best->position.y, best->position.z);
			t.width = best->hitBox.x > 0.1f ? best->hitBox.x : 0.6f;
			t.height = best->hitBox.y > 0.1f ? best->hitBox.y : 1.8f;
			t.health = best->health;
			t.hurtTime = best->hurtTime;
			for (Player* a : players) {
				if ((Actor*)a != (Actor*)lp && a->getName() == best->nickname) {
					t.actor = (uintptr_t)a;
					break;
				}
			}
			// un salto grande (teleport, reaparecer) no se interpola
			t.prevEye = t.name == g_vfxTargetName && glm::length(t.eye - g_vfxTargetEye) < 6.0f ? g_vfxTargetEye : t.eye;
		}
	}
	g_vfxTargetName = t.valid ? t.name : std::string();
	g_vfxTargetEye = t.eye;
	if (t.valid) VfxMarkBusy(now, now + 1.0);  // mas que el fundido al soltarlo
	std::lock_guard<std::mutex> lock(g_vfxMutex);
	g_vfxTarget = t;
	g_vfxTargetStamp = now;
}

// Desde LevelRendererPlayer::setupFog, como NametagsOnFrame: la posicion del
// objetivo que usa el juego en este frame (anterior y actual del StateVector
// mezcladas con el alpha del reloj). Si el actor se borro despues del tick, la
// lectura segura falla o da algo lejos y se descarta.
static void VfxOnFrame() {
#if defined(__aarch64__)
	if (!targetRing || panic || inMenu || !CI) return;
	uintptr_t actor = 0;
	glm::vec3 tickEye;
	{
		std::lock_guard<std::mutex> lock(g_vfxMutex);
		if (!g_vfxTarget.valid || !g_vfxTarget.actor) return;
		actor = g_vfxTarget.actor;
		tickEye = g_vfxTarget.eye;
	}
	float alpha = 0.0f;
	if (!TimerAlpha(CI, alpha)) return;
	LevelRenderer* lr = CI->getLevelRenderer();
	LevelRendererCamera* camera = lr ? lr->getLevelRendererPlayer() : nullptr;
	if (!camera) return;
	const vec3_t& cam = camera->getCameraPos();
	// StateVectorComponent: posicion + 0, anterior + 12
	uintptr_t state = 0;
	float sv[6];
	if (!ExSafeRead(actor + Fields64::GetPosition, &state, 8) || !state || !ExSafeRead(state, sv, sizeof(sv))) return;
	glm::vec3 cur(sv[0], sv[1], sv[2]), old(sv[3], sv[4], sv[5]);
	glm::vec3 eye = old + (cur - old) * alpha;
	if (!std::isfinite(eye.x) || !std::isfinite(eye.y) || !std::isfinite(eye.z)) return;
	if (glm::length(eye - tickEye) > 12.0f) return;
	std::lock_guard<std::mutex> lock(g_vfxMutex);
	VfxFrameRec& rec = g_vfxFrames[g_vfxFrameNext];
	g_vfxFrameNext = (g_vfxFrameNext + 1) % kVfxFrameRecs;
	rec.actor = actor;
	rec.eye = eye;
	rec.cam = glm::vec3(cam.x, cam.y, cam.z);
	rec.stamp = GatyoNow();
#endif
}

// ---------------------------------------------------------------------------
// Dibujo: caminos 3D proyectados y cintas con brillo, en una malla
// ---------------------------------------------------------------------------
// Los puntos van relativos a la camara (la del overlay o la exacta del frame
// del juego). Lejos del origen del mundo (x de un millon en un servidor) un
// float salta de a 1/16 de bloque: armar el anillo en coordenadas del mundo lo
// dejaba dentado y temblando.
//
// VfxCam proyecta igual en los dos lados: h_i = dot(row[i], (p, 1)); la
// pantalla sale de h.xy / h.w (en pixeles del overlay), la profundidad de
// h.z / h.w (la del buffer del juego) y h.w es la distancia hacia adelante.
static GatyoView g_vfxView;  // vista del overlay con la camara en el origen (flechas)

struct VfxCam {
	glm::vec4 row[4];
	glm::vec2 display = glm::vec2(1.0f);
	float fovY = 1.0f;  // escala vertical de la proyeccion
	float aa = 1.0f;    // ancho del borde suavizado, en px del overlay
};

// Overlay: el mismo calculo que GatyoToView + GatyoProjectView.
static VfxCam VfxCamOverlay(const GatyoView& v) {
	VfxCam c;
	c.row[0] = v.view[0] * v.fov.x;
	c.row[1] = v.view[1] * v.fov.y;
	c.row[2] = glm::vec4(0.0f);
	c.row[3] = -v.view[2];
	c.display = v.display;
	c.fovY = v.fov.y;
	c.aa = ImMax(1.0f, scaleGlobal);
	return c;
}

// Pase del mundo: u_proj * u_view del terreno. El espacio de render es
// (p - camara) + ViewPos, asi que ViewPos se suma en la traslacion.
static VfxCam VfxCamWorld(const WrChamsPass& pass) {
	VfxCam c;
	const glm::mat4& m = pass.mvp;
	for (int i = 0; i < 4; i++) {
		glm::vec4 r(m[0][i], m[1][i], m[2][i], m[3][i]);
		r.w += r.x * pass.viewPos.x + r.y * pass.viewPos.y + r.z * pass.viewPos.z;
		c.row[i] = r;
	}
	c.display = glm::vec2((float)screenWidth, (float)screenHeight);
	c.fovY = glm::length(glm::vec3(c.row[1]));
	// el mundo puede ir a menos resolucion que el overlay: el borde suavizado
	// no baja de un pixel del juego
	float px = pass.viewport[2] > 0 ? c.display.x / (float)pass.viewport[2] : 1.0f;
	c.aa = ImMax(ImMax(1.0f, scaleGlobal), px);
	return c;
}

static glm::vec4 VfxClip(const VfxCam& c, glm::vec3 p) {
	glm::vec4 q(p, 1.0f);
	return glm::vec4(glm::dot(c.row[0], q), glm::dot(c.row[1], q), glm::dot(c.row[2], q), glm::dot(c.row[3], q));
}

static ImVec2 VfxScreen(const VfxCam& c, const glm::vec4& h) {
	float mX = c.display.x * 0.5f, mY = c.display.y * 0.5f;
	float w = ImMax(h.w, kGatyoNear);
	return ImVec2(mX + mX * h.x / w, mY - mY * h.y / w);
}

// (z, w) del punto acercado un poco al ojo (el origen): lo que va pegado al
// piso (los anillos van 3 cm arriba) no parpadea contra el bloque.
static const float kVfxDepthPull = 0.05f;
static glm::vec2 VfxDepthH(const VfxCam& c, glm::vec3 p) {
	float len = glm::length(p);
	if (len > kVfxDepthPull * 2.0f) p *= 1.0f - kVfxDepthPull / len;
	glm::vec4 q(p, 1.0f);
	return glm::vec2(glm::dot(c.row[2], q), glm::dot(c.row[3], q));
}

static float VfxDepthOf(glm::vec2 d) {
	return d.x / ImMax(d.y, 1e-4f);
}

struct VfxIn {
	glm::vec3 w;  // punto relativo a la camara
	float t, a;   // posicion a lo largo del camino (0..1) y alpha del punto
};
struct VfxPt {
	ImVec2 p;
	float t, a;
	float z = 0.0f;  // profundidad (NDC del juego)
};
struct VfxRun {
	std::vector<VfxPt> pts;
	bool closed = false;
};

// Triangulos sueltos en pixeles del overlay, con profundidad y color.
struct VfxVert {
	float x, y, z;
	ImU32 col;
};
struct VfxMesh {
	std::vector<VfxVert> v;
	void Tri(const VfxVert& a, const VfxVert& b, const VfxVert& c) {
		v.push_back(a);
		v.push_back(b);
		v.push_back(c);
	}
	void Quad(const VfxVert& a, const VfxVert& b, const VfxVert& c, const VfxVert& d) {
		Tri(a, b, c);
		Tri(a, c, d);
	}
};

// Proyecta el camino y lo corta en el plano cercano. Un camino cerrado que se
// ve entero queda cerrado; si no, cada tramo visible es abierto.
static void VfxProject(const VfxCam& cam, const std::vector<VfxIn>& in, bool closed, std::vector<VfxRun>& out) {
	int n = (int)in.size();
	if (n < 2) return;
	std::vector<glm::vec4> h(n);
	std::vector<glm::vec2> d(n);
	bool all = true;
	for (int i = 0; i < n; i++) {
		h[i] = VfxClip(cam, in[i].w);
		d[i] = VfxDepthH(cam, in[i].w);
		if (h[i].w < kGatyoNear) all = false;
	}
	auto point = [&](const glm::vec4& hh, const glm::vec2& dd, float t, float a) {
		return VfxPt{VfxScreen(cam, hh), t, a, VfxDepthOf(dd)};
	};
	if (all) {
		VfxRun run;
		run.closed = closed;
		run.pts.reserve(n);
		for (int i = 0; i < n; i++) run.pts.push_back(point(h[i], d[i], in[i].t, in[i].a));
		out.push_back(std::move(run));
		return;
	}
	// cerrado: se empieza en un punto de atras, asi ningun tramo da la vuelta
	int start = 0;
	if (closed) {
		for (int i = 0; i < n; i++) {
			if (h[i].w < kGatyoNear) { start = i; break; }
		}
	}
	int segs = closed ? n : n - 1;
	VfxRun cur;
	auto flush = [&]() {
		if (cur.pts.size() >= 2) out.push_back(cur);
		cur.pts.clear();
	};
	for (int s = 0; s < segs; s++) {
		int i = (start + s) % n, j = (start + s + 1) % n;
		float ti = in[i].t, tj = (closed && j == 0) ? 1.0f : in[j].t;
		float da = h[i].w - kGatyoNear, db = h[j].w - kGatyoNear;
		bool ia = da >= 0.0f, ib = db >= 0.0f;
		if (ia && cur.pts.empty()) cur.pts.push_back(point(h[i], d[i], ti, in[i].a));
		if (ia && ib) {
			cur.pts.push_back(point(h[j], d[j], tj, in[j].a));
		} else if (ia != ib) {
			float k = da / (da - db);
			cur.pts.push_back(point(h[i] + (h[j] - h[i]) * k, d[i] + (d[j] - d[i]) * k, ti + (tj - ti) * k, in[i].a + (in[j].a - in[i].a) * k));
			if (ia) flush();
			else cur.pts.push_back(point(h[j], d[j], tj, in[j].a));
		}
	}
	flush();
}

// Cinta de pantalla: centro solido de 2*half px y un borde de `feather` px que
// se desvanece. El color (con su alpha) lo da colorOf por punto.
template <typename ColorFn>
static void VfxRibbon(VfxMesh& mesh, const VfxRun& run, float half, float feather, ColorFn colorOf) {
	int n = (int)run.pts.size();
	if (n < 2) return;
	bool closed = run.closed && n >= 3;
	int segs = closed ? n : n - 1;
	float outer = half + feather;
	std::vector<VfxVert> q(n * 4);
	for (int i = 0; i < n; i++) {
		const ImVec2& prev = run.pts[closed ? (i + n - 1) % n : ImMax(i - 1, 0)].p;
		const ImVec2& next = run.pts[closed ? (i + 1) % n : ImMin(i + 1, n - 1)].p;
		float dx = next.x - prev.x, dy = next.y - prev.y;
		float len = sqrtf(dx * dx + dy * dy);
		ImVec2 nrm = len > 1e-4f ? ImVec2(-dy / len, dx / len) : ImVec2(0.0f, 1.0f);
		const VfxPt& pt = run.pts[i];
		ImVec4 c = colorOf(pt);
		ImU32 solid = GatyoU32(c), clear = GatyoU32(ImVec4(c.x, c.y, c.z, 0.0f));
		q[i * 4 + 0] = {pt.p.x + nrm.x * outer, pt.p.y + nrm.y * outer, pt.z, clear};
		q[i * 4 + 1] = {pt.p.x + nrm.x * half, pt.p.y + nrm.y * half, pt.z, solid};
		q[i * 4 + 2] = {pt.p.x - nrm.x * half, pt.p.y - nrm.y * half, pt.z, solid};
		q[i * 4 + 3] = {pt.p.x - nrm.x * outer, pt.p.y - nrm.y * outer, pt.z, clear};
	}
	for (int s = 0; s < segs; s++) {
		int a = s * 4, b = ((s + 1) % n) * 4;
		for (int k = 0; k < 3; k++) mesh.Quad(q[a + k], q[b + k], q[b + k + 1], q[a + k + 1]);
	}
}

// Linea 3D: brillo ancho y tenue (opcional) y el trazo con borde suavizado.
template <typename ColorFn>
static void VfxStroke(VfxMesh& mesh, const VfxCam& cam, const std::vector<VfxIn>& path, bool closed, float th, bool glow, ColorFn color) {
	std::vector<VfxRun> runs;
	VfxProject(cam, path, closed, runs);
	for (const VfxRun& r : runs) {
		if (glow) {
			VfxRibbon(mesh, r, th * 0.8f, th * 3.5f + 2.0f * cam.aa, [&](const VfxPt& p) {
				ImVec4 c = color(p);
				c.w *= 0.3f;
				return c;
			});
		}
		VfxRibbon(mesh, r, th * 0.5f, cam.aa, color);
	}
}

// Circulo relleno de pantalla con el borde suavizado (como AddCircleFilled).
static void VfxDot(VfxMesh& mesh, const VfxCam& cam, ImVec2 c, float z, float r, ImVec4 col) {
	if (r <= 0.0f || col.w <= 0.0f) return;
	int n = ImClamp((int)(r * 0.8f) + 12, 12, 40);
	ImU32 solid = GatyoU32(col), clear = GatyoU32(ImVec4(col.x, col.y, col.z, 0.0f));
	float inner = ImMax(r - cam.aa * 0.5f, 0.0f), outer = r + cam.aa * 0.5f;
	VfxVert center = {c.x, c.y, z, solid};
	for (int i = 0; i < n; i++) {
		float a0 = (float)i / n * 6.2831853f, a1 = (float)(i + 1) / n * 6.2831853f;
		float c0 = cosf(a0), s0 = sinf(a0), c1 = cosf(a1), s1 = sinf(a1);
		VfxVert i0 = {c.x + c0 * inner, c.y + s0 * inner, z, solid}, i1 = {c.x + c1 * inner, c.y + s1 * inner, z, solid};
		VfxVert o0 = {c.x + c0 * outer, c.y + s0 * outer, z, clear}, o1 = {c.x + c1 * outer, c.y + s1 * outer, z, clear};
		mesh.Tri(center, i0, i1);
		mesh.Quad(i0, o0, o1, i1);
	}
}

// Poligono convexo con un color por vertice, recortado contra el plano
// cercano (el recorte interpola tambien el color). `aa`: borde suavizado
// hacia afuera, como AddConvexPolyFilled.
static void VfxFill(VfxMesh& mesh, const VfxCam& cam, const glm::vec3* pts, const ImVec4* cols, int count, bool aa) {
	glm::vec4 h[8], ch[12];
	glm::vec2 d[8], cd[12];
	ImVec4 cc[12];
	for (int i = 0; i < count; i++) {
		h[i] = VfxClip(cam, pts[i]);
		d[i] = VfxDepthH(cam, pts[i]);
	}
	int n = 0;
	for (int i = 0; i < count; i++) {
		int j = (i + 1) % count;
		float da = h[i].w - kGatyoNear, db = h[j].w - kGatyoNear;
		if (da >= 0.0f) {
			ch[n] = h[i];
			cd[n] = d[i];
			cc[n++] = cols[i];
		}
		if ((da >= 0.0f) != (db >= 0.0f)) {
			float t = da / (da - db);
			ch[n] = h[i] + (h[j] - h[i]) * t;
			cd[n] = d[i] + (d[j] - d[i]) * t;
			cc[n++] = GatyoMix(cols[i], cols[j], t);
		}
	}
	if (n < 3) return;
	VfxVert v[12];
	for (int i = 0; i < n; i++) {
		ImVec2 s = VfxScreen(cam, ch[i]);
		v[i] = {s.x, s.y, VfxDepthOf(cd[i]), GatyoU32(cc[i])};
	}
	for (int i = 2; i < n; i++) mesh.Tri(v[0], v[i - 1], v[i]);
	if (!aa) return;
	float area = 0.0f;
	for (int i = 0; i < n; i++) {
		const VfxVert &a = v[i], &b = v[(i + 1) % n];
		area += a.x * b.y - b.x * a.y;
	}
	float side = area >= 0.0f ? 1.0f : -1.0f;  // normal (e.y, -e.x) hacia afuera con area positiva
	VfxVert o[12];
	for (int i = 0; i < n; i++) {
		const VfxVert &p = v[(i + n - 1) % n], &c = v[i], &q = v[(i + 1) % n];
		ImVec2 e0(c.x - p.x, c.y - p.y), e1(q.x - c.x, q.y - c.y);
		float l0 = ImMax(sqrtf(e0.x * e0.x + e0.y * e0.y), 1e-4f), l1 = ImMax(sqrtf(e1.x * e1.x + e1.y * e1.y), 1e-4f);
		ImVec2 dm((e0.y / l0 + e1.y / l1) * 0.5f * side, (-e0.x / l0 - e1.x / l1) * 0.5f * side);
		float d2 = dm.x * dm.x + dm.y * dm.y;
		float k = d2 > 1e-6f ? ImMin(1.0f / d2, 3.0f) : 1.0f;
		o[i] = {c.x + dm.x * k * cam.aa, c.y + dm.y * k * cam.aa, c.z, c.col & ~IM_COL32_A_MASK};
	}
	for (int i = 0; i < n; i++) {
		int j = (i + 1) % n;
		mesh.Quad(v[i], o[i], o[j], v[j]);
	}
}

// Donde cae un punto en pantalla (para el color de la paleta); detras de la
// camara, el centro.
static ImVec2 VfxScreenOf(const VfxCam& cam, glm::vec3 w) {
	glm::vec4 h = VfxClip(cam, w);
	if (h.w < kGatyoNear) return ImVec2(cam.display.x * 0.5f, cam.display.y * 0.5f);
	return VfxScreen(cam, h);
}

static ImVec4 VfxHue(float hue, float alpha) {
	hue = fmodf(hue, 1.0f);
	if (hue < 0.0f) hue += 1.0f;
	ImVec4 c(0, 0, 0, alpha);
	ImGui::ColorConvertHSVtoRGB(hue, 0.65f, 1.0f, c.x, c.y, c.z);
	return c;
}

// Circulo horizontal de `n` puntos.
static std::vector<VfxIn> VfxCircle(glm::vec3 center, float radius, int n, float alpha = 1.0f) {
	std::vector<VfxIn> out(n);
	for (int i = 0; i < n; i++) {
		float a = (float)i / n * 6.2831853f;
		out[i] = {center + glm::vec3(cosf(a) * radius, 0.0f, sinf(a) * radius), (float)i / n, alpha};
	}
	return out;
}

// Disco con degradado del centro (alpha `inner`) al borde (alpha `edge`).
template <typename ColorFn>
static void VfxDisc(VfxMesh& mesh, const VfxCam& cam, glm::vec3 center, const std::vector<VfxIn>& ring, float inner, float edge, ColorFn color) {
	int n = (int)ring.size();
	if (n < 3) return;
	ImVec4 cc = color(VfxPt{VfxScreenOf(cam, center), 0.0f, 1.0f});
	cc.w *= inner;
	std::vector<ImVec4> cols(n);
	for (int i = 0; i < n; i++) {
		cols[i] = color(VfxPt{VfxScreenOf(cam, ring[i].w), ring[i].t, 1.0f});
		cols[i].w *= edge;
	}
	for (int i = 0; i < n; i++) {
		int j = (i + 1) % n;
		glm::vec3 tri[3] = {center, ring[i].w, ring[j].w};
		ImVec4 tc[3] = {cc, cols[i], cols[j]};
		VfxFill(mesh, cam, tri, tc, 3, false);
	}
}

// Malla al overlay de ImGui (sin profundidad), en tandas que entran en
// indices de 16 bits.
static void VfxMeshToDrawList(ImDrawList* dl, const VfxMesh& mesh) {
	ImVec2 uv = dl->_Data->TexUvWhitePixel;
	const size_t chunk = 3 * 4000;
	for (size_t s = 0; s < mesh.v.size(); s += chunk) {
		int n = (int)ImMin(mesh.v.size() - s, chunk);
		dl->PrimReserve(n, n);
		unsigned int base = dl->_VtxCurrentIdx;
		for (int i = 0; i < n; i++) {
			const VfxVert& v = mesh.v[s + i];
			dl->PrimWriteVtx(ImVec2(v.x, v.y), uv, v.col);
			dl->PrimWriteIdx((ImDrawIdx)(base + i));
		}
	}
}

// Lo que el dibujo necesita de g_vfxMutex, copiado de una vez. Tambien saca
// los anillos vencidos (los dos lados lo pueden hacer).
struct VfxSnap {
	VfxTarget target;
	double stamp = 0.0;
	VfxFrameRec frames[kVfxFrameRecs];
	std::vector<VfxRing> rings;
};

static void VfxTakeSnap(VfxSnap& s, double now) {
	std::lock_guard<std::mutex> lock(g_vfxMutex);
	s.target = g_vfxTarget;
	s.stamp = g_vfxTargetStamp;
	for (int i = 0; i < kVfxFrameRecs; i++) s.frames[i] = g_vfxFrames[i];
	g_vfxRings.erase(std::remove_if(g_vfxRings.begin(), g_vfxRings.end(), [now](const VfxRing& r) {
		return now - r.start >= kVfxRingMaxLife;
	}), g_vfxRings.end());
	if (!groundRings) g_vfxRings.clear();
	s.rings = g_vfxRings;
}

// Ojo del objetivo relativo a `cam`. Con lectura de un frame del juego: la
// misma distancia a su camara que en ese frame. `match` elige el frame cuya
// camara es `cam` (el pase del mundo conoce la camara exacta de lo que dibuja);
// empatados, o sin buscar, el mas nuevo. Sin lectura, entre ticks.
static glm::vec3 VfxTargetEyeRel(const VfxSnap& s, glm::vec3 cam, bool match, double now) {
	const VfxTarget& t = s.target;
	const VfxFrameRec* best = nullptr;
	float bestScore = 0.0f;
	if (t.actor) {
		for (const VfxFrameRec& r : s.frames) {
			if (r.actor != t.actor || now - r.stamp >= 0.25) continue;
			float score = match ? glm::length(r.cam - cam) : 0.0f;
			if (!best || score < bestScore - 0.002f || (fabsf(score - bestScore) <= 0.002f && r.stamp > best->stamp)) {
				best = &r;
				bestScore = score;
			}
		}
	}
	if (best) return best->eye - best->cam;
	float k = ImSaturate((float)((now - s.stamp) / 0.05));
	return (t.prevEye - cam) + (t.eye - t.prevEye) * k;
}

// ---------------------------------------------------------------------------
// TargetRing
// ---------------------------------------------------------------------------
// Estado de la animacion: uno para el overlay (hilo de ImGui) y otro para el
// pase del mundo (hilo de render del juego).
struct VfxTrState {
	float appear = 0.0f, flash = 0.0f;
	double clock = 0.0, last = -100.0;
	VfxTarget shown;  // ultimo objetivo dibujado (se desvanece al soltarlo)
	// Pies del ultimo objetivo, relativos a la camara de ese frame (y esa
	// camara): al soltarlo, el anillo se desvanece quieto en el mundo.
	glm::vec3 feetRel = glm::vec3(0.0f), feetCam = glm::vec3(0.0f);
};
static VfxTrState g_trOverlay, g_trWorld;

static void RenderTargetRing(VfxMesh& mesh, const VfxCam& cam, const VfxPalette& pal, VfxTrState& st, const VfxSnap& s,
							 glm::vec3 camPos, bool match, double now) {
	if (now - st.last > 0.3) st = VfxTrState();  // un rato sin dibujar: no revive un anillo viejo
	float dt = (float)ImClamp(now - st.last, 0.0, 0.1);
	st.last = now;
	const VfxTarget& t = s.target;
	bool have = targetRing && t.valid;
	if (have) {
		glm::vec3 eyeRel = VfxTargetEyeRel(s, camPos, match, now);
		if (!st.shown.valid || st.shown.name != t.name) st.appear = ImMin(st.appear, 0.2f);  // otro objetivo: entra de nuevo
		st.shown = t;
		st.feetRel = eyeRel - glm::vec3(0.0f, kVfxEyeHeight, 0.0f);
		st.feetCam = camPos;
	}
	st.appear = ImClamp(st.appear + (have ? dt * 5.0f : -dt * 4.0f), 0.0f, 1.0f);
	if (st.appear <= 0.0f || !st.shown.valid) return;
	st.clock += dt * trSpeed;
	// hurtTime: 10 al recibir el golpe y baja uno por tick
	float hurt = trHitFlash && have ? ImSaturate((st.shown.hurtTime - 3) / 7.0f) : 0.0f;
	st.flash += (hurt - st.flash) * ImMin(1.0f, dt * 18.0f);

	float appear = CharmsEaseOut(st.appear);
	float H = ImMax(0.6f, st.shown.height);
	float radius = ImMax(0.42f, st.shown.width * 0.85f) * trSize * (0.7f + 0.3f * appear) * (1.0f + 0.12f * st.flash);
	float th = trThickness * ImMax(scaleGlobal, 0.5f);
	float alphaBase = (trColorMode == 2 ? trColor[3] : 1.0f) * appear;
	float flash = st.flash;
	int health = st.shown.health;
	auto color = [&](const VfxPt& pt) -> ImVec4 {
		ImVec4 col;
		switch (trColorMode) {
			case 1: col = EspHealthColor(health / 20.0f); break;
			case 2: col = ImVec4(trColor[0], trColor[1], trColor[2], 1.0f); break;
			default: col = VfxPaletteAt(pal, pt.p); break;
		}
		if (flash > 0.0f) col = GatyoMix(col, GatyoState::Danger, 0.75f * flash);
		col.w = alphaBase * pt.a;
		return col;
	};
	const glm::vec3 c = st.feetRel + (st.feetCam - camPos);  // pies relativos a la camara de este frame
	const int N = 64;
	double clock = st.clock;

	if (trStyle == 1) {
		// tres luces que giran a distintas alturas, con su estela
		for (int k = 0; k < 3; k++) {
			float dir = (k % 2) ? -1.0f : 1.0f;
			float h = H * (0.22f + 0.3f * k);
			float a0 = (float)clock * 2.6f * dir + k * 2.0943951f;
			const int M = 24;
			const float span = 1.8f;
			std::vector<VfxIn> tail(M);
			for (int m = 0; m < M; m++) {
				float f = (float)m / (M - 1);  // 0 = la luz, 1 = la punta de la cola
				float a = a0 - dir * span * f;
				float bob = 0.06f * sinf((float)clock * 3.0f + k * 1.7f);
				tail[m] = {c + glm::vec3(cosf(a) * radius, h + bob, sinf(a) * radius), f, powf(1.0f - f, 1.6f)};
			}
			VfxStroke(mesh, cam, tail, false, th * 1.1f, trGlow, color);
			glm::vec3 head = tail[0].w;
			glm::vec4 hh = VfxClip(cam, head);
			if (hh.w < kGatyoNear) continue;
			ImVec2 sp = VfxScreen(cam, hh);
			float z = VfxDepthOf(VfxDepthH(cam, head));
			float depth = ImMax(hh.w, 0.3f);
			float px = ImClamp(0.07f * cam.display.y * 0.5f * cam.fovY / depth, 2.0f, 24.0f) * (0.6f + 0.25f * trThickness);
			ImVec4 col = color(VfxPt{sp, 0.0f, 1.0f, z});
			if (trGlow) {
				for (int g = 3; g >= 1; g--) VfxDot(mesh, cam, sp, z, px * (1.0f + 0.9f * g), ImVec4(col.x, col.y, col.z, col.w * 0.1f));
			}
			VfxDot(mesh, cam, sp, z, px, col);
			VfxDot(mesh, cam, sp, z, px * 0.45f, ImVec4(1.0f, 1.0f, 1.0f, col.w * 0.85f));
		}
		return;
	}

	if (trStyle == 2) {
		// circulo en el piso: disco suave, guiones que giran, anillo interior y
		// cuatro marcas que apuntan hacia adentro
		glm::vec3 floor = c + glm::vec3(0.0f, 0.04f, 0.0f);
		std::vector<VfxIn> edge = VfxCircle(floor, radius, N);
		VfxDisc(mesh, cam, floor, edge, 0.0f, 0.22f, color);
		const int dashes = 8;
		float rot = (float)clock * 1.4f;
		for (int d = 0; d < dashes; d++) {
			float a0 = rot + d * 6.2831853f / dashes;
			std::vector<VfxIn> dash(9);
			for (int m = 0; m < 9; m++) {
				float a = a0 + 0.55f * m / 8.0f;
				dash[m] = {floor + glm::vec3(cosf(a) * radius, 0.0f, sinf(a) * radius), (float)d / dashes, 1.0f};
			}
			VfxStroke(mesh, cam, dash, false, th, trGlow, color);
		}
		VfxStroke(mesh, cam, VfxCircle(floor, radius * 0.7f, N, 0.55f), true, th * 0.6f, false, color);
		for (int k = 0; k < 4; k++) {
			float a = -(float)clock * 0.9f + k * 1.5707964f;
			glm::vec3 tri[3] = {
				floor + glm::vec3(cosf(a) * radius * 0.86f, 0.0f, sinf(a) * radius * 0.86f),
				floor + glm::vec3(cosf(a - 0.13f) * radius * 1.2f, 0.0f, sinf(a - 0.13f) * radius * 1.2f),
				floor + glm::vec3(cosf(a + 0.13f) * radius * 1.2f, 0.0f, sinf(a + 0.13f) * radius * 1.2f),
			};
			ImVec4 col = color(VfxPt{VfxScreenOf(cam, tri[0]), 0.0f, 0.9f});
			ImVec4 tc[3] = {col, col, col};
			VfxFill(mesh, cam, tri, tc, 3, true);
		}
		return;
	}

	// halo: un anillo que sube y baja por el cuerpo y deja una cortina que se
	// desvanece hacia donde estaba un momento antes
	float ph = (float)clock * 2.2f;
	auto heightAt = [&](float p) { return 0.06f + (0.5f - 0.5f * cosf(p)) * (H - 0.12f); };
	float hRing = heightAt(ph), hTail = heightAt(ph - 0.8f);
	std::vector<VfxIn> ring = VfxCircle(c + glm::vec3(0.0f, hRing, 0.0f), radius, N);
	if (fabsf(hRing - hTail) > 0.01f) {
		std::vector<ImVec4> cols(N);
		for (int i = 0; i < N; i++) cols[i] = color(VfxPt{VfxScreenOf(cam, ring[i].w), ring[i].t, 0.42f});
		glm::vec3 drop(0.0f, hTail - hRing, 0.0f);
		for (int i = 0; i < N; i++) {
			int j = (i + 1) % N;
			glm::vec3 q[4] = {ring[i].w, ring[j].w, ring[j].w + drop, ring[i].w + drop};
			ImVec4 qc[4] = {cols[i], cols[j], ImVec4(cols[j].x, cols[j].y, cols[j].z, 0.0f), ImVec4(cols[i].x, cols[i].y, cols[i].z, 0.0f)};
			VfxFill(mesh, cam, q, qc, 4, false);
		}
	}
	VfxStroke(mesh, cam, ring, true, th, trGlow, color);
}

// ---------------------------------------------------------------------------
// GroundRings
// ---------------------------------------------------------------------------
static void RenderGroundRings(VfxMesh& mesh, const VfxCam& cam, const VfxPalette& pal, const VfxSnap& s, glm::vec3 camPos, double now) {
	if (!groundRings || s.rings.empty()) return;
	float dur = ImMax(0.1f, grDuration);
	float th = grThickness * ImMax(scaleGlobal, 0.5f);
	float hueShift = (float)fmod(now * 0.25, 1.0);
	for (const VfxRing& r : s.rings) {
		float age = (float)(now - r.start);
		float scale = r.kind == VFX_RING_HIT ? 0.75f : (r.kind == VFX_RING_LAND ? 1.15f : 1.0f);
		auto drawRing = [&](float t, float size, float alphaMul) {
			if (t <= 0.0f || t >= 1.0f) return;
			float radius = (0.12f + (grRadius - 0.12f) * CharmsEaseOut(t)) * size;
			float a = powf(1.0f - t, 1.4f) * alphaMul * ImSaturate(t * 12.0f) * (grColorMode == 2 ? grColor[3] : 1.0f);
			auto color = [&](const VfxPt& p) -> ImVec4 {
				ImVec4 col;
				switch (grColorMode) {
					case 1: col = VfxHue(p.t + hueShift, 1.0f); break;
					case 2: col = ImVec4(grColor[0], grColor[1], grColor[2], 1.0f); break;
					default: col = VfxPaletteAt(pal, p.p); break;
				}
				if (r.kind == VFX_RING_HIT) col = GatyoMix(col, GatyoState::Danger, 0.35f);
				col.w = a * p.a;
				return col;
			};
			glm::vec3 center = (r.feet - camPos) + glm::vec3(0.0f, 0.03f, 0.0f);
			std::vector<VfxIn> path = VfxCircle(center, radius, 56);
			if (grStyle == 2) VfxDisc(mesh, cam, center, path, 0.05f, 0.32f, color);
			VfxStroke(mesh, cam, path, true, th * (1.0f - 0.5f * t), true, color);
		};
		drawRing(age / dur, scale, 1.0f);
		if (grStyle == 1) drawRing((age - 0.15f * dur) / dur, scale * 0.6f, 0.8f);
	}
}

// Prueba desde el menu: un anillo de cada tipo delante tuyo.
static void VfxPreviewRings() {
	if (!g_visuals.inWorld) return;
	float yaw = glm::radians(g_visuals.yaw);
	glm::vec3 feet(g_visuals.feet.x, g_visuals.feet.y, g_visuals.feet.z);
	glm::vec3 forward(-sinf(yaw), 0.0f, cosf(yaw)), right(cosf(yaw), 0.0f, sinf(yaw));
	glm::vec3 front = feet + forward * 3.0f;
	VfxPushRing(front, VFX_RING_JUMP);
	VfxPushRing(front + right * 2.5f, VFX_RING_LAND);
	VfxPushRing(front - right * 2.5f, VFX_RING_HIT);
}

// ---------------------------------------------------------------------------
// OffscreenArrows
// ---------------------------------------------------------------------------
static std::unordered_map<std::string, float> g_arAppear;

// Flecha que apunta en `dir` (unitario) con la punta a `s` px del centro.
static void VfxDrawArrow(ImDrawList* dl, ImVec2 pos, ImVec2 dir, float s, ImVec4 col, float alpha) {
	ImVec2 side(-dir.y, dir.x);
	auto at = [&](float fwd, float lat) {
		return ImVec2(pos.x + dir.x * fwd + side.x * lat, pos.y + dir.y * fwd + side.y * lat);
	};
	ImVec4 c(col.x, col.y, col.z, alpha);
	ImU32 main = GatyoU32(c);
	ImU32 glow = GatyoU32(ImVec4(col.x, col.y, col.z, 0.18f * alpha));
	ImU32 shadow = GatyoU32(GatyoAlpha(GatyoState::Shadow, 0.6f * alpha));
	float aa = ImMax(1.0f, scaleGlobal);
	switch (arStyle) {
		case 1: {
			ImVec2 v[3] = {at(-0.45f * s, -0.95f * s), at(0.55f * s, 0.0f), at(-0.45f * s, 0.95f * s)};
			dl->AddPolyline(v, 3, glow, 0, s * 1.1f);
			dl->AddPolyline(v, 3, shadow, 0, s * 0.62f);
			dl->AddPolyline(v, 3, main, 0, s * 0.36f);
			break;
		}
		case 2: {
			float r = s * 0.55f;
			dl->AddCircleFilled(pos, r * 2.2f, glow, 24);
			dl->AddCircleFilled(pos, r + 1.5f * aa, shadow, 24);
			dl->AddCircleFilled(pos, r, main, 24);
			break;
		}
		default: {
			// punta con muesca atras (concava): dos triangulos sin suavizado y un
			// contorno suavizado encima
			ImVec2 v[4] = {at(s, 0.0f), at(-0.7f * s, -0.8f * s), at(-0.25f * s, 0.0f), at(-0.7f * s, 0.8f * s)};
			ImVec2 big[4];
			for (int i = 0; i < 4; i++) big[i] = ImVec2(pos.x + (v[i].x - pos.x) * 1.7f, pos.y + (v[i].y - pos.y) * 1.7f);
			auto fill = [&](const ImVec2* p, ImU32 color) {
				ImVec2 uv = dl->_Data->TexUvWhitePixel;
				dl->PrimReserve(6, 4);
				unsigned int b = dl->_VtxCurrentIdx;
				for (int i = 0; i < 4; i++) dl->PrimWriteVtx(p[i], uv, color);
				dl->PrimWriteIdx((ImDrawIdx)b); dl->PrimWriteIdx((ImDrawIdx)(b + 1)); dl->PrimWriteIdx((ImDrawIdx)(b + 2));
				dl->PrimWriteIdx((ImDrawIdx)b); dl->PrimWriteIdx((ImDrawIdx)(b + 2)); dl->PrimWriteIdx((ImDrawIdx)(b + 3));
			};
			fill(big, glow);
			dl->AddPolyline(v, 4, shadow, ImDrawFlags_Closed, 2.5f * aa);
			fill(v, main);
			dl->AddPolyline(v, 4, main, ImDrawFlags_Closed, 1.0f * aa);
			break;
		}
	}
}

static void RenderOffscreenArrows(ImDrawList* dl, float dt) {
	if (!offscreenArrows) {
		if (!g_arAppear.empty()) g_arAppear.clear();
		return;
	}
	// ejes horizontales de la camara: la derecha (fila 0 de la vista) no se
	// inclina al mirar arriba o abajo; adelante sale de ella
	glm::vec2 r2(g_view.view[0].x, g_view.view[0].z);
	float rl = glm::length(r2);
	if (rl < 1e-3f) return;
	r2 /= rl;
	glm::vec2 f2(r2.y, -r2.x);
	// por si la vista viniera espejada: adelante es -fila 2 (z negativo delante)
	glm::vec2 back(g_view.view[2].x, g_view.view[2].z);
	if (glm::length(back) > 0.2f && glm::dot(f2, back) > 0.0f) f2 = -f2;
	ImVec2 center(g_view.display.x * 0.5f, g_view.display.y * 0.5f);
	float R = arRadius * ImMax(scaleGlobal, 0.5f);
	float margin = 24.0f * ImMax(scaleGlobal, 0.5f);
	ImFont* font = ImGui::GetFont();
	float fontSize = ImGui::GetFontSize() * 0.55f * ImClamp(arSize, 0.8f, 1.6f);
	std::unordered_set<std::string> seen;
	for (const PlayerStruct& p : g_world.players) {
		if (p.isBot || (p.isFriend && !arFriends)) continue;
		glm::vec3 body(p.position.x, p.position.y - 0.7f, p.position.z);
		glm::vec3 d = body - g_view.cam;
		float dist = glm::length(d);
		if (dist > arRange || dist < 0.5f) continue;
		ImVec2 s;
		bool onScreen = GatyoWorldToScreen(g_vfxView, d, s) && s.x > margin && s.x < g_view.display.x - margin &&
						s.y > margin && s.y < g_view.display.y - margin;
		bool want = !(arOnlyOffscreen && onScreen);
		float& appear = g_arAppear[p.nickname];
		appear = ImClamp(appear + (want ? dt : -dt) * 6.0f, 0.0f, 1.0f);
		seen.insert(p.nickname);
		if (appear <= 0.0f) continue;

		float ang = atan2f(d.x * r2.x + d.z * r2.y, d.x * f2.x + d.z * f2.y);
		ImVec2 dir(sinf(ang), -cosf(ang));
		float closeness = 1.0f - ImSaturate(dist / arRange);
		float size = 11.0f * ImMax(scaleGlobal, 0.5f) * arSize * (0.8f + 0.45f * closeness);
		ImVec2 pos(center.x + dir.x * R, center.y + dir.y * R);
		ImVec4 col;
		float alpha = appear * (0.55f + 0.45f * closeness);
		if (p.isFriend) {
			col = GatyoState::Friend;
		} else {
			switch (arColorMode) {
				case 1: col = GatyoMix(GatyoState::Danger, GatyoState::Healthy, ImSaturate((dist - 4.0f) / ImMax(arRange * 0.6f, 1.0f))); break;
				case 2: col = GatyoVisualColor(pos); break;
				case 3: col = ImVec4(arColor[0], arColor[1], arColor[2], 1.0f); alpha *= arColor[3]; break;
				default: col = EspHealthColor(p.health / 20.0f); break;
			}
		}
		VfxDrawArrow(dl, pos, dir, size, col, alpha);
		if (arDistance) {
			char text[16];
			snprintf(text, sizeof(text), "%.0fm", dist);
			ImVec2 ts = font->CalcTextSizeA(fontSize, FLT_MAX, 0.0f, text);
			ImVec2 tp(pos.x - dir.x * size * 2.1f - ts.x * 0.5f, pos.y - dir.y * size * 2.1f - ts.y * 0.5f);
			ImU32 outline = GatyoU32(GatyoAlpha(GatyoState::Shadow, 0.85f * alpha));
			dl->AddText(font, fontSize, ImVec2(tp.x + 1, tp.y + 1), outline, text);
			dl->AddText(font, fontSize, ImVec2(tp.x - 1, tp.y - 1), outline, text);
			dl->AddText(font, fontSize, tp, GatyoU32(ImVec4(1.0f, 1.0f, 1.0f, alpha)), text);
		}
	}
	for (auto it = g_arAppear.begin(); it != g_arAppear.end();) {
		if (!seen.count(it->first)) it = g_arAppear.erase(it);
		else ++it;
	}
}

// ---------------------------------------------------------------------------
// Pase del mundo (hilo de render del juego, desde WrFlushChams)
// ---------------------------------------------------------------------------
// La malla ya viene en pixeles con la profundidad del juego: el vertex shader
// solo la pasa a NDC. Dos dibujos: el color (sin escribir profundidad, la
// mezcla sale como en el overlay) y despues solo la profundidad de lo solido,
// para que lo que el juego dibuja despues (los jugadores) quede detras de la
// linea que tiene adelante. Lo tenue (brillo, cortina, disco) no la escribe:
// no esconde lo que tiene atras.
static const float kVfxSolidAlpha = 0.45f;
static GLuint g_vfxProgram = 0, g_vfxVao = 0, g_vfxVbo = 0;
static GLint g_vfxLocDisplay = -1, g_vfxLocCut = -1;
static EGLContext g_vfxGlContext = EGL_NO_CONTEXT, g_vfxGlFailed = EGL_NO_CONTEXT;
static std::atomic<bool> g_vfxGlBroken{false};    // no compilo: el overlay toma el relevo
static std::atomic<double> g_vfxWorldLast{-100.0};  // ultima vez que dibujo el pase del mundo
static std::atomic<bool> g_vfxWorldEver{false};     // el pase del mundo ya dibujo alguna vez

static bool VfxTrWorld() { return trDepth && (targetRing || g_trWorld.appear > 0.0f); }
static bool VfxGrWorld() { return grDepth && groundRings; }

// El pase del mundo tiene algo para dibujar (worldrender_gatyo.h lo consulta
// en cada dibujo del juego: sin nada, no se guarda ni se toca estado GL).
bool VfxWorldWanted() {
	if (panic || g_vfxGlBroken.load() || GatyoNow() >= g_vfxBusyUntil.load()) return false;
	return (trDepth && targetRing) || (grDepth && groundRings);
}

// El overlay deja de dibujar lo que va con profundidad: el pase del mundo
// dibujo hace poco o recien empieza a haber algo y ya funciono antes.
static bool VfxWorldDrawing(double now) {
	if (panic || g_vfxGlBroken.load() || g_wrChamsNoSlot.load()) return false;
	if (now - g_vfxWorldLast.load() < 0.3) return true;
	return g_vfxWorldEver.load() && now - g_vfxBusyFrom.load() < 0.3;
}

static bool VfxGlEnsure() {
	EGLContext ctx = eglGetCurrentContext();
	if (ctx == EGL_NO_CONTEXT) return false;
	if (ctx == g_vfxGlContext && g_vfxProgram) return true;
	if (ctx == g_vfxGlFailed) return false;
	g_vfxGlContext = ctx;
	g_vfxProgram = g_vfxVao = g_vfxVbo = 0;
	static const char* vs =
		"#version 300 es\n"
		"uniform vec2 u_display;\n"
		"in vec3 a_pos;\n"
		"in vec4 a_color;\n"
		"out vec4 v_color;\n"
		"void main() {\n"
		"  v_color = a_color;\n"
		"  gl_Position = vec4(a_pos.x / u_display.x * 2.0 - 1.0, 1.0 - a_pos.y / u_display.y * 2.0, a_pos.z, 1.0);\n"
		"}\n";
	static const char* fs =
		"#version 300 es\n"
		"precision mediump float;\n"
		"uniform float u_cut;\n"
		"in vec4 v_color;\n"
		"out vec4 fragColor;\n"
		"void main() {\n"
		"  if (v_color.a < u_cut) discard;\n"
		"  fragColor = v_color;\n"
		"}\n";
	GLuint v = WrCompile(GL_VERTEX_SHADER, vs), f = WrCompile(GL_FRAGMENT_SHADER, fs);
	GLuint program = 0;
	if (v && f) {
		program = glCreateProgram();
		glAttachShader(program, v);
		glAttachShader(program, f);
		glBindAttribLocation(program, 0, "a_pos");
		glBindAttribLocation(program, 1, "a_color");
		glLinkProgram(program);
		GLint linked = 0;
		glGetProgramiv(program, GL_LINK_STATUS, &linked);
		if (!linked) {
			char log[512] = {};
			glGetProgramInfoLog(program, sizeof(log), nullptr, log);
			__android_log_print(ANDROID_LOG_ERROR, "Savage", "vfx: link: %s", log);
			glDeleteProgram(program);
			program = 0;
		}
	}
	if (v) glDeleteShader(v);
	if (f) glDeleteShader(f);
	if (!program) {
		g_vfxGlFailed = ctx;
		g_vfxGlBroken = true;
		__android_log_print(ANDROID_LOG_WARN, "Savage", "vfx: sin shader, los anillos pasan al overlay");
		return false;
	}
	g_vfxProgram = program;
	g_vfxLocDisplay = glGetUniformLocation(program, "u_display");
	g_vfxLocCut = glGetUniformLocation(program, "u_cut");
	glGenVertexArrays(1, &g_vfxVao);
	glGenBuffers(1, &g_vfxVbo);
	glBindVertexArray(g_vfxVao);
	glBindBuffer(GL_ARRAY_BUFFER, g_vfxVbo);
	glEnableVertexAttribArray(0);
	glEnableVertexAttribArray(1);
	glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, sizeof(VfxVert), (void*)offsetof(VfxVert, x));
	glVertexAttribPointer(1, 4, GL_UNSIGNED_BYTE, GL_TRUE, sizeof(VfxVert), (void*)offsetof(VfxVert, col));
	return true;
}

// Con el estado que deja WrFlushChams: mezcla normal, sin cull, profundidad
// del juego sin escribir. Lo que se cambia aca se deja igual al salir (y
// WrFlushChams devuelve despues el estado del juego).
static void VfxDrawWorld(const WrChamsPass& pass) {
	if (!VfxWorldWanted() || screenWidth <= 0 || screenHeight <= 0) return;
	if (!VfxGlEnsure()) return;
	double now = GatyoNow();
	g_vfxWorldLast = now;
	g_vfxWorldEver = true;
	VfxPalette pal;
	{
		std::lock_guard<std::mutex> lock(g_vfxPalMutex);
		pal = g_vfxPal;
	}
	VfxSnap snap;
	VfxTakeSnap(snap, now);
	VfxCam cam = VfxCamWorld(pass);
	VfxMesh mesh;
	mesh.v.reserve(4096);
	if (VfxGrWorld()) RenderGroundRings(mesh, cam, pal, snap, pass.cam, now);
	if (VfxTrWorld()) RenderTargetRing(mesh, cam, pal, g_trWorld, snap, pass.cam, true, now);
	if (mesh.v.empty()) return;

	glBindVertexArray(g_vfxVao);
	glBindBuffer(GL_ARRAY_BUFFER, g_vfxVbo);
	glBufferData(GL_ARRAY_BUFFER, mesh.v.size() * sizeof(VfxVert), mesh.v.data(), GL_STREAM_DRAW);
	glUseProgram(g_vfxProgram);
	glUniform2f(g_vfxLocDisplay, cam.display.x, cam.display.y);
	glUniform1f(g_vfxLocCut, -1.0f);
	glDrawArrays(GL_TRIANGLES, 0, (GLsizei)mesh.v.size());
	glColorMask(GL_FALSE, GL_FALSE, GL_FALSE, GL_FALSE);
	glDepthMask(GL_TRUE);
	glUniform1f(g_vfxLocCut, kVfxSolidAlpha);
	glDrawArrays(GL_TRIANGLES, 0, (GLsizei)mesh.v.size());
	glDepthMask(GL_FALSE);
	glColorMask(GL_TRUE, GL_TRUE, GL_TRUE, GL_TRUE);
}

// ---------------------------------------------------------------------------
// Overlay (hilo de ImGui)
// ---------------------------------------------------------------------------
// Desde el bloque de overlays del mundo (menu.h), con g_view armada. Dibuja
// lo que va sin profundidad, o todo si el pase del mundo no esta.
static void RenderVfx(ImDrawList* dl) {
	double now = GatyoNow();
	float dt = ImMin(ImGui::GetIO().DeltaTime, 0.1f);
	g_vfxView = g_view;
	g_vfxView.cam = glm::vec3(0.0f);
	bool world = VfxWorldDrawing(now);
	bool rings = groundRings && !(grDepth && world);
	bool target = (targetRing || g_trOverlay.appear > 0.0f) && !(trDepth && world);
	if (!target) g_trOverlay = VfxTrState();  // lo dibuja el pase del mundo (o nada)
	if (rings || target) {
		VfxSnap snap;
		VfxTakeSnap(snap, now);
		VfxPalette pal = VfxPaletteNow();
		VfxCam cam = VfxCamOverlay(g_vfxView);
		VfxMesh mesh;
		if (rings) RenderGroundRings(mesh, cam, pal, snap, g_view.cam, now);
		if (target) RenderTargetRing(mesh, cam, pal, g_trOverlay, snap, g_view.cam, false, now);
		VfxMeshToDrawList(dl, mesh);
	}
	RenderOffscreenArrows(dl, dt);
}
