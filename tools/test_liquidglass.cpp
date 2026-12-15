// GLES integration tests: compile/render the production port on an EGL pbuffer.
#include <cassert>
#include <cstdio>
#include <cmath>
#include <string>
#include <vector>
#define IMGUI_DEFINE_MATH_OPERATORS
#include "ImGui/imgui_internal.h"
#include "ImGui/backends/imgui_impl_opengl3.h"
#include <EGL/egl.h>
#include <EGL/eglext.h>

bool uiAnimations=true,uiHudShadow=true,panic=false;
int uiGlassBlur=24,uiTheme=1,visualColorMode=0,uiLang=0;
float calcResX=1;
#include "production_glass_settings.h"
float scaleGlobal=1, uiScale=1, uiGlassOpacity=.88f, uiRounding=0, uiAnimSpeed=1, flowSpeed=1;
float uiAccent[3]={0.0f,.55f,1.0f}, flowColorA[3]={0,.5f,1}, flowColorB[3]={.5f,.2f,1};
float uiManualBg[3]={},uiManualPanel[3]={},uiManualBorder[3]={},uiManualText[3]={};
float uiManualMuted[3]={},uiManualSecondary[3]={},uiManualOff[3]={};
#include "liquidglass_gatyo.h"
#include "liquidglass_profiles.h"
#include "theme_gatyo.h"
static bool g_touchScrolled=false;
static ImGuiID g_touchPressedItem=0;
#include "production_switch.h"
#include "production_config.h"
#include "production_language.h"
#include "production_appearance.h"
#include "production_sidebar.h"
static bool demoOn=true;
static ImVec2 switchCenter;
#include "ProductSansRegular.h"
static bool updateBackdrop=true;
static bool backgroundDiagnostic=false, appearancePreview=false;
static const char* backgroundPreviewPath=nullptr;
static GLuint guiTexture=0;
static EGLContext guiTextureOwner=EGL_NO_CONTEXT;
static float sourcePhase=0;
static bool rampTexture=false, lastRampTexture=false;
static bool sidebarHasLens=false;
static ImVec4 sidebarLens;
static ImVec2 sidebarPosition,sidebarSize,sidebarPadding;
static float sidebarExpectedY=0,sidebarRowHeight=0;
static ImVec2 sidebarTestPadding(0,0);
static void RecordSidebar() {
    auto* window=ImGui::GetCurrentWindow()->DC.ChildWindows.back();
    sidebarPosition=window->Pos;sidebarSize=window->Size;sidebarPadding=window->WindowPadding;
    sidebarRowHeight=ImGui::GetFrameHeight()+6*scaleGlobal*uiScale;
    sidebarHasLens=false;
    for(const ImDrawCmd& cmd:window->DrawList->CmdBuffer) if(cmd.UserCallback==GatyoLiquid::Render) {
        const auto* d=(const GatyoLiquid::Draw*)cmd.UserCallbackData;
        const auto r=d->shapes[0].rect;
        if(d->count==1 && fabsf((r.w-r.y)-sidebarRowHeight)<.01f) { sidebarLens=r;sidebarHasLens=true; }
    }
    float y=window->DC.CursorStartPos.y;
    y=float(int(y+ImGui::GetFrameHeight()+ImGui::GetStyle().ItemSpacing.y));
    y=float(int(y+4*scaleGlobal+ImGui::GetStyle().ItemSpacing.y));
    for(int i=0;i<pageId;++i) y=float(int(y+sidebarRowHeight+2*scaleGlobal));
    sidebarExpectedY=y;
}
static void GuiPainter(ImDrawList* dl,ImVec2 min,ImVec2 max,float radius) {
    if(!GatyoLiquid::guiHasSources) return;
    dl->AddImageRounded((ImTextureID)(intptr_t)guiTexture,min,max,ImVec2(0,0),ImVec2(1,1),IM_COL32_WHITE,radius);
    float x=min.x+65+sourcePhase;
    dl->AddRectFilled(ImVec2(x,min.y),ImVec2(x+9,max.y),IM_COL32(240,180,40,255));
}
static void PrepareGuiTexture() {
    if(guiTextureOwner!=eglGetCurrentContext()) { guiTexture=0; guiTextureOwner=eglGetCurrentContext(); }
    if(guiTexture && rampTexture==lastRampTexture) return;
    if(guiTexture) glDeleteTextures(1,&guiTexture);
    guiTexture=0;lastRampTexture=rampTexture;
    GatyoLiquid::GLState state;
    std::vector<unsigned char> pixels(128*128*4);
    for(int y=0;y<128;++y) for(int x=0;x<128;++x) {
        int i=(y*128+x)*4;
        pixels[i]=rampTexture?x*255/127:30+(x/4%2)*180;
        pixels[i+1]=rampTexture?y*255/127:30+(y/4%2)*160;
        pixels[i+2]=rampTexture?64:40+(x+y)/2;pixels[i+3]=255;
    }
    glActiveTexture(GL_TEXTURE0);GatyoLiquid::Texture(guiTexture);
    glBindBuffer(GL_PIXEL_UNPACK_BUFFER,0);glPixelStorei(GL_UNPACK_ROW_LENGTH,0);
    glPixelStorei(GL_UNPACK_SKIP_ROWS,0);glPixelStorei(GL_UNPACK_SKIP_PIXELS,0);
    glTexImage2D(GL_TEXTURE_2D,0,GL_RGBA,128,128,0,GL_RGBA,GL_UNSIGNED_BYTE,pixels.data());
}

