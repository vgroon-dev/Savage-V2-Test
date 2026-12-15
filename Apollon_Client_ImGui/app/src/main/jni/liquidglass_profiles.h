#pragma once

namespace GatyoLiquid {
// Material-only presets: custom colors, opacity, corner radii and the chosen
// quality are retained, so applying a preset doesn't reset a personal layout.
struct MaterialPreset {
    int style;
    float refraction, bevel, dispersion, rim, tint, vibrancy, contrast, magnify, brightness, blur, curvature;
};
static const MaterialPreset materialPresets[] = {
    {0,.45f,14,.08f,.40f,.32f,.08f,.65f,.01f,1.00f,6.f,.35f}, // Discreet
    {1,1.15f,24,.20f,.70f,.08f,.15f,.25f,.05f,1.05f,2.f,.70f}, // Clear
    {2,.65f,20,.08f,.45f,.40f,.10f,.65f,.01f,1.00f,16.f,.40f}, // Frosted
    {0,1.70f,36,.70f,1.20f,.12f,.30f,.30f,.10f,1.10f,3.f,1.00f}, // Prismatic
};

static void CopyControlsToBackground() {
    uiLiquidBackgroundStyle=uiLiquidStyle;
    uiLiquidBackgroundRefraction=uiLiquidRefraction;
    uiLiquidBackgroundCurvature=uiLiquidCurvature;
    uiLiquidBackgroundBevel=uiLiquidBevel;
    uiLiquidBackgroundDispersion=uiLiquidDispersion;
    uiLiquidBackgroundRim=uiLiquidRim;
    uiLiquidBackgroundTint=uiLiquidTint;
    uiLiquidBackgroundVibrancy=uiLiquidVibrancy;
    uiLiquidBackgroundContrast=uiLiquidContrast;
    uiLiquidBackgroundMagnify=uiLiquidMagnify;
    uiLiquidBackgroundBrightness=uiLiquidBrightness;
    uiLiquidBackgroundBlur=uiGlassBlur*.35f*uiLiquidBlurScale;
    uiLiquidBackgroundRadius=uiLiquidSurfaceRadius;
    uiLiquidBackgroundCustomTint=uiLiquidCustomTint;
    for(int i=0;i<3;++i) uiLiquidBackgroundTintColor[i]=uiLiquidTintColor[i];
    uiLiquidBackgroundLinked=false;
}

static void ApplyMaterialPreset(int index, bool background) {
    if(index<0 || index>=int(sizeof(materialPresets)/sizeof(materialPresets[0]))) return;
    const MaterialPreset& p=materialPresets[index];
    if(background) {
        uiLiquidBackgroundLinked=false;
        uiLiquidBackgroundStyle=p.style; uiLiquidBackgroundRefraction=p.refraction;
        uiLiquidBackgroundCurvature=p.curvature;
        uiLiquidBackgroundBevel=p.bevel; uiLiquidBackgroundDispersion=p.dispersion;
        uiLiquidBackgroundRim=p.rim; uiLiquidBackgroundTint=p.tint;
        uiLiquidBackgroundVibrancy=p.vibrancy; uiLiquidBackgroundContrast=p.contrast;
        uiLiquidBackgroundMagnify=p.magnify; uiLiquidBackgroundBrightness=p.brightness;
        uiLiquidBackgroundBlur=p.blur;
    } else {
        uiLiquidStyle=p.style; uiLiquidRefraction=p.refraction;
        uiLiquidCurvature=p.curvature;
        uiLiquidBevel=p.bevel; uiLiquidDispersion=p.dispersion;
        uiLiquidRim=p.rim; uiLiquidTint=p.tint;
        uiLiquidVibrancy=p.vibrancy; uiLiquidContrast=p.contrast;
        uiLiquidMagnify=p.magnify; uiLiquidBrightness=p.brightness;
        uiGlassBlur=24; uiLiquidBlurScale=p.blur/8.4f;
    }
}
}
