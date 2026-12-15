#pragma once
// Animaciones de abrir y cerrar el panel (modo Panel y ClickGUI).
//
// Mientras dura una transicion, las ventanas del menu se dibujan en una
// textura (FBO) en vez de en pantalla, y un shader las compone con el efecto
// elegido: zoom, 3D con perspectiva, disolver, iris, glitch, onda... Quieto no
// hay capa ni costo: el menu se dibuja directo como siempre.
//
// La capa se arma despues de ImGui::Render(): las listas de dibujo de las
// ventanas capturadas se juntan, al principio se enlaza el FBO y al final se
// compone la textura (PanelAnimInject). El menu se reparte en "piezas"
// (rectangulos de pantalla): en el modo Panel el cuerpo se anima y la barra de
// titulo queda quieta (el panel sale de ella y vuelve a ella); en el ClickGUI
// cada ventana es una pieza con su propio retraso (cascada desde la burbuja).
// Cada pixel de la textura lo dibuja una sola pieza, la de mas arriba que lo
// cubre, asi las ventanas encimadas no se ven dobles.
//
// Las combos, tooltips y modales son ventanas aparte y no entran en la capa.

#include <atomic>

enum PaStyle {
	PA_NONE, PA_FADE, PA_ZOOM, PA_EMERGE, PA_SLIDE, PA_FLIP, PA_SWING, PA_BLINDS,
	PA_WIPE, PA_IRIS, PA_DISSOLVE, PA_PIXELATE, PA_GLITCH, PA_RIPPLE, PA_SWIRL, PA_COUNT
};
enum PaEase { PE_SMOOTH, PE_EXPO, PE_BACK, PE_ELASTIC, PE_BOUNCE, PE_SINE, PE_LINEAR, PE_COUNT };
enum PaDir { PD_DOWN, PD_UP, PD_LEFT, PD_RIGHT, PD_COUNT };

struct PaPhase {
	int style, ease, dir;
	float time;       // segundos (a velocidad de animacion 1x)
	float intensity;  // 0.25 .. 2
};

// Ajustes (se guardan en la config, claves "uiPa*").
bool uiPaEnabled = true;
PaPhase uiPaPhase[2] = {
	{PA_EMERGE, PE_BACK, PD_DOWN, 0.42f, 1.0f},    // al abrir
	{PA_EMERGE, PE_SMOOTH, PD_DOWN, 0.26f, 1.0f},  // al cerrar
};
bool uiPaMirror = true;     // el cierre repite la apertura al reves
bool uiPaFromTouch = true;  // sale del punto tocado (barra o burbuja)
bool uiPaBlur = true;
bool uiPaGlow = true;
float uiPaStagger = 0.35f;  // cascada del ClickGUI

static const char* const kPaPhaseKey[2] = {"uiPaOpen", "uiPaClose"};

void PanelAnimStoreConfig() {
	cfg["uiPaEnabled"] = uiPaEnabled;
	cfg["uiPaMirror"] = uiPaMirror;
	cfg["uiPaFromTouch"] = uiPaFromTouch;
	cfg["uiPaBlur"] = uiPaBlur;
	cfg["uiPaGlow"] = uiPaGlow;
	cfg["uiPaStagger"] = uiPaStagger;
	for (int i = 0; i < 2; i++) {
		std::string k = kPaPhaseKey[i];
		cfg[k + "Style"] = uiPaPhase[i].style;
		cfg[k + "Ease"] = uiPaPhase[i].ease;
		cfg[k + "Dir"] = uiPaPhase[i].dir;
		cfg[k + "Time"] = uiPaPhase[i].time;
		cfg[k + "Intensity"] = uiPaPhase[i].intensity;
	}
}

void PanelAnimApplyConfig() {
	uiPaEnabled = cfg.value("uiPaEnabled", uiPaEnabled);
	uiPaMirror = cfg.value("uiPaMirror", uiPaMirror);
	uiPaFromTouch = cfg.value("uiPaFromTouch", uiPaFromTouch);
	uiPaBlur = cfg.value("uiPaBlur", uiPaBlur);
	uiPaGlow = cfg.value("uiPaGlow", uiPaGlow);
	uiPaStagger = ImClamp(cfg.value("uiPaStagger", uiPaStagger), 0.0f, 1.0f);
	for (int i = 0; i < 2; i++) {
		std::string k = kPaPhaseKey[i];
		PaPhase& ph = uiPaPhase[i];
		ph.style = ImClamp(cfg.value(k + "Style", ph.style), 0, PA_COUNT - 1);
		ph.ease = ImClamp(cfg.value(k + "Ease", ph.ease), 0, PE_COUNT - 1);
		ph.dir = ImClamp(cfg.value(k + "Dir", ph.dir), 0, PD_COUNT - 1);
		ph.time = ImClamp(cfg.value(k + "Time", ph.time), 0.1f, 1.5f);
		ph.intensity = ImClamp(cfg.value(k + "Intensity", ph.intensity), 0.25f, 2.0f);
	}
}

// Curvas de salida (0 -> 1). Algunas pasan de 1 (rebote); quien las usa decide
// si deja pasar el rebote (escala, posicion) o lo recorta (opacidad, mascaras).
static float PaEaseValue(int ease, float t) {
	t = ImSaturate(t);
	switch (ease) {
		case PE_SMOOTH: { float u = 1.0f - t; return 1.0f - u * u * u; }
		case PE_EXPO: return t >= 1.0f ? 1.0f : 1.0f - powf(2.0f, -10.0f * t);
		case PE_BACK: { const float c1 = 1.70158f, c3 = c1 + 1.0f; float u = t - 1.0f; return 1.0f + c3 * u * u * u + c1 * u * u; }
		case PE_ELASTIC:
			if (t <= 0.0f || t >= 1.0f) return t;
			return powf(2.0f, -10.0f * t) * sinf((t * 10.0f - 0.75f) * (2.0f * IM_PI / 3.0f)) + 1.0f;
		case PE_BOUNCE: {
			const float n1 = 7.5625f, d1 = 2.75f;
			if (t < 1.0f / d1) return n1 * t * t;
			if (t < 2.0f / d1) { t -= 1.5f / d1; return n1 * t * t + 0.75f; }
			if (t < 2.5f / d1) { t -= 2.25f / d1; return n1 * t * t + 0.9375f; }
			t -= 2.625f / d1;
			return n1 * t * t + 0.984375f;
		}
		case PE_SINE: return 0.5f - 0.5f * cosf(IM_PI * t);
	}
	return t;
}

static ImVec2 PaDirVec(int dir) {
	switch (dir) {
		case PD_UP: return ImVec2(0, -1);
		case PD_LEFT: return ImVec2(-1, 0);
		case PD_RIGHT: return ImVec2(1, 0);
	}
	return ImVec2(0, 1);
}

static bool PaUsesDir(int style) {
	return style == PA_SLIDE || style == PA_FLIP || style == PA_SWING || style == PA_BLINDS ||
	       style == PA_WIPE || style == PA_DISSOLVE || style == PA_SWIRL;
}

