#pragma once
#include <atomic>
#include <chrono>
#include <cstring>
#include <deque>
#include <mutex>
#include <vector>
#include <EGL/egl.h>
#include <GLES3/gl3.h>
#include "ImGui/gatyo_material.h"
#include "liquidglass_shaders.h"

namespace GatyoLiquid {
constexpr int kMaxShapes = 16;
struct Shape { ImVec4 rect; ImVec4 radius; }; // radius.y: hard union
struct SourceCapture { bool active=false, ready=false; GLint readFbo=0, drawFbo=0; };
struct Draw {
    Shape shapes[kMaxShapes];
    int count = 1;
    ImVec4 tint, p0, p1, p2, p3, p4, hole, holeP, bounds;
    float blur = 0;
    float curvature = 0;
    int quality = 1;
    SourceCapture* source = nullptr;
};
struct Backdrop {
    std::vector<unsigned char> pixels;
    int width = 0, height = 0;
    ImVec4 rect;
    bool pending = false;
    std::chrono::steady_clock::time_point at{};
};
static std::mutex backdropMutex;
static Backdrop backdrop;
static std::atomic<int> captureRate{0};
static std::atomic<bool> hasBackdrop{false};
static std::deque<Draw> commands; // stable addresses until the frame is rendered
static std::deque<SourceCapture> sources;
static EGLContext owner = EGL_NO_CONTEXT;
static GLuint program = 0, vao = 0, world = 0, overlay = 0;
static GLuint sourceTexture = 0, sourceFbo = 0;
static int sourceW = 0, sourceH = 0;
static int overlayW = 0, overlayH = 0, worldW = 0, worldH = 0;
static bool tried = false, ready = false, worldValid = false;
static ImVec4 worldRect;
using GuiPainter = void(*)(ImDrawList*, ImVec2, ImVec2, float);
static GuiPainter guiPainter = nullptr;
static bool guiHasSources = true;

// All GL work runs on the overlay GL thread. PixelCopy only publishes bytes.
static void SubmitBackdrop(const void* data, size_t bytes, int width, int height, ImVec4 rect) {
    if (!data || width < 1 || height < 1 || width > 1920 || height > 1920 || rect.z <= 0 || rect.w <= 0) return;
    const size_t size = size_t(width) * size_t(height) * 4;
    if (bytes < size) return;
    std::lock_guard<std::mutex> lock(backdropMutex);
    backdrop.pixels.assign((const unsigned char*)data, (const unsigned char*)data + size);
    backdrop.width = width; backdrop.height = height; backdrop.rect = rect;
    backdrop.at = std::chrono::steady_clock::now();
    backdrop.pending = true;
}

// Protect the game's/ImGui's bindings, sampler objects, PBO and pixel-store
// state even on allocation/compilation failures or an early return.
struct GLState {
    GLint active, textures[3], samplers[3], prog, vertexArray, viewport[4], scissor[4], readFbo, drawFbo;
    GLint unpack[4], pbo, srcRGB, dstRGB, srcA, dstA, eqRGB, eqA;
    GLboolean blend, depth, cull, scissorTest;
    GLState() {
        glGetIntegerv(GL_ACTIVE_TEXTURE, &active);
        for (int i=0; i<3; ++i) {
            glActiveTexture(GL_TEXTURE0+i);
            glGetIntegerv(GL_TEXTURE_BINDING_2D, &textures[i]);
            glGetIntegerv(GL_SAMPLER_BINDING, &samplers[i]);
        }
        glActiveTexture(active);
        glGetIntegerv(GL_CURRENT_PROGRAM,&prog); glGetIntegerv(GL_VERTEX_ARRAY_BINDING,&vertexArray);
        glGetIntegerv(GL_READ_FRAMEBUFFER_BINDING,&readFbo); glGetIntegerv(GL_DRAW_FRAMEBUFFER_BINDING,&drawFbo);
        glGetIntegerv(GL_VIEWPORT,viewport); glGetIntegerv(GL_SCISSOR_BOX,scissor);
        glGetIntegerv(GL_PIXEL_UNPACK_BUFFER_BINDING,&pbo);
        const GLenum keys[] = {GL_UNPACK_ALIGNMENT,GL_UNPACK_ROW_LENGTH,GL_UNPACK_SKIP_ROWS,GL_UNPACK_SKIP_PIXELS};
        for (int i=0;i<4;++i) glGetIntegerv(keys[i],&unpack[i]);
        glGetIntegerv(GL_BLEND_SRC_RGB,&srcRGB); glGetIntegerv(GL_BLEND_DST_RGB,&dstRGB);
        glGetIntegerv(GL_BLEND_SRC_ALPHA,&srcA); glGetIntegerv(GL_BLEND_DST_ALPHA,&dstA);
        glGetIntegerv(GL_BLEND_EQUATION_RGB,&eqRGB); glGetIntegerv(GL_BLEND_EQUATION_ALPHA,&eqA);
        blend=glIsEnabled(GL_BLEND); depth=glIsEnabled(GL_DEPTH_TEST);
        cull=glIsEnabled(GL_CULL_FACE); scissorTest=glIsEnabled(GL_SCISSOR_TEST);
    }
    ~GLState() {
        for (int i=0;i<3;++i) {
            glActiveTexture(GL_TEXTURE0+i); glBindTexture(GL_TEXTURE_2D,textures[i]); glBindSampler(i,samplers[i]);
        }
        glActiveTexture(active); glUseProgram(prog); glBindVertexArray(vertexArray);
        glBindFramebuffer(GL_READ_FRAMEBUFFER,readFbo); glBindFramebuffer(GL_DRAW_FRAMEBUFFER,drawFbo);
        glBindBuffer(GL_PIXEL_UNPACK_BUFFER,pbo);
        const GLenum keys[] = {GL_UNPACK_ALIGNMENT,GL_UNPACK_ROW_LENGTH,GL_UNPACK_SKIP_ROWS,GL_UNPACK_SKIP_PIXELS};
        for (int i=0;i<4;++i) glPixelStorei(keys[i],unpack[i]);
        glViewport(viewport[0],viewport[1],viewport[2],viewport[3]); glScissor(scissor[0],scissor[1],scissor[2],scissor[3]);
        glBlendFuncSeparate(srcRGB,dstRGB,srcA,dstA); glBlendEquationSeparate(eqRGB,eqA);
        const GLenum caps[]={GL_BLEND,GL_DEPTH_TEST,GL_CULL_FACE,GL_SCISSOR_TEST};
        const GLboolean values[]={blend,depth,cull,scissorTest};
        for(int i=0;i<4;++i) { if(values[i]) glEnable(caps[i]); else glDisable(caps[i]); }
    }
};

static GLuint Compile(GLenum type, const char* source) {
    GLuint shader=glCreateShader(type);
    glShaderSource(shader,1,&source,nullptr); glCompileShader(shader);
    GLint ok=0; glGetShaderiv(shader,GL_COMPILE_STATUS,&ok);
    if (!ok) {
        char log[1024]; glGetShaderInfoLog(shader,sizeof(log),nullptr,log);
        fprintf(stderr,"[Savage Liquid Glass] %s\n",log);
        glDeleteShader(shader); return 0;
    }
    return shader;
}
static void Init() {
    EGLContext context=eglGetCurrentContext();
    if (context==EGL_NO_CONTEXT) return;
    if (owner!=context) {
        // Objects from a lost context must never be deleted in its successor.
        owner=context; program=vao=world=overlay=0;
        sourceTexture=sourceFbo=0; sourceW=sourceH=0;
        overlayW=overlayH=worldW=worldH=0; tried=ready=worldValid=false;
    }
    if (tried) return;
    tried=true;
    GLuint vs=Compile(GL_VERTEX_SHADER,kVertexShader), fs=Compile(GL_FRAGMENT_SHADER,kFragmentShader);
    if (vs && fs) {
        program=glCreateProgram(); glAttachShader(program,vs); glAttachShader(program,fs); glLinkProgram(program);
        GLint ok=0; glGetProgramiv(program,GL_LINK_STATUS,&ok);
        if(!ok) { glDeleteProgram(program); program=0; }
    }
    if(vs) glDeleteShader(vs); if(fs) glDeleteShader(fs);
    if(program) { glGenVertexArrays(1,&vao); ready=vao!=0; }
}
static void Texture(GLuint& texture) {
    if(!texture) glGenTextures(1,&texture);
    glBindTexture(GL_TEXTURE_2D,texture);
    glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_S,GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_T,GL_CLAMP_TO_EDGE);
}
static void Uniform(const char* name, ImVec4 v) { glUniform4f(glGetUniformLocation(program,name),v.x,v.y,v.z,v.w); }