static EGLDisplay display;
static EGLConfig config;
static EGLSurface surface;
static EGLContext context;
static constexpr int W=1000,H=650;
static void MakeContext() {
    EGLint attrs[]={EGL_CONTEXT_CLIENT_VERSION,3,EGL_NONE};
    context=eglCreateContext(display,config,EGL_NO_CONTEXT,attrs);
    assert(context!=EGL_NO_CONTEXT && eglMakeCurrent(display,surface,surface,context));
}
static void Start() {
    auto getDisplay=(PFNEGLGETPLATFORMDISPLAYEXTPROC)eglGetProcAddress("eglGetPlatformDisplayEXT");
    display=getDisplay?getDisplay(EGL_PLATFORM_SURFACELESS_MESA,EGL_DEFAULT_DISPLAY,nullptr):eglGetDisplay(EGL_DEFAULT_DISPLAY);
    EGLint major,minor; assert(eglInitialize(display,&major,&minor));
    assert(eglBindAPI(EGL_OPENGL_ES_API));
    const EGLint attrs[]={EGL_SURFACE_TYPE,EGL_PBUFFER_BIT,EGL_RENDERABLE_TYPE,EGL_OPENGL_ES3_BIT,
        EGL_RED_SIZE,8,EGL_GREEN_SIZE,8,EGL_BLUE_SIZE,8,EGL_ALPHA_SIZE,8,EGL_NONE};
    EGLint count;assert(eglChooseConfig(display,attrs,&config,1,&count) && count);
    const EGLint pb[]={EGL_WIDTH,W,EGL_HEIGHT,H,EGL_NONE};surface=eglCreatePbufferSurface(display,config,pb);
    assert(surface!=EGL_NO_SURFACE);MakeContext();
    ImGui::CreateContext();ImGui::GetIO().IniFilename=nullptr;
    ImGui::GetIO().DisplaySize=ImVec2(W,H);ImGui::GetIO().DeltaTime=1.f/60;
    ImFontConfig font; font.FontDataOwnedByAtlas=false;
    ImGui::GetIO().Fonts->AddFontFromMemoryTTF(ProductSansRegular,sizeof(ProductSansRegular),18,&font);
    ImGui::StyleColorsDark();GatyoInitStyle();GatyoCaptureBaseStyle();
    assert(ImGui_ImplOpenGL3_Init("#version 300 es"));
}
static std::vector<unsigned char> Backdrop() {
    std::vector<unsigned char> pixels(W*H*4);
    for(int y=0;y<H;++y) for(int x=0;x<W;++x) {
        int i=(y*W+x)*4;
        // Rich landscape stand-in with straight grid lines revealing refraction.
        pixels[i]=40+(x/16%2)*70;pixels[i+1]=70+(y/16%2)*100;pixels[i+2]=120+x*100/W;pixels[i+3]=255;
    }
    return pixels;
}
static std::vector<unsigned char> Frame(bool diagnostic=false) {
    if(updateBackdrop) { auto pixels=Backdrop(); GatyoLiquid::SubmitBackdrop(pixels.data(),pixels.size(),W,H,ImVec4(0,0,W,H)); }
    PrepareGuiTexture();
    ImGui_ImplOpenGL3_NewFrame();GatyoLiquid::BeginFrame();
    GatyoLiquid::guiPainter=(backgroundDiagnostic||appearancePreview)?GuiPainter:nullptr;
    ImGui::NewFrame();GatyoApplyTheme();
    if(backgroundDiagnostic) {
        ImGui::SetNextWindowPos(ImVec2(30,30));ImGui::SetNextWindowSize(ImVec2(940,590));
        ImGui::Begin("Gatyo###GatyoMain",nullptr,ImGuiWindowFlags_NoResize|ImGuiWindowFlags_NoCollapse);
        ImGui::TextUnformatted("Text stays above the wallpaper lens");
        ImGui::GetWindowDrawList()->AddRectFilled(ImVec2(400,200),ImVec2(420,220),IM_COL32(255,0,255,255));
        ImGui::End();
    } else if(diagnostic) {
        auto* dl=ImGui::GetBackgroundDrawList();
        // Check command scissor explicitly: lower half of this shape is clipped.
        dl->PushClipRect(ImVec2(50,50),ImVec2(350,180),true);
        GatyoLiquid::Paint(dl,ImVec2(50,50),ImVec2(350,300),IM_COL32(28,28,30,255),35,GatyoMaterial::Surface);
        dl->PopClipRect();
        GatyoLiquid::Shape pieces[]={{{410,60,650,120},{18,0,0,0}},{{440,120,650,180},{18,0,0,0}}};
        assert(GatyoLiquid::Group(dl,pieces,2,IM_COL32(30,30,34,255),uiLiquidFusion));
        assert(GatyoLiquid::Ring(dl,ImVec2(720,60),ImVec2(900,180),10,IM_COL32(245,245,250,255)));
    } else {
        ImGui::SetNextWindowPos(ImVec2(30,30));ImGui::SetNextWindowSize(ImVec2(940,590));
        ImGui::Begin(appearancePreview?"Gatyo###GatyoMain":"Gatyo | Liquid Glass",nullptr,ImGuiWindowFlags_NoResize|ImGuiWindowFlags_NoCollapse);
        auto p=GatyoGetPalette();
        if(sidebarTestPadding.x>0) ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding,sidebarTestPadding);
        DrawSidebar(215*uiScale);RecordSidebar();
        if(sidebarTestPadding.x>0) ImGui::PopStyleVar();
        ImGui::SameLine();ImGui::BeginChild("content",ImVec2(0,0));
        ImGui::SetWindowFontScale(1.6f);ImGui::TextUnformatted("Apariencia");ImGui::SetWindowFontScale(1);
        if(appearancePreview) DrawLiquidAppearance();
        else {
        ImGui::TextDisabled("LIQUID GLASS");
        switchCenter=ImGui::GetCursorScreenPos()+ImVec2(16,16);
        GatyoSwitch("Apariencia Apple",&demoOn);
        static bool off=false;ImGui::Checkbox("Cristal en el HUD",&off);
        ImGui::TextWrapped("Cristal con profundidad, reflejos y controles flotantes.");
        ImGui::Spacing();ImGui::SetNextItemWidth(300);
        const char* quality[]={"Ligera","Equilibrada","Alta"};static int q=2;
        ImGui::Combo("Calidad del cristal",&q,quality,3);
        static float r=.85f,bevel=14;ImGui::SetNextItemWidth(300);ImGui::SliderFloat("Refraccion",&r,0,2);
        ImGui::SetNextItemWidth(300);ImGui::SliderFloat("Bisel",&bevel,2,40);
        ImGui::Button("Restablecer");ImGui::SameLine();ImGui::Button("Listo");
        }
        ImGui::EndChild();ImGui::End();
    }
    ImGui::Render();glViewport(0,0,W,H);glClearColor(0,0,0,0);glClear(GL_COLOR_BUFFER_BIT);
    ImGui_ImplOpenGL3_RenderDrawData(ImGui::GetDrawData());
    GLenum error=glGetError(); if(error)fprintf(stderr,"GL error: 0x%x\n",error);assert(error==GL_NO_ERROR);
    std::vector<unsigned char> pixels(W*H*4);glReadPixels(0,0,W,H,GL_RGBA,GL_UNSIGNED_BYTE,pixels.data());return pixels;
}
static int Alpha(const std::vector<unsigned char>& p,int x,int y) {return p[((H-1-y)*W+x)*4+3];}
static void Save(const std::vector<unsigned char>& p,const char* path) {
    if(!path)return;FILE* f=fopen(path,"wb");assert(f);fprintf(f,"P6\n%d %d\n255\n",W,H);
    for(int y=0;y<H;++y)for(int x=0;x<W;++x){int i=((H-1-y)*W+x)*4;fwrite(&p[i],1,3,f);}fclose(f);
}
static void StateRestored() {
    auto* data=ImGui::GetDrawData();assert(data);
    GLuint tex[3],samplers[3],buffer,vertexArray;
    glGenTextures(3,tex);glGenSamplers(3,samplers);glGenBuffers(1,&buffer);glGenVertexArrays(1,&vertexArray);
    for(int i=0;i<3;++i){glActiveTexture(GL_TEXTURE0+i);glBindTexture(GL_TEXTURE_2D,tex[i]);glBindSampler(i,samplers[i]);}
    glBindBuffer(GL_PIXEL_UNPACK_BUFFER,buffer);glBufferData(GL_PIXEL_UNPACK_BUFFER,256,nullptr,GL_STATIC_DRAW);
    glPixelStorei(GL_UNPACK_ROW_LENGTH,17);glPixelStorei(GL_UNPACK_SKIP_ROWS,2);glPixelStorei(GL_UNPACK_SKIP_PIXELS,3);glPixelStorei(GL_UNPACK_ALIGNMENT,8);
    glBindVertexArray(vertexArray);glViewport(2,3,100,200);glScissor(4,5,90,190);
    glDisable(GL_BLEND);glEnable(GL_CULL_FACE);glEnable(GL_DEPTH_TEST);glDisable(GL_SCISSOR_TEST);
    glBlendFuncSeparate(GL_SRC_ALPHA,GL_ONE,GL_ZERO,GL_ONE);glBlendEquationSeparate(GL_FUNC_REVERSE_SUBTRACT,GL_FUNC_ADD);
    {
    GatyoLiquid::GLState before;
    ImDrawCmd cmd;cmd.ClipRect=ImVec4(0,0,W,H);cmd.UserCallbackData=&GatyoLiquid::commands.front();
    GatyoLiquid::Render(nullptr,&cmd);
    GatyoLiquid::GLState after;
    assert(before.active==after.active && before.prog==after.prog && before.vertexArray==after.vertexArray);
    for(int i=0;i<3;++i){assert(before.textures[i]==after.textures[i]);assert(before.samplers[i]==after.samplers[i]);}
    for(int i=0;i<4;++i){assert(before.unpack[i]==after.unpack[i]);assert(before.scissor[i]==after.scissor[i]);assert(before.viewport[i]==after.viewport[i]);}
    assert(before.readFbo==after.readFbo && before.drawFbo==after.drawFbo);
    assert(before.pbo==after.pbo && before.blend==after.blend && before.cull==after.cull && before.depth==after.depth && before.scissorTest==after.scissorTest);
    assert(before.srcRGB==after.srcRGB && before.dstRGB==after.dstRGB && before.srcA==after.srcA && before.dstA==after.dstA && before.eqRGB==after.eqRGB && before.eqA==after.eqA);
    assert(glGetError()==GL_NO_ERROR);
    }
    glBindBuffer(GL_PIXEL_UNPACK_BUFFER,0);glPixelStorei(GL_UNPACK_ROW_LENGTH,0);glPixelStorei(GL_UNPACK_SKIP_ROWS,0);glPixelStorei(GL_UNPACK_SKIP_PIXELS,0);
    glDeleteBuffers(1,&buffer);glDeleteTextures(3,tex);glDeleteSamplers(3,samplers);glDeleteVertexArrays(1,&vertexArray);
}
static void ConfigAndMotion() {
    uiLiquidGlass=false;StoreGlass();const json defaults=cfg;
    assert(cfg.size()==44);
    uiLiquidGlass=true;uiLiquidQuality=999;uiLiquidBevel=999;uiLiquidTint=-1;uiLiquidElasticity=99;StoreGlass();
    const std::string exported=cfg.dump();cfg=json::parse(exported);LoadGlass();
    assert(uiLiquidGlass && uiLiquidQuality==2 && uiLiquidBevel==40 && uiLiquidTint==0 && uiLiquidElasticity==2);
    cfg["uiLiquidCurvature"]=5;cfg["uiLiquidBackgroundCurvature"]=-2;
    cfg["uiLiquidBackgroundBevel"]=1000;cfg["uiLiquidBackgroundOpacity"]=-3;cfg["uiLiquidBackgroundTintColor"]=json::array({-1,4,.3});
    LoadGlass();assert(uiLiquidBackgroundBevel==80 && uiLiquidBackgroundOpacity==0 && uiLiquidBackgroundTintColor[0]==0 && uiLiquidBackgroundTintColor[1]==1);
    assert(uiLiquidCurvature==1 && uiLiquidBackgroundCurvature==0);
    cfg["uiLiquidGlass"]="bad";json parsed;
    assert(!GatyoConfig::parse(cfg.dump(),defaults,parsed));
    // The actual Appearance reset key list covers every new persisted value.
    for(auto it=defaults.begin();it!=defaults.end();++it) {
        bool found=false;for(auto key:kKeysAppearance) found|=it.key()==key;assert(found);
    }
    cfg=defaults;LoadGlass();StoreGlass();assert(cfg==defaults && !uiLiquidGlass);
    uiLiquidGlass=true;uiLiquidQuality=2;
    GatyoMaterial::animate=true;GatyoMaterial::elasticity=.6f;GatyoMaterial::motionSpeed=1;
    float value=0,velocity=0;
    for(int i=0;i<600;++i) GatyoMaterial::Spring(value,velocity,1);
    assert(fabsf(value-1)<.001f && fabsf(velocity)<.01f);
    GatyoMaterial::animate=false;GatyoMaterial::Spring(value,velocity,0);assert(value==0 && velocity==0);
}
static int PixelDifference(const std::vector<unsigned char>& a,const std::vector<unsigned char>& b) {
    int changed=0;
    for(int y=60;y<620;++y)for(int x=30;x<970;++x)for(int c=0;c<3;++c) {
        int i=((H-1-y)*W+x)*4+c;changed+=abs(int(a[i])-int(b[i]))>5;
    }
    return changed;
}
static void SidebarAlignment() {
    const float oldScale=uiScale;const bool oldAnimations=uiAnimations;
    const int oldPage=pageId,oldLanguage=uiLang;
    uiAnimations=false;pageId=PAGE_APPEARANCE;g_searchQuery.clear();
    for(int language:{0,1}) for(float size:{.8f,1.f,1.4f}) {
        uiLang=language;uiScale=size;sidebarTestPadding=ImVec2(19*size,11*size);
        Frame();Frame();
        assert(sidebarHasLens);
        const float left=sidebarLens.x-sidebarPosition.x;
        const float right=sidebarPosition.x+sidebarSize.x-sidebarLens.z;
        if(!(fabsf(left-right)<1.1f && left>=sidebarPadding.x-1.05f)) fprintf(stderr,"sidebar size=%f language=%d: left=%f right=%f padding=%f window=(%f,%f) width=%f lens=(%f,%f,%f,%f)\n",size,language,left,right,sidebarPadding.x,sidebarPosition.x,sidebarPosition.y,sidebarSize.x,sidebarLens.x,sidebarLens.y,sidebarLens.z,sidebarLens.w);
        assert(fabsf(left-right)<1.1f && left>=sidebarPadding.x-1.05f);
        assert(fabsf(sidebarLens.y-sidebarExpectedY)<1.f);
        assert(fabsf((sidebarLens.w-sidebarLens.y)-sidebarRowHeight)<.01f);
    }
    // Change geometry while animation is enabled: the selected row stays
    // attached to its real hitbox, rather than interpolating obsolete pixels.
    uiAnimations=true;uiScale=1;Frame();uiScale=1.35f;Frame();
    assert(fabsf(sidebarLens.y-sidebarExpectedY)<1.f);
    g_searchQuery="test";Frame();assert(!sidebarHasLens);
    g_searchQuery.clear();Frame();assert(sidebarHasLens && fabsf(sidebarLens.y-sidebarExpectedY)<1.f);
    sidebarTestPadding=ImVec2(0,0);uiScale=oldScale;uiAnimations=oldAnimations;pageId=oldPage;uiLang=oldLanguage;
}
static int InteriorDifference(const std::vector<unsigned char>& a,const std::vector<unsigned char>& b) {
    int changes=0;
    for(int y=140;y<530;++y)for(int x=140;x<850;++x)for(int c=0;c<3;++c) {
        int i=((H-1-y)*W+x)*4+c;
        changes+=abs(int(a[i])-int(b[i]))>3;
    }
    return changes;
}
static void SourceStateRestored() {
    GLuint fbo,texture;
    glGenFramebuffers(1,&fbo);glGenTextures(1,&texture);
    glBindTexture(GL_TEXTURE_2D,texture);glTexImage2D(GL_TEXTURE_2D,0,GL_RGBA,W,H,0,GL_RGBA,GL_UNSIGNED_BYTE,nullptr);
    glBindFramebuffer(GL_DRAW_FRAMEBUFFER,fbo);glFramebufferTexture2D(GL_DRAW_FRAMEBUFFER,GL_COLOR_ATTACHMENT0,GL_TEXTURE_2D,texture,0);
    assert(glCheckFramebufferStatus(GL_DRAW_FRAMEBUFFER)==GL_FRAMEBUFFER_COMPLETE);
    glBindFramebuffer(GL_READ_FRAMEBUFFER,0);
    {
        GatyoLiquid::GLState before;
        GLfloat clearBefore[4],clearAfter[4];glGetFloatv(GL_COLOR_CLEAR_VALUE,clearBefore);
        GatyoLiquid::SourceCapture capture;
        ImDrawCmd command;command.UserCallbackData=&capture;
        GatyoLiquid::SourceBegin(nullptr,&command);assert(capture.active);
        GatyoLiquid::SourceEnd(nullptr,&command);assert(capture.ready && !capture.active);
        GatyoLiquid::GLState after;
        assert(before.readFbo==after.readFbo && before.drawFbo==after.drawFbo);
        assert(before.active==after.active && before.prog==after.prog && before.vertexArray==after.vertexArray);
        for(int i=0;i<3;++i) assert(before.textures[i]==after.textures[i] && before.samplers[i]==after.samplers[i]);
        for(int i=0;i<4;++i) assert(before.viewport[i]==after.viewport[i] && before.scissor[i]==after.scissor[i]);
        glGetFloatv(GL_COLOR_CLEAR_VALUE,clearAfter);
        for(int i=0;i<4;++i) assert(clearBefore[i]==clearAfter[i]);
        assert(before.scissorTest==after.scissorTest && before.pbo==after.pbo);
        assert(glGetError()==GL_NO_ERROR);
    }
    glBindFramebuffer(GL_FRAMEBUFFER,0);glDeleteFramebuffers(1,&fbo);glDeleteTextures(1,&texture);
}
static void BackgroundOptics() {
    StoreGlass();json saved=cfg;
    backgroundDiagnostic=true;
    uiLiquidBackground=true;uiLiquidBackgroundLinked=false;uiLiquidBackgroundOpacity=1;
    uiLiquidBackgroundRefraction=0;uiLiquidBackgroundBevel=36;uiLiquidBackgroundDispersion=0;
    uiLiquidBackgroundRim=0;uiLiquidBackgroundTint=0;uiLiquidBackgroundContrast=0;
    uiLiquidBackgroundBlur=0;uiLiquidBackgroundMagnify=0;uiLiquidBackgroundBrightness=1;
    uiLiquidBackgroundVibrancy=0;uiLiquidShadow=0;uiLiquidRefraction=0;
    auto flat=Frame();
    assert(GatyoLiquid::sourceFbo && GatyoLiquid::sources.size()==1 && GatyoLiquid::sources.front().ready);
    GLint fbo;glGetIntegerv(GL_DRAW_FRAMEBUFFER_BINDING,&fbo);assert(fbo==0);
    SourceStateRestored();
    uiLiquidBackgroundRefraction=2;auto bent=Frame();
    Save(bent,backgroundPreviewPath);
    assert(PixelDifference(flat,bent)>500); // own GUI image, not only the world, bends
    int i=((H-1-210)*W+410)*4;
    assert(bent[i]==255 && bent[i+1]==0 && bent[i+2]==255 && bent[i+3]==255); // content remains sharp, never enters source FBO
    // A coordinate-encoded image distinguishes real ray displacement from
    // a glow/tint: moving a sample right raises R, moving it up lowers G,
    // while the constant blue channel must stay constant.
    rampTexture=true;sourcePhase=10000;
    uiLiquidBackgroundRefraction=1;uiLiquidBackgroundCurvature=0;auto bodyFlat=Frame();
    uiLiquidBackgroundCurvature=.65f;auto bodyBent=Frame();
    assert(InteriorDifference(bodyFlat,bodyBent)>1000);
    int ray=((H-1-500)*W+130)*4;
    assert(bodyBent[ray]>bodyFlat[ray]+3 && bodyBent[ray+1]<bodyFlat[ray+1]-3);
    assert(abs(int(bodyBent[ray+2])-int(bodyFlat[ray+2]))<=1);
    rampTexture=false;sourcePhase=0;
    GatyoLiquid::guiHasSources=false;
    uiLiquidBackgroundCurvature=0;auto worldFlat=Frame();
    uiLiquidBackgroundCurvature=.65f;auto worldBent=Frame();
    assert(InteriorDifference(worldFlat,worldBent)>1000); // game-only surface bends too
    GatyoLiquid::guiHasSources=true;
    uiLiquidBackgroundOpacity=.3f;auto faded=Frame();
    assert(Alpha(faded,200,400)>=250); // pane coverage stays opaque; opacity changes the material, not coverage
    uiLiquidBackgroundOpacity=0;auto hidden=Frame();
    assert(Alpha(hidden,200,400)>=250 && Alpha(hidden,410,210)==255); // zero effect strength is still a solid clear pane
    uiLiquidBackgroundOpacity=1;uiLiquidBackgroundLinked=true;
    uiLiquidRefraction=0;auto linkedFlat=Frame();uiLiquidRefraction=2;auto linkedBent=Frame();
    assert(PixelDifference(linkedFlat,linkedBent)>100);
    uiLiquidBackgroundLinked=false;uiLiquidBackgroundRefraction=0;
    uiLiquidBackgroundBlur=25;auto blurred=Frame();uiLiquidBackgroundBlur=0;auto sharp=Frame();
    assert(PixelDifference(blurred,sharp)>1000);
    sourcePhase=40;auto moved=Frame();assert(PixelDifference(sharp,moved)>500);sourcePhase=0; // procedural effects are sampled too
    float before=uiLiquidRefraction;
    GatyoLiquid::ApplyMaterialPreset(3,true);assert(uiLiquidRefraction==before && !uiLiquidBackgroundLinked && uiLiquidBackgroundDispersion==.7f);
    uiLiquidCustomTint=true;uiLiquidTintColor[0]=.6f;GatyoLiquid::CopyControlsToBackground();
    assert(uiLiquidBackgroundRefraction==uiLiquidRefraction && uiLiquidBackgroundCustomTint && uiLiquidBackgroundTintColor[0]==.6f);
    uiLiquidBackground=false;auto original=Frame();uiLiquidBackgroundRefraction=3;auto optedOut=Frame();
    assert(PixelDifference(original,optedOut)==0); // background optics can be opted out without disabling UI glass
    uiLiquidBackground=true;uiLiquidQuality=0;Frame();
    assert(GatyoLiquid::sourceFbo==0 && GatyoLiquid::sourceTexture==0); // compatible tier releases the extra GPU layer
    backgroundDiagnostic=false;cfg=saved;LoadGlass();
}
static void SwitchInput() {
    auto& io=ImGui::GetIO();
    const bool before=demoOn;
    io.AddMousePosEvent(switchCenter.x,switchCenter.y);io.AddMouseButtonEvent(0,true);Frame();
    io.AddMouseButtonEvent(0,false);Frame();assert(demoOn!=before && g_touchPressedItem);
    // Scrolling must consume the release, rather than accidentally toggling.
    io.AddMouseButtonEvent(0,true);Frame();g_touchScrolled=true;
    io.AddMouseButtonEvent(0,false);Frame();assert(demoOn!=before);g_touchScrolled=false;
}
int main(int argc,char** argv) {
    backgroundPreviewPath=argc>2?argv[2]:nullptr;
    Start();ConfigAndMotion();auto backdrop=Backdrop();GatyoLiquid::SubmitBackdrop(backdrop.data(),backdrop.size(),W,H,ImVec4(0,0,W,H));
    auto bent=Frame(true);assert(GatyoLiquid::ready && GatyoLiquid::hasBackdrop.load());
    assert(Alpha(bent,150,120)>200 && Alpha(bent,150,220)==0); // clip honored
    assert(Alpha(bent,800,120)==0 && Alpha(bent,715,120)>50); // ring hole preserved
    uiLiquidRefraction=0;auto flat=Frame(true);int changed=0;
    for(size_t i=0;i<flat.size();++i) changed+=std::abs(int(flat[i])-int(bent[i]))>5;
    assert(changed>100); // changing refraction must alter real sampled pixels
    uiLiquidRefraction=.85f;Frame(true);StateRestored();
    BackgroundOptics();
    SidebarAlignment();
    appearancePreview=true;Frame();auto ui=Frame();Save(ui,argc>1?argv[1]:nullptr);
    uiLang=1;Frame();uiLang=0;appearancePreview=false;Frame();
    SwitchInput();
    uiLiquidRefractText=true;Frame();uiLiquidRefractText=false;
    uiLiquidStyle=1;Frame();uiLiquidStyle=2;Frame();uiLiquidStyle=0;
    // Changing theme restores geometry; no opt-in mutations leak into legacy.
    uiLiquidQuality=0;Frame();assert(GatyoLiquid::captureRate.load()==0);
    uiLiquidGlass=false;Frame();assert(!GatyoMaterial::enabled && ImGui::GetStyle().FrameRounding==0);
    uiLiquidGlass=true;uiLiquidQuality=2;uiTheme=2;Frame();assert(GatyoGetPalette().light);
    uiTheme=1;uiAnimations=false;Frame();assert(!GatyoMaterial::animate);
    // Data loss/context restoration and stale captures use a stable fallback.
    GatyoLiquid::Shutdown();ImGui_ImplOpenGL3_Shutdown();
    eglMakeCurrent(display,EGL_NO_SURFACE,EGL_NO_SURFACE,EGL_NO_CONTEXT);eglDestroyContext(display,context);MakeContext();
    updateBackdrop=false;
    assert(ImGui_ImplOpenGL3_Init("#version 300 es"));Frame();assert(GatyoLiquid::ready && !GatyoLiquid::hasBackdrop.load());
    GatyoLiquid::Shutdown();ImGui_ImplOpenGL3_Shutdown();ImGui::DestroyContext();
    eglMakeCurrent(display,EGL_NO_SURFACE,EGL_NO_SURFACE,EGL_NO_CONTEXT);eglDestroyContext(display,context);eglDestroySurface(display,surface);eglTerminate(display);
    printf("Liquid Glass: GPU shader, real refraction, clip, SDF union/hole, GL state, light/dark, quality/off, config/reset, sidebar alignment/scaling, interior ray displacement, background image/animation, independent/linked optics, opacity/blur, presets, touch/scroll, springs, reduced motion and context recreation OK (%d changed channels)\n",changed);
}