namespace PanelAnim {

enum Target { T_NONE, T_PANEL, T_CG };

struct State {
	int target = T_NONE;
	float p = 1.0f;          // 0 oculto .. 1 visible (lineal en el tiempo)
	int dir = 0;             // +1 abriendo, -1 cerrando, 0 quieto
	PaPhase spec = {PA_FADE, PE_SMOOTH, PD_DOWN, 0.3f, 1.0f};  // fija hasta terminar
	ImVec2 origin = ImVec2(0, 0);
	bool bodyOnly = false;   // panel: la barra de titulo queda quieta
	bool closedEvent = false;
	int demo = 0;            // vista previa: 1 cerrando, 2 en pausa, 3 abriendo
	double demoAt = 0.0;
	int tickFrame = -1;
};
static State s;

static std::atomic<float> s_blurFactor{1.0f};
static std::atomic<bool> s_rectOverride{false};
static std::atomic<void*> s_rectWindow{nullptr};
static std::atomic<int> s_rectX{0}, s_rectY{0}, s_rectW{0}, s_rectH{0};

static bool s_glFailed = false;   // el FBO o el shader no se pudieron crear
static int s_panelLastFrame = -10, s_cgLastFrame = -10;
static bool s_panelAppeared = false;
static double s_bubblePopAt = -10.0;

static bool Wanted() {
	return uiAnimations && uiPaEnabled;
}

static bool LayerUsable() {
	return Wanted() && !s_glFailed;
}

static PaPhase PhaseFor(int dir) {
	if (dir > 0) return uiPaPhase[0];
	if (!uiPaMirror) return uiPaPhase[1];
	PaPhase ph = uiPaPhase[0];
	ph.time = uiPaPhase[1].time;
	return ph;
}

static bool NeedsLayer() {
	return s.target != T_NONE && (s.dir != 0 || s.p < 0.999f);
}

// En movimiento (o en la pausa de la vista previa). Quieto y plegado no cuenta.
static bool Animating() {
	return s.target != T_NONE && (s.dir != 0 || s.demo != 0);
}

static float Visibility() {
	return ImSaturate(PaEaseValue(s.spec.ease, s.p));
}

static void Reset(int target) {
	s = State();
	s.target = target;
}

// Avanza la animacion una vez por frame.
static void Tick(int target) {
	int frame = ImGui::GetFrameCount();
	if (s.tickFrame == frame) return;
	if (s.target != target) Reset(target);
	s.tickFrame = frame;
	s.closedEvent = false;
	double now = ImGui::GetTime();
	if (!Wanted() && (s.dir != 0 || s.demo)) {
		if (s.dir < 0 && !s.demo) s.closedEvent = true;
		s.p = s.dir < 0 && !s.demo ? 0.0f : 1.0f;
		s.dir = 0;
		s.demo = 0;
	}
	if (s.dir != 0) {
		float duration = s.spec.style == PA_NONE ? 0.001f : ImMax(0.05f, s.spec.time) / ImMax(uiAnimSpeed, 0.05f);
		// un tiron del juego no se come la animacion entera
		float dt = ImMin(ImGui::GetIO().DeltaTime, 1.0f / 20.0f);
		s.p += s.dir * dt / duration;
		if (s.p >= 1.0f) {
			s.p = 1.0f;
			s.dir = 0;
			if (s.demo == 3) s.demo = 0;
		} else if (s.p <= 0.0f) {
			s.p = 0.0f;
			s.dir = 0;
			if (s.demo == 1) {
				s.demo = 2;
				s.demoAt = now;
			} else {
				s.closedEvent = true;
			}
		}
	}
	if (s.demo == 2 && now - s.demoAt > 0.35) {
		s.demo = 3;
		s.spec = PhaseFor(+1);
		s.dir = +1;
	}
	s_blurFactor.store(Animating() ? powf(Visibility(), 1.3f) : 1.0f);
}

// Empieza (o invierte) una apertura. fromHidden: si esta quieto y visible,
// arranca desde oculto (primera aparicion).
static void Open(ImVec2 origin, bool bodyOnly, bool fromHidden) {
	if (!Wanted()) {
		s.p = 1.0f;
		s.dir = 0;
		return;
	}
	if (s.dir > 0) return;
	if (s.dir == 0) {
		if (s.p >= 0.999f && !fromHidden) return;
		s.spec = PhaseFor(+1);
		s.origin = origin;
		s.bodyOnly = bodyOnly;
		if (s.p >= 0.999f) s.p = 0.0f;
	}
	s.demo = 0;
	s.dir = +1;
}

// Empieza (o invierte) un cierre. Devuelve false si no hay animacion: quien
// llama cierra al instante como siempre.
static bool Close(ImVec2 origin, bool bodyOnly) {
	if (!LayerUsable()) return false;
	if (s.dir < 0) return true;
	if (s.dir == 0) {
		s.spec = PhaseFor(-1);
		s.origin = origin;
		s.bodyOnly = bodyOnly;
	}
	s.demo = 0;
	s.dir = -1;
	return true;
}

// Ventanas a capturar este frame (raiz; sus hijas entran solas).
struct Root {
	ImGuiWindow* window;
	bool panel;
};
static ImVector<Root> s_roots;
static int s_rootsFrame = -1;

static void Capture(ImGuiWindow* w, bool panel) {
	int frame = ImGui::GetFrameCount();
	if (s_rootsFrame != frame) {
		s_roots.resize(0);
		s_rootsFrame = frame;
	}
	if (!w) return;
	w = w->RootWindow;
	for (const Root& r : s_roots) if (r.window == w) return;
	s_roots.push_back({w, panel});
}

// ---------------------------------------------------------------------------
// GL: textura de la capa y shader de composicion
// ---------------------------------------------------------------------------
static const char* kVertexShader = R"GLSL(#version 300 es
precision highp float;
uniform vec4 uRect;        // pieza en px de pantalla, sin transformar
uniform vec2 uDisplay;
uniform vec2 uPivot, uScale, uMove;
uniform vec3 uRot;         // radianes: inclinacion (x), giro (y), plano (z)
uniform float uPersp;
out vec2 vSrc;
const vec2 corners[6] = vec2[6](vec2(0,0),vec2(1,0),vec2(1,1),vec2(0,0),vec2(1,1),vec2(0,1));
vec2 toNdc(vec2 p) { vec2 n = p / uDisplay * 2.0 - 1.0; return vec2(n.x, -n.y); }
void main() {
    vec2 p = mix(uRect.xy, uRect.zw, corners[gl_VertexID]);
    vSrc = p;
    vec3 q = vec3((p - uPivot) * uScale, 0.0);
    float c = cos(uRot.z), s = sin(uRot.z);
    q.xy = vec2(q.x * c - q.y * s, q.x * s + q.y * c);
    c = cos(uRot.x); s = sin(uRot.x);
    q.yz = vec2(q.y * c - q.z * s, q.y * s + q.z * c);
    c = cos(uRot.y); s = sin(uRot.y);
    q.xz = vec2(q.x * c + q.z * s, -q.x * s + q.z * c);
    // perspectiva alrededor del pivote; w en gl_Position para que la textura
    // se interpole con perspectiva correcta
    float w = max(1.0 + q.z / uPersp, 0.05);
    vec2 screen = uPivot + uMove + q.xy / w;
    gl_Position = vec4(toNdc(screen) * w, 0.0, w);
}
)GLSL";

static const char* kFragmentShader = R"GLSL(#version 300 es
precision highp float;
uniform sampler2D uTex;
uniform vec2 uDisplay;
uniform vec4 uRect, uClip;     // pieza con margen / ventana sin margen
uniform float uAlpha, uLod, uV, uK, uTime, uUnit;
uniform int uFx;
uniform vec2 uDir, uOrigin, uRange;
uniform vec4 uGlow;
uniform vec4 uOccl[16];
uniform int uOcclN;
in vec2 vSrc;
out vec4 FragColor;

float hash(vec2 p) {
    vec3 p3 = fract(vec3(p.xyx) * 0.1031);
    p3 += dot(p3, p3.yzx + 33.33);
    return fract((p3.x + p3.y) * p3.z);
}
float vnoise(vec2 p) {
    vec2 i = floor(p), f = fract(p);
    f = f * f * (3.0 - 2.0 * f);
    return mix(mix(hash(i), hash(i + vec2(1.0, 0.0)), f.x),
               mix(hash(i + vec2(0.0, 1.0)), hash(i + vec2(1.0, 1.0)), f.x), f.y);
}
float fbm(vec2 p) {
    float r = 0.0, a = 0.5;
    for (int i = 0; i < 4; i++) { r += a * vnoise(p); p = p * 2.07 + vec2(13.1, 7.7); a *= 0.5; }
    return r / 0.9375;
}
bool inside(vec2 p, vec4 r) { return p.x >= r.x && p.y >= r.y && p.x < r.z && p.y < r.w; }
vec4 fetch(vec2 p, float lod) {
    if (!inside(p, uRect)) return vec4(0.0);
    return textureLod(uTex, vec2(p.x / uDisplay.x, 1.0 - p.y / uDisplay.y), lod);
}
vec4 fetchBlur(vec2 p, float lod) {
    if (lod < 0.05) return fetch(p, 0.0);
    float r = exp2(lod) * 0.75;
    vec4 c = fetch(p, lod) * 0.4;
    c += fetch(p + vec2( r,  r), lod) * 0.15;
    c += fetch(p + vec2(-r,  r), lod) * 0.15;
    c += fetch(p + vec2( r, -r), lod) * 0.15;
    c += fetch(p + vec2(-r, -r), lod) * 0.15;
    return c;
}
// 0..1 a lo largo de la direccion dentro de la ventana
float along(vec2 p, vec2 center, vec2 size) {
    return dot(p - center, uDir) / max(dot(abs(uDir), size), 1.0) + 0.5;
}