// Render just the wallpaper and procedural effects to a reusable transparent
// layer. The lens samples this layer; raw pixels never leak under the lens or
// outside its rounded shape, and an opacity of zero really hides the result.
static void SourceBegin(const ImDrawList*, const ImDrawCmd* cmd) {
    SourceCapture& source=*(SourceCapture*)cmd->UserCallbackData;
    source.active=source.ready=false;
    const ImDrawData* data=ImGui::GetDrawData();
    int w=int(data->DisplaySize.x*data->FramebufferScale.x), h=int(data->DisplaySize.y*data->FramebufferScale.y);
    if(!ready || w<1 || h<1) return;
    bool complete=false;
    {
        GLState state;
        source.readFbo=state.readFbo; source.drawFbo=state.drawFbo;
        glActiveTexture(GL_TEXTURE2); glBindSampler(2,0); Texture(sourceTexture);
        glBindBuffer(GL_PIXEL_UNPACK_BUFFER,0);
        glPixelStorei(GL_UNPACK_ALIGNMENT,1); glPixelStorei(GL_UNPACK_ROW_LENGTH,0);
        glPixelStorei(GL_UNPACK_SKIP_ROWS,0); glPixelStorei(GL_UNPACK_SKIP_PIXELS,0);
        if(sourceW!=w || sourceH!=h) {
            glTexImage2D(GL_TEXTURE_2D,0,GL_RGBA,w,h,0,GL_RGBA,GL_UNSIGNED_BYTE,nullptr);
            if(glGetError()!=GL_NO_ERROR) { sourceW=sourceH=0; return; }
            sourceW=w; sourceH=h;
        }
        if(!sourceFbo) glGenFramebuffers(1,&sourceFbo);
        glBindFramebuffer(GL_DRAW_FRAMEBUFFER,sourceFbo);
        glFramebufferTexture2D(GL_DRAW_FRAMEBUFFER,GL_COLOR_ATTACHMENT0,GL_TEXTURE_2D,sourceTexture,0);
        complete=glCheckFramebufferStatus(GL_DRAW_FRAMEBUFFER)==GL_FRAMEBUFFER_COMPLETE;
        if(complete) {
            GLfloat clear[4]; glGetFloatv(GL_COLOR_CLEAR_VALUE,clear);
            glDisable(GL_SCISSOR_TEST); glClearColor(0,0,0,0); glClear(GL_COLOR_BUFFER_BIT);
            glClearColor(clear[0],clear[1],clear[2],clear[3]);
        }
    }
    if(complete) { glBindFramebuffer(GL_DRAW_FRAMEBUFFER,sourceFbo); source.active=true; }
}
static void SourceEnd(const ImDrawList*, const ImDrawCmd* cmd) {
    SourceCapture& source=*(SourceCapture*)cmd->UserCallbackData;
    if(!source.active) return;
    glBindFramebuffer(GL_READ_FRAMEBUFFER,source.readFbo); glBindFramebuffer(GL_DRAW_FRAMEBUFFER,source.drawFbo);
    source.active=false;
    GLState state;
    glActiveTexture(GL_TEXTURE2); glBindSampler(2,0); glBindTexture(GL_TEXTURE_2D,sourceTexture);
    glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_LINEAR_MIPMAP_LINEAR);
    glGenerateMipmap(GL_TEXTURE_2D);
    source.ready=glGetError()==GL_NO_ERROR;
}
static SourceCapture* BeginGuiSource(ImDrawList* dl) {
    if(!ready || uiLiquidQuality==0) return nullptr;
    sources.emplace_back();
    dl->AddCallback(SourceBegin,&sources.back());
    dl->AddCallback(ImDrawCallback_ResetRenderState,nullptr);
    return &sources.back();
}
static void EndGuiSource(ImDrawList* dl, SourceCapture* source) {
    if(!source) return;
    dl->AddCallback(SourceEnd,source);
    dl->AddCallback(ImDrawCallback_ResetRenderState,nullptr);
}

