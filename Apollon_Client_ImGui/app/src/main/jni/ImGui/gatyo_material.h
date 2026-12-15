#pragma once
#include "imgui.h"
#include <cmath>

// Optional app material hook. Keeping ImGui independent of Android and config
// lets the original controls and their input/navigation behavior stay intact.
namespace GatyoMaterial {
enum Kind { Control, Surface, Knob, Background };
inline bool enabled = false;
inline bool animate = true;
inline bool refractText = false;
inline float elasticity = .6f;
inline float motionSpeed = 1.0f;
// GatoClient's damped spring, integrated in four bounded substeps. A stalled
// frame can't explode the simulation; Reduce Motion snaps to the target.
inline void Spring(float& value, float& velocity, float target) {
    if (!animate) { value=target; velocity=0; return; }
    float el=elasticity;
    float damping=el<=1.f ? 1.f-.62f*el : fmaxf(.04f,.38f-.34f*(el-1.f));
    float stiffness=240.f*motionSpeed;
    float friction=2.f*damping*sqrtf(stiffness);
    float step=fminf(ImGui::GetIO().DeltaTime,.05f)/4.f;
    for(int i=0;i<4;++i) {
        velocity+=(-stiffness*(value-target)-friction*velocity)*step;
        value+=velocity*step;
    }
    if(fabsf(value-target)<.001f && fabsf(velocity)<.01f) { value=target; velocity=0; }
}
inline bool (*paint)(ImDrawList*, ImVec2, ImVec2, ImU32, float, Kind) = nullptr;
// App wallpaper/effects must be composed before title text and other controls.
inline bool (*windowBackground)(ImDrawList*, ImVec2, ImVec2, ImU32, float) = nullptr;
inline bool Draw(ImDrawList* dl, ImVec2 min, ImVec2 max, ImU32 color, float radius, Kind kind = Control) {
    return enabled && paint && paint(dl, min, max, color, radius, kind);
}

// Modo Tarjetas (cardgui_gatyo.h): mientras `cards` esta activo, Checkbox es
// una fila (texto a la izquierda, interruptor a la derecha) y SliderScalar una
// linea fina con perilla redonda y el valor a la derecha. Los colores los
// pone el modo cada frame.
inline bool cards = false;
inline ImVec4 cardOn(1,1,1,1), cardOnKnob(0,0,0,1), cardOff(.2f,.2f,.22f,1), cardOffKnob(.5f,.5f,.52f,1);
inline ImVec4 cardText(1,1,1,1);
// Ultima etiqueta escrita arriba de un control: si el slider va justo debajo,
// pone su valor en esa linea, a la derecha, como "Alcance ....... 32".
inline const void* labelWindow = nullptr;  // draw list de la ventana (no hace falta imgui_internal)
inline int labelFrame = -1;
inline float labelTop = 0, labelBottom = 0, labelWidth = 0;
inline void NoteLabel(const char* text) {
    if (!cards) return;
    labelWindow = ImGui::GetWindowDrawList();
    labelFrame = ImGui::GetFrameCount();
    labelBottom = ImGui::GetItemRectMax().y;
    labelTop = labelBottom - ImGui::GetTextLineHeight();
    labelWidth = ImGui::CalcTextSize(text, NULL, true).x;
}
// Linea de la etiqueta de arriba si el control que empieza en `top` cabe a su
// derecha con `need` px; si no, -1.
inline float LabelLineFor(float top, float left, float right, float need) {
    const ImGuiStyle& style = ImGui::GetStyle();
    if (!cards || labelFrame != ImGui::GetFrameCount() || labelWindow != ImGui::GetWindowDrawList()) return -1.0f;
    if (fabsf(top - (labelBottom + style.ItemSpacing.y)) > 2.0f) return -1.0f;
    if (left + labelWidth + style.ItemInnerSpacing.x * 2.0f + need > right) return -1.0f;
    return labelTop;
}
// Interruptor de pildora. `t` va de 0 (apagado) a 1 (prendido).
inline void CardSwitch(ImDrawList* dl, ImVec2 min, ImVec2 max, float t, bool hovered, float alpha) {
    auto mix = [t](const ImVec4& a, const ImVec4& b) { return ImVec4(a.x + (b.x - a.x) * t, a.y + (b.y - a.y) * t, a.z + (b.z - a.z) * t, a.w + (b.w - a.w) * t); };
    ImVec4 track = mix(cardOff, cardOn);
    ImVec4 knob = mix(cardOffKnob, cardOnKnob);
    track.w *= alpha; knob.w *= alpha;
    float h = max.y - min.y;
    dl->AddRectFilled(min, max, ImGui::ColorConvertFloat4ToU32(track), h * 0.5f);
    if (hovered) dl->AddRectFilled(min, max, ImGui::ColorConvertFloat4ToU32(ImVec4(cardText.x, cardText.y, cardText.z, 0.08f * alpha)), h * 0.5f);
    float inset = h * 0.16f;
    float r = h * 0.5f - inset;
    float x = min.x + inset + r + (max.x - min.x - (inset + r) * 2.0f) * t;
    dl->AddCircleFilled(ImVec2(x, (min.y + max.y) * 0.5f), r, ImGui::ColorConvertFloat4ToU32(knob), 24);
}
}