void main() {
    vec2 p = vSrc;
    for (int i = 0; i < 16; i++) {
        if (i >= uOcclN) break;
        if (inside(p, uOccl[i])) discard;
    }
    float v = clamp(uV, 0.0, 1.0);
    float h = 1.0 - v;
    float lod = uLod;
    float mask = 1.0;
    float glow = 0.0;
    vec2 q = p;
    vec2 size = max(uClip.zw - uClip.xy, vec2(1.0));
    vec2 center = (uClip.xy + uClip.zw) * 0.5;
    float soft = (14.0 + 18.0 * uK) * uUnit;
    float gate = smoothstep(0.0, 0.06, v);

    if (uFx == 7) {
        // persiana: franjas que se abren una tras otra
        bool vertical = abs(uDir.y) > 0.5;
        float a = vertical ? (uDir.y > 0.0 ? p.y - uClip.y : uClip.w - p.y)
                           : (uDir.x > 0.0 ? p.x - uClip.x : uClip.z - p.x);
        float across = vertical ? size.y : size.x;
        float band = max(16.0, 40.0 / max(uK, 0.25)) * uUnit;
        float n = max(1.0, floor(across / band));
        band = across / n;
        float idx = floor(a / band);
        float f = fract(a / band);
        float spread = 0.65;
        float r = clamp(v * (1.0 + spread) - spread * idx / max(n - 1.0, 1.0), 0.0, 1.0);
        float sw = 0.14;
        float e = r * (1.0 + sw);
        mask = clamp((e - f) / sw, 0.0, 1.0);
        glow = exp(-pow((f - e + sw * 0.5) / (sw * 0.8), 2.0)) * step(0.001, r) * (1.0 - r) * 1.6;
    } else if (uFx == 8) {
        // barrido: una linea de luz descubre la ventana
        float sa = along(p, center, size);
        float w = soft / max(dot(abs(uDir), size), 1.0);
        float e = mix(-w, 1.0 + w, v);
        mask = 1.0 - smoothstep(e - w, e + w, sa);
        glow = exp(-pow((sa - e) / (w * 0.9), 2.0)) * (1.0 - v * v) * 1.8;
        glow += exp(-pow((e - sa) / (w * 5.0), 2.0)) * mask * 0.3 * h;
        glow *= gate;
    } else if (uFx == 9 || uFx == 13) {
        float d = distance(p, uOrigin);
        float r = mix(uRange.x - soft, uRange.y + soft, v);
        if (uFx == 13) {
            // onda: el contenido ondula detras del frente que avanza
            vec2 dv = d > 0.5 ? (p - uOrigin) / d : vec2(0.0);
            float amp = (5.0 + 9.0 * uK) * uUnit * h;
            float wave = sin((d - r) / ((9.0 + 4.0 * uK) * uUnit)) * amp * exp(-max(r - d, 0.0) / (110.0 * uUnit));
            q = p - dv * wave;
            mask = 1.0 - smoothstep(r - soft * 1.6, r + soft * 0.4, d);
            glow = exp(-pow((d - r) / (soft * 0.9), 2.0)) * h * 0.45;
        } else {
            // iris: circulo con borde brillante
            mask = 1.0 - smoothstep(r - soft * 0.5, r + soft * 0.5, d);
            glow = exp(-pow((d - r) / (soft * 0.6), 2.0)) * (1.0 - v * v) * 2.0;
        }
        glow *= gate;
    } else if (uFx == 10) {
        // disolver: ruido con un frente que arde en el acento
        float n = fbm(p / ((34.0 + 26.0 * uK) * uUnit));
        n = mix(n, along(p, center, size), 0.3);
        float edge = 0.08;
        float t = mix(-edge, 1.0 + edge, v);
        mask = clamp((t - n) / 0.012, 0.0, 1.0);
        float burn = 1.0 - clamp((t - n) / edge, 0.0, 1.0);
        glow = burn * mask * 2.2 + (1.0 - clamp((n - t) / (edge * 0.45), 0.0, 1.0)) * (1.0 - mask) * 0.7;
        glow *= gate;
    } else if (uFx == 11) {
        // pixelar: bloques que se achican
        float block = mix(1.0, (14.0 + 34.0 * uK) * uUnit, h * h);
        if (block > 1.5) {
            q = uClip.xy + (floor((p - uClip.xy) / block) + 0.5) * block;
            lod = max(lod, log2(block) - 0.5);
        }
    } else if (uFx == 14) {
        // remolino: torsion que se deshace al llegar
        vec2 o = p - center;
        float d = length(o);
        float R = length(size) * 0.5;
        float ang = h * h * uK * 2.6 * (1.0 - smoothstep(0.0, R, d)) * (uDir.x < 0.0 ? -1.0 : 1.0);
        float cs = cos(ang), sn = sin(ang);
        q = center + vec2(o.x * cs - o.y * sn, o.x * sn + o.y * cs);
    }

    vec4 c;
    if (uFx == 12) {
        // glitch: franjas corridas, separacion RGB, bloques que faltan y parpadeo
        float a = h * clamp(uK, 0.25, 2.0);
        float tb = floor(uTime * 20.0);
        float rowH = (6.0 + 10.0 * hash(vec2(tb, 3.1))) * uUnit;
        float row = floor(p.y / rowH);
        bool shifted = hash(vec2(row, tb)) < a * 0.55;
        if (shifted) q.x += (hash(vec2(row * 1.7, tb + 2.0)) - 0.5) * 80.0 * uUnit * a;
        if (hash(floor(p / (24.0 * uUnit)) + tb * 0.13) < a * 0.16) mask = 0.0;
        float split = (1.5 + 9.0 * a) * uUnit * min(a * 2.0, 1.0);
        vec4 cr = fetch(q + vec2(split, 0.0), lod);
        vec4 cg = fetch(q, lod);
        vec4 cb = fetch(q - vec2(split, 0.0), lod);
        c = vec4(cr.r, cg.g, cb.b, max(cg.a, max(cr.a, cb.a)));
        c.rgb *= 1.0 - 0.18 * a * step(0.5, fract(p.y / (3.0 * uUnit)));
        mask *= 1.0 - 0.35 * a * step(0.72, hash(vec2(tb, 9.0)));
        glow = shifted ? 0.35 * a : 0.0;
    } else {
        c = fetchBlur(q, lod);
    }
    float cover = c.a;
    c *= mask * uAlpha;
    c.rgb += uGlow.rgb * (glow * cover * uGlow.a * uAlpha);
    FragColor = c;
}
)GLSL";

struct Loc {
	GLint display, rect, pivot, scale, move, rot, persp;
	GLint tex, clip, alpha, lod, v, k, time, unit, fx, dir, origin, range, glow, occl, occlN;
};
static Loc L;
static EGLContext s_owner = EGL_NO_CONTEXT;
static GLuint s_prog = 0, s_vao = 0, s_tex = 0, s_fbo = 0;
static int s_texW = 0, s_texH = 0;
static bool s_tried = false;
static double s_lastLayer = 0.0;
static GLint s_prevRead = 0, s_prevDraw = 0;

struct Piece {
	ImVec4 rect;    // con margen
	ImVec4 clip;    // ventana
	bool fixed;     // barra de titulo quieta
	float delay;
	ImVec2 pivot, scale, move;
	float rot[3];
	float persp, alpha, lod, v;
	ImVec2 range;
};
static Piece s_pieces[16];
static int s_pieceCount = 0;
static bool s_needMips = false;
static ImVec2 s_display;
static int s_fbW = 0, s_fbH = 0;