static void Render(const ImDrawList*, const ImDrawCmd* cmd) {
    if(!ready) return;
    const Draw& d=*(const Draw*)cmd->UserCallbackData;
    const ImDrawData* data=ImGui::GetDrawData();
    const ImVec2 scale=data->FramebufferScale, origin=data->DisplayPos, size=data->DisplaySize;
    const int w=int(size.x*scale.x), h=int(size.y*scale.y);
    if(w<=0 || h<=0) return;
    // Callbacks don't inherit their command's scissor in the ImGui backend.
    const int x0=ImClamp(int((cmd->ClipRect.x-origin.x)*scale.x),0,w);
    const int y0=ImClamp(int((cmd->ClipRect.y-origin.y)*scale.y),0,h);
    const int x1=ImClamp(int(ceilf((cmd->ClipRect.z-origin.x)*scale.x)),0,w);
    const int y1=ImClamp(int(ceilf((cmd->ClipRect.w-origin.y)*scale.y)),0,h);
    if(x1<=x0 || y1<=y0) return;
    GLState state;
    glActiveTexture(GL_TEXTURE1); glBindSampler(1,0);
    Texture(overlay);
    glBindBuffer(GL_PIXEL_UNPACK_BUFFER,0);
    glPixelStorei(GL_UNPACK_ALIGNMENT,1); glPixelStorei(GL_UNPACK_ROW_LENGTH,0);
    glPixelStorei(GL_UNPACK_SKIP_ROWS,0); glPixelStorei(GL_UNPACK_SKIP_PIXELS,0);
    bool snapshotAvailable=true;
    if(overlayW!=w || overlayH!=h) {
        glTexImage2D(GL_TEXTURE_2D,0,GL_RGBA,w,h,0,GL_RGBA,GL_UNSIGNED_BYTE,nullptr);
        snapshotAvailable=glGetError()==GL_NO_ERROR;
        overlayW=snapshotAvailable?w:0; overlayH=snapshotAvailable?h:0;
    }
    // Copy only the lens neighborhood, never the full screen for each button.
    // Include displacement, blur and magnification when computing its margin.
    const ImVec4& shape=d.shapes[0].rect;
    const float bodyReach=ImMin(shape.z-shape.x,shape.w-shape.y)*.12f*d.curvature*d.p0.x;
    const float margin=d.p0.x*d.p0.y*2.0f+bodyReach+d.blur+ImMax(size.x,size.y)*d.p4.y+4.0f;
    const int left=ImClamp(int((d.bounds.x-origin.x-margin)*scale.x),0,w);
    const int right=ImClamp(int(ceilf((d.bounds.z-origin.x+margin)*scale.x)),0,w);
    const int top=ImClamp(int((d.bounds.y-origin.y-margin)*scale.y),0,h);
    const int bottom=ImClamp(int(ceilf((d.bounds.w-origin.y+margin)*scale.y)),0,h);
    GLint samples=0; glGetIntegerv(GL_SAMPLES,&samples);
    bool copied=snapshotAvailable && samples==0 && right>left && bottom>top;
    if(copied) {
        glCopyTexSubImage2D(GL_TEXTURE_2D,0,left,h-bottom,left,h-bottom,right-left,bottom-top);
        copied=glGetError()==GL_NO_ERROR;
    }
    glActiveTexture(GL_TEXTURE0); glBindSampler(0,0); glBindTexture(GL_TEXTURE_2D,world);
    glActiveTexture(GL_TEXTURE2); glBindSampler(2,0); glBindTexture(GL_TEXTURE_2D,sourceTexture);
    glUseProgram(program); glBindVertexArray(vao);
    glEnable(GL_BLEND); glBlendEquation(GL_FUNC_ADD); glBlendFunc(GL_ONE,GL_ONE_MINUS_SRC_ALPHA);
    glDisable(GL_DEPTH_TEST); glDisable(GL_CULL_FACE); glEnable(GL_SCISSOR_TEST);
    glViewport(0,0,w,h); glScissor(x0,h-y1,x1-x0,y1-y0);
    Uniform("uDisplay",ImVec4(origin.x,origin.y,size.x,size.y)); Uniform("uBounds",d.bounds);
    Uniform("uWorldRect",worldRect);
    glUniform2f(glGetUniformLocation(program,"uScale"),scale.x,scale.y);
    glUniform1i(glGetUniformLocation(program,"uWorld"),0); glUniform1i(glGetUniformLocation(program,"uOverlay"),1);
    glUniform1i(glGetUniformLocation(program,"uGuiSource"),2);
    glUniform1i(glGetUniformLocation(program,"uHasGuiSource"),d.source && d.source->ready);
    glUniform1i(glGetUniformLocation(program,"uHasWorld"),worldValid); glUniform1i(glGetUniformLocation(program,"uHasOverlay"),copied);
    float worldLod=log2f(ImMax(1.f,d.blur*float(worldW)/ImMax(worldRect.z,1.f)));
    glUniform1f(glGetUniformLocation(program,"uWorldLod"),worldLod);
    glUniform1f(glGetUniformLocation(program,"uCurvature"),d.curvature);
    glUniform1f(glGetUniformLocation(program,"uGuiLod"),log2f(ImMax(1.f,d.blur)));
    glUniform1f(glGetUniformLocation(program,"uBlur"),d.blur); glUniform1i(glGetUniformLocation(program,"uQuality"),d.quality);
    ImVec4 rects[kMaxShapes], radii[kMaxShapes];
    for(int i=0;i<d.count;++i) { rects[i]=d.shapes[i].rect; radii[i]=d.shapes[i].radius; }
    glUniform4fv(glGetUniformLocation(program,"shapes"),d.count,&rects[0].x);
    glUniform4fv(glGetUniformLocation(program,"shapeR"),d.count,&radii[0].x);
    Uniform("tint",d.tint); Uniform("p0",d.p0); Uniform("p1",d.p1); Uniform("p2",d.p2);
    Uniform("p3",d.p3); Uniform("p4",d.p4); Uniform("hole",d.hole); Uniform("holeP",d.holeP);
    glDrawArrays(GL_TRIANGLES,0,6);
}

