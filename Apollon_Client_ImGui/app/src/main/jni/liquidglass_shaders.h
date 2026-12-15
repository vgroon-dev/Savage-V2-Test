#pragma once
// Port of GatoClient Lexical/Renderer/LiquidGlass.cpp (HLSL -> GLSL ES 3.0).
// Same SDF, smooth unions, hole subtraction, rounded lens field, convex
// refraction, RGB dispersion, adaptive contrast, point light and rim shading.
namespace GatyoLiquid {
static const char* kVertexShader = R"GLSL(#version 300 es
precision highp float;
uniform vec4 uBounds, uDisplay;
const vec2 corners[6] = vec2[6](vec2(0,0),vec2(1,0),vec2(1,1),vec2(0,0),vec2(1,1),vec2(0,1));
void main() {
    vec2 p = mix(uBounds.xy, uBounds.zw, corners[gl_VertexID]);
    vec2 ndc = (p-uDisplay.xy)/uDisplay.zw*2.0-1.0;
    gl_Position = vec4(ndc.x,-ndc.y,0,1);
}
)GLSL";
static const char* kFragmentShader = R"GLSL(#version 300 es
precision highp float;
precision highp int;
#define saturate(x) clamp(x, 0.0, 1.0)
uniform vec4 shapes[16], shapeR[16];
uniform vec4 tint, p0, p1, p2, p3, p4, hole, holeP;
uniform sampler2D uWorld, uOverlay, uGuiSource;
uniform vec4 uWorldRect, uDisplay;
uniform vec2 uScale;
uniform bool uHasWorld, uHasOverlay, uHasGuiSource;
uniform float uBlur, uWorldLod, uGuiLod;
uniform float uCurvature;
uniform int uQuality;
out vec4 FragColor;
float pixelBlur;
float sdRoundBox(vec2 p, vec4 r, float rad)
{
    vec2 c = (r.xy + r.zw) * 0.5;
    vec2 hs = max((r.zw - r.xy) * 0.5, 0.0);
    rad = clamp(rad, 0.0, min(hs.x, hs.y));
    vec2 q = abs(p - c) - hs + rad;
    return length(max(q, 0.0)) + min(max(q.x, q.y), 0.0) - rad;
}

float smin(float a, float b, float k)
{
    float h = saturate(0.5 + 0.5 * (b - a) / k);
    return mix(b, a, h) - k * h * (1.0 - h);
}

// minR: radio minimo de las esquinas. La forma real usa 0; el campo de la lente
// usa el ancho del bisel: con radio < bisel la distancia interior tiene un
// pliegue en la diagonal de cada esquina y la lente se cortaba en dos (costura
// en las esquinas al subir el bisel).
float sceneSdfR(vec2 p, float minR)
{
    int n = int(p3.w);
    float k = p1.y;
    float d = sdRoundBox(p, shapes[0], max(shapeR[0].x, minR));
    for (int i = 1; i < n; i++) {
        float di = sdRoundBox(p, shapes[i], max(shapeR[i].x, minR));
        // shapeR.y = 1: union dura. Las ventanas fundidas NO se deforman entre
        // ellas; solo los puentes (shapeR.y = 0) se mezclan con smooth-min.
        d = (k > 0.01 && shapeR[i].y < 0.5) ? smin(d, di, k) : min(d, di);
    }
    // Hueco (marco de cristal alrededor de una vista previa): resta de SDF.
    if (holeP.y > 0.5)
        d = max(d, -sdRoundBox(p, hole, max(holeP.x, minR)));
    return d;
}

float sceneSdf(vec2 p) { return sceneSdfR(p, 0.0); }

vec3 sampleRaw(vec2 target, vec2 basePos, vec4 uv0)
{
    target = clamp(target, vec2(0.5), p2.zw - 0.5);
    vec2 uv = (target - uWorldRect.xy) / max(uWorldRect.zw, vec2(1.0));
    float blurBias = log2(max(pixelBlur,1.0)/max(uBlur,1.0));
    vec3 world = uHasWorld ? textureLod(uWorld, clamp(uv, 0.0, 1.0), max(0.0,uWorldLod+blurBias)).rgb : tint.rgb;
    // Snapshot of already rendered ImGui, cropped per lens. This also bends
    // custom wallpapers, neighboring controls and underlying text correctly.
    vec2 overlayUV = (target - uDisplay.xy) / uDisplay.zw;
    vec4 over = uHasOverlay ? texture(uOverlay, vec2(overlayUV.x, 1.0-overlayUV.y)) : vec4(0.0);
    vec3 base = over.rgb + world * (1.0 - over.a); // ImGui framebuffer is premultiplied
    vec4 gui = uHasGuiSource ? textureLod(uGuiSource, vec2(overlayUV.x, 1.0-overlayUV.y), max(0.0,uGuiLod+blurBias)) : vec4(0.0);
    return gui.rgb + base * (1.0-gui.a);
}