static void ResetGL() {
	s_prog = s_vao = s_tex = s_fbo = 0;
	s_texW = s_texH = 0;
	s_tried = false;
	s_glFailed = false;
}

static void ReleaseLayer() {
	if (s_owner == eglGetCurrentContext() && s_owner != EGL_NO_CONTEXT) {
		if (s_tex) glDeleteTextures(1, &s_tex);
		if (s_fbo) glDeleteFramebuffers(1, &s_fbo);
	}
	s_tex = s_fbo = 0;
	s_texW = s_texH = 0;
}

static bool EnsureGL(int w, int h) {
	EGLContext context = eglGetCurrentContext();
	if (context == EGL_NO_CONTEXT) return false;
	if (context != s_owner) {
		// los objetos de un contexto perdido no se borran en el nuevo
		s_owner = context;
		ResetGL();
	}
	if (!s_tried) {
		s_tried = true;
		GLuint vs = GatyoLiquid::Compile(GL_VERTEX_SHADER, kVertexShader);
		GLuint fs = GatyoLiquid::Compile(GL_FRAGMENT_SHADER, kFragmentShader);
		if (vs && fs) {
			s_prog = glCreateProgram();
			glAttachShader(s_prog, vs);
			glAttachShader(s_prog, fs);
			glLinkProgram(s_prog);
			GLint ok = 0;
			glGetProgramiv(s_prog, GL_LINK_STATUS, &ok);
			if (!ok) {
				glDeleteProgram(s_prog);
				s_prog = 0;
			}
		}
		if (vs) glDeleteShader(vs);
		if (fs) glDeleteShader(fs);
		if (s_prog) {
			glGenVertexArrays(1, &s_vao);
			L.display = glGetUniformLocation(s_prog, "uDisplay");
			L.rect = glGetUniformLocation(s_prog, "uRect");
			L.pivot = glGetUniformLocation(s_prog, "uPivot");
			L.scale = glGetUniformLocation(s_prog, "uScale");
			L.move = glGetUniformLocation(s_prog, "uMove");
			L.rot = glGetUniformLocation(s_prog, "uRot");
			L.persp = glGetUniformLocation(s_prog, "uPersp");
			L.tex = glGetUniformLocation(s_prog, "uTex");
			L.clip = glGetUniformLocation(s_prog, "uClip");
			L.alpha = glGetUniformLocation(s_prog, "uAlpha");
			L.lod = glGetUniformLocation(s_prog, "uLod");
			L.v = glGetUniformLocation(s_prog, "uV");
			L.k = glGetUniformLocation(s_prog, "uK");
			L.time = glGetUniformLocation(s_prog, "uTime");
			L.unit = glGetUniformLocation(s_prog, "uUnit");
			L.fx = glGetUniformLocation(s_prog, "uFx");
			L.dir = glGetUniformLocation(s_prog, "uDir");
			L.origin = glGetUniformLocation(s_prog, "uOrigin");
			L.range = glGetUniformLocation(s_prog, "uRange");
			L.glow = glGetUniformLocation(s_prog, "uGlow");
			L.occl = glGetUniformLocation(s_prog, "uOccl");
			L.occlN = glGetUniformLocation(s_prog, "uOcclN");
		}
	}
	if (!s_prog || !s_vao) {
		s_glFailed = true;
		return false;
	}
	if (s_tex && s_texW == w && s_texH == h) return true;

	GatyoLiquid::GLState state;  // restaura texturas y framebuffers al salir
	if (s_tex) glDeleteTextures(1, &s_tex);
	s_tex = 0;
	// pocos niveles: el desenfoque de movimiento no necesita mas de 32 px
	int levels = 1;
	while (levels < 6 && (ImMax(w, h) >> levels) > 0) levels++;
	glActiveTexture(GL_TEXTURE0);
	glGenTextures(1, &s_tex);
	glBindTexture(GL_TEXTURE_2D, s_tex);
	glTexStorage2D(GL_TEXTURE_2D, levels, GL_RGBA8, w, h);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAX_LEVEL, levels - 1);
	if (!s_fbo) glGenFramebuffers(1, &s_fbo);
	glBindFramebuffer(GL_FRAMEBUFFER, s_fbo);
	glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, s_tex, 0);
	bool complete = glCheckFramebufferStatus(GL_FRAMEBUFFER) == GL_FRAMEBUFFER_COMPLETE;
	if (!complete || glGetError() != GL_NO_ERROR) {
		glDeleteTextures(1, &s_tex);
		glDeleteFramebuffers(1, &s_fbo);
		s_tex = s_fbo = 0;
		s_glFailed = true;
		return false;
	}
	s_texW = w;
	s_texH = h;
	return true;
}

// Al principio de las ventanas capturadas: dibujar en la capa.
static void LayerBegin(const ImDrawList*, const ImDrawCmd*) {
	glGetIntegerv(GL_READ_FRAMEBUFFER_BINDING, &s_prevRead);
	glGetIntegerv(GL_DRAW_FRAMEBUFFER_BINDING, &s_prevDraw);
	glBindFramebuffer(GL_FRAMEBUFFER, s_fbo);
	GLboolean scissor = glIsEnabled(GL_SCISSOR_TEST);
	GLfloat clear[4];
	glGetFloatv(GL_COLOR_CLEAR_VALUE, clear);
	glDisable(GL_SCISSOR_TEST);
	glClearColor(0, 0, 0, 0);
	glClear(GL_COLOR_BUFFER_BIT);
	glClearColor(clear[0], clear[1], clear[2], clear[3]);
	if (scissor) glEnable(GL_SCISSOR_TEST);
}

// Al final: volver a la pantalla y componer las piezas con el efecto.
static void LayerEnd(const ImDrawList*, const ImDrawCmd*) {
	glBindFramebuffer(GL_READ_FRAMEBUFFER, s_prevRead);
	glBindFramebuffer(GL_DRAW_FRAMEBUFFER, s_prevDraw);
	GatyoLiquid::GLState state;
	glActiveTexture(GL_TEXTURE0);
	glBindSampler(0, 0);
	glBindTexture(GL_TEXTURE_2D, s_tex);
	if (s_needMips) glGenerateMipmap(GL_TEXTURE_2D);
	glUseProgram(s_prog);
	glBindVertexArray(s_vao);
	glEnable(GL_BLEND);
	glBlendEquation(GL_FUNC_ADD);
	glBlendFunc(GL_ONE, GL_ONE_MINUS_SRC_ALPHA);  // la capa queda premultiplicada
	glDisable(GL_DEPTH_TEST);
	glDisable(GL_CULL_FACE);
	glDisable(GL_SCISSOR_TEST);
	glViewport(0, 0, s_fbW, s_fbH);

	GatyoPalette pal = GatyoGetPalette();
	float unit = ImMax(scaleGlobal, 0.5f) * uiScale;
	ImVec2 dir = PaDirVec(s.spec.dir);
	glUniform1i(L.tex, 0);
	glUniform2f(L.display, s_display.x, s_display.y);
	glUniform1f(L.k, s.spec.intensity);
	glUniform1f(L.time, (float)fmod(ImGui::GetTime(), 600.0));
	glUniform1f(L.unit, unit);
	glUniform1i(L.fx, s.spec.style);
	glUniform2f(L.dir, dir.x, dir.y);
	glUniform2f(L.origin, s.origin.x, s.origin.y);
	glUniform4f(L.glow, pal.accent.x, pal.accent.y, pal.accent.z, uiPaGlow ? 1.0f : 0.0f);

	ImVec4 occl[16];
	for (int i = 0; i < s_pieceCount; i++) {
		const Piece& pc = s_pieces[i];
		if (pc.alpha <= 0.002f) continue;
		int n = 0;
		for (int j = i + 1; j < s_pieceCount && n < 16; j++) occl[n++] = s_pieces[j].rect;
		glUniform4f(L.rect, pc.rect.x, pc.rect.y, pc.rect.z, pc.rect.w);
		glUniform4f(L.clip, pc.clip.x, pc.clip.y, pc.clip.z, pc.clip.w);
		glUniform2f(L.pivot, pc.pivot.x, pc.pivot.y);
		glUniform2f(L.scale, pc.scale.x, pc.scale.y);
		glUniform2f(L.move, pc.move.x, pc.move.y);
		glUniform3f(L.rot, pc.rot[0], pc.rot[1], pc.rot[2]);
		glUniform1f(L.persp, pc.persp);
		glUniform1f(L.alpha, pc.alpha);
		glUniform1f(L.lod, s_needMips ? pc.lod : 0.0f);
		glUniform1f(L.v, pc.v);
		glUniform2f(L.range, pc.range.x, pc.range.y);
		// la barra quieta no lleva efecto de mascara
		if (pc.fixed) glUniform1i(L.fx, PA_FADE);
		glUniform1i(L.occlN, n);
		if (n > 0) glUniform4fv(L.occl, n, &occl[0].x);
		glDrawArrays(GL_TRIANGLES, 0, 6);
		if (pc.fixed) glUniform1i(L.fx, s.spec.style);
	}
}