static bool Paint(ImDrawList* dl, ImVec2 min, ImVec2 max, ImU32 color, float radius, GatyoMaterial::Kind kind) {
    if(!uiLiquidGlass) return false;
    const bool background=kind==GatyoMaterial::Background;
    const bool ownBackground=background && !uiLiquidBackgroundLinked;
    const bool surface=kind==GatyoMaterial::Surface || background, knob=kind==GatyoMaterial::Knob;
    ImVec4 fill=ImGui::ColorConvertU32ToFloat4(color);
    // The GUI background covers the live game. Its opacity must not become
    // output alpha: the real (sharp, current) game would then show through
    // under the displaced, blurred and ~20 fps PixelCopy of it, a double image
    // that reads as a hologram. Instead the shader keeps the pane solid and
    // mixes the material with the unrefracted scene; the color alpha (the
    // window fade) stays the coverage.
    const float frame=fill.w, strength=background ? uiLiquidBackgroundOpacity : uiLiquidOpacity;
    fill.w*=strength;
    // A background at opacity 0 is still a clear refracting pane; only its
    // fade (frame) hides it. Elsewhere opacity remains coverage.
    if((background&&ready&&uiLiquidQuality>0?frame:fill.w)<.001f || max.x<=min.x || max.y<=min.y) return true;
    const float size=ImMin(max.x-min.x,max.y-min.y);
    const float unit=ImMax(scaleGlobal,.5f)*uiScale;
    radius=background ? (ownBackground?uiLiquidBackgroundRadius:uiLiquidSurfaceRadius)*unit :
        surface?uiLiquidSurfaceRadius*unit : knob?size*.5f : ImMax(radius,uiLiquidControlRadius*unit);
    radius=ImClamp(radius,0.f,size*.5f);
    const bool customTint=ownBackground?uiLiquidBackgroundCustomTint:uiLiquidCustomTint;
    const float* tintColor=ownBackground?uiLiquidBackgroundTintColor:uiLiquidTintColor;
    float chroma=ImMax(fill.x,ImMax(fill.y,fill.z))-ImMin(fill.x,ImMin(fill.y,fill.z));
    // Neutral materials can be colored; switch tracks and primary actions keep
    // their semantic state color. Perillas remain clear/white.
    if(customTint && !knob && (background || chroma<.15f)) { fill.x=tintColor[0]; fill.y=tintColor[1]; fill.z=tintColor[2]; }
    if(!ready || uiLiquidQuality==0) {
        dl->AddRectFilled(min,max,ImGui::ColorConvertFloat4ToU32(fill),radius);
        dl->AddRect(min,max,IM_COL32(245,245,250,int(65*fill.w)),radius,0,ImMax(1.f,unit));
        return true;
    }
    const int style=ownBackground?uiLiquidBackgroundStyle:uiLiquidStyle;
    const float refraction=ownBackground?uiLiquidBackgroundRefraction:uiLiquidRefraction;
    const float bevel=ImMin((ownBackground?uiLiquidBackgroundBevel:uiLiquidBevel)*unit,size*(surface?.3f:.38f));
    const float dispersion=ownBackground?uiLiquidBackgroundDispersion:uiLiquidDispersion;
    const float rim=ownBackground?uiLiquidBackgroundRim:uiLiquidRim;
    const float vibrancy=ownBackground?uiLiquidBackgroundVibrancy:uiLiquidVibrancy;
    const float contrast=ownBackground?uiLiquidBackgroundContrast:uiLiquidContrast;
    float tintAmount=(ownBackground?uiLiquidBackgroundTint:uiLiquidTint)*(style==1?.55f:style==2?1.6f:1.f);
    Draw d;
    d.shapes[0]={ImVec4(min.x,min.y,max.x,max.y),ImVec4(radius,0,0,0)};
    d.tint=ImVec4(fill.x,fill.y,fill.z,knob?.5f:ImMin(tintAmount,1.f));
    d.p0=ImVec4(refraction,bevel,uiLiquidQuality==2?dispersion:0.0f,rim);
    d.curvature=surface?(ownBackground?uiLiquidBackgroundCurvature:uiLiquidCurvature):0.f;
    d.p1=ImVec4(vibrancy,0,uiHudShadow?uiLiquidShadow*(surface?1.f:.5f):0.0f,background?frame:fill.w);
    const ImGuiIO& io=ImGui::GetIO();
    float angle=uiLiquidLightAngle*3.14159265f/180.f;
    d.p2=ImVec4(cosf(angle),-sinf(angle),io.DisplaySize.x,io.DisplaySize.y);
    const bool point=uiLiquidMouseLight && uiAnimations && ImGui::IsMousePosValid(&io.MousePos);
    d.p3=ImVec4(io.MousePos.x,io.MousePos.y,point?1.0f:0.0f,1);
    float magnify=background?(ownBackground?uiLiquidBackgroundMagnify:uiLiquidMagnify):knob?uiLiquidMagnify:0.f;
    d.p4=ImVec4(contrast,magnify,ownBackground?uiLiquidBackgroundBrightness:uiLiquidBrightness,background?strength:1.f);
    float shadow=d.p1.z>.001f ? (7.f+bevel*.88f)*ImMax(1.f,.5f+.5f*d.p1.z)+2.f : 2.f;
    d.bounds=ImVec4(min.x-shadow,min.y-shadow,max.x+shadow,max.y+shadow);
    float blurScale=style==1?.25f:style==2?1.8f:1.f;
    d.blur=(ownBackground?uiLiquidBackgroundBlur:surface?uiGlassBlur*.35f:ImMin(uiGlassBlur*.12f,3.f))*blurScale*(ownBackground?1.f:uiLiquidBlurScale);
    d.quality=uiLiquidQuality;
    commands.push_back(d);
    dl->AddCallback(Render,&commands.back());
    dl->AddCallback(ImDrawCallback_ResetRenderState,nullptr);
    return true;
}