vec3 sampleScene(vec2 q, vec2 basePos, vec4 uv0) {
    if (pixelBlur < 0.1) return sampleRaw(q,basePos,uv0);
    vec2 x = vec2(pixelBlur * .55,0.0), y = x.yx;
    vec3 c = sampleRaw(q,basePos,uv0)*4.0;
    c += sampleRaw(q+x,basePos,uv0)+sampleRaw(q-x,basePos,uv0);
    c += sampleRaw(q+y,basePos,uv0)+sampleRaw(q-y,basePos,uv0);
    if (uQuality < 2) return c/8.0;
    c += sampleRaw(q+x+y,basePos,uv0)+sampleRaw(q-x-y,basePos,uv0);
    c += sampleRaw(q+x-y,basePos,uv0)+sampleRaw(q-x+y,basePos,uv0);
    return c/12.0;
}

float luma(vec3 c) { return dot(c, vec3(0.2126, 0.7152, 0.0722)); }

vec4 glass(vec2 p)
{
    vec4 uv0 = vec4(0.0);
    float d = sceneSdf(p);
    float bevel = max(p0.y, 1.0);
    float opacity = p1.w;

    // Sombra: la misma SDF corrida hacia abajo, caida cuadratica. Hasta 1 solo
    // oscurece; por encima tambien se agranda y se aleja (sombra "flotante").
    // Solo se evalua donde puede verse: fuera de la forma (o bajo un cristal
    // translucido en un fundido) y dentro de su alcance: la SDF es
    // 1-Lipschitz, mas lejos que radio + desplazamiento no llega nada.
    float shadowA = 0.0;
    if (p1.z > 0.001 && (d > -0.5 || opacity < 0.999)) {
        float sk = max(1.0, 0.5 + 0.5 * p1.z);
        float sr = (5.0 + bevel * 0.7) * sk;
        float soff = (2.0 + bevel * 0.18) * sk;
        if (d < sr + soff + 1.0) {
            float ds = sceneSdf(p - vec2(0.0, soff));
            float s = saturate(1.0 - max(ds, 0.0) / sr);
            shadowA = min(s * s * p1.z * 0.5, 0.92);
        }
    }

    // p4.w: material strength. < 1 only for the GUI background, which stays
    // solid. Strength fades the tint/frost/lighting toward the SAME refracted
    // sample; blending with any unrefracted copy of the scene (the live game
    // through alpha, or a second raw sample) would show two displaced images.
    // Refraction, curvature and blur never depend on it: opacity 0 is a clear
    // lens that still bends the scene.
    float strength = p4.w;
    float cov = saturate(0.5 - d);
    if (cov <= 0.0)
        return vec4(0.0, 0.0, 0.0, shadowA * opacity * strength);

    float inside = max(-d, 0.0);
    float rimW = 1.1 + bevel * 0.07;

    // Campo de la lente (esquinas con radio >= bisel: sin pliegues). Su normal
    // hacia afuera solo hace falta en el bisel y el borde: el interior plano
    // no se desplaza ni brilla. En el interior profundo ni se evalua: el campo
    // de la lente difiere de la forma real a lo sumo (bisel - radio) * 0.414
    // en las esquinas, asi que mas adentro que 1.42 * bisel ya es meseta
    // (t = 1) y el resultado es identico a evaluarlo.
    float insideL = inside + bevel * 2.0;
    vec2 n = vec2(0.0, -1.0);
    if (inside < bevel * 1.42 + rimW + 1.0) {
        float dl = sceneSdfR(p, bevel);
        insideL = max(-dl, 0.0);
        if (min(inside, insideL) < max(bevel, rimW) + 1.0) {
            vec2 g = vec2(sceneSdfR(p + vec2(1.0, 0.0), bevel) - sceneSdfR(p - vec2(1.0, 0.0), bevel),
                              sceneSdfR(p + vec2(0.0, 1.0), bevel) - sceneSdfR(p - vec2(0.0, 1.0), bevel));
            float gl = length(g);
            if (gl > 1e-4) n = g / gl;
        }
    }

    // Perfil de bisel circular: 0 en el borde, 1 en la meseta.
    float t = saturate(insideL / bevel);
    float h = sqrt(saturate(1.0 - (1.0 - t) * (1.0 - t)));
    float lens = 1.0 - h;

    // Refraccion de lente convexa: el bisel inclinado desvia el rayo hacia el
    // centro, asi que el borde muestra lo que hay mas adentro (lo de detras se
    // estira hacia el borde y las lineas lo siguen curvandose, como el cristal
    // de iOS 26). Igual en todos los lados: solo depende de la normal. Lupa
    // opcional alrededor del centro de la primera forma.
    float disp = p0.x * bevel * lens * 1.25;
    vec2 c0 = (shapes[0].xy + shapes[0].zw) * 0.5;
    vec2 q = c0 + (p - c0) * (1.0 - p4.y);
    vec2 off = -n * disp;

    // Large panes need an optical field across their body, just as a small
    // knob's bevel spans most of its area. This aspheric displacement changes
    // sampling coordinates nonlinearly: it bends lines inside the material,
    // rather than merely adding colored highlights or applying a uniform zoom.
    vec2 halfSize = max((shapes[0].zw-shapes[0].xy)*0.5,vec2(1.0));
    vec2 bodyPos = clamp((p-c0)/halfSize,-1.0,1.0);
    float bodyProfile = 0.25+0.75*dot(bodyPos,bodyPos)*0.5;
    off -= bodyPos * bodyProfile * min(halfSize.x,halfSize.y)*0.24*uCurvature*p0.x;
    // Keep the refracting area clearer. A fixed heavy blur on a large pane
    // otherwise removes the very image details that reveal the curved rays.
    pixelBlur = uBlur * mix(1.0,0.25,max(lens,uCurvature*0.8));

    vec3 col;
    float chroma = p0.z;
    if (chroma > 0.001 && disp > 0.05) {
        float sp = chroma * 0.5;
        col.r = sampleScene(q + off * (1.0 + sp), p, uv0).r;
        col.g = sampleScene(q + off, p, uv0).g;
        col.b = sampleScene(q + off * (1.0 - sp), p, uv0).b;
    } else {
        col = sampleScene(q + off, p, uv0);
    }
    vec3 scene = col;

    // Viveza (saturacion), contraste adaptativo hacia la luminancia del tinte,
    // brillo y tinte.
    float L = luma(col);
    col = max(mix(vec3(L, L, L), col, 1.0 + p1.x), 0.0);
    float L2 = luma(col);
    col += mix(L2, luma(tint.rgb), p4.x) - L2;
    col = saturate(col * p4.z);
    col = mix(col, tint.rgb, tint.a);

    // Luz: direccion fija o hacia un punto (el mouse).
    vec2 ldir = p2.xy;
    if (p3.z > 0.5) {
        vec2 v = p3.xy - p;
        float lv = length(v);
        ldir = lv > 0.001 ? v / lv : vec2(0.0, -1.0);
    }
    float facing = dot(n, ldir);
    float lit = saturate(facing);
    float back = saturate(-facing);
    float rim = p0.w;

    // Sombreado del bisel PAREJO en todo el contorno (el grosor se ve igual de
    // los dos lados); la luz solo suma un brillo extra del lado que la mira y
    // un reflejo menor del opuesto (esquinas opuestas brillan, como en Apple).
    float bevelGlow = lens * lens;
    col += bevelGlow * rim * (0.07 + 0.10 * lit + 0.06 * back);

    // Brillo especular fino pegado al borde.
    float e = saturate(1.0 - inside / rimW);
    e *= e;
    col += rim * e * (0.30 + 0.75 * lit * lit + 0.45 * back * back);

    if (strength < 0.999)
        col = mix(scene, col, strength);

    col = saturate(col);
    float a = cov * opacity;
    float sa = shadowA * opacity * strength * (1.0 - a);
    return vec4(col * a, a + sa);
}

void main() {
    vec2 p = uDisplay.xy + vec2(gl_FragCoord.x/uScale.x, uDisplay.w-gl_FragCoord.y/uScale.y);
    FragColor = glass(p);
}
)GLSL";
}