// Transformacion y opacidad de una pieza para su visibilidad v (con rebote).
static void Shape(Piece& pc, float v) {
	const PaPhase& spec = s.spec;
	float k = spec.intensity;
	float a = ImSaturate(v);
	float h = 1.0f - v;               // ocultamiento (negativo en el rebote)
	float hs = ImMax(h, 0.0f);
	float vs = v > 1.0f ? 1.0f + (v - 1.0f) * 0.35f : v;  // escala: rebote suave
	ImVec2 c((pc.clip.x + pc.clip.z) * 0.5f, (pc.clip.y + pc.clip.w) * 0.5f);
	ImVec2 size(pc.clip.z - pc.clip.x, pc.clip.w - pc.clip.y);
	ImVec2 d = PaDirVec(spec.dir);
	float unit = ImMax(scaleGlobal, 0.5f) * uiScale;
	float blur = uiPaBlur ? 1.0f : 0.0f;

	pc.pivot = c;
	pc.scale = ImVec2(1, 1);
	pc.move = ImVec2(0, 0);
	pc.rot[0] = pc.rot[1] = pc.rot[2] = 0.0f;
	pc.persp = ImMax(s_display.x, s_display.y) * 0.9f;
	pc.alpha = 1.0f;
	pc.lod = 0.0f;
	pc.v = v;
	if (pc.fixed) {
		pc.v = 1.0f;
		return;
	}
	switch (spec.style) {
		case PA_NONE:
			pc.alpha = a;
			break;
		case PA_FADE:
			pc.alpha = a;
			pc.lod = blur * hs * 2.5f * k;
			break;
		case PA_ZOOM: {
			float sc = 1.0f - 0.14f * k * (1.0f - vs);
			pc.scale = ImVec2(sc, sc);
			pc.alpha = powf(a, 0.7f);
			pc.lod = blur * hs * 3.0f * k;
			break;
		}
		case PA_EMERGE: {
			float start = ImMax(0.02f, 1.0f - 0.96f * k);
			float sc = ImMax(0.02f, start + (1.0f - start) * vs);
			pc.scale = ImVec2(sc, sc);
			if (uiPaFromTouch) pc.pivot = s.origin;
			pc.alpha = ImSaturate(v * 2.5f);
			pc.lod = blur * hs * 4.0f;
			break;
		}
		case PA_SLIDE: {
			float dist = (d.x != 0.0f ? size.x : size.y) * 0.3f * k + 30.0f * unit;
			pc.move = ImVec2(-d.x * dist * h, -d.y * dist * h);
			float sc = 1.0f - 0.03f * hs;
			pc.scale = ImVec2(sc, sc);
			pc.alpha = ImSaturate(v * 1.5f);
			pc.lod = blur * hs * 2.0f;
			break;
		}
		case PA_FLIP: {
			// bisagra en el borde de donde sale; el resto se aleja hacia el fondo
			float ang = IM_PI * 0.5f * ImMin(k, 1.2f) * h;
			if (d.y != 0.0f) {
				pc.pivot = ImVec2(c.x, d.y > 0.0f ? pc.clip.y : pc.clip.w);
				pc.rot[0] = d.y > 0.0f ? ang : -ang;
			} else {
				pc.pivot = ImVec2(d.x > 0.0f ? pc.clip.x : pc.clip.z, c.y);
				pc.rot[1] = d.x > 0.0f ? -ang : ang;
			}
			pc.alpha = ImSaturate(v * 3.0f);
			pc.lod = blur * hs * 1.5f;
			break;
		}
		case PA_SWING: {
			float sign = (d.x < 0.0f || d.y < 0.0f) ? -1.0f : 1.0f;
			if (d.x != 0.0f) {
				pc.rot[1] = 0.75f * k * h * sign;
				pc.rot[0] = 0.12f * k * h;
			} else {
				pc.rot[0] = 0.6f * k * h * sign;
				pc.rot[1] = 0.15f * k * h;
			}
			pc.rot[2] = -0.06f * k * h * sign;
			float sc = 1.0f - 0.1f * k * hs;
			pc.scale = ImVec2(sc, sc);
			pc.move = ImVec2(-d.x * 40.0f * unit * k * h, -d.y * 40.0f * unit * k * h);
			pc.alpha = ImSaturate(v * 1.6f);
			pc.lod = blur * hs * 2.0f;
			break;
		}
		case PA_BLINDS: case PA_WIPE: case PA_IRIS: case PA_DISSOLVE: {
			float sc = 1.0f - 0.02f * hs;
			pc.scale = ImVec2(sc, sc);
			break;
		}
		case PA_RIPPLE: {
			float sc = 1.0f - 0.04f * hs;
			pc.scale = ImVec2(sc, sc);
			break;
		}
		case PA_PIXELATE:
			pc.alpha = ImSaturate(v * 1.6f);
			break;
		case PA_GLITCH: {
			pc.alpha = ImSaturate(v * 2.0f);
			// sacudon horizontal por tramos, no por frame
			float tb = floorf((float)ImGui::GetTime() * 20.0f);
			float jitter = fabsf(ImFmod(sinf(tb * 12.9898f) * 43758.5453f, 1.0f));
			pc.move = ImVec2((jitter - 0.5f) * 14.0f * unit * hs * k, 0.0f);
			break;
		}
		case PA_SWIRL: {
			float sc = ImMax(0.05f, 1.0f - 0.55f * ImMin(k, 1.5f) * (1.0f - vs));
			pc.scale = ImVec2(sc, sc);
			pc.rot[2] = h * k * 1.4f * (d.x < 0.0f ? -1.0f : 1.0f);
			pc.alpha = ImSaturate(v * 1.8f);
			pc.lod = blur * hs * 2.5f;
			break;
		}
	}
	pc.lod = ImClamp(pc.lod, 0.0f, 5.0f);
	// distancia del origen a la ventana (iris y onda recorren solo ese tramo)
	float dmin = 0.0f, dmax = 0.0f;
	float dx = ImMax(ImMax(pc.clip.x - s.origin.x, 0.0f), s.origin.x - pc.clip.z);
	float dy = ImMax(ImMax(pc.clip.y - s.origin.y, 0.0f), s.origin.y - pc.clip.w);
	dmin = sqrtf(dx * dx + dy * dy);
	for (int i = 0; i < 4; i++) {
		ImVec2 corner(i & 1 ? pc.clip.z : pc.clip.x, i & 2 ? pc.clip.w : pc.clip.y);
		float ex = corner.x - s.origin.x, ey = corner.y - s.origin.y;
		dmax = ImMax(dmax, sqrtf(ex * ex + ey * ey));
	}
	pc.range = ImVec2(dmin, dmax);
}