static bool PaintGuiBackground(ImDrawList* dl, ImVec2 min, ImVec2 max, ImU32 color, SourceCapture* source) {
    if(!uiLiquidGlass || !uiLiquidBackground) return false;
    const size_t before=commands.size();
    Paint(dl,min,max,color,0,GatyoMaterial::Background);
    if(commands.size()>before) commands.back().source=source;
    return true;
}

static bool ComposeGuiBackground(ImDrawList* dl, ImVec2 min, ImVec2 max, ImU32 color, float radius, GuiPainter painter) {
    if(!uiLiquidGlass) return false;
    if(!uiLiquidBackground) {
        Paint(dl,min,max,color,radius,GatyoMaterial::Surface);
        if(painter) painter(dl,min,max,radius);
        return true;
    }
    // Keep source imagery and frame opacity separate. In particular a hidden
    // frame must not leave its unprocessed wallpaper in the output.
    if((color&IM_COL32_A_MASK)==0) return true;
    radius=(uiLiquidBackgroundLinked?uiLiquidSurfaceRadius:uiLiquidBackgroundRadius)*ImMax(scaleGlobal,.5f)*uiScale;
    SourceCapture* source=painter && guiHasSources ? BeginGuiSource(dl) : nullptr;
    int first=dl->VtxBuffer.Size;
    if(painter) painter(dl,min,max,radius);
    if(!source) {
        const float opacity=uiLiquidBackgroundOpacity*ImGui::GetStyle().Alpha;
        for(int i=first;i<dl->VtxBuffer.Size;++i) {
            ImDrawVert& v=dl->VtxBuffer[i];
            int alpha=int(((v.col>>IM_COL32_A_SHIFT)&255)*opacity);
            v.col=(v.col&~IM_COL32_A_MASK)|(ImU32(alpha)<<IM_COL32_A_SHIFT);
        }
    }
    EndGuiSource(dl,source);
    return PaintGuiBackground(dl,min,max,color,source);
}