// Igual que el vertex shader, para la caja que sigue el desenfoque de Android.
static ImVec2 Project(const Piece& pc, ImVec2 p) {
	float x = (p.x - pc.pivot.x) * pc.scale.x, y = (p.y - pc.pivot.y) * pc.scale.y, z = 0.0f;
	float c = cosf(pc.rot[2]), s_ = sinf(pc.rot[2]);
	float nx = x * c - y * s_, ny = x * s_ + y * c;
	x = nx; y = ny;
	c = cosf(pc.rot[0]); s_ = sinf(pc.rot[0]);
	ny = y * c - z * s_; float nz = y * s_ + z * c;
	y = ny; z = nz;
	c = cosf(pc.rot[1]); s_ = sinf(pc.rot[1]);
	nx = x * c + z * s_; nz = -x * s_ + z * c;
	x = nx; z = nz;
	float w = ImMax(1.0f + z / pc.persp, 0.05f);
	return ImVec2(pc.pivot.x + pc.move.x + x / w, pc.pivot.y + pc.move.y + y / w);
}

static void AddPiece(ImVec4 rect, ImVec4 clip, bool fixed) {
	if (s_pieceCount >= IM_ARRAYSIZE(s_pieces)) return;
	Piece& pc = s_pieces[s_pieceCount++];
	pc = Piece();
	pc.rect = rect;
	pc.clip = clip;
	pc.fixed = fixed;
	pc.delay = 0.0f;
}

// Despues de ImGui::Render(): junta las listas de las ventanas capturadas y
// las envuelve en la capa.
static void Inject(ImDrawData* dd) {
	int frame = ImGui::GetFrameCount();
	bool have = s_rootsFrame == frame && s_roots.Size > 0;
	double now = ImGui::GetTime();
	if (!have || !NeedsLayer() || !LayerUsable() || !dd || dd->CmdListsCount == 0) {
		s_rectOverride.store(false);
		// la capa ocupa memoria de una pantalla entera: se suelta si no se usa
		if (s_tex && now - s_lastLayer > 8.0) ReleaseLayer();
		return;
	}
	int fbW = (int)(dd->DisplaySize.x * dd->FramebufferScale.x);
	int fbH = (int)(dd->DisplaySize.y * dd->FramebufferScale.y);
	if (fbW <= 0 || fbH <= 0 || !EnsureGL(fbW, fbH)) return;
	s_lastLayer = now;
	s_fbW = fbW;
	s_fbH = fbH;
	s_display = dd->DisplaySize;

	// lista de dibujo -> raiz capturada
	ImGuiContext& g = *GImGui;
	ImVector<int> owner;
	owner.resize(dd->CmdListsCount);
	for (int n = 0; n < owner.Size; n++) owner[n] = -1;
	for (ImGuiWindow* w : g.Windows) {
		if (!w->Active || w->Hidden) continue;
		int r = -1;
		for (int j = 0; j < s_roots.Size; j++) if (w->RootWindow == s_roots[j].window) r = j;
		if (r < 0) continue;
		for (int n = 0; n < dd->CmdListsCount; n++) {
			if (dd->CmdLists[n] == w->DrawList) { owner[n] = r; break; }
		}
	}

	// las listas capturadas pasan juntas al lugar de la primera; las demas
	// (botones en pantalla, otras ventanas) quedan por encima
	ImVector<ImDrawList*> rest, members;
	int firstSlot = -1;
	int order[16], orderCount = 0;
	for (int j = 0; j < 16; j++) order[j] = -1;
	for (int n = 0; n < dd->CmdListsCount; n++) {
		if (owner[n] < 0) {
			rest.push_back(dd->CmdLists[n]);
			continue;
		}
		if (firstSlot < 0) firstSlot = rest.Size;
		members.push_back(dd->CmdLists[n]);
		bool seen = false;
		for (int j = 0; j < orderCount; j++) if (order[j] == owner[n]) seen = true;
		if (!seen && orderCount < 16) order[orderCount++] = owner[n];
	}
	if (members.empty()) return;

	// piezas en orden de dibujo
	s_pieceCount = 0;
	float unit = ImMax(scaleGlobal, 0.5f) * uiScale;
	for (int o = 0; o < orderCount; o++) {
		const Root& root = s_roots[order[o]];
		ImGuiWindow* w = root.window;
		ImRect wr = w->Rect();
		float pad = (root.panel ? 10.0f : 6.0f) * unit;
		ImVec4 clip(wr.Min.x, wr.Min.y, wr.Max.x, wr.Max.y);
		if (root.panel && s.bodyOnly && !w->Collapsed) {
			ImRect bar = w->TitleBarRect();
			AddPiece(ImVec4(wr.Min.x - pad, bar.Max.y, wr.Max.x + pad, wr.Max.y + pad),
			         ImVec4(wr.Min.x, bar.Max.y, wr.Max.x, wr.Max.y), false);
			AddPiece(ImVec4(wr.Min.x - pad, wr.Min.y - pad, wr.Max.x + pad, bar.Max.y), ImVec4(bar.Min.x, bar.Min.y, bar.Max.x, bar.Max.y), true);
		} else {
			AddPiece(ImVec4(wr.Min.x - pad, wr.Min.y - pad, wr.Max.x + pad, wr.Max.y + pad), clip, false);
		}
	}

	// cascada: retraso segun la distancia al origen (solo ClickGUI)
	float maxDelay = 0.0f;
	if (s.target == T_CG && uiPaStagger > 0.001f && s_pieceCount > 1) {
		float far = 1.0f;
		for (int i = 0; i < s_pieceCount; i++) {
			const Piece& pc = s_pieces[i];
			ImVec2 c((pc.clip.x + pc.clip.z) * 0.5f, (pc.clip.y + pc.clip.w) * 0.5f);
			far = ImMax(far, sqrtf(ImLengthSqr(ImVec2(c.x - s.origin.x, c.y - s.origin.y))));
		}
		for (int i = 0; i < s_pieceCount; i++) {
			Piece& pc = s_pieces[i];
			ImVec2 c((pc.clip.x + pc.clip.z) * 0.5f, (pc.clip.y + pc.clip.w) * 0.5f);
			pc.delay = uiPaStagger * 0.55f * sqrtf(ImLengthSqr(ImVec2(c.x - s.origin.x, c.y - s.origin.y))) / far;
			maxDelay = ImMax(maxDelay, pc.delay);
		}
	}

	s_needMips = false;
	ImVec2 bbMin(FLT_MAX, FLT_MAX), bbMax(-FLT_MAX, -FLT_MAX);
	for (int i = 0; i < s_pieceCount; i++) {
		Piece& pc = s_pieces[i];
		float t = maxDelay > 0.0f ? ImSaturate((s.p - pc.delay) / (1.0f - maxDelay)) : s.p;
		Shape(pc, PaEaseValue(s.spec.ease, t));
		if (pc.lod > 0.01f || (s.spec.style == PA_PIXELATE && pc.v < 0.999f)) s_needMips = true;
		if (pc.alpha > 0.02f) {
			for (int k = 0; k < 4; k++) {
				ImVec2 corner(k & 1 ? pc.clip.z : pc.clip.x, k & 2 ? pc.clip.w : pc.clip.y);
				ImVec2 q = Project(pc, corner);
				bbMin = ImMin(bbMin, q);
				bbMax = ImMax(bbMax, q);
			}
		}
	}
	// el desenfoque y la zona tactil de Android siguen al panel (en el
	// ClickGUI ya ocupan toda la pantalla)
	if (s.target == T_PANEL && bbMax.x > bbMin.x && s_roots.Size > 0) {
		s_rectWindow.store(s_roots[0].window);
		s_rectX.store((int)bbMin.x);
		s_rectY.store((int)bbMin.y);
		s_rectW.store((int)(bbMax.x - bbMin.x));
		s_rectH.store((int)(bbMax.y - bbMin.y));
		s_rectOverride.store(true);
	} else {
		s_rectOverride.store(false);
	}

	// callbacks: enlazar la capa antes de la primera lista y componerla
	// despues de la ultima
	ImDrawCmd cmd;
	cmd.ClipRect = ImVec4(0, 0, dd->DisplaySize.x, dd->DisplaySize.y);
	cmd.UserCallback = LayerBegin;
	members[0]->CmdBuffer.push_front(cmd);
	ImDrawList* last = members.back();
	cmd.IdxOffset = (unsigned int)last->IdxBuffer.Size;
	cmd.UserCallback = LayerEnd;
	last->CmdBuffer.push_back(cmd);
	cmd.UserCallback = ImDrawCallback_ResetRenderState;
	last->CmdBuffer.push_back(cmd);

	ImVector<ImDrawList*> lists;
	lists.reserve(dd->CmdListsCount);
	for (int n = 0; n < firstSlot; n++) lists.push_back(rest[n]);
	for (ImDrawList* list : members) lists.push_back(list);
	for (int n = firstSlot; n < rest.Size; n++) lists.push_back(rest[n]);
	for (int n = 0; n < lists.Size && n < dd->CmdLists.Size; n++) dd->CmdLists[n] = lists[n];
}

}  // namespace PanelAnim