static bool IsGuiWindow(const ImDrawList* dl) {
    return dl->_OwnerName && (strstr(dl->_OwnerName,"###GatyoMain") || strstr(dl->_OwnerName,"###GatyoIntro"));
}
static bool WindowBackground(ImDrawList* dl, ImVec2 min, ImVec2 max, ImU32 color, float radius) {
    if(!IsGuiWindow(dl) || !guiPainter) return false;
    ImVec4 fill=ImGui::ColorConvertU32ToFloat4(color);
    // Background opacity is its own setting; the title/content fade is kept.
    fill.w=ImGui::GetStyle().Alpha;
    radius=(uiLiquidBackground && !uiLiquidBackgroundLinked ? uiLiquidBackgroundRadius : uiLiquidSurfaceRadius)*ImMax(scaleGlobal,.5f)*uiScale;
    return ComposeGuiBackground(dl,min,max,ImGui::ColorConvertFloat4ToU32(fill),radius,guiPainter);
}

// Up to 16 pieces share one SDF and one framebuffer snapshot, like GatoClient.
// Used for the arraylist staircase; a hard union is available per piece.
static bool Group(ImDrawList* dl, const Shape* shapes, int count, ImU32 color, float fusion) {
    if (!uiLiquidGlass || !shapes || count <= 0) return false;
    count = ImMin(count,kMaxShapes);
    if (!ready || uiLiquidQuality==0) {
        for (int i=0;i<count;++i) Paint(dl,ImVec2(shapes[i].rect.x,shapes[i].rect.y),ImVec2(shapes[i].rect.z,shapes[i].rect.w),color,shapes[i].radius.x,GatyoMaterial::Surface);
        return true;
    }
    ImVec4 bounds=shapes[0].rect;
    for(int i=1;i<count;++i) {
        bounds.x=ImMin(bounds.x,shapes[i].rect.x); bounds.y=ImMin(bounds.y,shapes[i].rect.y);
        bounds.z=ImMax(bounds.z,shapes[i].rect.z); bounds.w=ImMax(bounds.w,shapes[i].rect.w);
    }
    const size_t previous=commands.size();
    Paint(dl,ImVec2(bounds.x,bounds.y),ImVec2(bounds.z,bounds.w),color,shapes[0].radius.x,GatyoMaterial::Surface);
    if(commands.size()==previous) return true;
    Draw& d=commands.back();
    d.count=count; d.p3.w=float(count); d.p1.y=fusion;
    d.curvature=0; // short HUD rows already have a bevel across their height
    d.bounds.x-=fusion*.25f; d.bounds.y-=fusion*.25f; d.bounds.z+=fusion*.25f; d.bounds.w+=fusion*.25f;
    for(int i=0;i<count;++i) d.shapes[i]=shapes[i];
    return true;
}