// ---------------------------------------------------------------------------
// Enganches del modo Panel (menu.h)
// ---------------------------------------------------------------------------

// Antes de Begin del panel: el toque en la barra no pliega al instante, empieza
// el cierre animado; al terminar se pliega de verdad.
void PanelAnimPanelPreBegin(const char* title) {
	using namespace PanelAnim;
	Tick(T_PANEL);
	int frame = ImGui::GetFrameCount();
	s_panelAppeared = s_panelLastFrame != frame - 1;
	s_panelLastFrame = frame;
	ImGuiWindow* w = ImGui::FindWindowByName(title);
	if (!w) return;
	if (s.closedEvent) ImGui::SetNextWindowCollapsed(true, ImGuiCond_Always);
	if (w->WantCollapseToggle && Wanted()) {
		ImRect bar = w->TitleBarRect();
		ImVec2 click = ImGui::GetIO().MouseClickedPos[ImGuiMouseButton_Left];
		ImVec2 origin(uiPaFromTouch && bar.Contains(click) ? click.x : bar.GetCenter().x, bar.Max.y);
		if (!w->Collapsed) {
			// a mitad de un cierre, otro toque lo vuelve a abrir
			if (s.dir < 0) {
				w->WantCollapseToggle = false;
				Open(origin, true, false);
			} else if (Close(origin, true)) {
				w->WantCollapseToggle = false;
			}
		} else {
			Open(origin, true, true);  // Begin lo despliega en este frame
		}
	}
}

// Despues de Begin: captura el panel y sigue los cambios que no pasaron por la
// barra (doble toque, primera aparicion).
void PanelAnimPanelPostBegin() {
	using namespace PanelAnim;
	ImGuiWindow* w = ImGui::GetCurrentWindow();
	if (!w) return;
	if (w->Collapsed) {
		if (s.dir != 0 || s.p > 0.0f) {
			s.p = 0.0f;
			s.dir = 0;
			s.demo = 0;
		}
		return;
	}
	if (s_panelAppeared && Wanted()) {
		Open(w->Rect().GetCenter(), false, true);
	} else if (s.dir == 0 && s.p <= 0.0f && s.demo == 0) {
		ImRect bar = w->TitleBarRect();
		Open(ImVec2(bar.GetCenter().x, bar.Max.y), true, true);
	}
	Capture(w, true);
}

// Opacidad del panel: con la capa, ella hace la entrada; sin capa (o si no se
// pudo crear) queda el fundido de siempre.
float PanelAnimPanelAlpha(float base) {
	using namespace PanelAnim;
	if (LayerUsable()) return 1.0f;
	if (Wanted() && Animating()) return base * Visibility();
	return base;
}

// ---------------------------------------------------------------------------
// Enganches del ClickGUI (clickgui_gatyo.h)
// ---------------------------------------------------------------------------

// Una vez por frame, antes de dibujar el ClickGUI. Cierra de verdad al
// terminar la animacion y anima la primera aparicion.
void PanelAnimCgFrame(bool* open, double* openTime, ImVec2 center) {
	using namespace PanelAnim;
	Tick(T_CG);
	if (s.closedEvent && *open) {
		*open = false;
		*openTime = ImGui::GetTime();
		s_bubblePopAt = ImGui::GetTime();
	}
	int frame = ImGui::GetFrameCount();
	if (*open) {
		bool appeared = s_cgLastFrame != frame - 1;
		s_cgLastFrame = frame;
		if (appeared && Wanted() && s.dir == 0) Open(center, false, true);
	} else if (s.dir != 0 || s.p > 0.0f) {
		s.p = 0.0f;
		s.dir = 0;
		s.demo = 0;
	}
}

void PanelAnimCgOpen(ImVec2 origin) {
	PanelAnim::Open(origin, false, true);
}

// false: no hay animacion, quien llama cierra al instante.
bool PanelAnimCgClose(ImVec2 origin) {
	return PanelAnim::Close(origin, false);
}

void PanelAnimCapture(ImGuiWindow* w) {
	PanelAnim::Capture(w, false);
}

// Opacidad del fondo atenuado del ClickGUI (no entra en la capa).
float PanelAnimBackdropAlpha() {
	using namespace PanelAnim;
	return Animating() && Wanted() ? Visibility() : 1.0f;
}

// Opacidad de las ventanas del ClickGUI: igual que el panel.
float PanelAnimCgAlpha(float base) {
	return PanelAnimPanelAlpha(base);
}

// Cerrandose (animacion hacia la burbuja): la ventana sigue dibujada y su zona
// tactil sigue puesta, pero ya no debe recibir toques.
bool PanelAnimCgClosing() {
	using namespace PanelAnim;
	return s.target == T_CG && s.dir < 0 && !s.demo;
}

// Escala de la burbuja al aparecer despues de cerrar (salta con un rebote).
float PanelAnimBubblePop() {
	using namespace PanelAnim;
	if (!Wanted()) return 1.0f;
	float t = (float)(ImGui::GetTime() - s_bubblePopAt) / (0.32f / ImMax(uiAnimSpeed, 0.05f));
	if (t >= 1.0f) return 1.0f;
	return ImMax(0.0f, PaEaseValue(PE_BACK, t));
}

// ---------------------------------------------------------------------------
// Puente con Java (Platform2.getWindowRect / getBlurRadius)
// ---------------------------------------------------------------------------
float PanelAnimBlurFactor() {
	return PanelAnim::s_blurFactor.load();
}

void PanelAnimTouchRect(const void* window, int* x, int* y, int* w, int* h) {
	using namespace PanelAnim;
	if (!s_rectOverride.load() || s_rectWindow.load() != window) return;
	*x = s_rectX.load();
	*y = s_rectY.load();
	*w = s_rectW.load();
	*h = s_rectH.load();
}

void PanelAnimInject(ImDrawData* dd) {
	if (panic) return;
	PanelAnim::Inject(dd);
}

// ---------------------------------------------------------------------------
// Ajustes (pagina Apariencia y ventana del ClickGUI)
// ---------------------------------------------------------------------------
static const StrId kPaStyleNames[PA_COUNT] = {
	S_PaFxNone, S_PaFxFade, S_PaFxZoom, S_PaFxEmerge, S_PaFxSlide, S_PaFxFlip, S_PaFxSwing, S_PaFxBlinds,
	S_PaFxWipe, S_PaFxIris, S_PaFxDissolve, S_PaFxPixelate, S_PaFxGlitch, S_PaFxRipple, S_PaFxSwirl,
};
static const StrId kPaStyleDesc[PA_COUNT] = {
	S_PaDescNone, S_PaDescFade, S_PaDescZoom, S_PaDescEmerge, S_PaDescSlide, S_PaDescFlip, S_PaDescSwing, S_PaDescBlinds,
	S_PaDescWipe, S_PaDescIris, S_PaDescDissolve, S_PaDescPixelate, S_PaDescGlitch, S_PaDescRipple, S_PaDescSwirl,
};
static const StrId kPaEaseNames[PE_COUNT] = {
	S_PaEaseSmooth, S_PaEaseExpo, S_PaEaseBack, S_PaEaseElastic, S_PaEaseBounce, S_PaEaseSine, S_PaEaseLinear,
};
static const StrId kPaDirNames[PD_COUNT] = {S_PaDirDown, S_PaDirUp, S_PaDirLeft, S_PaDirRight};

struct PaPreset {
	StrId name;
	PaPhase open, close;
	bool mirror, blur, glow;
	float stagger;
};
static const PaPreset kPaPresets[] = {
	{S_PaPresetSubtle,     {PA_ZOOM, PE_SMOOTH, PD_DOWN, 0.30f, 0.8f},    {PA_ZOOM, PE_SMOOTH, PD_DOWN, 0.20f, 0.8f},     true,  true,  false, 0.25f},
	{S_PaPresetElegant,    {PA_EMERGE, PE_BACK, PD_DOWN, 0.42f, 1.0f},    {PA_EMERGE, PE_SMOOTH, PD_DOWN, 0.26f, 1.0f},   true,  true,  true,  0.35f},
	{S_PaPresetCinematic,  {PA_FLIP, PE_EXPO, PD_DOWN, 0.65f, 1.0f},      {PA_FLIP, PE_SMOOTH, PD_DOWN, 0.38f, 1.0f},     true,  true,  true,  0.45f},
	{S_PaPresetFuturistic, {PA_GLITCH, PE_EXPO, PD_DOWN, 0.50f, 1.0f},    {PA_DISSOLVE, PE_SMOOTH, PD_DOWN, 0.45f, 1.0f}, false, false, true,  0.30f},
	{S_PaPresetMagic,      {PA_IRIS, PE_SMOOTH, PD_DOWN, 0.55f, 1.0f},    {PA_SWIRL, PE_SMOOTH, PD_RIGHT, 0.40f, 1.0f},   false, true,  true,  0.40f},
	{S_PaPresetPlayful,    {PA_SLIDE, PE_ELASTIC, PD_DOWN, 0.70f, 1.0f},  {PA_ZOOM, PE_BACK, PD_DOWN, 0.25f, 1.2f},       false, true,  true,  0.50f},
};

static void PaApplyPreset(const PaPreset& preset) {
	uiPaPhase[0] = preset.open;
	uiPaPhase[1] = preset.close;
	uiPaMirror = preset.mirror;
	uiPaBlur = preset.blur;
	uiPaGlow = preset.glow;
	uiPaStagger = preset.stagger;
	uiPaEnabled = true;
}

// Cierra y vuelve a abrir el menu sin plegarlo, para ver la animacion.
static void PaPreview() {
	using namespace PanelAnim;
	if (!LayerUsable() || s.target == T_NONE || s.dir != 0 || s.p < 0.999f) return;
	ImVec2 origin(screenWidth * 0.5f, screenHeight * 0.5f);
	bool bodyOnly = false;
	if (s.target == T_PANEL && !s_roots.empty()) {
		ImRect bar = s_roots[0].window->TitleBarRect();
		origin = ImVec2(bar.GetCenter().x, bar.Max.y);
		bodyOnly = true;
	} else if (s.target == T_CG) {
		origin = s.origin.x > 0.0f || s.origin.y > 0.0f ? s.origin : origin;
	}
	s.spec = PhaseFor(-1);
	s.origin = origin;
	s.bodyOnly = bodyOnly;
	s.dir = -1;
	s.demo = 1;
}

static void PaPhaseControls(int i, float width, bool narrow) {
	PaPhase& ph = uiPaPhase[i];
	ImGui::PushID(i);
	ImGui::PushItemWidth(width);
	if (i == 1) {
		GatyoSwitch(TL(S_PaMirror), &uiPaMirror);
		if (uiPaMirror) MutedText(T(S_PaMirrorHint));
	}
	bool full = i == 0 || !uiPaMirror;
	if (full) {
		if (narrow) MutedText(T(S_PaStyle));
		ComboT(narrow ? "##style" : TL(S_PaStyle), &ph.style, kPaStyleNames, PA_COUNT);
		MutedText(T(kPaStyleDesc[ph.style]));
		if (ph.style != PA_NONE) {
			if (narrow) MutedText(T(S_PaEase));
			ComboT(narrow ? "##ease" : TL(S_PaEase), &ph.ease, kPaEaseNames, PE_COUNT);
			if (PaUsesDir(ph.style)) {
				if (narrow) MutedText(T(S_PaDir));
				ComboT(narrow ? "##dir" : TL(S_PaDir), &ph.dir, kPaDirNames, PD_COUNT);
			}
		}
	}
	if (!full || ph.style != PA_NONE) {
		if (narrow) MutedText(T(S_PaTime));
		float ms = ph.time * 1000.0f;
		if (ImGui::SliderFloat(narrow ? "##time" : TL(S_PaTime), &ms, 100.0f, 1500.0f, "%.0f ms")) ph.time = ms / 1000.0f;
	}
	if (full && ph.style != PA_NONE) {
		if (narrow) MutedText(T(S_PaIntensity));
		ImGui::SliderFloat(narrow ? "##intensity" : TL(S_PaIntensity), &ph.intensity, 0.25f, 2.0f, "%.2fx");
		Tip(S_TipPaIntensity);
	}
	ImGui::PopItemWidth();
	ImGui::PopID();
}

// width: ancho de los controles (-1 = todo el ancho, ClickGUI). narrow:
// etiquetas arriba del control, para ventanas angostas.
void DrawPanelAnimSettings(float width, bool narrow) {
	ImGui::PushID("panelanim");
	SectionTitle(S_PaSection);
	GatyoSwitch(TL(S_PaEnabled), &uiPaEnabled);
	if (!uiAnimations) MutedText(T(S_PaNeedsAnimations));
	else if (PanelAnim::s_glFailed) MutedText(T(S_PaUnsupported));
	ImGui::BeginDisabled(!uiPaEnabled || !uiAnimations);

	// preajustes en filas que se parten segun el ancho
	if (narrow) MutedText(T(S_PaPresets));
	else ImGui::TextUnformatted(T(S_PaPresets));
	ImGuiStyle& style = ImGui::GetStyle();
	float avail = ImGui::GetContentRegionAvail().x;
	float x = 0.0f;
	for (int i = 0; i < IM_ARRAYSIZE(kPaPresets); i++) {
		const char* label = T(kPaPresets[i].name);
		float w = ImGui::CalcTextSize(label).x + style.FramePadding.x * 2.0f;
		if (i > 0 && x + style.ItemSpacing.x + w <= avail) ImGui::SameLine();
		else if (i > 0) x = 0.0f;
		x += (x > 0.0f ? style.ItemSpacing.x : 0.0f) + w;
		ImGui::PushID(i);
		if (ImGui::Button(label)) {
			PaApplyPreset(kPaPresets[i]);
			Notify(TF(S_PaNotifyPreset, label).c_str(), NOTIFY_INFO);
			PaPreview();
		}
		ImGui::PopID();
	}

	if (ImGui::BeginTabBar("##pa_tabs")) {
		if (ImGui::BeginTabItem(TL(S_PaTabOpen))) {
			PaPhaseControls(0, width, narrow);
			ImGui::EndTabItem();
		}
		if (ImGui::BeginTabItem(TL(S_PaTabClose))) {
			PaPhaseControls(1, width, narrow);
			ImGui::EndTabItem();
		}
		ImGui::EndTabBar();
	}

	GatyoSwitch(TL(S_PaFromTouch), &uiPaFromTouch);
	Tip(S_TipPaFromTouch);
	GatyoSwitch(TL(S_PaBlur), &uiPaBlur);
	GatyoSwitch(TL(S_PaGlow), &uiPaGlow);
	ImGui::PushItemWidth(width);
	if (narrow) MutedText(T(S_PaStagger));
	ImGui::SliderFloat(narrow ? "##stagger" : TL(S_PaStagger), &uiPaStagger, 0.0f, 1.0f, "%.2f");
	Tip(S_TipPaStagger);
	ImGui::PopItemWidth();
	if (AccentButton(TL(S_PaPreview), ImVec2(narrow ? -1.0f : 0.0f, 0.0f))) PaPreview();
	MutedText(T(S_PaHint));
	ImGui::EndDisabled();
	ImGui::PopID();
}