static bool Ring(ImDrawList* dl, ImVec2 min, ImVec2 max, float thickness, ImU32 color) {
    if (!uiLiquidGlass || !ready || uiLiquidQuality==0) return false;
    const size_t previous=commands.size();
    Paint(dl,ImVec2(min.x-thickness,min.y-thickness),ImVec2(max.x+thickness,max.y+thickness),color,thickness+6,GatyoMaterial::Control);
    if(commands.size()==previous) return true;
    Draw& d=commands.back();
    d.hole=ImVec4(min.x,min.y,max.x,max.y); d.holeP=ImVec4(5,1,0,0);
    d.p0.y=ImMin(d.p0.y,thickness*.5f); d.p1.z=0;
    return true;
}

static void BeginFrame() {
    commands.clear(); sources.clear();
    GatyoMaterial::enabled=uiLiquidGlass;
    GatyoMaterial::animate=uiAnimations;
    GatyoMaterial::refractText=uiLiquidRefractText;
    GatyoMaterial::elasticity=uiLiquidElasticity;
    GatyoMaterial::motionSpeed=uiAnimSpeed;
    GatyoMaterial::paint=Paint;
    GatyoMaterial::windowBackground=WindowBackground;
    if((!uiLiquidGlass || !uiLiquidBackground || uiLiquidQuality==0) && owner==eglGetCurrentContext()) {
        if(sourceTexture) glDeleteTextures(1,&sourceTexture);
        if(sourceFbo) glDeleteFramebuffers(1,&sourceFbo);
        sourceTexture=sourceFbo=0; sourceW=sourceH=0;
    }
    captureRate.store(uiLiquidGlass && !panic && uiLiquidQuality>0 ? (uiLiquidQuality==2?30:20) : 0);
    if(!uiLiquidGlass || uiLiquidQuality==0) { hasBackdrop.store(false); return; }
    GLState state;
    Init();
    if(!ready) { captureRate.store(0); hasBackdrop.store(false); return; }
    std::lock_guard<std::mutex> lock(backdropMutex);
    worldValid=world && std::chrono::steady_clock::now()-backdrop.at<std::chrono::milliseconds(750);
    if(backdrop.pending) {
        glActiveTexture(GL_TEXTURE0); Texture(world);
        glBindBuffer(GL_PIXEL_UNPACK_BUFFER,0);
        glPixelStorei(GL_UNPACK_ALIGNMENT,1); glPixelStorei(GL_UNPACK_ROW_LENGTH,0);
        glPixelStorei(GL_UNPACK_SKIP_ROWS,0); glPixelStorei(GL_UNPACK_SKIP_PIXELS,0);
        if(worldW!=backdrop.width || worldH!=backdrop.height) {
            glTexImage2D(GL_TEXTURE_2D,0,GL_RGBA,backdrop.width,backdrop.height,0,GL_RGBA,GL_UNSIGNED_BYTE,backdrop.pixels.data());
            worldW=backdrop.width; worldH=backdrop.height;
        } else glTexSubImage2D(GL_TEXTURE_2D,0,0,0,worldW,worldH,GL_RGBA,GL_UNSIGNED_BYTE,backdrop.pixels.data());
        glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_LINEAR_MIPMAP_LINEAR);
        glGenerateMipmap(GL_TEXTURE_2D);
        worldRect=backdrop.rect; backdrop.pending=false;
        worldValid=glGetError()==GL_NO_ERROR;
        if(!worldValid) worldW=worldH=0;
    }
    hasBackdrop.store(worldValid);
}

static void Shutdown() {
    captureRate.store(0); hasBackdrop.store(false); GatyoMaterial::enabled=false;
    if(owner==eglGetCurrentContext() && owner!=EGL_NO_CONTEXT) {
        if(program) glDeleteProgram(program); if(vao) glDeleteVertexArrays(1,&vao);
        if(world) glDeleteTextures(1,&world); if(overlay) glDeleteTextures(1,&overlay);
        if(sourceTexture) glDeleteTextures(1,&sourceTexture); if(sourceFbo) glDeleteFramebuffers(1,&sourceFbo);
    }
    owner=EGL_NO_CONTEXT; program=vao=world=overlay=0;
    sourceTexture=sourceFbo=0; sourceW=sourceH=0;
    GatyoMaterial::windowBackground=nullptr;
    guiPainter=nullptr;
    overlayW=overlayH=worldW=worldH=0; tried=ready=worldValid=false;
    commands.clear(); sources.clear();
    std::lock_guard<std::mutex> lock(backdropMutex);
    backdrop=Backdrop{};
}
}
