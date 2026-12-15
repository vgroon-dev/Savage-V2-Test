#pragma once
// Piezas de interfaz de Gatyo: widgets, buscador, favoritos, reset por
// seccion, perfiles, fondo del menu, editor de HUD y las paginas nuevas.
// menu.h arma la ventana principal con esto.

#include <mutex>
#include <dirent.h>
#include <sys/stat.h>
#include "build_info.h"

// Unidad de layout: el ancho de referencia del cliente escalado por la escala
// del menu.
static inline float UiUnit() {
	return calcResX * uiScale;
}

#if defined(__aarch64__)
static const char* kArchName = "arm64";
#elif defined(__ARM_ARCH_7A__)
static const char* kArchName = "armv7";
#else
static const char* kArchName = "x86_64";
#endif

// ---------------------------------------------------------------------------
// Puente de texto con Java. La ventana del overlay no puede tener foco, asi
// que para escribir se abre un dialogo nativo de Android (Platform1.java) que
// devuelve el texto mientras se escribe.
// ---------------------------------------------------------------------------
struct TextRequest {
	bool pending = false;
	bool hasIncoming = false;
	bool finished = false;
	std::string title;
	std::string initial;
	std::string incoming;
	std::string* target = nullptr;
	// Pedido numerico (doble toque en un slider): el texto se interpreta y se
	// escribe en numTarget con el tipo del widget, limitado a su rango.
	void* numTarget = nullptr;
	ImGuiDataType numType = ImGuiDataType_Float;
	double numMin = 0.0, numMax = 0.0;
};
static TextRequest g_textRequest;  // con g_textMutex (variables.h)

void RequestTextInput(const char* title, std::string* target) {
	std::lock_guard<std::mutex> lock(g_textMutex);
	g_textRequest.pending = true;
	g_textRequest.hasIncoming = false;
	g_textRequest.finished = false;
	g_textRequest.title = title;
	g_textRequest.initial = *target;
	g_textRequest.target = target;
	g_textRequest.numTarget = nullptr;
}

static double NumberFromData(ImGuiDataType type, const void* data) {
	switch (type) {
		case ImGuiDataType_S8:     return *(const int8_t*)data;
		case ImGuiDataType_U8:     return *(const uint8_t*)data;
		case ImGuiDataType_S16:    return *(const int16_t*)data;
		case ImGuiDataType_U16:    return *(const uint16_t*)data;
		case ImGuiDataType_S32:    return *(const int32_t*)data;
		case ImGuiDataType_U32:    return *(const uint32_t*)data;
		case ImGuiDataType_S64:    return (double)*(const int64_t*)data;
		case ImGuiDataType_U64:    return (double)*(const uint64_t*)data;
		case ImGuiDataType_Float:  return *(const float*)data;
		case ImGuiDataType_Double: return *(const double*)data;
	}
	return 0.0;
}

static void NumberToData(ImGuiDataType type, void* data, double v) {
	bool integer = type != ImGuiDataType_Float && type != ImGuiDataType_Double;
	if (integer) v = floor(v + 0.5);
	switch (type) {
		case ImGuiDataType_S8:     *(int8_t*)data = (int8_t)v; break;
		case ImGuiDataType_U8:     *(uint8_t*)data = (uint8_t)ImMax(v, 0.0); break;
		case ImGuiDataType_S16:    *(int16_t*)data = (int16_t)v; break;
		case ImGuiDataType_U16:    *(uint16_t*)data = (uint16_t)ImMax(v, 0.0); break;
		case ImGuiDataType_S32:    *(int32_t*)data = (int32_t)v; break;
		case ImGuiDataType_U32:    *(uint32_t*)data = (uint32_t)ImMax(v, 0.0); break;
		case ImGuiDataType_S64:    *(int64_t*)data = (int64_t)v; break;
		case ImGuiDataType_U64:    *(uint64_t*)data = (uint64_t)ImMax(v, 0.0); break;
		case ImGuiDataType_Float:  *(float*)data = (float)v; break;
		case ImGuiDataType_Double: *(double*)data = v; break;
	}
}

// Los widgets que editan una variable local del frame no se pueden escribir
// despues (el teclado responde varios frames mas tarde): se ignoran.
static bool AddressOnThisStack(const void* p) {
	static thread_local uintptr_t lo = 0, hi = 0;
	if (!hi) {
		pthread_attr_t attr;
		if (pthread_getattr_np(pthread_self(), &attr) == 0) {
			void* base = nullptr;
			size_t size = 0;
			if (pthread_attr_getstack(&attr, &base, &size) == 0) {
				lo = (uintptr_t)base;
				hi = lo + size;
			}
			pthread_attr_destroy(&attr);
		}
		if (!hi) hi = 1;
	}
	return (uintptr_t)p >= lo && (uintptr_t)p < hi;
}

// Hook de ImGui (GImGuiNumericInputHook): doble toque en un slider o drag.
static void GatyoNumericInputHook(ImGuiID, const char* label, ImGuiDataType type, void* data, const void* min, const void* max, const char* format) {
	if (!data || AddressOnThisStack(data)) return;
	const char* end = ImGui::FindRenderedTextEnd(label);
	std::string title(label, end);
	if (title.empty()) title = T(S_NumberValue);
	char buf[64];
	ImGui::DataTypeFormatString(buf, sizeof(buf), type, data, format ? format : ImGui::DataTypeGetInfo(type)->PrintFmt);
	// solo el numero: sin sufijos como "x", " px" o " s"
	std::string initial;
	for (const char* c = buf; *c; c++) {
		if (isdigit((unsigned char)*c) || *c == '-' || *c == '.' || *c == ',') initial += *c;
		else if (!initial.empty()) break;
	}
	std::lock_guard<std::mutex> lock(g_textMutex);
	g_textRequest.pending = true;
	g_textRequest.hasIncoming = false;
	g_textRequest.finished = false;
	g_textRequest.title = title;
	g_textRequest.initial = initial;
	g_textRequest.target = nullptr;
	g_textRequest.numTarget = data;
	g_textRequest.numType = type;
	g_textRequest.numMin = min ? NumberFromData(type, min) : 0.0;
	g_textRequest.numMax = max ? NumberFromData(type, max) : 0.0;
}

// Interpreta lo escrito ("1,5" tambien vale) y lo deja dentro del rango.
static void ApplyNumberText(const std::string& text) {
	std::string clean;
	for (char c : text) clean += c == ',' ? '.' : c;
	const char* begin = clean.c_str();
	char* stop = nullptr;
	double v = strtod(begin, &stop);
	if (stop == begin || !std::isfinite(v)) return;
	TextRequest& r = g_textRequest;
	if (r.numMin < r.numMax) v = ImClamp(v, r.numMin, r.numMax);
	NumberToData(r.numType, r.numTarget, v);
}

// Con g_textMutex tomado: suelta el pedido si escribe dentro de [begin, end),
// antes de borrar o mover esos textos (listas editables).
void ForgetTextTargetIn(const void* begin, const void* end) {
	const char* target = (const char*)g_textRequest.target;
	if (target >= (const char*)begin && target < (const char*)end) g_textRequest.target = nullptr;
}

// Se llama una vez por frame desde el hilo de render.
void ProcessTextInput() {
	if (!GImGuiNumericInputHook) GImGuiNumericInputHook = GatyoNumericInputHook;
	std::lock_guard<std::mutex> lock(g_textMutex);
	if (g_textRequest.hasIncoming && g_textRequest.target) {
		*g_textRequest.target = g_textRequest.incoming;
		g_textRequest.hasIncoming = false;
	}
	if (g_textRequest.hasIncoming && g_textRequest.numTarget) {
		ApplyNumberText(g_textRequest.incoming);
		g_textRequest.hasIncoming = false;
	}
	if (g_textRequest.finished) {
		g_textRequest.target = nullptr;
		g_textRequest.numTarget = nullptr;
		g_textRequest.finished = false;
	}
}

// ---------------------------------------------------------------------------
// Explorador de archivos de Android (Platform1.java): exportar e importar la
// config, perfiles e imagenes. Java abre el selector del sistema y copia entre
// el archivo elegido y una ruta de la carpeta de Gatyo; cuando termina avisa
// con fileResult y el resultado se aplica aca, en el hilo de render (las
// imagenes necesitan el contexto de GL).
// ---------------------------------------------------------------------------
enum FileRequestKind {
	FILE_CONFIG_EXPORT, FILE_CONFIG_IMPORT, FILE_PROFILE_EXPORT, FILE_PROFILE_IMPORT, FILE_IMAGE_BG, FILE_IMAGE_HUD, FILE_IMAGE_MAPART, FILE_MAPART_EXPORT,
	FILE_MAPART_PROJECT_EXPORT, FILE_MAPART_PROJECT_IMPORT, FILE_VIDEO_BG,
};

struct FileRequest {
	int id = 0;
	int kind = 0;
	bool save = false;     // crear un archivo (exportar) o abrir uno (importar)
	std::string mime;
	std::string title;     // nombre sugerido al guardar
	std::string path;      // origen al exportar, destino temporal al importar
	bool sent = false;     // ya lo tomo Java
	bool done = false, ok = false;
	std::string picked;    // nombre del archivo que eligio el usuario
};
static std::mutex g_fileMutex;
static std::vector<FileRequest> g_fileRequests;

std::string GatyoDir();
static void EnsureGatyoDirs();

static void RequestFile(int kind, bool save, const char* mime, const std::string& title, const std::string& path) {
	static int nextId = 1;
	std::lock_guard<std::mutex> lock(g_fileMutex);
	if (g_fileRequests.size() >= 4) return;  // ya hay pedidos esperando
	FileRequest r;
	r.id = nextId++;
	r.kind = kind;
	r.save = save;
	r.mime = mime;
	r.title = title;
	r.path = path;
	g_fileRequests.push_back(r);
}

// Ruta temporal dentro de la carpeta de Gatyo (Java tambien puede escribirla).
static std::string FileTempPath(const char* name) {
	EnsureGatyoDirs();
	return GatyoDir() + "/.tmp_" + name;
}

static bool g_blurSupported = true;
static bool g_hudEditor = false;

// Desplazamiento tactil compartido por el panel y el ClickGUI: si el toque
// actual ya se uso para desplazar, los interruptores no se activan al soltar.
static bool g_touchScrolled = false;
static ImGuiID g_touchKeepItem = 0;
static const float kTouchDragThreshold = 10.0f;  // px de referencia antes de que un toque sea arrastre  // slider que ya decidio seguir al dedo en horizontal
static ImGuiID g_touchPressedItem = 0;
static ImGuiID g_touchSlideBar = 0;  // tira de pestañas que el toque actual esta deslizando

void BeginTouchFrame() {
	if (ImGui::IsMouseClicked(ImGuiMouseButton_Left)) {
		g_touchScrolled = false;
		g_touchPressedItem = 0;
		g_touchKeepItem = 0;
		g_touchSlideBar = 0;
	}
}

// Llamar al final de una ventana o child desplazable. Arrastrar en vertical
// desplaza; no interfiere con sliders ni drags (solo actua sin item activo o
// si el activo es un interruptor/fila). Un toque que se arrastra ya no cuenta
// como click al soltarlo. Con `stealActive`, el arrastre le quita el toque a
// cualquier item de esta ventana (botones, combos): solo para ventanas cuyos
// sliders deciden solos si siguen al dedo (CgGuardSlider).
void TouchScroll(bool stealActive = false) {
	// tocar un espacio vacio deja activo el "mover ventana" de ImGui, aunque
	// la ventana no se pueda mover desde ahi: eso tambien cuenta como libre
	ImGuiContext& g = *GImGui;
	bool windowMove = g.ActiveIdWindow && g.ActiveId == g.ActiveIdWindow->MoveId;
	bool ownActive = stealActive && g.ActiveIdWindow == g.CurrentWindow && g.ActiveId != g_touchKeepItem;
	bool canScroll = !ImGui::IsAnyItemActive() || windowMove || ownActive || ImGui::GetActiveID() == g_touchPressedItem;
	if (!canScroll || !ImGui::IsWindowHovered(ImGuiHoveredFlags_AllowWhenBlockedByActiveItem | ImGuiHoveredFlags_ChildWindows)) return;
	if (!ImGui::IsMouseDragging(ImGuiMouseButton_Left, kTouchDragThreshold * scaleGlobal)) return;
	g_touchScrolled = true;
	if (ownActive && !windowMove && ImGui::GetActiveID() != g_touchPressedItem) ImGui::ClearActiveID();
	ImVec2 drag = ImGui::GetMouseDragDelta(ImGuiMouseButton_Left);
	if (fabsf(drag.y) <= fabsf(drag.x)) return;
	ImGui::SetScrollY(ImGui::GetScrollY() - ImGui::GetIO().MouseDelta.y);
}

// Tira de pestañas que no se encoge: si no caben, se desliza con el dedo y
// una barrita debajo marca por donde va. El toque tiene que empezar sobre la
// tira; pasado el umbral sigue al dedo y la pestaña tocada ya no se elige.
bool BeginSlideTabBar(const char* id) {
	if (!ImGui::BeginTabBar(id, ImGuiTabBarFlags_FittingPolicyScroll | ImGuiTabBarFlags_NoTabListScrollingButtons)) return false;
	ImGuiContext& g = *GImGui;
	ImGuiTabBar* bar = g.CurrentTabBar;
	if (!ImGui::IsMouseDown(ImGuiMouseButton_Left) || !bar->BarRect.Contains(g.IO.MouseClickedPos[ImGuiMouseButton_Left])) return true;
	if (g_touchSlideBar != bar->ID) {
		if (!ImGui::IsMouseDragging(ImGuiMouseButton_Left, kTouchDragThreshold * scaleGlobal)) return true;
		g_touchSlideBar = bar->ID;
		g_touchScrolled = true;
		if (g.ActiveIdWindow == g.CurrentWindow) ImGui::ClearActiveID();
	}
	// se escribe antes del layout del frame (primer BeginTabItem), que lo aplica ya
	float maxScroll = ImMax(0.0f, bar->WidthAllTabs - bar->BarRect.GetWidth());
	bar->ScrollingAnim = bar->ScrollingTarget = ImClamp(bar->ScrollingAnim - g.IO.MouseDelta.x, 0.0f, maxScroll);
	bar->ScrollingTargetDistToVisibility = 0.0f;
	return true;
}

void EndSlideTabBar() {
	ImGuiTabBar* bar = GImGui->CurrentTabBar;
	float width = bar->BarRect.GetWidth();
	if (bar->WidthAllTabs > width + 1.0f) {
		GatyoPalette p = GatyoGetPalette();
		ImGuiStyle& style = ImGui::GetStyle();
		// va en el hueco de ItemSpacing entre las pestañas y el contenido
		float thick = ImMax(2.0f, style.ItemSpacing.y * 0.18f);
		float y = bar->BarRect.Max.y + style.ItemSpacing.y * 0.3f;
		float thumb = ImMax(width * width / bar->WidthAllTabs, thick * 6.0f);
		float x = bar->BarRect.Min.x + bar->ScrollingAnim / (bar->WidthAllTabs - width) * (width - thumb);
		ImDrawList* dl = ImGui::GetWindowDrawList();
		dl->AddRectFilled(ImVec2(bar->BarRect.Min.x, y), ImVec2(bar->BarRect.Max.x, y + thick), GatyoU32(GatyoAlpha(p.border, 0.35f)), thick * 0.5f);
		dl->AddRectFilled(ImVec2(x, y), ImVec2(x + thumb, y + thick), GatyoU32(GatyoAlpha(p.accent, 0.9f)), thick * 0.5f);
	}
	ImGui::EndTabBar();
}

extern "C" {
	// Devuelve "titulo\x01texto\x01aceptar\x01cancelar\x01numerico" si hay un pedido nuevo.
	JNIEXPORT jstring JNICALL Java_com_mojang_minecraftpe_platforms_Platform2_pollTextRequest(JNIEnv* env, jclass) {
		std::lock_guard<std::mutex> lock(g_textMutex);
		if (!g_textRequest.pending) return nullptr;
		g_textRequest.pending = false;
		std::string payload = g_textRequest.title + "\x01" + g_textRequest.initial + "\x01" + T(S_Accept) + "\x01" + T(S_Cancel) +
		                      "\x01" + (g_textRequest.numTarget ? "1" : "0");
		return env->NewStringUTF(payload.c_str());
	}

	// Pedido de archivo pendiente: "id\x01save|open\x01mime\x01nombre\x01ruta" o null.
	JNIEXPORT jboolean JNICALL Java_com_mojang_minecraftpe_platforms_Platform2_pollMapartClose(JNIEnv*, jclass) { std::lock_guard<std::recursive_mutex> lock(g_amMutex); if (panic || !autoMapart || !g_am.running || inHudScreen) return false; return g_amCloseScreen.exchange(false); }
	JNIEXPORT jstring JNICALL Java_com_mojang_minecraftpe_platforms_Platform2_pollFileRequest(JNIEnv* env, jclass) {
		std::lock_guard<std::mutex> lock(g_fileMutex);
		for (FileRequest& r : g_fileRequests) {
			if (r.sent) continue;
			r.sent = true;
			std::string payload = std::to_string(r.id) + "\x01" + (r.save ? "save" : "open") + "\x01" + r.mime + "\x01" + r.title + "\x01" + r.path;
			return env->NewStringUTF(payload.c_str());
		}
		return nullptr;
	}

	JNIEXPORT void JNICALL Java_com_mojang_minecraftpe_platforms_Platform2_fileResult(JNIEnv* env, jclass, jint id, jboolean ok, jstring name) {
		const char* chars = name ? env->GetStringUTFChars(name, nullptr) : nullptr;
		{
			std::lock_guard<std::mutex> lock(g_fileMutex);
			for (FileRequest& r : g_fileRequests) {
				if (r.id != id) continue;
				r.done = true;
				r.ok = ok;
				r.picked = chars ? chars : "";
			}
		}
		if (chars) env->ReleaseStringUTFChars(name, chars);
	}

	JNIEXPORT void JNICALL Java_com_mojang_minecraftpe_platforms_Platform2_submitText(JNIEnv* env, jclass, jstring text, jboolean done) {
		const char* chars = env->GetStringUTFChars(text, nullptr);
		std::lock_guard<std::mutex> lock(g_textMutex);
		g_textRequest.incoming = chars ? chars : "";
		g_textRequest.hasIncoming = true;
		if (done) g_textRequest.finished = true;
		if (chars) env->ReleaseStringUTFChars(text, chars);
	}

	// Radio del desenfoque detras del menu, en px de pantalla (0 = ninguno).
	JNIEXPORT jint JNICALL Java_com_mojang_minecraftpe_platforms_Platform2_getBlurRadius(JNIEnv*, jclass) {
		if (!g_Initialized || panic || g_hudEditor || !g_window || (uiLiquidGlass && GatyoLiquid::hasBackdrop.load())) return 0;
		// mientras el panel se abre o se cierra el desenfoque lo acompaña
		return (jint)(uiGlassBlur * ImMax(scaleGlobal, 0.5f) * PanelAnimBlurFactor());
	}

	JNIEXPORT void JNICALL Java_com_mojang_minecraftpe_platforms_Platform2_setBlurSupported(JNIEnv*, jclass, jboolean supported) {
		g_blurSupported = supported;
	}
}

// ---------------------------------------------------------------------------
// Widgets
// ---------------------------------------------------------------------------
void Tip(const char* text) {
	if (!uiTooltips || !text || !*text) return;
	if (ImGui::IsItemHovered(ImGuiHoveredFlags_ForTooltip | ImGuiHoveredFlags_AllowWhenDisabled)) {
		ImGui::BeginTooltip();
		ImGui::PushTextWrapPos(ImGui::GetFontSize() * 22.0f);
		ImGui::TextUnformatted(text);
		ImGui::PopTextWrapPos();
		ImGui::EndTooltip();
	}
}

inline void Tip(StrId id) { Tip(T(id)); }

// Interruptor rectangular con la perilla deslizandose (reemplaza al checkbox
// en los modulos).
bool GatyoSwitch(const char* label, bool* value) {
	ImGuiWindow* window = ImGui::GetCurrentWindow();
	if (window->SkipItems) return false;

	ImGuiContext& g = *GImGui;
	const ImGuiStyle& style = g.Style;
	const ImGuiID id = window->GetID(label);
	const ImVec2 labelSize = ImGui::CalcTextSize(label, NULL, true);
	const float height = ImGui::GetFrameHeight();
	const float width = height * 1.8f;

	ImVec2 pos = window->DC.CursorPos;
	if (GatyoMaterial::cards) {
		// dentro de una tarjeta (cardgui_gatyo.h): fila con el texto a la
		// izquierda y el interruptor pegado a la derecha
		float swH = height * 0.9f, swW = swH * 1.8f;
		float minW = (labelSize.x > 0 ? labelSize.x + style.ItemInnerSpacing.x * 2.0f : 0.0f) + swW;
		ImRect rowBb(pos, ImVec2(pos.x + ImMax(ImGui::GetContentRegionAvail().x, minW), pos.y + height));
		ImGui::ItemSize(rowBb, style.FramePadding.y);
		if (!ImGui::ItemAdd(rowBb, id)) return false;
		bool hovered, held;
		bool pressed = ImGui::ButtonBehavior(rowBb, id, &hovered, &held);
		if (held) g_touchPressedItem = id;
		if (pressed && g_touchScrolled) pressed = false;
		if (pressed) {
			*value = !*value;
			ImGui::MarkItemEdited(id);
		}
		float target = *value ? 1.0f : 0.0f;
		float anim = window->StateStorage.GetFloat(id, target);
		anim = uiAnimations ? anim + (target - anim) * ImMin(1.0f, g.IO.DeltaTime * 16.0f * uiAnimSpeed) : target;
		if (fabsf(anim - target) < 0.002f) anim = target;
		window->StateStorage.SetFloat(id, anim);
		ImVec2 swMin(rowBb.Max.x - swW, pos.y + (height - swH) * 0.5f);
		GatyoMaterial::CardSwitch(window->DrawList, swMin, ImVec2(swMin.x + swW, swMin.y + swH), anim, hovered, style.Alpha);
		if (labelSize.x > 0) {
			float textMax = swMin.x - style.ItemInnerSpacing.x;
			ImGui::RenderTextEllipsis(window->DrawList, ImVec2(pos.x, pos.y + style.FramePadding.y), ImVec2(textMax, rowBb.Max.y), textMax, textMax, label, NULL, &labelSize);
		}
		return pressed;
	}
	ImRect totalBb(pos, ImVec2(pos.x + width + (labelSize.x > 0 ? style.ItemInnerSpacing.x + labelSize.x : 0.0f), pos.y + height));
	ImGui::ItemSize(totalBb, style.FramePadding.y);
	if (!ImGui::ItemAdd(totalBb, id)) return false;

	bool hovered, held;
	bool pressed = ImGui::ButtonBehavior(totalBb, id, &hovered, &held);
	if (held) g_touchPressedItem = id;
	if (pressed && g_touchScrolled) pressed = false;
	if (pressed) {
		*value = !*value;
		ImGui::MarkItemEdited(id);
	}

	float anim = window->StateStorage.GetFloat(id, *value ? 1.0f : 0.0f);
	float target = *value ? 1.0f : 0.0f;
	if (uiLiquidGlass) {
        ImGuiID velocityId=ImHashStr("##glass_velocity",0,id);
        float velocity=window->StateStorage.GetFloat(velocityId,0);
        GatyoMaterial::Spring(anim,velocity,target);
        window->StateStorage.SetFloat(velocityId,velocity);
    } else if (uiAnimations) anim += (target - anim) * ImMin(1.0f, g.IO.DeltaTime * 14.0f * uiAnimSpeed);
	else anim = target;
    window->StateStorage.SetFloat(id,anim);
    anim=ImSaturate(anim);

	GatyoPalette p = GatyoGetPalette();
	ImDrawList* dl = window->DrawList;
	ImVec2 trackMax(pos.x + width, pos.y + height);
	ImVec4 track = GatyoMix(GatyoAlpha(p.off, 0.95f), GatyoAlpha(p.accent, 0.9f), anim);
    if (uiLiquidGlass) track = GatyoMix(p.off,GatyoRgb(48,209,88),anim);
    if (!GatyoMaterial::Draw(dl,pos,trackMax,GatyoU32(GatyoAlpha(track,style.Alpha)),height*.5f))
	    dl->AddRectFilled(pos, trackMax, GatyoU32(track));
	if (hovered) dl->AddRectFilled(pos, trackMax, GatyoU32(GatyoAlpha(p.hover, 0.35f)),uiLiquidGlass?height*.5f:0.f);
	if (!uiLiquidGlass) dl->AddRect(pos, trackMax, GatyoU32(GatyoAlpha(p.border, 0.9f)));

	float inset = ImMax(2.0f, height * 0.16f);
	float knob = height - inset * 2.0f;
	float knobX = pos.x + inset + (width - inset * 2.0f - knob) * anim;
	ImVec4 knobColor = p.light ? GatyoMix(p.bg, p.text, 0.08f) : p.text;
	if (anim < 0.5f) knobColor = GatyoMix(knobColor, p.muted, 0.5f);
    if (uiLiquidGlass) knobColor = GatyoRgb(245,245,250);
    if (!GatyoMaterial::Draw(dl,ImVec2(knobX,pos.y+inset),ImVec2(knobX+knob,pos.y+inset+knob),GatyoU32(GatyoAlpha(knobColor,style.Alpha)),knob*.5f,GatyoMaterial::Knob))
    dl->AddRectFilled(ImVec2(knobX, pos.y + inset), ImVec2(knobX + knob, pos.y + inset + knob), GatyoU32(knobColor));

	if (labelSize.x > 0) {
		ImGui::RenderText(ImVec2(trackMax.x + style.ItemInnerSpacing.x, pos.y + style.FramePadding.y), label);
	}
	return pressed;
}

bool ModToggle(int mod) {
	const ModuleInfo& m = kModules[mod];
	char label[192];
	snprintf(label, sizeof(label), "%s###mod_%s", ModName(mod), m.key);
	bool changed = GatyoSwitch(label, m.value);
	if (changed && (m.flags & MF_XRAY)) rebuildChunkGeometry = true;
	Tip(ModDesc(mod));
	return changed;
}

bool ComboT(const char* label, int* value, const StrId* items, int count) {
	const char* names[16];
	count = ImMin(count, 16);
	for (int i = 0; i < count; i++) names[i] = T(items[i]);
	*value = ImClamp(*value, 0, count - 1);
	return ImGui::Combo(label, value, names, count);
}

// Titulo de seccion: texto de acento y una linea fina hasta el borde.
void SectionTitle(StrId id) {
	GatyoPalette p = GatyoGetPalette();
	ImGui::Dummy(ImVec2(0.0f, 4.0f * scaleGlobal));
	ImGui::PushStyleColor(ImGuiCol_Text, uiLiquidGlass ? p.muted : p.accent);
	ImGui::TextUnformatted(T(id));
	ImGui::PopStyleColor();
	ImVec2 min = ImGui::GetItemRectMin();
	ImVec2 max = ImGui::GetItemRectMax();
	float y = (min.y + max.y) * 0.5f;
	float right = ImGui::GetWindowPos().x + ImGui::GetWindowContentRegionMax().x;
	if (!uiLiquidGlass && right > max.x + 10.0f) {
		ImGui::GetWindowDrawList()->AddLine(ImVec2(max.x + 10.0f * scaleGlobal, y), ImVec2(right, y), GatyoU32(GatyoAlpha(p.border, 0.7f)), 1.0f);
	}
}

void MutedText(const char* text) {
	ImGui::PushStyleColor(ImGuiCol_Text, GatyoGetPalette().muted);
	ImGui::TextWrapped("%s", text);
	ImGui::PopStyleColor();
	GatyoMaterial::NoteLabel(text);  // modo Tarjetas: el slider de abajo pone su valor en esta linea
}

// Estrella de 5 puntas dibujada a mano (la fuente no trae el glifo).
void DrawStar(ImDrawList* dl, ImVec2 center, float radius, ImU32 color, bool filled) {
	ImVec2 pts[10];
	for (int i = 0; i < 10; i++) {
		float r = (i % 2 == 0) ? radius : radius * 0.45f;
		float a = -IM_PI / 2.0f + i * IM_PI / 5.0f;
		pts[i] = ImVec2(center.x + cosf(a) * r, center.y + sinf(a) * r);
	}
	if (filled) {
		for (int i = 0; i < 10; i++) dl->AddTriangleFilled(center, pts[i], pts[(i + 1) % 10], color);
	} else {
		dl->AddPolyline(pts, 10, color, ImDrawFlags_Closed, ImMax(1.0f, 1.5f * scaleGlobal));
	}
}

bool StarButton(const char* id, bool filled) {
	float size = ImGui::GetFrameHeight();
	bool pressed = ImGui::InvisibleButton(id, ImVec2(size, size));
	GatyoPalette p = GatyoGetPalette();
	ImVec2 min = ImGui::GetItemRectMin();
	ImU32 color = GatyoU32(filled ? p.secondary : (ImGui::IsItemHovered() ? p.accent : p.muted));
	DrawStar(ImGui::GetWindowDrawList(), ImVec2(min.x + size * 0.5f, min.y + size * 0.5f), size * 0.38f, color, filled);
	return pressed;
}

// Boton de acento (accion principal).
bool AccentButton(const char* label, ImVec2 size = ImVec2(0, 0)) {
	GatyoPalette p = GatyoGetPalette();
	ImGui::PushStyleColor(ImGuiCol_Button, GatyoAlpha(p.accent, 0.75f));
	ImGui::PushStyleColor(ImGuiCol_ButtonHovered, GatyoAlpha(p.accent, 0.9f));
	ImGui::PushStyleColor(ImGuiCol_ButtonActive, p.secondary);
	bool pressed = ImGui::Button(label, size);
	ImGui::PopStyleColor(3);
	return pressed;
}

// ---------------------------------------------------------------------------
// Favoritos
// ---------------------------------------------------------------------------
bool IsFavorite(int mod) {
	return std::find(uiFavorites.begin(), uiFavorites.end(), kModules[mod].key) != uiFavorites.end();
}

void ToggleFavorite(int mod) {
	auto it = std::find(uiFavorites.begin(), uiFavorites.end(), kModules[mod].key);
	if (it != uiFavorites.end()) uiFavorites.erase(it);
	else uiFavorites.push_back(kModules[mod].key);
}

static bool ModuleBlocked(int mod) {
	return (kModules[mod].flags & MF_NOLAN) && isLANGame;
}

// Cambia un modulo desde el buscador o los favoritos, respetando el bloqueo
// por anti-cheat y la reconstruccion de chunks del Xray.
static void ToggleModuleFromShortcut(int mod) {
	if (ModuleBlocked(mod)) return;
	*kModules[mod].value = !*kModules[mod].value;
	if (kModules[mod].flags & MF_XRAY) rebuildChunkGeometry = true;
}

// Fila de favoritos fijada arriba del contenido de cada pagina.
void DrawFavoritesStrip() {
	if (uiFavorites.empty()) return;
	static bool editing = false;
	GatyoPalette p = GatyoGetPalette();

	float starSize = ImGui::GetFontSize();
	ImVec2 cursor = ImGui::GetCursorScreenPos();
	DrawStar(ImGui::GetWindowDrawList(), ImVec2(cursor.x + starSize * 0.5f, cursor.y + ImGui::GetFrameHeight() * 0.5f), starSize * 0.4f, GatyoU32(p.secondary), true);
	ImGui::Dummy(ImVec2(starSize, ImGui::GetFrameHeight()));
	ImGui::SameLine();
	ImGui::AlignTextToFramePadding();
	ImGui::PushStyleColor(ImGuiCol_Text, p.muted);
	ImGui::TextUnformatted(T(S_Favorites));
	ImGui::PopStyleColor();

	float right = ImGui::GetWindowPos().x + ImGui::GetWindowContentRegionMax().x;
	int removeIndex = -1;
	for (size_t i = 0; i < uiFavorites.size(); i++) {
		int mod = FindModuleByKey(uiFavorites[i]);
		if (mod < 0) continue;
		const char* name = ModName(mod);
		char label[192];
		snprintf(label, sizeof(label), editing ? "%s  x###fav_%s" : "%s###fav_%s", name, kModules[mod].key);
		float width = ImGui::CalcTextSize(label, NULL, true).x + ImGui::GetStyle().FramePadding.x * 2.0f;
		ImGui::SameLine();
		if (ImGui::GetCursorScreenPos().x + width > right) ImGui::NewLine();

		bool on = *kModules[mod].value;
		bool blocked = ModuleBlocked(mod);
		ImGui::PushStyleColor(ImGuiCol_Button, on ? GatyoAlpha(p.accent, 0.7f) : GatyoAlpha(p.off, 0.8f));
		ImGui::PushStyleColor(ImGuiCol_Text, on ? p.text : p.muted);
		ImGui::BeginDisabled(blocked && !editing);
		if (ImGui::Button(label)) {
			if (editing) removeIndex = (int)i;
			else ToggleModuleFromShortcut(mod);
		}
		ImGui::EndDisabled();
		ImGui::PopStyleColor(2);
		Tip(blocked ? T(S_BlockedByAntiCheat) : ModDesc(mod));
	}
	if (removeIndex >= 0) uiFavorites.erase(uiFavorites.begin() + removeIndex);

	const char* editLabel = editing ? TL(S_Done) : TL(S_FavoritesEdit);
	float editWidth = ImGui::CalcTextSize(editLabel, NULL, true).x + ImGui::GetStyle().FramePadding.x * 2.0f;
	ImGui::SameLine();
	if (ImGui::GetCursorScreenPos().x + editWidth > right) ImGui::NewLine();
	ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(0, 0, 0, 0));
	ImGui::PushStyleColor(ImGuiCol_Text, p.muted);
	if (ImGui::Button(editLabel)) editing = !editing;
	ImGui::PopStyleColor(2);
	ImGui::Separator();
}

// ---------------------------------------------------------------------------
// Buscador
// ---------------------------------------------------------------------------
static std::string g_searchQuery;

// Minusculas sin tildes, para que "camara" encuentre "Cámara".
static std::string FoldForSearch(const char* text) {
	std::string out;
	for (const unsigned char* c = (const unsigned char*)text; *c; c++) {
		if (*c == 0xC3 && c[1]) {
			unsigned char n = c[1];
			char folded = 0;
			if ((n >= 0xA0 && n <= 0xA5) || (n >= 0x80 && n <= 0x85)) folded = 'a';
			else if ((n >= 0xA8 && n <= 0xAB) || (n >= 0x88 && n <= 0x8B)) folded = 'e';
			else if ((n >= 0xAC && n <= 0xAF) || (n >= 0x8C && n <= 0x8F)) folded = 'i';
			else if ((n >= 0xB2 && n <= 0xB6) || (n >= 0x92 && n <= 0x96)) folded = 'o';
			else if ((n >= 0xB9 && n <= 0xBC) || (n >= 0x99 && n <= 0x9C)) folded = 'u';
			else if (n == 0xB1 || n == 0x91) folded = 'n';
			if (folded) {
				out += folded;
				c++;
				continue;
			}
		}
		out += (char)tolower(*c);
	}
	return out;
}

static bool ModuleMatches(int mod, const std::string& query) {
	const ModuleInfo& m = kModules[mod];
	const char* fields[] = {m.name[0], m.name[1], ModDesc(mod), m.key};
	for (const char* field : fields) {
		if (FoldForSearch(field).find(query) != std::string::npos) return true;
	}
	return false;
}

// Campo de busqueda del panel lateral: al tocarlo abre el teclado de Android
// y filtra mientras se escribe.
void DrawSearchField(float width) {
	GatyoPalette p = GatyoGetPalette();
	float height = ImGui::GetFrameHeight();
	ImVec2 pos = ImGui::GetCursorScreenPos();
	bool hasQuery = !g_searchQuery.empty();
	float clearWidth = hasQuery ? height : 0.0f;

	if (ImGui::InvisibleButton("##gatyo_search", ImVec2(width - clearWidth, height))) {
		RequestTextInput(T(S_SearchTitle), &g_searchQuery);
	}
	bool hovered = ImGui::IsItemHovered();
	ImDrawList* dl = ImGui::GetWindowDrawList();
	ImVec2 max(pos.x + width, pos.y + height);
    if (!GatyoMaterial::Draw(dl,pos,max,GatyoU32(GatyoAlpha(hovered?GatyoMix(p.panel,p.text,.08f):p.panel,.9f)),height*.5f))
	    dl->AddRectFilled(pos, max, GatyoU32(hovered ? p.hover : GatyoAlpha(p.panel, 0.85f)));
	if (!uiLiquidGlass) dl->AddRect(pos, max, GatyoU32(GatyoAlpha(hasQuery ? p.accent : p.border, 0.9f)));

	// lupa
	float r = height * 0.2f;
	ImVec2 c(pos.x + height * 0.45f, pos.y + height * 0.45f);
	ImU32 iconColor = GatyoU32(p.muted);
	dl->AddCircle(c, r, iconColor, 12, ImMax(1.0f, 1.6f * scaleGlobal));
	dl->AddLine(ImVec2(c.x + r * 0.7f, c.y + r * 0.7f), ImVec2(c.x + r * 1.7f, c.y + r * 1.7f), iconColor, ImMax(1.0f, 1.8f * scaleGlobal));

	const char* text = hasQuery ? g_searchQuery.c_str() : T(S_Search);
	ImVec2 textPos(pos.x + height * 0.9f, pos.y + ImGui::GetStyle().FramePadding.y);
	dl->PushClipRect(pos, ImVec2(max.x - clearWidth, max.y), true);
	dl->AddText(textPos, GatyoU32(hasQuery ? p.text : p.muted), text);
	dl->PopClipRect();

	if (hasQuery) {
		ImGui::SameLine(0, 0);
		if (ImGui::InvisibleButton("##gatyo_search_clear", ImVec2(clearWidth, height))) g_searchQuery.clear();
		ImVec2 cm = ImGui::GetItemRectMin();
		float k = height * 0.22f;
		ImVec2 cc(cm.x + height * 0.5f, cm.y + height * 0.5f);
		ImU32 xColor = GatyoU32(ImGui::IsItemHovered() ? p.accent : p.muted);
		dl->AddLine(ImVec2(cc.x - k, cc.y - k), ImVec2(cc.x + k, cc.y + k), xColor, ImMax(1.0f, 2.0f * scaleGlobal));
		dl->AddLine(ImVec2(cc.x + k, cc.y - k), ImVec2(cc.x - k, cc.y + k), xColor, ImMax(1.0f, 2.0f * scaleGlobal));
		Tip(S_ClearSearch);
	}
}

bool SearchActive() {
	return !g_searchQuery.empty();
}

void DrawSearchResults() {
	GatyoPalette p = GatyoGetPalette();
	std::string query = FoldForSearch(g_searchQuery.c_str());
	std::vector<int> results;
	for (int i = 0; i < MOD_COUNT; i++) {
		if (ModuleMatches(i, query)) results.push_back(i);
	}

	ImGui::PushStyleColor(ImGuiCol_Text, p.muted);
	ImGui::Text(T(S_SearchResults), g_searchQuery.c_str());
	ImGui::PopStyleColor();
	ImGui::Separator();
	if (results.empty()) {
		MutedText(T(S_NoResults));
		return;
	}

	ImGui::BeginChild("##gatyo_results", ImVec2(0, 0), false);
	for (int mod : results) {
		ImGui::PushID(mod);
		bool favorite = IsFavorite(mod);
		if (StarButton("##fav", favorite)) ToggleFavorite(mod);
		Tip(favorite ? S_FavoriteRemove : S_FavoriteAdd);
		ImGui::SameLine();
		bool blocked = ModuleBlocked(mod);
		ImGui::BeginDisabled(blocked);
		ModToggle(mod);
		ImGui::EndDisabled();
		if (blocked) Tip(S_BlockedByAntiCheat);

		const char* pageName = T(kPageNames[kModules[mod].page]);
		char goLabel[96];
		snprintf(goLabel, sizeof(goLabel), "%s##go", pageName);
		float goWidth = ImGui::CalcTextSize(pageName).x + ImGui::GetStyle().FramePadding.x * 2.0f;
		ImGui::SameLine(ImMax(ImGui::GetCursorPosX(), ImGui::GetWindowContentRegionMax().x - goWidth));
		ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(0, 0, 0, 0));
		ImGui::PushStyleColor(ImGuiCol_Text, p.muted);
		if (ImGui::Button(goLabel)) {
			pageId = kModules[mod].page;
			g_searchQuery.clear();
		}
		ImGui::PopStyleColor(2);
		Tip(TF(S_GoToPage, pageName).c_str());

		MutedText(ModDesc(mod));
		ImGui::Separator();
		ImGui::PopID();
	}
	TouchScroll();
	ImGui::EndChild();
}

// ---------------------------------------------------------------------------
// Reset por seccion y general
// ---------------------------------------------------------------------------
static const char* const kKeysMovement[] = {
	"speedValue", "waterSpeedValue", "lavaSpeedValue", "alwaysSprinting", "noSlowDown", "offSlowdownTrigger",
	"noJumpDelay", "jumpValue", "gravityValue", "fastFall", "step", "ladderFly", "noclip", "creativeFly",
	"forceCreativeFly", "offWaterTrigger", "strafe", "offDrown", "damageFly",
	"gatoFly", "bypassFly", "flyDynamic", "flyAntiKick", "flyHSpeed", "flyVSpeed", "flyGlide", "flyHDynamic",
	"flyVDynamic", "flyKickInterval", "flyKickAmount", "bfInitialH", "bfInitialV", "bfInitBypH", "bfInitBypV",
	"bfFinalH", "bfFinalV", "bfFinalBypH", "bfFinalBypV", "bfGlide", "bfReleaseDelay", "bfDescentSpeed",
	"bfDescentHorizontal", "bfOnlyShift", "flyLookControl",
	"timer", "timerTps", "timerMode", "timerMaxBalance", "timerResyncDamage",
};
static const char* const kKeysCombat[] = {
	"gatoAuraX", "gaxHurttime", "gaxAttackMobs", "gaxRandomizeHit", "gaxTargetVisualize", "gaxNoSwing",
	"gaxMoveCamera", "gaxTargetMode", "gaxInterval", "gaxMultiplier", "gaxRotationMode", "gaxHitChance",
	"gaxRange", "gaxVertOffset", "gaxEclipseLead", "gaxTvColor", "gaxSwitchMode", "gaxAutoTrident", "gaxRainMode",
	"gaxFastTurbo", "gaxFastLockDeg", "gaxAbysmMaxSpeed", "gaxAbysmHumanize", "gaxAstralWobble",
	"gaxMindExplore", "gaxMindLearn", "gaxMindTiming", "gaxMindTargeting", "gaxMindEdgeSafe", "gaxMindMove",
	"plus999Aura", "p9Hurttime", "p9TargetVisualize", "p9NoSwing", "p9AutoTrident", "p9RainMode", "p9MoveCamera",
	"p9TargetMode", "p9Interval", "p9Multiplier", "p9RotationMode", "p9SwitchMode", "p9Range", "p9VertOffset", "p9TvColor",
	"autoHotbar", "autoHotbarDelay", "autoHotbarItems", "autoHotbarSlots",
	"offhand", "offhandSmart",
	"offhandSurroundOnly", "offhandItem", "offhandDelay", "offhandSwapTotem", "offhandSwapShield", "offhandInstantPop",
	"kaSwitchMode", "kaRainMode", "kaAutoTrident",
	"popCounter", "popCountSelf", "popCountFriends", "popSendPop", "popSendDeath", "popRandomMessage",
	"popMessages", "popDeathMessages",
	"killAura", "killRange", "rotationsRange", "maxKillTick", "useGeyserCooldown", "hitBox", "hitBoxValue",
	"auraType", "swing", "rotations", "targetLock", "hurtCheck", "emulateNativeAttack", "mobAura",
	"mobAuraRange", "maxMobAuraTick", "killItems", "antiFireball", "autoClicker", "maxAutoClickTick",
	"antiKnockback", "noHorses", "noVillagers", "noSnowMan", "noIronGolem", "noDonkeys", "noAllays",
	"noArmadillos", "noAxolotls", "noBats", "noBees", "noCamels", "noCats", "noChickens", "noCods",
	"noCopperGolems", "noCows", "noDolphins", "noFoxes", "noFrogs", "noGlowSquids", "noGoats",
	"noHappyGhasts", "noLlamas", "noOcelots", "noPandas", "noParrots", "noPigs", "noPiglins",
	"noPufferfishes", "noRabbits", "noSalmons", "noSheeps", "noSniffers", "noSquids", "noStriders",
	"noTadpoles", "noTropicalfishes", "noTurtles", "noWanderingtraders", "noWolfs", "noZombiepiglins",
	"noZombievillagers",
	// Suite de cristales: AutoCrystal
	"autoCrystal", "acPriority", "acWhileEating", "acBreak", "acInhibit", "acBreakDelay", "acBreakRange",
	"acMultitask", "acBuildSpeed", "acPlace", "acPlaceDelay", "acPlaceRange", "acPacketPlace", "acPacketAttack",
	"acProximity", "acEnemyDamage", "acSelfDamage", "acSwitch", "acAlternate", "acMultiPlace", "acIDPredict",
	"acIDDelay", "acKASync", "acPostDelay", "acRotate", "acSelf", "acRender", "acSlide", "acSlideSpeed",
	"acDamageText", "acFade", "acFadeDuration", "acFlat", "acFillColor", "acLineColor", "acTextColor",
	// AutoCrystalX
	"autoCrystalX", "acxPlace", "acxPacketPlace", "acxBreak", "acxPlaceDelay", "acxBreakDelay", "acxEatStop",
	"acxSync", "acxSyncDelay", "acxTargetRange", "acxPlaceRange", "acxBreakRange", "acxProximity",
	"acxEnemyDamage", "acxSelfDamage", "acxMinDamage", "acxPriority", "acxPhase", "acxMultitask", "acxJava",
	"acxRotate", "acxTerrain", "acxPacketTerrain", "acxAirPlace", "acxBlocksPerTick", "acxTerrainProx",
	"acxTerrainDelay", "acxSwitch", "acxAlternate", "acxPlaceCount", "acxSpread", "acxWasteAmount", "acxSelf", "acxIDPredict", "acxIDDelay", "acxIDPackets", "acxIDDamage",
	"acxDynamic", "acxPredictTicks", "acxVelWeight", "acxIntercept", "acxRender", "acxLerp", "acxSpeed",
	"acxDamageText", "acxFade", "acxFadeDuration", "acxFlat", "acxFillColor", "acxLineColor", "acxTextColor",
	// Placer, Helper y AntiCrystal
	"crystalPlacer", "crystalHelper",
	"antiCrystal", "antiCrystalReduceY", "antiCrystalReduceXZ", "antiCrystalHorizontal", "antiCrystalMotionSpoof",
	"antiCrystalFeetOnly",
	// SelfTrap
	"selfTrap", "selfTrapHeight", "selfTrapThickness", "selfTrapNetherite", "selfTrapRoof", "selfTrapCorners",
	"selfTrapBlocksPerTick", "selfTrapSwitch",
	// Surround
	"surround", "surroundBlocksPerTick", "surroundDelay", "surroundFloor", "surroundSupport", "surroundCorners",
	"surroundNetherite", "surroundEatStop", "surroundJumpDisable", "surroundCenter", "surroundBreakCrystals",
	"surroundRotate", "surroundSwitch", "surroundRender", "surroundFade", "surroundFillColor", "surroundLineColor",
	// AutoTrap
	"autoTrap", "autoTrapRange", "autoTrapTargets", "autoTrapBlocksPerTick", "autoTrapDelay", "autoTrapHeight",
	"autoTrapRoof", "autoTrapFloor", "autoTrapCorners", "autoTrapSupport", "autoTrapNetherite", "autoTrapEatStop",
	"autoTrapRotate", "autoTrapSwitch", "autoTrapRender", "autoTrapFade", "autoTrapFillColor", "autoTrapLineColor",
	// AutoAnchor, AutoBed y AutoCity
	"autoAnchor", "aaTargetRange", "aaPlaceRange", "aaProximity", "aaEnemyDamage", "aaSelfDamage", "aaPriority",
	"aaDelay", "aaSwitch", "aaEatStop", "aaRotate", "aaRender", "aaFade",
	"autoBed", "abTargetRange", "abPlaceRange", "abProximity", "abEnemyDamage", "abSelfDamage", "abPriority",
	"abDelay", "abSwitch", "abEatStop", "abRotate", "abRender", "abFade",
	"autoCity", "ctRange", "ctReach", "ctMode", "ctEnclosed", "ctBurrow", "ctEnemyDamage", "ctSelfDamage",
	"ctPlaceAt", "ctHit", "ctSwitch", "ctEatStop", "ctRender", "blastFillColor", "blastLineColor",
	"fxSlide", "fxSlideSpeed", "fxText", "fxPulse", "fxShaded", "fxShockwave", "fxTextColor",
};
static const char* const kKeysBuilding[] = {
	"clickAutoMine", "fastBridge", "blockReach",
	"platform", "platformRadius", "platformBlocksPerTick", "platformDelay", "platformSupport", "platformProximity",
	"packetMine", "pmType", "pmSpeed", "pmRange", "pmSwitch", "pmDelay", "pmContinueReset", "pmContinueDelay",
	"pmRetryDelay", "pmMultitask", "pmRender", "pmStartColor", "pmEndColor",
};
static const char* const kKeysPlayers[] = {"antiBot"};
static const char* const kKeysVisuals[] = {
	"xrayDefault", "xrayCaves", "xrayCam", "xrayDiamond", "xrayIron", "xrayGold", "xrayCoal", "xrayCopper",
	"xrayLapis", "xrayEmerald", "xrayRedstone", "xrayAmethyst", "xrayNetherite", "xrayQuartz",
	"xrayObsidian", "xrayBarrel", "fogState", "chamsint", "visibleColor.x", "visibleColor.y",
	"visibleColor.z", "inWallColor.x", "inWallColor.y", "inWallColor.z", "enableRainbow",
	"enableRainbowWall", "enableFov", "fov", "fullBright", "osmtBoost", "look360", "noHurtCam", "noCamDist",
	"noBoatRotation", "noCamSleep", "placeCam", "antiInvis", "derp", "noBlur", "antiBlind", "fontSize",
	"showPaperdoll", "noCaveVignette", "deathPosition", "esp", "espBox", "espLine", "espDistance",
	"espNametag", "espHealth", "espPlatform", "espHealthBar", "espHealthColor", "espLineMode",
	"espBoxStyle", "espThickness", "espOpacity", "espDistanceScale", "espHealthGradient", "espPaletteColor",
	"tracerThickness", "tracerGradient", "damageIndicators", "dmgSize", "dmgDuration", "dmgColorMode",
	"dmgColor", "visualColorMode", "flowColorA", "flowColorB", "flowSpeed", "customFov", "customFovValue",
	"espPops", "pearlTracker", "pearlPredict", "pearlOwner", "pearlColor", "logSpot", "logSpotNotify",
	"logSpotMinutes", "logSpotColor", "waypoints", "waypointDistance", "chunkBorders", "screenTint", "screenTintColor",
	// CrystalChams
	"crystalChams", "crystalChamsRotateSpeed", "crystalChamsBobSpeed", "crystalChamsBobAmount", "crystalChamsScale",
	"crystalChamsFancy", "crystalChamsFade", "crystalChamsFadeDuration", "crystalChamsFillColor",
	"crystalChamsLineColor",
	// ViewModel y SwingSpeed
	"viewModel", "swingSpeed", "swingDuration", "vmMainPos", "vmMainRot", "vmMainScale", "vmOffPos", "vmOffRot", "vmOffScale",
	// Nametags
	"nametags", "ntArmor", "ntSelf", "ntDynamic", "ntHealth", "ntColoredNames", "ntMode", "ntOpacity", "ntTextSize",
	"ntRectColor",
	// ShulkerPreview
	"shulkerPreview", "spTint", "spPosition", "spOpacity", "spScale",
	// Charms
	"charms", "charmsPop", "charmsDeath", "charmsHit", "charmsSelf", "charmsFriends", "charmsRainbow",
	"charmsPopDuration", "charmsPopRise", "charmsPopExpand", "charmsPopGlow", "charmsPopFill", "charmsPopLine",
	"charmsDeathMode", "charmsDeathDuration", "charmsDeathSize", "charmsDeathColor",
	"charmsHitMode", "charmsHitCount", "charmsHitSize", "charmsHitSpeed", "charmsHitDuration",
	"charmsHitDamageOnly", "charmsHitMobs", "charmsHitColor",
	// HoleESP y AllESP
	"holeEsp", "holeEspFill", "holeEspOutline", "holeEspRadiusH", "holeEspRadiusV", "holeEspDistance",
	"holeEspHeight", "holeEspOpacity", "holeBedrockColor", "holeObsidianColor", "holeMixedColor",
	"allEsp", "allEspPlayers", "allEspMobs", "allEspItems", "allEspXp", "allEspCrystals", "allEspTnt",
	"allEspBoats", "allEspMinecarts", "allEspMode", "allEspRadius", "allEspYRange", "allEspBudget",
	"allEspMaxBoxes", "allEspOpacity", "allEspSelected", "allEspCustom",
	"noRender", "noRenderEntities", "noRenderBlockEntities", "noRenderParticles", "noRenderWeather",
};
static const char* const kKeysHud[] = {
	"watermark", "watermarkStyle", "watermarkFps", "watermarkTps", "watermarkCoords", "watermarkVersion",
	"hudWatermarkX", "hudWatermarkY", "showPosition", "offsetTextPosX", "offsetTextPosY", "hudCoordsDecimals",
	"playerNear", "offsetTextPlayerNearPosX", "offsetTextPlayerNearPosY", "hudFpsGraph", "hudFpsGraphX",
	"hudFpsGraphY", "hudFpsGraphSeconds", "hudArrayList", "hudArrayListX", "hudArrayListY",
	"targetHud", "targetHudCompare", "targetHudTotems", "targetHudFollow", "targetHudRange", "hudTargetX", "hudTargetY",
	"itemCounter", "itemCounterVertical", "itemCounterHideZero", "hudItemsX", "hudItemsY", "hudInfo",
	"hudInfoDirection", "hudInfoBps", "hudInfoX", "hudInfoY", "sessionHud", "hudSessionX", "hudSessionY",
	"customText", "customTextValue", "customTextSize", "hudTextX", "hudTextY", "hudImage", "hudImageScale",
	"hudImageOpacity", "hudImageX", "hudImageY",
	"alAlign", "alSort", "alColorMode", "alBarStyle", "alColor", "alBgOpacity", "alTextScale", "alShadow",
	"alSuffix", "alLowercase", "alAnimate", "alHideVisuals", "alHidden", "watermarkText",
	"effectsHud", "effectsHudIcons", "effectsHudColors", "effectsHudVertical", "effectsHudBlink", "effectsHudScale",
	"hudEffectsX", "hudEffectsY", "armorHud", "armorHudVertical", "armorHudDurability", "armorHudHands",
	"armorHudScale", "hudArmorX", "hudArmorY",
};
static const char* const kKeysAppearance[] = {
    "uiLiquidCurvature", "uiLiquidBackgroundCurvature",
    "uiLiquidOpacity", "uiLiquidBrightness", "uiLiquidBlurScale", "uiLiquidControlRadius", "uiLiquidSurfaceRadius", "uiLiquidCustomTint", "uiLiquidBackground", "uiLiquidBackgroundLinked", "uiLiquidBackgroundStyle", "uiLiquidBackgroundOpacity", "uiLiquidBackgroundRefraction", "uiLiquidBackgroundBevel", "uiLiquidBackgroundDispersion", "uiLiquidBackgroundRim", "uiLiquidBackgroundTint", "uiLiquidBackgroundVibrancy", "uiLiquidBackgroundContrast", "uiLiquidBackgroundMagnify", "uiLiquidBackgroundBrightness", "uiLiquidBackgroundBlur", "uiLiquidBackgroundRadius", "uiLiquidBackgroundCustomTint", "uiLiquidTintColor", "uiLiquidBackgroundTintColor",
    "uiLiquidStyle", "uiLiquidElasticity", "uiLiquidShadow", "uiLiquidLightAngle", "uiLiquidRefractText",
	"uiLiquidGlass", "uiLiquidQuality", "uiLiquidRefraction", "uiLiquidBevel", "uiLiquidDispersion", "uiLiquidRim", "uiLiquidTint", "uiLiquidVibrancy", "uiLiquidContrast", "uiLiquidMagnify", "uiLiquidFusion", "uiLiquidMouseLight", "uiLiquidHud",
	"uiTheme", "uiAccent", "uiManualBg", "uiManualPanel", "uiManualBorder", "uiManualText", "uiManualMuted",
	"uiManualSecondary", "uiManualOff", "uiGlassOpacity", "uiGlassBlur", "uiScale", "uiAnimations",
	"uiAnimSpeed", "uiBgStyle", "uiBgDotsDensity", "uiBgIntensity", "uiBgImage", "uiBgImageOpacity",
	"uiBgVideo", "uiBgVideoOpacity", "uiBgVideoVolume",
	"uiTooltips", "notifEnabled", "notifDuration", "notifPosition", "telemetry", "uiLayout", "cgWidthScale",
	"cgBubbleX", "cgBubbleY", "cgWindows", "cgTextScale", "cgRowScale", "cgHeaderStyle", "cgBackdropDim",
	"cdWinScale", "cdOpacity", "cdColorMode", "cdColumns", "cdShowDesc", "cdX", "cdY",
	"uiRounding", "uiHudShadow",
	"uiPaEnabled", "uiPaMirror", "uiPaFromTouch", "uiPaBlur", "uiPaGlow", "uiPaStagger",
	"uiPaOpenStyle", "uiPaOpenEase", "uiPaOpenDir", "uiPaOpenTime", "uiPaOpenIntensity",
	"uiPaCloseStyle", "uiPaCloseEase", "uiPaCloseDir", "uiPaCloseTime", "uiPaCloseIntensity",
};
static const char* const kKeysKeybinds[] = {
	"hotkeyVolumeUp", "hotkeyVolumeDown", "hotkeyBack", "hotkey_A", "hotkey_B", "hotkey_C", "hotkey_D",
	"hotkey_E", "hotkey_F", "hotkey_G", "hotkey_H", "hotkey_I", "hotkey_J", "hotkey_K", "hotkey_L",
	"hotkey_M", "hotkey_N", "hotkey_O", "hotkey_P", "hotkey_Q", "hotkey_R", "hotkey_S", "hotkey_T",
	"hotkey_U", "hotkey_V", "hotkey_W", "hotkey_X", "hotkey_Y", "hotkey_Z", "hotkey_numpad_0",
	"hotkey_numpad_1", "hotkey_numpad_2", "hotkey_numpad_3", "hotkey_numpad_4", "hotkey_numpad_5",
	"hotkey_numpad_6", "hotkey_numpad_7", "hotkey_numpad_8", "hotkey_numpad_9",
	"screenButtons", "screenButtonScale", "screenButtonOpacity", "screenButtonsLocked",
};
static const char* const kKeysOther[] = {
	"iris", "irisNotify", "irisAutoOpen", "irisHideUnknown", "irisDropDupes", "irisClipboardNBT", "irisManualNbt",
	"irisDebug", "irisTrigger", "irisAmount", "irisMaxCycles", "irisCycleDelay",
	"unlockMarket", "fastDrop", "noEmoteCooldown", "myMaxPlayers", "chatModule", "chatGreenText", "chatClientSuffix",
	"chatFancy", "chatFakeName", "chatPrefixTag", "chatPrefixUpper", "chatPrefixLower", "chatPrefixNums",
	"chatSuffixTag", "chatSuffixUpper", "chatSuffixLower", "chatSuffixNums", "chatPrefixLength",
	"chatSuffixLength", "chatFakeNameValue", "chatClientName", "quickCommands",
	"chatCustomBefore", "chatCustomAfter", "chatCustomRandom", "chatBeforePhrases", "chatAfterPhrases",
	"welcomer", "welcomerLeave", "welcomerPublic", "welcomerRandom", "welcomerFriendsOnly", "welcomerCooldown",
	"welcomerJoinMessages", "welcomerLeaveMessages",
};

// Claves que el reset general no toca.
static const char* const kKeysPreserved[] = {
	"friendList", "botList", "uiLang", "uiFavorites", "uiSkipIntro", "uiDiscordShown", "playerDeathPosX", "playerDeathPosY",
	"playerDeathPosZ", "panic", "cfgVersion", "waypointList",
};

struct SectionKeys {
	const char* const* keys;
	int count;
};

SectionKeys GetSectionKeys(int page) {
	switch (page) {
		case PAGE_MOVEMENT:   return {kKeysMovement, IM_ARRAYSIZE(kKeysMovement)};
		case PAGE_COMBAT:     return {kKeysCombat, IM_ARRAYSIZE(kKeysCombat)};
		case PAGE_BUILDING:   return {kKeysBuilding, IM_ARRAYSIZE(kKeysBuilding)};
		case PAGE_PLAYERS:    return {kKeysPlayers, IM_ARRAYSIZE(kKeysPlayers)};
		case PAGE_VISUALS:    return {kKeysVisuals, IM_ARRAYSIZE(kKeysVisuals)};
		case PAGE_HUD:        return {kKeysHud, IM_ARRAYSIZE(kKeysHud)};
		case PAGE_APPEARANCE: return {kKeysAppearance, IM_ARRAYSIZE(kKeysAppearance)};
		case PAGE_KEYBINDS:   return {kKeysKeybinds, IM_ARRAYSIZE(kKeysKeybinds)};
		case PAGE_OTHER:      return {kKeysOther, IM_ARRAYSIZE(kKeysOther)};
	}
	return {nullptr, 0};
}

void ResetSection(int page) {
	SectionKeys section = GetSectionKeys(page);
	if (!section.keys) return;
	applyDefaults(section.keys, section.count);
	std::vector<const char*> msKeys = MsKeysForPage(page);
	if (!msKeys.empty()) applyDefaults(msKeys.data(), (int)msKeys.size());
	if (page == PAGE_VISUALS) rebuildChunkGeometry = true;
	onFunctionSound = true;
	Notify(TF(S_NotifySectionReset, T(kPageNames[page])), NOTIFY_INFO);
}

void ResetAll() {
	std::vector<std::string> keys;
	for (auto it = g_defaultCfg.begin(); it != g_defaultCfg.end(); ++it) {
		bool preserved = false;
		for (const char* key : kKeysPreserved) {
			if (it.key() == key) preserved = true;
		}
		if (!preserved) keys.push_back(it.key());
	}
	std::vector<const char*> ptrs;
	for (const std::string& key : keys) ptrs.push_back(key.c_str());
	applyDefaults(ptrs.data(), (int)ptrs.size());
	rebuildChunkGeometry = true;
	onFunctionSound = true;
	Notify(T(S_NotifyAllReset), NOTIFY_INFO);
}

// Modal de confirmacion compartido. `ConfirmRequest` lo abre en el proximo
// frame y `DrawConfirmModal` ejecuta la accion si el usuario confirma.
enum ConfirmAction { CONFIRM_NONE, CONFIRM_RESET_SECTION, CONFIRM_RESET_ALL, CONFIRM_DELETE_PROFILE };
static int g_confirmAction = CONFIRM_NONE;
static int g_confirmPage = 0;
static std::string g_confirmText;
static std::string g_confirmProfile;
static bool g_confirmOpenPending = false;

void ConfirmRequest(int action, const std::string& text) {
	g_confirmAction = action;
	g_confirmText = text;
	g_confirmOpenPending = true;
}

void DeleteProfile(const std::string& name);

void DrawConfirmModal() {
	if (g_confirmOpenPending) {
		ImGui::OpenPopup("##gatyo_confirm");
		g_confirmOpenPending = false;
	}
	ImGui::SetNextWindowPos(ImGui::GetMainViewport()->GetCenter(), ImGuiCond_Always, ImVec2(0.5f, 0.5f));
	if (ImGui::BeginPopupModal("##gatyo_confirm", NULL, ImGuiWindowFlags_AlwaysAutoResize | ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_NoMove)) {
		ImGui::PushTextWrapPos(ImGui::GetFontSize() * 24.0f);
		ImGui::TextUnformatted(g_confirmText.c_str());
		ImGui::PopTextWrapPos();
		ImGui::Dummy(ImVec2(0, 6.0f * scaleGlobal));
		if (AccentButton(TL(S_Confirm))) {
			if (g_confirmAction == CONFIRM_RESET_SECTION) ResetSection(g_confirmPage);
			if (g_confirmAction == CONFIRM_RESET_ALL) ResetAll();
			if (g_confirmAction == CONFIRM_DELETE_PROFILE) DeleteProfile(g_confirmProfile);
			g_confirmAction = CONFIRM_NONE;
			ImGui::CloseCurrentPopup();
		}
		ImGui::SameLine();
		if (ImGui::Button(TL(S_Cancel))) {
			g_confirmAction = CONFIRM_NONE;
			ImGui::CloseCurrentPopup();
		}
		ImGui::EndPopup();
	}
}

void RequestResetSection(int page) {
	g_confirmPage = page;
	ConfirmRequest(CONFIRM_RESET_SECTION, TF(S_ResetConfirmSection, T(kPageNames[page])));
}

// ---------------------------------------------------------------------------
// Carpeta de Gatyo, perfiles y exportacion
// ---------------------------------------------------------------------------
std::string GatyoDir() {
	return std::string("/sdcard/Android/data/") + GameName + "/files/Savage";
}

std::string ProfilesDir() {
	return GatyoDir() + "/profiles";
}

static void EnsureDir(const std::string& path) {
	mkdir(path.c_str(), 0775);
}

static void EnsureGatyoDirs() {
	EnsureDir(std::string("/sdcard/Android/data/") + GameName + "/files");
	EnsureDir(GatyoDir());
	EnsureDir(ProfilesDir());
}

static std::string SanitizeProfileName(const std::string& name) {
	std::string out;
	for (unsigned char c : name) {
		if (c >= 0x80 || isalnum(c) || c == ' ' || c == '-' || c == '_') out += (char)c;
		if (out.size() >= 32) break;
	}
	while (!out.empty() && out.back() == ' ') out.pop_back();
	while (!out.empty() && out.front() == ' ') out.erase(out.begin());
	return out;
}

static std::vector<std::string> g_profiles;
static std::string g_activeProfile;  // ultimo perfil guardado o cargado (lo muestra el modo Tarjetas)
static bool g_profilesDirty = true;

void RefreshProfiles() {
	g_profiles.clear();
	DIR* dir = opendir(ProfilesDir().c_str());
	if (dir) {
		while (dirent* entry = readdir(dir)) {
			std::string name = entry->d_name;
			if (name.size() > 5 && name.compare(name.size() - 5, 5, ".json") == 0) {
				g_profiles.push_back(name.substr(0, name.size() - 5));
			}
		}
		closedir(dir);
	}
	std::sort(g_profiles.begin(), g_profiles.end());
	g_profilesDirty = false;
}

static bool FileExists(const std::string& path) {
	struct stat st;
	return stat(path.c_str(), &st) == 0;
}

void SaveProfile(const std::string& rawName) {
	std::string name = SanitizeProfileName(rawName);
	if (name.empty()) {
		errorFunctionSound = true;
		Notify(T(S_NotifyNameRequired), NOTIFY_ERROR);
		return;
	}
	EnsureGatyoDirs();
	std::string path = ProfilesDir() + "/" + name + ".json";
	saveConfig(path);
	g_profilesDirty = true;
	if (FileExists(path)) {
		g_activeProfile = name;
		onFunctionSound = true;
		Notify(TF(S_NotifyProfileSaved, name.c_str()), NOTIFY_ON);
	} else {
		errorFunctionSound = true;
		Notify(T(S_NotifyProfileError), NOTIFY_ERROR);
	}
}

// El idioma es una preferencia del dispositivo: cargar un perfil no lo cambia.
static bool LoadConfigKeepingLanguage(const std::string& path) {
	int lang = uiLang;
	bool ok = loadConfig(path);
	uiLang = lang;
	if (ok) rebuildChunkGeometry = true;
	return ok;
}

void LoadProfile(const std::string& name) {
	if (LoadConfigKeepingLanguage(ProfilesDir() + "/" + name + ".json")) {
		g_activeProfile = name;
		onFunctionSound = true;
		Notify(TF(S_NotifyProfileLoaded, name.c_str()), NOTIFY_ON);
	} else {
		errorFunctionSound = true;
		Notify(T(S_NotifyProfileError), NOTIFY_ERROR);
	}
}

void DeleteProfile(const std::string& name) {
	if (remove((ProfilesDir() + "/" + name + ".json").c_str()) == 0) {
		if (g_activeProfile == name) g_activeProfile.clear();
		offFunctionSound = true;
		Notify(TF(S_NotifyProfileDeleted, name.c_str()), NOTIFY_OFF);
	} else {
		errorFunctionSound = true;
		Notify(T(S_NotifyProfileError), NOTIFY_ERROR);
	}
	g_profilesDirty = true;
}

// ---------------------------------------------------------------------------
// Fondo del menu: imagen propia y/o puntos animados
// ---------------------------------------------------------------------------
static GLuint g_bgTexture = 0;
static int g_bgWidth = 0, g_bgHeight = 0;
static bool g_bgTried = false;
static EGLContext g_bgContext = EGL_NO_CONTEXT;

std::string BackgroundImagePath() {
	const char* names[] = {"fondo.png", "fondo.jpg", "background.png", "background.jpg"};
	for (const char* name : names) {
		std::string path = GatyoDir() + "/" + name;
		if (FileExists(path)) return path;
	}
	return GatyoDir() + "/fondo.png";
}

bool LoadBackgroundImage() {
	EGLContext context = eglGetCurrentContext();
	if (context == EGL_NO_CONTEXT) return false;
	if (g_bgContext != context) {
		g_bgTexture = 0;
		g_bgContext = context;
	}
	g_bgTried = true;
	EnsureGatyoDirs();
	std::string data = readFile(BackgroundImagePath());
	if (data.empty()) return false;
	int w, h, channels;
	if (!stbi_info_from_memory((const stbi_uc*)data.data(), (int)data.size(), &w, &h, &channels)) return false;
	GLuint texture = CreateTextureFromMemoryPNG((const unsigned char*)data.data(), (int)data.size());
	if (!texture) return false;
	if (g_bgTexture) glDeleteTextures(1, &g_bgTexture);
	g_bgTexture = texture;
	g_bgWidth = w;
	g_bgHeight = h;
	return true;
}

// Video del fondo: el ultimo encontrado de estos nombres en la carpeta de Gatyo.
static const char* const kBgVideoNames[] = {"fondo.mp4", "fondo.webm", "fondo.mkv", "fondo.3gp", "fondo.mov", "background.mp4"};

std::string BackgroundVideoPath() {
	for (const char* name : kBgVideoNames) {
		std::string path = GatyoDir() + "/" + name;
		if (FileExists(path)) return path;
	}
	return GatyoDir() + "/fondo.mp4";
}

// Recorte tipo "cover": llena la ventana sin deformar la imagen.
static void DrawCoverTexture(ImDrawList* dl, GLuint texture, int width, int height, ImVec2 min, ImVec2 max,
		float opacity, float radius) {
	ImVec2 size(max.x - min.x, max.y - min.y);
	float windowAspect = size.x / ImMax(size.y, 1.0f);
	float imageAspect = (float)width / ImMax(height, 1);
	ImVec2 uv0(0, 0), uv1(1, 1);
	if (imageAspect > windowAspect) {
		float crop = (1.0f - windowAspect / imageAspect) * 0.5f;
		uv0.x = crop;
		uv1.x = 1.0f - crop;
	} else {
		float crop = (1.0f - imageAspect / windowAspect) * 0.5f;
		uv0.y = crop;
		uv1.y = 1.0f - crop;
	}
	dl->AddImageRounded((ImTextureID)(intptr_t)texture, min, max, uv0, uv1,
		GatyoU32(ImVec4(1, 1, 1, ImClamp(opacity, 0.f, 1.f))), radius);
}

void DrawMenuBackgroundSource(ImDrawList* dl, ImVec2 min, ImVec2 max, float radius) {
	// mientras hay un cuadro del video, reemplaza a la imagen; mientras carga
	// (o si falla) queda la imagen
	bool video = false;
	if (uiBgVideo) {
		GatyoVideoBg::MarkDrawn();
		if (GatyoVideoBg::Ready()) {
			int w = GatyoVideoBg::videoW > 0 ? GatyoVideoBg::videoW : GatyoVideoBg::texW;
			int h = GatyoVideoBg::videoH > 0 ? GatyoVideoBg::videoH : GatyoVideoBg::texH;
			DrawCoverTexture(dl, GatyoVideoBg::color, w, h, min, max, uiBgVideoOpacity, radius);
			video = true;
		}
	}
	if (uiBgImage && !video) {
		if (!g_bgTried || g_bgContext != eglGetCurrentContext()) LoadBackgroundImage();
		if (g_bgTexture && g_bgWidth > 0 && g_bgHeight > 0)
			DrawCoverTexture(dl, g_bgTexture, g_bgWidth, g_bgHeight, min, max, uiBgImageOpacity, radius);
	}
	DrawBackgroundEffect(min, max);
}

void DrawMenuBackground() {
    ImDrawList* dl=ImGui::GetWindowDrawList();
    // For panel/intro the hook already drew this before the title glyphs.
    if(uiLiquidGlass && GatyoMaterial::windowBackground && GatyoLiquid::guiPainter && GatyoLiquid::IsGuiWindow(dl)) return;
    ImVec2 min=ImGui::GetWindowPos(), size=ImGui::GetWindowSize();
    ImVec2 max(min.x+size.x,min.y+size.y);
    if(!uiLiquidBackground && dl->_OwnerName && strstr(dl->_OwnerName,"##cg_backdrop")) {
        DrawMenuBackgroundSource(dl,min,max,ImGui::GetStyle().WindowRounding);
        return;
    }
    if(uiLiquidGlass) {
        ImVec4 fill=GatyoGetPalette().bg; fill.w=ImGui::GetStyle().Alpha;
        GatyoLiquid::ComposeGuiBackground(dl,min,max,GatyoU32(fill),ImGui::GetStyle().WindowRounding,DrawMenuBackgroundSource);
    } else DrawMenuBackgroundSource(dl,min,max,ImGui::GetStyle().WindowRounding);
}

// ---------------------------------------------------------------------------
// Resultados del explorador de archivos (ver RequestFile)
// ---------------------------------------------------------------------------
bool LoadHudImage();  // visuals_gatyo.h

static bool ImageFileValid(const std::string& path) {
	std::string data = readFile(path);
	int w, h, channels;
	return !data.empty() && stbi_info_from_memory((const stbi_uc*)data.data(), (int)data.size(), &w, &h, &channels);
}

// Nombre libre en la carpeta de perfiles: "nombre", "nombre (2)", ...
static std::string FreeProfileName(const std::string& base) {
	std::string name = base.empty() ? std::string("perfil") : base;
	for (int n = 2; FileExists(ProfilesDir() + "/" + name + ".json") && n < 100; n++) {
		name = base + " (" + std::to_string(n) + ")";
	}
	return name;
}

static void AmImportImage(const std::string&, const std::string&);
static void AmImportProjectFile(const std::string&);
static void ApplyFileResult(const FileRequest& r) {
	auto fail = [] {
		errorFunctionSound = true;
		Notify(T(S_NotifyFileError), NOTIFY_ERROR);
	};
	bool temp = !r.save;
	if (!r.ok) {
		// cancelado: no es un error, solo se limpia el temporal
		if (temp || r.kind == FILE_CONFIG_EXPORT || r.kind == FILE_MAPART_EXPORT || r.kind == FILE_MAPART_PROJECT_EXPORT) remove(r.path.c_str());
		return;
	}
	switch (r.kind) {
		case FILE_IMAGE_MAPART: AmImportImage(r.path,r.picked); break;
		case FILE_MAPART_EXPORT: Notify("Lista de materiales exportada", NOTIFY_ON); remove(r.path.c_str()); return;
		case FILE_MAPART_PROJECT_EXPORT: Notify("Proyecto de AutoMapart exportado", NOTIFY_ON); remove(r.path.c_str()); return;
		case FILE_MAPART_PROJECT_IMPORT: AmImportProjectFile(r.path); return;
		case FILE_CONFIG_EXPORT:
		case FILE_PROFILE_EXPORT:
			onFunctionSound = true;
			Notify(TF(S_NotifyFileSaved, r.picked.empty() ? r.title.c_str() : r.picked.c_str()), NOTIFY_ON);
			if (r.kind == FILE_CONFIG_EXPORT) remove(r.path.c_str());
			return;
		case FILE_CONFIG_IMPORT: {
			bool ok = LoadConfigKeepingLanguage(r.path);
			(ok ? onFunctionSound : errorFunctionSound) = true;
			Notify(ok ? T(S_NotifyConfigLoaded) : T(S_NotifyFileError), ok ? NOTIFY_ON : NOTIFY_ERROR);
			break;
		}
		case FILE_PROFILE_IMPORT: {
			std::string data = readFile(r.path);
			json imported;
			if (!GatyoConfig::parse(data, g_defaultCfg, imported)) {
				fail();
				break;
			}
			std::string base = r.picked;
			size_t dot = base.rfind('.');
			if (dot != std::string::npos && dot > 0) base.resize(dot);
			std::string name = FreeProfileName(SanitizeProfileName(base));
			EnsureGatyoDirs();
			if (!writeFile(ProfilesDir() + "/" + name + ".json", data)) { fail(); break; }
			g_profilesDirty = true;
			onFunctionSound = true;
			Notify(TF(S_NotifyProfileImported, name.c_str()), NOTIFY_ON);
			break;
		}
		case FILE_VIDEO_BG: {
			// se mueve el temporal (no se copia: puede pesar cientos de MB);
			// el reproductor viejo conserva su archivo abierto hasta cerrarse
			std::string ext = ".mp4";
			size_t dot = r.picked.rfind('.');
			if (dot != std::string::npos) {
				std::string e = r.picked.substr(dot);
				for (char& c : e) c = (char)tolower((unsigned char)c);
				if (e == ".webm" || e == ".mkv" || e == ".3gp" || e == ".mov") ext = e;
			}
			std::string dest = GatyoDir() + "/fondo" + ext;
			for (const char* name : kBgVideoNames) {
				std::string other = GatyoDir() + "/" + name;
				if (other != dest) remove(other.c_str());
			}
			if (rename(r.path.c_str(), dest.c_str()) != 0) { fail(); break; }
			uiBgVideo = true;
			GatyoVideoBg::Reload(true);
			onFunctionSound = true;
			Notify(T(S_NotifyVideoImported), NOTIFY_ON);
			break;
		}
		case FILE_IMAGE_BG:
		case FILE_IMAGE_HUD: {
			if (!ImageFileValid(r.path)) {
				fail();
				break;
			}
			// el nombre que leen LoadBackgroundImage y LoadHudImage primero
			std::string dest = GatyoDir() + (r.kind == FILE_IMAGE_BG ? "/fondo.png" : "/hud.png");
			EnsureGatyoDirs();
			if (!writeFile(dest, readFile(r.path))) { fail(); break; }
			bool loaded;
			if (r.kind == FILE_IMAGE_BG) {
				loaded = LoadBackgroundImage();
				if (loaded) uiBgImage = true;
			} else {
				loaded = LoadHudImage();
				if (loaded) hudImage = true;
			}
			if (!loaded) { fail(); break; }
			onFunctionSound = true;
			Notify(T(S_NotifyImageImported), NOTIFY_ON);
			break;
		}
	}
	if (temp) remove(r.path.c_str());
}

// Una vez por frame, desde el hilo de render.
void ProcessFileResults() {
	std::vector<FileRequest> finished;
	{
		std::lock_guard<std::mutex> lock(g_fileMutex);
		for (auto it = g_fileRequests.begin(); it != g_fileRequests.end();) {
			if (it->done) {
				finished.push_back(*it);
				it = g_fileRequests.erase(it);
			} else {
				++it;
			}
		}
	}
	for (const FileRequest& r : finished) ApplyFileResult(r);
}

void RequestExportConfig() {
	std::string tmp = FileTempPath("export.json");
	saveConfig(tmp);
	if (!FileExists(tmp)) {
		errorFunctionSound = true;
		Notify(T(S_NotifyFileError), NOTIFY_ERROR);
		return;
	}
	RequestFile(FILE_CONFIG_EXPORT, true, "application/json", "Savage.json", tmp);
}

void RequestImportConfig() {
	RequestFile(FILE_CONFIG_IMPORT, false, "*/*", "", FileTempPath("import.json"));
}

void RequestImportImage(bool hud) {
	RequestFile(hud ? FILE_IMAGE_HUD : FILE_IMAGE_BG, false, "image/*", "", FileTempPath(hud ? "hud" : "bg"));
}

void RequestImportVideo() {
	RequestFile(FILE_VIDEO_BG, false, "video/*", "", FileTempPath("video"));
}

// Fallos del video de fondo (se detectan en el hilo GL, se avisan aca).
void ProcessVideoNotices() {
	if (!GatyoVideoBg::notifyError) return;
	GatyoVideoBg::notifyError = false;
	errorFunctionSound = true;
	Notify(T(S_NotifyVideoError), NOTIFY_ERROR);
}

// Ajustes del video compartidos por el panel y el ClickGUI (sin el interruptor).
static void VideoStatusText() {
	ImGui::AlignTextToFramePadding();
	switch (GatyoVideoBg::State()) {
		case GatyoVideoBg::ST_PLAYING:
			ImGui::TextUnformatted(TF(S_VideoPlaying, GatyoVideoBg::videoW, GatyoVideoBg::videoH).c_str());
			break;
		case GatyoVideoBg::ST_MISSING: ImGui::TextColored(GatyoState::Danger, "%s", T(S_VideoMissing)); break;
		case GatyoVideoBg::ST_ERROR: ImGui::TextColored(GatyoState::Danger, "%s", T(S_VideoError)); break;
		default: ImGui::TextDisabled("%s", T(S_VideoLoading)); break;
	}
}

// ---------------------------------------------------------------------------
// Editor de HUD: ventana transparente a pantalla completa (asi la ventana
// tactil de Java cubre toda la pantalla) donde cada elemento se arrastra.
// ---------------------------------------------------------------------------
static const int kHudNames[HUD_COUNT] = {
	MOD_watermark, MOD_showPosition, MOD_playerNear, MOD_hudFpsGraph, MOD_hudArrayList,
	MOD_targetHud, MOD_itemCounter, MOD_hudInfo, MOD_sessionHud, MOD_customText, MOD_hudImage,
	MOD_effectsHud, MOD_armorHud,
};

void DrawHudEditor() {
	ImGuiIO& io = ImGui::GetIO();
	GatyoPalette p = GatyoGetPalette();
	ImGui::SetNextWindowPos(ImVec2(0, 0));
	ImGui::SetNextWindowSize(io.DisplaySize);
	ImGuiWindowFlags flags = ImGuiWindowFlags_NoDecoration | ImGuiWindowFlags_NoBackground | ImGuiWindowFlags_NoMove |
	                         ImGuiWindowFlags_NoSavedSettings | ImGuiWindowFlags_NoScrollWithMouse;
	if (!ImGui::Begin("##GatyoHudEditor", NULL, flags)) {
		ImGui::End();
		return;
	}
	g_window = ImGui::GetCurrentWindow();
	ImDrawList* dl = ImGui::GetWindowDrawList();

	// cuadricula tenue y ejes centrales para alinear
	dl->AddRectFilled(ImVec2(0, 0), io.DisplaySize, GatyoU32(GatyoAlpha(p.bg, 0.30f)));
	float step = 48.0f * scaleGlobal;
	ImU32 grid = GatyoU32(GatyoAlpha(p.border, 0.35f));
	for (float x = step; x < io.DisplaySize.x; x += step) dl->AddLine(ImVec2(x, 0), ImVec2(x, io.DisplaySize.y), grid);
	for (float y = step; y < io.DisplaySize.y; y += step) dl->AddLine(ImVec2(0, y), ImVec2(io.DisplaySize.x, y), grid);
	ImU32 axis = GatyoU32(GatyoAlpha(p.accent, 0.35f));
	dl->AddLine(ImVec2(io.DisplaySize.x * 0.5f, 0), ImVec2(io.DisplaySize.x * 0.5f, io.DisplaySize.y), axis);
	dl->AddLine(ImVec2(0, io.DisplaySize.y * 0.5f), ImVec2(io.DisplaySize.x, io.DisplaySize.y * 0.5f), axis);

	// La barra se envia antes que los elementos: en ImGui, entre items que se
	// superponen gana el primero, y asi un elemento nunca le roba el toque a
	// "Listo". Se dibuja en el canal superior para quedar encima.
	dl->ChannelsSplit(2);
	dl->ChannelsSetCurrent(1);
	const char* hint = T(S_HudEditorHint);
	ImGuiStyle& style = ImGui::GetStyle();
	float buttonsWidth = ImGui::CalcTextSize(T(S_ResetPositions)).x + ImGui::CalcTextSize(T(S_Done)).x + style.FramePadding.x * 4.0f + style.ItemSpacing.x;
	float barWidth = ImMax(ImGui::CalcTextSize(hint).x, buttonsWidth) + style.WindowPadding.x * 2.0f;
	float barHeight = ImGui::GetTextLineHeight() + ImGui::GetFrameHeight() + style.ItemSpacing.y + style.WindowPadding.y * 2.0f;
	ImVec2 barMin((io.DisplaySize.x - barWidth) * 0.5f, io.DisplaySize.y - barHeight - 24.0f * scaleGlobal);
    if (!GatyoLiquid::Paint(dl,barMin,ImVec2(barMin.x+barWidth,barMin.y+barHeight),GatyoU32(p.bg),18*scaleGlobal,GatyoMaterial::Surface))
    GatyoGlassPanel(dl, barMin, ImVec2(barMin.x + barWidth, barMin.y + barHeight));
	ImGui::SetCursorScreenPos(ImVec2(barMin.x + style.WindowPadding.x, barMin.y + style.WindowPadding.y));
	ImGui::BeginGroup();
	ImGui::TextUnformatted(hint);
	if (ImGui::Button(TL(S_ResetPositions))) {
		HudResetPositions();
		Notify(T(S_NotifyPositionsReset), NOTIFY_INFO);
	}
	ImGui::SameLine();
	if (AccentButton(TL(S_Done))) {
		g_hudEditor = false;
		onFunctionSound = true;
		Notify(T(S_NotifyConfigSaved), NOTIFY_ON);
	}
	ImGui::EndGroup();
	dl->ChannelsSetCurrent(0);

	for (int e = 0; e < HUD_COUNT; e++) {
		HudRect& r = g_hudRects[e];
		if (!r.visible) continue;
		ImVec2 size(ImMax(r.max.x - r.min.x, 8.0f), ImMax(r.max.y - r.min.y, 8.0f));
		ImGui::SetCursorScreenPos(r.min);
		ImGui::PushID(e);
		ImGui::InvisibleButton("##hud_element", size);
		bool active = ImGui::IsItemActive();
		// el primer frame del toque trae el salto desde la posicion anterior del dedo
		if (active && !ImGui::IsMouseClicked(ImGuiMouseButton_Left) && ImGui::IsMouseDragging(ImGuiMouseButton_Left, 0.0f)) HudMove(e, io.MouseDelta);
		ImGui::PopID();

		ImVec4 outline = active ? p.secondary : (ImGui::IsItemHovered() ? p.accent : GatyoAlpha(p.accent, 0.6f));
		float pad = 4.0f * scaleGlobal;
        if (!GatyoLiquid::Ring(dl,r.min,r.max,ImMax(pad,3.f),GatyoU32(outline)))
    dl->AddRect(ImVec2(r.min.x - pad, r.min.y - pad), ImVec2(r.max.x + pad, r.max.y + pad), GatyoU32(outline), 0.0f, 0, ImMax(1.0f, 2.0f * scaleGlobal));
		const char* name = ModName(kHudNames[e]);
		float tagSize = 18.0f * scaleGlobal;
		ImVec2 tagPos(r.min.x - pad, r.min.y - pad - tagSize - 6.0f * scaleGlobal);
		if (tagPos.y < 0) tagPos.y = r.max.y + pad + 4.0f * scaleGlobal;
		float tagWidth = ImGui::CalcTextSize(name).x * (tagSize / ImGui::GetFontSize());
		dl->AddRectFilled(tagPos, ImVec2(tagPos.x + tagWidth + 10.0f * scaleGlobal, tagPos.y + tagSize + 6.0f * scaleGlobal), GatyoU32(GatyoAlpha(outline, 0.9f)));
		dl->AddText(nullptr, tagSize, ImVec2(tagPos.x + 5.0f * scaleGlobal, tagPos.y + 3.0f * scaleGlobal), GatyoU32(p.light ? p.bg : p.text), name);
	}
	dl->ChannelsMerge();
	ImGui::End();
}

// ---------------------------------------------------------------------------
// Panel lateral
// ---------------------------------------------------------------------------
static double g_pageSwitchTime = -10.0;
static int g_lastPage = -1;

void DrawSidebar(float width) {
    GatyoPalette p=GatyoGetPalette();
    ImGuiStyle& style=ImGui::GetStyle();
    const bool glass=uiLiquidGlass;
    // Child windows omit padding by default. Use the same real padding for
    // hitboxes, labels and the lens, instead of adding an assumed X offset.
    ImGuiWindowFlags flags=ImGuiWindowFlags_NoScrollbar;
    if(glass) flags|=ImGuiWindowFlags_AlwaysUseWindowPadding;
    ImGui::BeginChild("##gatyo_sidebar",ImVec2(width,0),false,flags);
    ImGuiWindow* window=ImGui::GetCurrentWindow();
    ImDrawList* dl=window->DrawList;
    if(glass) {
        ImVec2 a=window->Pos,b(a.x+window->Size.x,a.y+window->Size.y);
        dl->PushClipRect(window->OuterRectClipped.Min,window->OuterRectClipped.Max,false);
        GatyoLiquid::Paint(dl,a,b,GatyoU32(GatyoAlpha(p.panel,style.Alpha)),18*scaleGlobal*uiScale,GatyoMaterial::Surface);
        dl->PopClipRect();
        dl->ChannelsSplit(2); dl->ChannelsSetCurrent(1);
    }
    DrawSearchField(ImGui::GetContentRegionAvail().x);
    ImGui::Dummy(ImVec2(0,4.f*scaleGlobal));
    const float itemHeight=ImGui::GetFrameHeight()+6.f*scaleGlobal*uiScale;
    const float rowWidth=ImGui::GetContentRegionAvail().x;
    const float spacing=2.f*scaleGlobal;
    const bool searching=SearchActive();
    ImRect selectedRow;
    int selectedPage=-1;
    ImGui::PushStyleVar(ImGuiStyleVar_ItemSpacing,ImVec2(style.ItemSpacing.x,spacing));
    for(int page=0;page<PAGE_COUNT;++page) {
        ImGui::PushID(page);
        ImVec2 pos=ImGui::GetCursorScreenPos();
        if(ImGui::InvisibleButton("##page",ImVec2(rowWidth,itemHeight))) {
            pageId=page; g_searchQuery.clear();
        }
        const bool selected=pageId==page && !searching;
        const bool hovered=ImGui::IsItemHovered();
        ImVec2 max(pos.x+rowWidth,pos.y+itemHeight);
        if(selected) {
            selectedRow=ImRect(pos,max); selectedPage=page;
            if(!glass) dl->AddRectFilled(pos,max,GatyoU32(GatyoAlpha(p.accent,.20f)));
        } else if(hovered) {
            dl->AddRectFilled(pos,max,GatyoU32(GatyoAlpha(p.hover,.30f)),glass?itemHeight*.4f:0.f);
        }
        const float textX=pos.x+14.f*scaleGlobal*uiScale;
        dl->AddText(ImVec2(textX,pos.y+(itemHeight-ImGui::GetFontSize())*.5f),GatyoU32(selected?p.text:p.muted),T(kPageNames[page]));
        ImGui::PopID();
    }
    ImGui::PopStyleVar();
    if(selectedPage>=0) {
        // Animate row indices, not old pixels. Scaling, moving the window or
        // changing font metrics therefore cannot leave the indicator behind.
        const ImGuiID positionId=window->GetID("##selection_row");
        const ImGuiID velocityId=window->GetID("##selection_velocity");
        const ImGuiID frameId=window->GetID("##selection_frame");
        float row=window->StateStorage.GetFloat(positionId,float(selectedPage));
        float velocity=window->StateStorage.GetFloat(velocityId,0);
        const int frame=ImGui::GetFrameCount();
        if(!uiAnimations || window->StateStorage.GetInt(frameId,-2)!=frame-1) { row=float(selectedPage); velocity=0; }
        else if(glass) GatyoMaterial::Spring(row,velocity,float(selectedPage));
        else row+=(selectedPage-row)*ImMin(1.f,ImGui::GetIO().DeltaTime*16.f*uiAnimSpeed);
        row=ImClamp(row,0.f,float(PAGE_COUNT-1));
        window->StateStorage.SetFloat(positionId,row);
        window->StateStorage.SetFloat(velocityId,velocity);
        window->StateStorage.SetInt(frameId,frame);
        const float y=selectedRow.Min.y+(row-selectedPage)*(itemHeight+spacing);
        ImVec2 min(selectedRow.Min.x,y),max(selectedRow.Max.x,y+itemHeight);
        if(glass) {
            dl->ChannelsSetCurrent(uiLiquidRefractText?1:0);
            GatyoLiquid::Paint(dl,min,max,GatyoU32(GatyoAlpha(GatyoMix(p.panel,p.text,.10f),style.Alpha)),itemHeight*.45f,GatyoMaterial::Control);
        } else {
            min.x=window->Pos.x; max.x=min.x+4.f*scaleGlobal;
            int start=dl->VtxBuffer.Size;
            dl->AddRectFilled(min,max,GatyoU32(ImVec4(1,1,1,1)));
            GatyoShadeVerts(dl,start,dl->VtxBuffer.Size,false);
        }
    }
    if(glass) dl->ChannelsMerge();
    ImGui::EndChild();
}

// Encabezado de pagina: titulo grande con degradado y boton de reset.
void DrawPageHeader(int page) {
	GatyoPalette p = GatyoGetPalette();
	ImDrawList* dl = ImGui::GetWindowDrawList();
	float titleSize = ImGui::GetFontSize() * 1.35f;
	ImVec2 pos = ImGui::GetCursorScreenPos();
	GatyoFlowText(dl, pos, T(kPageNames[page]), titleSize, 1.0f, false);

	// derecha: acceso al ClickGUI y, si la pagina tiene ajustes, el reset
	SectionKeys keys = GetSectionKeys(page);
	ImGuiStyle& style = ImGui::GetStyle();
	const char* resetLabel = TL(S_Reset);
	const char* cgLabel = TL(S_LayoutClickGui);
	float resetWidth = keys.keys ? ImGui::CalcTextSize(resetLabel, NULL, true).x + style.FramePadding.x * 2.0f + style.ItemSpacing.x : 0.0f;
	float cgWidth = ImGui::CalcTextSize(cgLabel, NULL, true).x + style.FramePadding.x * 2.0f;
	float right = ImGui::GetWindowPos().x + ImGui::GetWindowContentRegionMax().x;
	ImGui::SetCursorScreenPos(ImVec2(right - resetWidth - cgWidth, pos.y));
	ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(0, 0, 0, 0));
	ImGui::PushStyleColor(ImGuiCol_Text, p.muted);
	if (ImGui::Button(cgLabel)) uiLayout = 1;
	Tip(S_TipLayout);
	if (keys.keys) {
		ImGui::SameLine();
		if (ImGui::Button(resetLabel)) RequestResetSection(page);
		Tip(S_ResetSection);
	}
	ImGui::PopStyleColor(2);
	ImGui::SetCursorScreenPos(ImVec2(pos.x, pos.y + titleSize + 6.0f * scaleGlobal));
	ImGui::Dummy(ImVec2(0, 0));
}

// ---------------------------------------------------------------------------
// Paginas nuevas
// ---------------------------------------------------------------------------
void ColorEditT(StrId id, float* color) {
	ImGui::ColorEdit3(TL(id), color, ImGuiColorEditFlags_NoInputs);
}

void DrawLanguageButtons() {
	GatyoPalette p = GatyoGetPalette();
	const char* names[] = {"Español", "English"};
	for (int i = 0; i < 2; i++) {
		if (i > 0) ImGui::SameLine();
		bool selected = uiLang == i;
		ImGui::PushStyleColor(ImGuiCol_Button, selected ? GatyoAlpha(p.accent, 0.8f) : GatyoAlpha(p.panel, 0.85f));
		if (ImGui::Button(names[i])) uiLang = i;
		ImGui::PopStyleColor();
	}
}

static void DrawLiquidPresets(bool background) {
    static const StrId names[]={S_LiquidPresetDiscreet,S_LiquidPresetClear,S_LiquidPresetFrosted,S_LiquidPresetPrism};
    if(ImGui::BeginCombo(TL(S_LiquidPreset),T(S_LiquidPresetPick))) {
        for(int i=0;i<IM_ARRAYSIZE(names);++i) {
            if(ImGui::Selectable(T(names[i]))) GatyoLiquid::ApplyMaterialPreset(i,background);
        }
        ImGui::EndCombo();
    }
}

static void DrawLiquidProfile(bool background) {
    ImGui::PushID(background?"liquid_background":"liquid_controls");
    if(!background) DrawLiquidPresets(false);
    auto& style=background?uiLiquidBackgroundStyle:uiLiquidStyle;
    auto& opacity=background?uiLiquidBackgroundOpacity:uiLiquidOpacity;
    auto& customTint=background?uiLiquidBackgroundCustomTint:uiLiquidCustomTint;
    auto* color=background?uiLiquidBackgroundTintColor:uiLiquidTintColor;
    auto& tint=background?uiLiquidBackgroundTint:uiLiquidTint;
    auto& brightness=background?uiLiquidBackgroundBrightness:uiLiquidBrightness;
    auto& refraction=background?uiLiquidBackgroundRefraction:uiLiquidRefraction;
    auto& curvature=background?uiLiquidBackgroundCurvature:uiLiquidCurvature;
    auto& bevel=background?uiLiquidBackgroundBevel:uiLiquidBevel;
    auto& dispersion=background?uiLiquidBackgroundDispersion:uiLiquidDispersion;
    auto& rim=background?uiLiquidBackgroundRim:uiLiquidRim;
    auto& vibrancy=background?uiLiquidBackgroundVibrancy:uiLiquidVibrancy;
    auto& contrast=background?uiLiquidBackgroundContrast:uiLiquidContrast;
    auto& magnify=background?uiLiquidBackgroundMagnify:uiLiquidMagnify;
    static const StrId materials[]={S_LiquidRegular,S_LiquidClear,S_LiquidFrosted};
    ComboT(TL(S_LiquidStyle),&style,materials,IM_ARRAYSIZE(materials));
    if(!background) ImGui::SliderFloat(TL(S_LiquidOpacity),&opacity,0.f,1.f,"%.2f");
    GatyoSwitch(TL(S_LiquidCustomTint),&customTint);
    if(customTint) ImGui::ColorEdit3(TL(S_LiquidTintColor),color,ImGuiColorEditFlags_NoInputs);
    ImGui::SliderFloat(TL(S_LiquidTint),&tint,0.f,1.f,"%.2f");
    if(background) ImGui::SliderFloat(TL(S_LiquidBackgroundRadius),&uiLiquidBackgroundRadius,0.f,64.f,"%.0f px");
    else {
        ImGui::SliderFloat(TL(S_LiquidControlRadius),&uiLiquidControlRadius,0.f,32.f,"%.0f px");
        ImGui::SliderFloat(TL(S_LiquidSurfaceRadius),&uiLiquidSurfaceRadius,0.f,48.f,"%.0f px");
    }
    {
        ImGui::SeparatorText(T(S_LiquidOptics));
        ImGui::SliderFloat(TL(S_LiquidRefraction),&refraction,0.f,background?3.f:2.f,"%.2f");
        ImGui::SliderFloat(TL(S_LiquidCurvature),&curvature,0.f,1.f,"%.2f");
        ImGui::SliderFloat(TL(S_LiquidBevel),&bevel,2.f,background?80.f:40.f,"%.0f px");
        if(background) ImGui::SliderFloat(TL(S_GlassBlur),&uiLiquidBackgroundBlur,0.f,60.f,"%.1f px");
        else ImGui::SliderFloat(TL(S_LiquidBlurScale),&uiLiquidBlurScale,0.f,3.f,"%.2fx");
        ImGui::SliderFloat(TL(S_LiquidBrightness),&brightness,.4f,2.f,"%.2f");
        ImGui::SliderFloat(TL(S_LiquidVibrancy),&vibrancy,0.f,1.f,"%.2f");
        ImGui::SliderFloat(TL(S_LiquidContrast),&contrast,0.f,1.f,"%.2f");
        ImGui::SliderFloat(TL(background?S_LiquidBackgroundMagnify:S_LiquidMagnify),&magnify,0.f,.3f,"%.2f");
        ImGui::BeginDisabled(uiLiquidQuality<2);
        ImGui::SliderFloat(TL(S_LiquidDispersion),&dispersion,0.f,1.f,"%.2f");
        ImGui::EndDisabled();
        if(uiLiquidQuality<2) MutedText(T(S_LiquidPresetQuality));
        ImGui::SliderFloat(TL(S_LiquidRim),&rim,0.f,2.f,"%.2f");
    }
    ImGui::PopID();
}

void DrawLiquidAppearance() {
    SectionTitle(S_LiquidSection);
    GatyoSwitch(TL(S_LiquidEnable), &uiLiquidGlass);
    MutedText(T(S_LiquidHint));
    if(!uiLiquidGlass) return;
    ImGui::PushItemWidth(UiUnit()*280);
    static const StrId quality[]={S_LiquidLow,S_LiquidBalanced,S_LiquidHigh};
    ComboT(TL(S_LiquidQuality),&uiLiquidQuality,quality,IM_ARRAYSIZE(quality));
    GatyoSwitch(TL(S_LiquidHud),&uiLiquidHud);
    GatyoSwitch(TL(S_LiquidBackground),&uiLiquidBackground);
    if(uiLiquidQuality>0 && !GatyoLiquid::hasBackdrop.load()) MutedText(T(S_LiquidFallback));
    // Pestanas siempre visibles: antes la optica estaba dentro de dos
    // desplegables cerrados y la del fondo solo aparecia al desvincularlo.
    if(ImGui::BeginTabBar("##liquid_tabs")) {
        if(ImGui::BeginTabItem(T(S_LiquidControls))) {
            DrawLiquidProfile(false);
            ImGui::EndTabItem();
        }
        if(ImGui::BeginTabItem(T(S_LiquidBackgroundTab))) {
            if(!uiLiquidBackground) {
                MutedText(T(S_LiquidBackgroundOff));
                if(ImGui::Button(TL(S_LiquidBackground))) uiLiquidBackground=true;
            } else {
                MutedText(T(S_LiquidBackgroundHint));
                ImGui::PushID("background_profile");
                ImGui::SliderFloat(TL(S_LiquidOpacity),&uiLiquidBackgroundOpacity,0.f,1.f,"%.2f");
                MutedText(T(S_LiquidBackgroundOpacityHint));
                GatyoSwitch(TL(S_LiquidBackgroundLinked),&uiLiquidBackgroundLinked);
                if(uiLiquidBackgroundLinked) {
                    MutedText(T(S_LiquidBackgroundLinkedHint));
                    if(ImGui::Button(TL(S_LiquidBackgroundCopy))) GatyoLiquid::CopyControlsToBackground();
                } else {
                    DrawLiquidPresets(true);
                    DrawLiquidProfile(true);
                }
                ImGui::PopID();
            }
            ImGui::EndTabItem();
        }
        if(ImGui::BeginTabItem(T(S_LiquidLighting))) {
            ImGui::SliderFloat(TL(S_LiquidElasticity),&uiLiquidElasticity,0.f,2.f,"%.2f");
            ImGui::SliderFloat(TL(S_LiquidShadow),&uiLiquidShadow,0.f,3.f,"%.2f");
            ImGui::SliderFloat(TL(S_LiquidFusion),&uiLiquidFusion,0.f,32.f,"%.0f px");
            GatyoSwitch(TL(S_LiquidMouseLight),&uiLiquidMouseLight);
            if(!uiLiquidMouseLight) ImGui::SliderFloat(TL(S_LiquidLightAngle),&uiLiquidLightAngle,0.f,360.f,"%.0f");
            GatyoSwitch(TL(S_LiquidRefractText),&uiLiquidRefractText);
            MutedText(T(S_LiquidMotion));
            ImGui::EndTabItem();
        }
        ImGui::EndTabBar();
    }
    ImGui::PopItemWidth();
}

void DrawCardGuiSettings(float width);  // cardgui_gatyo.h

void DrawAppearancePage() {
	float u = UiUnit();
    DrawLiquidAppearance();

	SectionTitle(S_SectionLanguage);
	DrawLanguageButtons();

	SectionTitle(S_SectionLayout);
	{
		static const StrId layouts[] = {S_LayoutPanel, S_LayoutClickGui, S_LayoutCards};
		ImGui::PushItemWidth(u * 300);
		ComboT("##layout", &uiLayout, layouts, IM_ARRAYSIZE(layouts));
		Tip(uiLayout == 2 ? S_TipLayoutCards : S_TipLayout);
		if (uiLayout == 1) ImGui::SliderFloat(TL(S_CgWindowWidth), &cgWidthScale, 0.6f, 1.6f, "%.2fx");
		ImGui::PopItemWidth();
		if (uiLayout == 2) DrawCardGuiSettings(u * 300);
	}

	SectionTitle(S_SectionTheme);
	ImGui::PushItemWidth(u * 300);
	// el orden es el del indice guardado (Manual sigue en el 3)
	static const StrId themes[] = {S_ThemeGatyo, S_ThemeDark, S_ThemeLight, S_ThemeManual, S_ThemeMidnight, S_ThemeForest, S_ThemeAmoled};
	ComboT("##theme", &uiTheme, themes, IM_ARRAYSIZE(themes));
	ImGui::SliderFloat(TL(S_UiRounding), &uiRounding, 0.0f, 16.0f, "%.0f px");
	Tip(S_TipUiRounding);
	ImGui::PopItemWidth();
	ModToggle(MOD_uiHudShadow);
	if (uiTheme == 3) {
		ColorEditT(S_ManualBg, uiManualBg); ImGui::SameLine();
		ColorEditT(S_ManualPanel, uiManualPanel); ImGui::SameLine();
		ColorEditT(S_ManualBorder, uiManualBorder);
		ColorEditT(S_ManualText, uiManualText); ImGui::SameLine();
		ColorEditT(S_ManualMuted, uiManualMuted);
		ColorEditT(S_ManualSecondary, uiManualSecondary); ImGui::SameLine();
		ColorEditT(S_ManualOff, uiManualOff);
	}

	SectionTitle(S_SectionAccent);
	ImGui::ColorEdit3("##accent", uiAccent, ImGuiColorEditFlags_NoInputs);
	static const StrId presetNames[] = {S_AccentViolet, S_AccentPink, S_AccentLavender, S_AccentCyan, S_AccentMint, S_AccentAmber, S_AccentCoral};
	for (int i = 0; i < IM_ARRAYSIZE(kAccentPresets); i++) {
		ImGui::SameLine();
		const GatyoAccentPreset& preset = kAccentPresets[i];
		ImGui::PushID(i);
		if (ImGui::ColorButton("##preset", GatyoRgb(preset.r, preset.g, preset.b), ImGuiColorEditFlags_NoTooltip, ImVec2(ImGui::GetFrameHeight(), ImGui::GetFrameHeight()))) {
			uiAccent[0] = preset.r / 255.0f;
			uiAccent[1] = preset.g / 255.0f;
			uiAccent[2] = preset.b / 255.0f;
		}
		Tip(presetNames[i]);
		ImGui::PopID();
	}

	SectionTitle(S_SectionGlass);
	ImGui::PushItemWidth(u * 300);
	ImGui::SliderFloat(TL(S_GlassOpacity), &uiGlassOpacity, 0.3f, 1.0f, "%.2f");
	ImGui::SliderInt(TL(S_GlassBlur), &uiGlassBlur, 0, 60, "%d px");
	Tip(S_TipGlassBlur);
	ImGui::PopItemWidth();
	if (!uiLiquidGlass && !g_blurSupported) MutedText(T(S_BlurUnsupported));

	SectionTitle(S_SectionMenu);
	ImGui::PushItemWidth(u * 300);
	static float pendingScale = 1.0f;
	ImGui::SliderFloat(TL(S_MenuScale), &pendingScale, 0.8f, 1.4f, "%.2fx");
	if (ImGui::IsItemDeactivatedAfterEdit()) uiScale = pendingScale;
	if (!ImGui::IsItemActive()) pendingScale = uiScale;
	Tip(S_TipMenuScale);
	ModToggle(MOD_uiAnimations);
	ImGui::SameLine();
	ModToggle(MOD_uiTooltips);
	ImGui::BeginDisabled(!uiAnimations);
	ImGui::SliderFloat(TL(S_AnimSpeed), &uiAnimSpeed, 0.25f, 3.0f, "%.2fx");
	ImGui::EndDisabled();
	ImGui::PopItemWidth();
	MutedText(T(S_TipDoubleTap));
	DrawPanelAnimSettings(u * 300, false);

	SectionTitle(S_SectionBackground);
	ImGui::PushItemWidth(u * 300);
	ComboT(TL(S_BgStyle), &uiBgStyle, kBackgroundNames, BG_COUNT);
	Tip(S_TipBgStyle);
	if (uiBgStyle != BG_NONE) {
		ImGui::SliderFloat(TL(S_BgIntensity), &uiBgIntensity, 0.1f, 1.0f, "%.2f");
		if (uiBgStyle == BG_DOTS || uiBgStyle == BG_PARTICLES || uiBgStyle == BG_STARS) {
			ImGui::SliderInt(TL(S_DotsDensity), &uiBgDotsDensity, 20, 400);
		}
	}
	if (ModToggle(MOD_uiBgImage) && uiBgImage) LoadBackgroundImage();
	if (uiBgImage) {
		ImGui::SliderFloat(TL(S_ImageOpacity), &uiBgImageOpacity, 0.05f, 1.0f, "%.2f");
		if (AccentButton(TL(S_PickImage))) RequestImportImage(false);
		Tip(S_TipFilePicker);
		ImGui::SameLine();
		if (ImGui::Button(TL(S_ReloadImage))) LoadBackgroundImage();
		ImGui::SameLine();
		if (g_bgTexture) {
			ImGui::AlignTextToFramePadding();
			ImGui::TextUnformatted(TF(S_ImageLoaded, g_bgWidth, g_bgHeight).c_str());
		} else {
			ImGui::AlignTextToFramePadding();
			ImGui::TextColored(GatyoState::Danger, "%s", T(S_ImageMissing));
		}
	}
	if (ModToggle(MOD_uiBgVideo) && uiBgVideo) GatyoVideoBg::Reload(false);
	if (uiBgVideo) {
		ImGui::SliderFloat(TL(S_VideoOpacity), &uiBgVideoOpacity, 0.05f, 1.0f, "%.2f");
		ImGui::SliderFloat(TL(S_VideoVolume), &uiBgVideoVolume, 0.0f, 1.0f, uiBgVideoVolume <= 0.0f ? T(S_VideoMuted) : "%.2f");
		if (AccentButton(TL(S_PickVideo))) RequestImportVideo();
		Tip(S_TipFilePicker);
		ImGui::SameLine();
		if (ImGui::Button(TL(S_ReloadVideo))) GatyoVideoBg::Reload(true);
		ImGui::SameLine();
		VideoStatusText();
		MutedText(T(S_TipBgVideo));
	}
	ImGui::PopItemWidth();

	SectionTitle(S_SectionNotifications);
	ImGui::PushItemWidth(u * 300);
	ModToggle(MOD_notifEnabled);
	ImGui::BeginDisabled(!notifEnabled);
	ImGui::SliderFloat(TL(S_NotifDuration), &notifDuration, 1.5f, 10.0f, "%.1f");
	static const StrId positions[] = {S_PosBottomRight, S_PosTopRight};
	ComboT(TL(S_NotifPosition), &notifPosition, positions, IM_ARRAYSIZE(positions));
	ImGui::EndDisabled();
	ModToggle(MOD_telemetry);
	ImGui::PopItemWidth();
}

// Combo de los modos de rotacion de GatoAuraX: "Ninguna" se traduce, el resto
// son nombres propios de GatoClient y de Abysm.
bool GatoAuraXRotationCombo(const char* label) {
	const char* names[GAX_ROT_COUNT];
	for (int i = 0; i < GAX_ROT_COUNT; i++) names[i] = i == GAX_ROT_NONE ? T(S_GaxRotNone) : kGaxRotNames[i];
	return ImGui::Combo(label, &gaxRotationMode, names, GAX_ROT_COUNT);
}

void DrawAuraWeaponSettings(int* switchMode, bool* rainMode, bool* autoTrident, float width);
void DrawGaxMindSettings(float width);

// Pestaña "GatoAuraX" de Combate.
void DrawGatoAuraXTab() {
	float u = UiUnit();
	ModToggle(MOD_gatoAuraX);
	ImGui::PushItemWidth(u * 300);
	static const StrId targetModes[] = {S_GaxSingle, S_GaxMulti};
	ComboT(TL(S_GaxTargetMode), &gaxTargetMode, targetModes, IM_ARRAYSIZE(targetModes));
	ImGui::SliderFloat(TL(S_GaxRange), &gaxRange, 2.0f, 150.0f, "%.1f");
	ImGui::SliderInt(TL(S_GaxInterval), &gaxInterval, 0, 20);
	ImGui::SliderInt(TL(S_GaxMultiplier), &gaxMultiplier, 1, 20);
	GatoAuraXRotationCombo(TL(S_GaxRotation));
	Tip(S_TipGaxRotation);
	if (gatoAuraX && gaxRotationMode != GAX_ROT_MIND) {
		std::string target;
		int style;
		{
			std::lock_guard<std::mutex> lock(g_gaxStatusMutex);
			target = g_gaxStatusTarget;
			style = g_gaxStatusStyle;
		}
		static const StrId kStyleNames[GAX_STYLE_COUNT] = {
			S_GaxStyleSpinner, S_GaxStyleJitter, S_GaxStyleSnap, S_GaxStyleAir,
			S_GaxStyleStrafer, S_GaxStyleLocked, S_GaxStyleIdle, S_GaxStyleUnknown,
		};
		if (target.empty()) MutedText(T(S_GaxStatusNone));
		else if (style >= 0 && style < GAX_STYLE_COUNT) MutedText(TF(S_GaxStatusStyle, target.c_str(), T(kStyleNames[style])).c_str());
		else MutedText(TF(S_GaxStatus, target.c_str()).c_str());
	}
	if (gaxRotationMode == GAX_ROT_ECLIPSE) {
		ImGui::SliderFloat(TL(S_GaxEclipseLead), &gaxEclipseLead, 0.0f, 4.0f, "%.1f");
		Tip(S_TipGaxEclipse);
	}
	if (GaxUsesFastChase(gaxRotationMode)) {
		ImGui::SliderFloat(TL(S_GaxFastTurbo), &gaxFastTurbo, 0.1f, 2.0f, "%.2f");
		Tip(S_TipGaxFastTurbo);
		ImGui::SliderFloat(TL(S_GaxFastLock), &gaxFastLockDeg, 0.0f, 15.0f, "%.1f");
		Tip(S_TipGaxFastLock);
	}
	if (gaxRotationMode == GAX_ROT_ASTRAL || gaxRotationMode == GAX_ROT_HVHGOD || gaxRotationMode == GAX_ROT_MIND) {
		ImGui::Checkbox(TL(S_GaxAstralWobble), &gaxAstralWobble);
		Tip(S_TipGaxAstralWobble);
	}
	if (gaxRotationMode == GAX_ROT_ABYSM || gaxRotationMode == GAX_ROT_MIND) {
		ImGui::SliderFloat(TL(S_GaxAbysmSpeed), &gaxAbysmMaxSpeed, 5.0f, 180.0f, "%.0f");
		Tip(S_TipGaxAbysmSpeed);
		ImGui::SliderFloat(TL(S_GaxAbysmHumanize), &gaxAbysmHumanize, 0.0f, 5.0f, "%.1f");
		Tip(S_TipGaxAbysmHumanize);
	}
	ImGui::SliderFloat(TL(S_GaxVertOffset), &gaxVertOffset, -1.0f, 1.0f, "%.2f");
	ImGui::PopItemWidth();
	DrawGaxMindSettings(u * 300);
	MutedText(T(S_TipGaxKeys));

	ModToggle(MOD_gaxMoveCamera);
	ImGui::SameLine();
	ModToggle(MOD_gaxHurttime);
	ModToggle(MOD_gaxAttackMobs);
	ImGui::SameLine();
	ModToggle(MOD_gaxNoSwing);
	ModToggle(MOD_gaxRandomizeHit);
	if (gaxRandomizeHit) {
		ImGui::SameLine();
		ImGui::PushItemWidth(u * 260);
		ImGui::SliderInt(TL(S_GaxHitChance), &gaxHitChance, 1, 100);
		ImGui::PopItemWidth();
	}
	ModToggle(MOD_gaxTargetVisualize);
	if (gaxTargetVisualize) {
		ImGui::SameLine();
		ImGui::ColorEdit4(TL(S_GaxTvColor), gaxTvColor, ImGuiColorEditFlags_NoInputs);
	}
	DrawAuraWeaponSettings(&gaxSwitchMode, &gaxRainMode, &gaxAutoTrident, u * 300);
}

// Cambio de arma, Modo lluvia y Tridente en el agua: los comparten GatoAuraX y
// el +999 Aura. Ancho negativo = fila del ClickGUI.
void DrawAuraWeaponSettings(int* switchMode, bool* rainMode, bool* autoTrident, float width) {
	static const StrId switchModes[] = {S_Off, S_AuraSwitchFull, S_AuraSwitchSilent};
	ImGui::PushID(switchMode);
	ImGui::PushItemWidth(width);
	ComboT(TL(S_AuraSwitch), switchMode, switchModes, IM_ARRAYSIZE(switchModes));
	Tip(S_TipAuraSwitch);
	ImGui::Checkbox(TL(S_AuraRainMode), rainMode);
	Tip(S_TipAuraRainMode);
	ImGui::Checkbox(TL(S_AuraAutoTrident), autoTrident);
	Tip(S_TipAuraAutoTrident);
	ImGui::PopItemWidth();
	ImGui::PopID();
}

// Lo que la Mente ve y decide (hilo de ImGui: copia del estado del tick).
static void DrawGaxMindStatus() {
	GaxMind::Status s = GaxMindStatus();
	if (!s.active) return;
	static const StrId kStyles[GAX_STYLE_COUNT] = {
		S_GaxStyleSpinner, S_GaxStyleJitter, S_GaxStyleSnap, S_GaxStyleAir,
		S_GaxStyleStrafer, S_GaxStyleLocked, S_GaxStyleIdle, S_GaxStyleUnknown,
	};
	static const StrId kTactics[] = {S_GaxMindTacPressure, S_GaxMindTacTrade, S_GaxMindTacDefensive};
	static const StrId kTimings[] = {S_GaxMindTimAsap, S_GaxMindTimSync, S_GaxMindTimCrit};
	static const StrId kMans[] = {S_GaxMindManOrbit, S_GaxMindManFlip, S_GaxMindManSpace, S_GaxMindManEngage, S_GaxMindManRetreat};
	MutedText(TF(S_GaxMindMemory, s.profiles).c_str());
	if (s.target.empty()) {
		MutedText(T(S_GaxStatusNone));
		return;
	}
	const char* style = T(kStyles[ImClamp(s.style, 0, GAX_STYLE_COUNT - 1)]);
	MutedText(TF(S_GaxMindLine1, s.target.c_str(), style, T(kTactics[ImClamp(s.tactic, 0, 2)])).c_str());
	const char* mode = s.mode >= 0 && s.mode < GAX_ROT_COUNT ? kGaxRotNames[s.mode] : T(S_GaxMindDeciding);
	const char* timing = s.timing >= 0 ? T(kTimings[ImClamp(s.timing, 0, 2)]) : T(S_Off);
	MutedText(TF(S_GaxMindLine2, mode, (int)(s.modeRate * 100.0f + 0.5f), s.modeN, timing, s.sync).c_str());
	if (s.man >= 0) MutedText(TF(S_GaxMindLine3, T(kMans[ImClamp(s.man, 0, 4)]), s.moving ? "" : T(S_GaxMindIdle), s.reaction).c_str());
	MutedText(TF(S_GaxMindLine4, s.hits, s.misses, s.encounters).c_str());
}

// Ajustes de la Mente (solo con ese modo). Ancho negativo = fila del ClickGUI.
void DrawGaxMindSettings(float width) {
	if (gaxRotationMode != GAX_ROT_MIND) return;
	bool row = width < 0.0f;
	ImGui::PushID("gaxmind");
	ImGui::PushItemWidth(width);
	if (gatoAuraX) DrawGaxMindStatus();
	if (row) MutedText(T(S_GaxMindExplore));
	ImGui::SliderFloat(row ? "##explore" : TL(S_GaxMindExplore), &gaxMindExplore, 0.0f, 30.0f, "%.0f");
	Tip(S_TipGaxMindExplore);
	static const StrId moveModes[] = {S_Off, S_GaxMindMoveAssist, S_GaxMindMoveFull};
	if (row) MutedText(T(S_GaxMindMove));
	ComboT(row ? "##move" : TL(S_GaxMindMove), &gaxMindMove, moveModes, IM_ARRAYSIZE(moveModes));
	Tip(S_TipGaxMindMove);
	ImGui::Checkbox(TL(S_GaxMindEdgeSafe), &gaxMindEdgeSafe);
	Tip(S_TipGaxMindEdgeSafe);
	ImGui::Checkbox(TL(S_GaxMindTiming), &gaxMindTiming);
	Tip(S_TipGaxMindTiming);
	ImGui::Checkbox(TL(S_GaxMindTargeting), &gaxMindTargeting);
	Tip(S_TipGaxMindTargeting);
	ImGui::Checkbox(TL(S_GaxMindLearn), &gaxMindLearn);
	Tip(S_TipGaxMindLearn);
	if (ImGui::Button(TL(S_GaxMindForget))) GaxMindForget(false);
	// borrar todo pide un segundo toque en menos de 3 s
	static double armedAt = -10.0;
	double now = ImGui::GetTime();
	bool armed = now - armedAt < 3.0;
	if (ImGui::Button(armed ? TL(S_GaxMindConfirm) : TL(S_GaxMindForgetAll))) {
		if (armed) {
			GaxMindForget(true);
			armedAt = -10.0;
		} else {
			armedAt = now;
		}
	}
	ImGui::PopItemWidth();
	ImGui::PopID();
}

// Cambio de arma del KillAura (tridente o espada segun el contexto). Ancho
// negativo = fila del ClickGUI.
void DrawKillAuraSwitchSettings(float width) {
	static const StrId switchModes[] = {S_Off, S_AuraSwitchFull, S_AuraSwitchSilent};
	ImGui::PushID("kaswitch");
	ImGui::PushItemWidth(width);
	if (width < 0.0f) MutedText(T(S_AuraSwitch));
	ComboT(width < 0.0f ? "##kaswitch" : TL(S_AuraSwitch), &kaSwitchMode, switchModes, IM_ARRAYSIZE(switchModes));
	Tip(S_TipKaSwitch);
	if (kaSwitchMode != 0) {
		ImGui::Checkbox(TL(S_AuraRainMode), &kaRainMode);
		Tip(S_TipAuraRainMode);
		if (width >= 0.0f) ImGui::SameLine();
		ImGui::Checkbox(TL(S_AuraAutoTrident), &kaAutoTrident);
		Tip(S_TipAuraAutoTrident);
	}
	ImGui::PopItemWidth();
	ImGui::PopID();
}

// Ajustes del +999 Aura (pestaña de Combate y fila del ClickGUI).
void DrawPlus999AuraSettings(float width) {
	static const StrId targetModes[] = {S_GaxSingle, S_GaxMulti};
	ImGui::PushID("p9");
	ImGui::PushItemWidth(width);
	const char* rotNames[P9_ROT_COUNT];
	for (int i = 0; i < P9_ROT_COUNT; i++) rotNames[i] = i == P9_ROT_NONE ? T(S_GaxRotNone) : kP9RotNames[i];
	ImGui::Combo(TL(S_GaxRotation), &p9RotationMode, rotNames, P9_ROT_COUNT);
	Tip(S_TipP9Rotation);
	ComboT(TL(S_GaxTargetMode), &p9TargetMode, targetModes, IM_ARRAYSIZE(targetModes));
	ImGui::SliderFloat(TL(S_GaxRange), &p9Range, 2.0f, 150.0f, "%.1f");
	ImGui::SliderInt(TL(S_GaxInterval), &p9Interval, 0, 20);
	ImGui::SliderInt(TL(S_GaxMultiplier), &p9Multiplier, 1, 20);
	if (p9RotationMode == P9_ROT_AIRHVH) {
		ImGui::SliderFloat(TL(S_GaxVertOffset), &p9VertOffset, -1.0f, 1.0f, "%.2f");
		Tip(S_TipP9VertOffset);
	}
	ImGui::Checkbox(TL(S_AuraMoveCamera), &p9MoveCamera);
	ImGui::Checkbox(TL(S_AuraHurttime), &p9Hurttime);
	ImGui::Checkbox(TL(S_AuraNoSwing), &p9NoSwing);
	ImGui::Checkbox(TL(S_AuraTargetVisualize), &p9TargetVisualize);
	Tip(S_TipP9TargetVisualize);
	if (p9TargetVisualize) ImGui::ColorEdit4(TL(S_GaxTvColor), p9TvColor, ImGuiColorEditFlags_NoInputs);
	ImGui::PopItemWidth();
	DrawAuraWeaponSettings(&p9SwitchMode, &p9RainMode, &p9AutoTrident, width);
	ImGui::PopID();
}

// Pestaña "+999 Aura" de Combate.
void DrawPlus999AuraTab() {
	ModToggle(MOD_plus999Aura);
	DrawPlus999AuraSettings(UiUnit() * 300);
	MutedText(T(S_TipGaxKeys));
}

// Ajustes de AutoHotbar: cada item con su casilla y su slot.
void DrawAutoHotbarSettings(float width) {
	ImGui::PushID("autohotbar");
	MutedText(T(S_TipAutoHotbar));
	ImGui::PushItemWidth(width);
	ImGui::SliderInt(TL(S_AhDelay), &autoHotbarDelay, 0, 20);
	ImGui::PopItemWidth();
	bool narrow = width < 0.0f;
	float slider = narrow ? -1.0f : UiUnit() * 160;
	for (int i = 0; i < AH_COUNT; i++) {
		ImGui::PushID(i);
		ImGui::Checkbox(T(kAutoHotbarEntries[i].label), &autoHotbarItems[i]);
		if (autoHotbarItems[i]) {
			if (!narrow) ImGui::SameLine(UiUnit() * 360);
			ImGui::PushItemWidth(slider);
			ImGui::SliderInt("##slot", &autoHotbarSlots[i], 1, 9, (std::string(T(S_AhSlot)) + " %d").c_str());
			ImGui::PopItemWidth();
		}
		ImGui::PopID();
	}
	ImGui::PopID();
}

// Ajustes de ViewModel: posicion, giro y tamaño de cada mano.
void DrawViewModelSettings(float width) {
	ImGui::PushID("viewmodel");
	ImGui::PushItemWidth(width);
	auto hand = [&](StrId title, float* pos, float* rot, float* scale, const char* id) {
		ImGui::PushID(id);
		SectionTitle(title);
		ImGui::SliderFloat3(TL(S_VmPosition), pos, -2.0f, 2.0f, "%.2f");
		Tip(S_TipVmPosition);
		ImGui::SliderFloat3(TL(S_VmRotation), rot, -180.0f, 180.0f, "%.0f");
		ImGui::SliderFloat3(TL(S_VmScale), scale, -1.0f, 2.0f, "%.2f");
		Tip(S_TipVmScale);
		if (ImGui::Button(TL(S_VmReset))) {
			for (int i = 0; i < 3; i++) {
				pos[i] = rot[i] = 0.0f;
				scale[i] = 1.0f;
			}
		}
		ImGui::PopID();
	};
	hand(S_VmMainHand, vmMainPos, vmMainRot, vmMainScale, "main");
	ImGui::SameLine();
	if (ImGui::Button(TL(S_VmCopyToOff))) {
		// la segunda mano esta del otro lado: X y los giros en Y/Z van espejados
		for (int i = 0; i < 3; i++) {
			vmOffPos[i] = i == 0 ? -vmMainPos[i] : vmMainPos[i];
			vmOffRot[i] = i == 0 ? vmMainRot[i] : -vmMainRot[i];
			vmOffScale[i] = vmMainScale[i];
		}
	}
	hand(S_VmOffHand, vmOffPos, vmOffRot, vmOffScale, "off");
	ImGui::PopItemWidth();
	ImGui::PopID();
}

void DrawSwingSpeedSettings(float width) {
	ImGui::PushItemWidth(width);
	ImGui::SliderInt(TL(S_SwingTicks), &swingDuration, 1, 70);
	Tip(S_TipSwingTicks);
	ImGui::PopItemWidth();
}

// Ajustes de Nametags (pestaña Render de Visuales y fila del ClickGUI).
void DrawNametagsSettings(float width) {
	static const StrId modes[] = {S_NtModeNone, S_NtModeUnderline, S_NtModeOutline};
	ImGui::PushID("nametags");
	ImGui::PushItemWidth(width);
	ComboT(TL(S_NtMode), &ntMode, modes, IM_ARRAYSIZE(modes));
	ImGui::SliderInt(TL(S_NtOpacity), &ntOpacity, 0, 255);
	ImGui::SliderFloat(TL(S_NtTextSize), &ntTextSize, 0.5f, 2.0f, "%.2f");
	if (ntMode > 0) ImGui::ColorEdit4(TL(S_NtRectColor), ntRectColor, ImGuiColorEditFlags_NoInputs);
	ImGui::Checkbox(TL(S_NtArmor), &ntArmor);
	Tip(S_TipNtArmor);
	ImGui::Checkbox(TL(S_NtSelf), &ntSelf);
	Tip(S_TipNtSelf);
	ImGui::Checkbox(TL(S_NtDynamic), &ntDynamic);
	Tip(S_TipNtDynamic);
	ImGui::Checkbox(TL(S_NtHealth), &ntHealth);
	ImGui::Checkbox(TL(S_NtColoredNames), &ntColoredNames);
	Tip(S_TipNtColoredNames);
	ImGui::PopItemWidth();
	ImGui::PopID();
}

// Ajustes de ShulkerPreview (pestaña Render de Visuales y fila del ClickGUI).
void DrawShulkerPreviewSettings(float width) {
	static const StrId positions[] = {S_SpPosTop, S_SpPosBottom, S_SpPosLeft, S_SpPosRight, S_SpPosNear};
	ImGui::PushID("shulkerPreview");
	ImGui::PushItemWidth(width);
	ComboT(TL(S_SpPosition), &spPosition, positions, IM_ARRAYSIZE(positions));
	Tip(S_TipSpPosition);
	ImGui::SliderFloat(TL(S_SpScale), &spScale, 0.5f, 2.0f, "%.2f");
	ImGui::SliderInt(TL(S_SpOpacity), &spOpacity, 0, 255);
	ImGui::Checkbox(TL(S_SpTint), &spTint);
	Tip(S_TipSpTint);
	ImGui::PopItemWidth();
	ImGui::PopID();
}

// ---------------------------------------------------------------------------
// Suite de cristales. Las mismas funciones pintan la pestaña del panel y la
// fila del ClickGUI; los bools de sub-ajustes son ajustes normales (con
// Checkbox), solo los 6 modulos entran en ModToggle.
// ---------------------------------------------------------------------------

// Ajustes de AutoCrystal (pestaña propia de Combate y panel del ClickGUI).
void DrawAutoCrystalSettings(float width) {
	ImGui::PushItemWidth(width);
	static const StrId prioridades[] = {S_AcPrioDamage, S_AcPrioDistance};
	SectionTitle(S_acSectBreak);
	ImGui::Checkbox(TL(S_AcBreak), &acBreak);
	if (acBreak) {
		ImGui::SliderInt(TL(S_AcBreakDelay), &acBreakDelay, 0, 20);
		ImGui::SliderFloat(TL(S_AcBreakRange), &acBreakRange, 0.5f, 12.0f, "%.1f");
		ImGui::Checkbox(TL(S_AcInhibit), &acInhibit);
		ImGui::Checkbox(TL(S_AcWhileEating), &acWhileEating);
	}
	SectionTitle(S_acSectPlace);
	ImGui::Checkbox(TL(S_AcPlace), &acPlace);
	if (acPlace) {
		ImGui::SliderInt(TL(S_AcPlaceDelay), &acPlaceDelay, 0, 20);
		ImGui::SliderFloat(TL(S_AcPlaceRange), &acPlaceRange, 0.5f, 12.0f, "%.1f");
		ImGui::SliderInt(TL(S_AcMultiPlace), &acMultiPlace, 1, 5);
		ImGui::SliderInt(TL(S_AcBuildSpeed), &acBuildSpeed, 1, 3);
		ImGui::Checkbox(TL(S_AcMultitask), &acMultitask);
		ImGui::Checkbox(TL(S_AcAlternate), &acAlternate);
	}
	ComboT(TL(S_AcPriority), &acPriority, prioridades, IM_ARRAYSIZE(prioridades));
	ImGui::SliderFloat(TL(S_AcEnemyDamage), &acEnemyDamage, 0.0f, 20.0f, "%.1f");
	ImGui::SliderFloat(TL(S_AcSelfDamage), &acSelfDamage, 0.0f, 20.0f, "%.1f");
	ImGui::SliderFloat(TL(S_AcProximity), &acProximity, 0.0f, 12.0f, "%.1f");
	ImGui::Checkbox(TL(S_AcSelf), &acSelf);
	SectionTitle(S_acSectOther);
	static const StrId slots[] = {S_AcSwNone, S_AcSwNormal, S_AcSwSilent, S_AcSwPacket};
	ComboT(TL(S_AcSwitch), &acSwitch, slots, IM_ARRAYSIZE(slots));
	ImGui::Checkbox(TL(S_AcRotate), &acRotate);
	ImGui::Checkbox(TL(S_AcKASync), &acKASync);
	if (acKASync) ImGui::SliderInt(TL(S_AcPostDelay), &acPostDelay, 0, 20);
	ImGui::Checkbox(TL(S_AcIDPredict), &acIDPredict);
	if (acIDPredict) {
		ImGui::SliderInt(TL(S_AcIDDelay), &acIDDelay, 0, 20);
		MutedText(T(S_NoteIDPredict));
	}
	if (acPacketPlace || acPacketAttack) MutedText(T(S_NotePacketFallback));
	ImGui::Checkbox(TL(S_AcPacketPlace), &acPacketPlace);
	ImGui::Checkbox(TL(S_AcPacketAttack), &acPacketAttack);
	SectionTitle(S_acSectRender);
	ImGui::Checkbox(TL(S_AcRender), &acRender);
	if (acRender) {
		ImGui::Checkbox(TL(S_AcDamageText), &acDamageText);
		ImGui::Checkbox(TL(S_AcFade), &acFade);
		if (acFade) ImGui::SliderInt(TL(S_AcFadeDuration), &acFadeDuration, 1, 40);
		ImGui::Checkbox(TL(S_AcSlide), &acSlide);
		if (acSlide) ImGui::SliderFloat(TL(S_AcSlideSpeed), &acSlideSpeed, 1.0f, 8.0f, "%.1f");
		ImGui::Checkbox(TL(S_AcFlat), &acFlat);
		ImGui::ColorEdit4(TL(S_AcFillColor), acFillColor, ImGuiColorEditFlags_NoInputs);
		ImGui::ColorEdit4(TL(S_AcLineColor), acLineColor, ImGuiColorEditFlags_NoInputs);
		if (acDamageText) ImGui::ColorEdit4(TL(S_AcTextColor), acTextColor, ImGuiColorEditFlags_NoInputs);
	}
	ImGui::PopItemWidth();
}

// Ajustes de AutoCrystalX (pestaña propia de Combate y panel del ClickGUI).
void DrawAutoCrystalXSettings(float width) {
	ImGui::PushItemWidth(width);
	static const StrId prioridades[] = {S_AcxPrioDamage, S_AcxPrioDistance};
	SectionTitle(S_acxSectTargets);
	ImGui::SliderFloat(TL(S_AcxTargetRange), &acxTargetRange, 1.0f, 48.0f, "%.1f");
	ImGui::SliderFloat(TL(S_AcxProximity), &acxProximity, 0.0f, 48.0f, "%.1f");
	ComboT(TL(S_AcxPriority), &acxPriority, prioridades, IM_ARRAYSIZE(prioridades));
	ImGui::SliderFloat(TL(S_AcxMinDamage), &acxMinDamage, 0.0f, 20.0f, "%.1f");
	ImGui::SliderFloat(TL(S_AcxEnemyDamage), &acxEnemyDamage, 0.0f, 20.0f, "%.1f");
	ImGui::SliderFloat(TL(S_AcxSelfDamage), &acxSelfDamage, 0.0f, 20.0f, "%.1f");
	ImGui::SliderFloat(TL(S_AcxWasteAmount), &acxWasteAmount, 0.0f, 10.0f, "%.1f");
	ImGui::Checkbox(TL(S_AcxSelf), &acxSelf);
	ImGui::Checkbox(TL(S_AcxJava), &acxJava);
	ImGui::Checkbox(TL(S_AcxPhase), &acxPhase);
	SectionTitle(S_acxSectBreak);
	ImGui::Checkbox(TL(S_AcxBreak), &acxBreak);
	if (acxBreak) {
		ImGui::SliderInt(TL(S_AcxBreakDelay), &acxBreakDelay, 0, 20);
		ImGui::SliderFloat(TL(S_AcxBreakRange), &acxBreakRange, 0.5f, 12.0f, "%.1f");
	}
	ImGui::Checkbox(TL(S_AcxEatStop), &acxEatStop);
	if (!acxEatStop) {
		ImGui::Checkbox(TL(S_AcxMultitask), &acxMultitask);
		Tip(S_TipAcxMultitask);
	}
	ImGui::Checkbox(TL(S_AcxSync), &acxSync);
	if (acxSync) ImGui::SliderInt(TL(S_AcxSyncDelay), &acxSyncDelay, 0, 20);
	ImGui::Checkbox(TL(S_AcxIDPredict), &acxIDPredict);
	Tip(S_TipAcxIDPredict);
	if (acxIDPredict) {
		ImGui::SliderInt(TL(S_AcxIDDelay), &acxIDDelay, 0, 20);
		ImGui::SliderInt(TL(S_AcxIDPackets), &acxIDPackets, 1, 20);
		ImGui::SliderFloat(TL(S_AcxIDDamage), &acxIDDamage, 0.0f, 20.0f, "%.1f");
		MutedText(T(S_NoteAcxIDPredict));
	}
	SectionTitle(S_acxSectPlace);
	ImGui::Checkbox(TL(S_AcxPlace), &acxPlace);
	if (autoCrystalX) MutedText(TF(S_AcxStatus, AcxStatusText().c_str()).c_str());
	if (acxPlace) {
		ImGui::SliderInt(TL(S_AcxPlaceDelay), &acxPlaceDelay, 0, 20);
		ImGui::SliderFloat(TL(S_AcxPlaceRange), &acxPlaceRange, 0.5f, 12.0f, "%.1f");
		ImGui::SliderInt(TL(S_AcxPlaceCount), &acxPlaceCount, 1, 6);
		Tip(S_TipAcxPlaceCount);
		if (acxPlaceCount > 1) {
			ImGui::Checkbox(TL(S_AcxSpread), &acxSpread);
			Tip(S_TipAcxSpread);
		}
		ImGui::Checkbox(TL(S_AcxAlternate), &acxAlternate);
		Tip(S_TipAcxAlternate);
	}
	ImGui::Checkbox(TL(S_AcxPacketPlace), &acxPacketPlace);
	SectionTitle(S_acxSectTerrain);
	ImGui::Checkbox(TL(S_AcxTerrain), &acxTerrain);
	if (acxTerrain) {
		ImGui::Checkbox(TL(S_AcxAirPlace), &acxAirPlace);
		if (acxAirPlace) MutedText(T(S_NoteAirPlace));
		ImGui::Checkbox(TL(S_AcxPacketTerrain), &acxPacketTerrain);
		ImGui::SliderInt(TL(S_AcxBlocksPerTick), &acxBlocksPerTick, 1, 4);
		ImGui::SliderFloat(TL(S_AcxTerrainProx), &acxTerrainProx, 0.5f, 10.0f, "%.1f");
		ImGui::SliderInt(TL(S_AcxTerrainDelay), &acxTerrainDelay, 0, 10);
		MutedText(T(S_NoteTerrain));
	}
	SectionTitle(S_acxSectDynamic);
	ImGui::Checkbox(TL(S_AcxDynamic), &acxDynamic);
	if (acxDynamic) {
		ImGui::SliderInt(TL(S_AcxPredictTicks), &acxPredictTicks, 0, 10);
		ImGui::SliderFloat(TL(S_AcxVelWeight), &acxVelWeight, 0.01f, 1.0f, "%.2f");
		ImGui::SliderFloat(TL(S_AcxIntercept), &acxIntercept, 0.0f, 2.0f, "%.2f");
	}
	SectionTitle(S_acxSectRender);
	ImGui::Checkbox(TL(S_AcxRender), &acxRender);
	if (acxRender) {
		ImGui::Checkbox(TL(S_AcxDamageText), &acxDamageText);
		ImGui::Checkbox(TL(S_AcxFade), &acxFade);
		if (acxFade) ImGui::SliderInt(TL(S_AcxFadeDuration), &acxFadeDuration, 1, 40);
		ImGui::Checkbox(TL(S_AcxFlat), &acxFlat);
		ImGui::Checkbox(TL(S_AcxLerp), &acxLerp);
		if (acxLerp) ImGui::SliderFloat(TL(S_AcxSpeed), &acxSpeed, 1.0f, 30.0f, "%.1f");
		ImGui::ColorEdit4(TL(S_AcxFillColor), acxFillColor, ImGuiColorEditFlags_NoInputs);
		ImGui::ColorEdit4(TL(S_AcxLineColor), acxLineColor, ImGuiColorEditFlags_NoInputs);
		if (acxDamageText) ImGui::ColorEdit4(TL(S_AcxTextColor), acxTextColor, ImGuiColorEditFlags_NoInputs);
	}
	ImGui::PopItemWidth();
}

// Ajustes de AntiCrystal (seccion Otros de Combate y panel del ClickGUI).
void DrawAntiCrystalSettings(float width) {
	ImGui::PushItemWidth(width);
	ImGui::SliderFloat(TL(S_AntiReduceY), &antiCrystalReduceY, -1.0f, 1.0f, "%.2f");
	ImGui::SliderFloat(TL(S_AntiReduceXZ), &antiCrystalReduceXZ, 0.0f, 2.0f, "%.2f");
	static const StrId modos[] = {S_AntiHorVelocity, S_AntiHorLook};
	ComboT(TL(S_AntiHorizontal), &antiCrystalHorizontal, modos, IM_ARRAYSIZE(modos));
	ImGui::Checkbox(TL(S_AntiMotionSpoof), &antiCrystalMotionSpoof);
	ImGui::Checkbox(TL(S_AntiFeetOnly), &antiCrystalFeetOnly);
	ImGui::PopItemWidth();
}

// Ajustes de Platform (pagina Construccion y panel del ClickGUI).
void DrawPlatformSettings(float width) {
	ImGui::PushID("platform");
	ImGui::PushItemWidth(width);
	if (platform) MutedText(TF(S_SurroundStatus, PlatformStatusText()).c_str());
	ImGui::SliderInt(TL(S_PlatformRadius), &platformRadius, 0, 4);
	Tip(S_TipPlatformRadius);
	ImGui::SliderInt(TL(S_SelfTrapBpt), &platformBlocksPerTick, 1, 25);
	Tip(S_TipSelfTrapBpt);
	ImGui::SliderInt(TL(S_SurroundDelay), &platformDelay, 0, 20);
	ImGui::Checkbox(TL(S_PlatformSupport), &platformSupport);
	Tip(S_TipPlatformSupport);
	if (platformSupport) ImGui::SliderInt(TL(S_PlatformProximity), &platformProximity, 1, 6);
	ImGui::PopItemWidth();
	ImGui::PopID();
}

// Estilo del render compartido por PacketMine, AutoTrap, AutoAnchor, AutoBed y AutoCity.
static void DrawFxStyle() {
	ImGui::Checkbox(TL(S_FxSlide), &fxSlide);
	Tip(S_TipFxSlide);
	if (fxSlide) ImGui::SliderFloat(TL(S_FxSlideSpeed), &fxSlideSpeed, 1.0f, 30.0f, "%.0f");
	ImGui::Checkbox(TL(S_FxPulse), &fxPulse);
	Tip(S_TipFxPulse);
	ImGui::Checkbox(TL(S_FxShaded), &fxShaded);
	Tip(S_TipFxShaded);
	ImGui::Checkbox(TL(S_FxShockwave), &fxShockwave);
	Tip(S_TipFxShockwave);
	ImGui::Checkbox(TL(S_FxText), &fxText);
	Tip(S_TipFxText);
	if (fxText) ImGui::ColorEdit4(TL(S_FxTextColor), fxTextColor, ImGuiColorEditFlags_NoInputs);
}

// El mismo estilo plegado dentro de los ajustes de cada modulo.
static void DrawFxStyleNode() {
	if (ImGui::TreeNode(TL(S_FxStyle))) {
		DrawFxStyle();
		ImGui::TreePop();
	}
}

// Cambio de slot compartido por los modulos nuevos.
static void DrawSwitchCombo(int* value) {
	static const StrId slots[] = {S_AcSwNone, S_AcSwNormal, S_AcSwSilent, S_AcSwPacket};
	ComboT(TL(S_AcSwitch), value, slots, IM_ARRAYSIZE(slots));
}

// Ajustes de PacketMine (pagina Construccion y panel del ClickGUI).
void DrawPacketMineSettings(float width) {
	ImGui::PushID("packetmine");
	ImGui::PushItemWidth(width);
	if (packetMine) MutedText(TF(S_SurroundStatus, PacketMineStatusText()).c_str());
	static const StrId types[] = {S_PmTypeNormal, S_PmTypeContinue, S_PmTypeInstant, S_PmTypeRetry};
	ComboT(TL(S_PmType), &pmType, types, IM_ARRAYSIZE(types));
	Tip(S_TipPmType);
	ImGui::SliderFloat(TL(S_PmSpeed), &pmSpeed, 0.1f, 2.0f, "%.2f");
	Tip(S_TipPmSpeed);
	ImGui::SliderFloat(TL(S_PmRange), &pmRange, 1.0f, 12.0f, "%.1f");
	Tip(S_TipPmRange);
	ImGui::SliderInt(TL(S_PmDelay), &pmDelay, 0, 15);
	Tip(S_TipPmDelay);
	if (pmType == 1 || pmType == 3) {
		ImGui::SliderFloat(TL(S_PmContinueReset), &pmContinueReset, 0.0f, 1.0f, "%.2f");
		Tip(S_TipPmContinueReset);
	}
	if (pmType == 1) ImGui::SliderInt(TL(S_PmContinueDelay), &pmContinueDelay, 0, 10);
	ImGui::SliderInt(TL(S_PmRetryDelay), &pmRetryDelay, 1, 10);
	Tip(S_TipPmRetryDelay);
	static const StrId multitask[] = {S_PmMtNormal, S_PmMtStrict, S_PmMtNone};
	ComboT(TL(S_PmMultitask), &pmMultitask, multitask, IM_ARRAYSIZE(multitask));
	Tip(S_TipPmMultitask);
	DrawSwitchCombo(&pmSwitch);
	ImGui::Checkbox(TL(S_SurroundRender), &pmRender);
	if (pmRender) {
		ImGui::ColorEdit4(TL(S_PmColorStart), pmStartColor, ImGuiColorEditFlags_NoInputs);
		ImGui::SameLine();
		ImGui::ColorEdit4(TL(S_PmColorEnd), pmEndColor, ImGuiColorEditFlags_NoInputs);
		DrawFxStyleNode();
	}
	ImGui::PopItemWidth();
	ImGui::PopID();
}

// Ajustes de AutoTrap (seccion Otros de Combate y panel del ClickGUI).
void DrawAutoTrapSettings(float width) {
	ImGui::PushID("autotrap");
	ImGui::PushItemWidth(width);
	if (autoTrap) MutedText(TF(S_SurroundStatus, AutoTrapStatusText()).c_str());
	ImGui::SliderFloat(TL(S_AutoTrapRange), &autoTrapRange, 1.0f, 12.0f, "%.1f");
	ImGui::SliderInt(TL(S_AutoTrapTargets), &autoTrapTargets, 1, 5);
	Tip(S_TipAutoTrapTargets);
	ImGui::SliderInt(TL(S_SelfTrapHeight), &autoTrapHeight, 1, 4);
	Tip(S_TipAutoTrapHeight);
	ImGui::SliderInt(TL(S_SelfTrapBpt), &autoTrapBlocksPerTick, 1, 10);
	Tip(S_TipSelfTrapBpt);
	ImGui::SliderInt(TL(S_SurroundDelay), &autoTrapDelay, 0, 10);
	ImGui::Checkbox(TL(S_SelfTrapRoof), &autoTrapRoof);
	Tip(S_TipAutoTrapRoof);
	ImGui::Checkbox(TL(S_SurroundFloor), &autoTrapFloor);
	Tip(S_TipAutoTrapFloor);
	ImGui::Checkbox(TL(S_SelfTrapCorners), &autoTrapCorners);
	Tip(S_TipAutoTrapCorners);
	ImGui::Checkbox(TL(S_SurroundSupport), &autoTrapSupport);
	Tip(S_TipAutoTrapSupport);
	ImGui::Checkbox(TL(S_SelfTrapNetherite), &autoTrapNetherite);
	Tip(S_TipSelfTrapNetherite);
	ImGui::Checkbox(TL(S_SurroundEatStop), &autoTrapEatStop);
	Tip(S_TipSurroundEatStop);
	ImGui::Checkbox(TL(S_AcRotate), &autoTrapRotate);
	DrawSwitchCombo(&autoTrapSwitch);
	ImGui::Checkbox(TL(S_SurroundRender), &autoTrapRender);
	if (autoTrapRender) {
		ImGui::Checkbox(TL(S_SurroundFade), &autoTrapFade);
		ImGui::ColorEdit4(TL(S_SurroundFill), autoTrapFillColor, ImGuiColorEditFlags_NoInputs);
		ImGui::ColorEdit4(TL(S_SurroundLine), autoTrapLineColor, ImGuiColorEditFlags_NoInputs);
		DrawFxStyleNode();
	}
	ImGui::PopItemWidth();
	ImGui::PopID();
}

// Color compartido de AutoAnchor, AutoBed y AutoCity.
static void DrawBlastColors() {
	ImGui::ColorEdit4(TL(S_SurroundFill), blastFillColor, ImGuiColorEditFlags_NoInputs);
	ImGui::SameLine();
	ImGui::ColorEdit4(TL(S_SurroundLine), blastLineColor, ImGuiColorEditFlags_NoInputs);
}

// Lo que AutoAnchor y AutoBed comparten: rangos, danos, prioridad y retardo.
static void DrawBlastCommon(float* targetRange, float* placeRange, int* proximity, float* enemyDamage, float* selfDamage,
							int* priority, int* delay, int* switchMode, bool* eatStop) {
	ImGui::SliderFloat(TL(S_BlastTargetRange), targetRange, 1.0f, 24.0f, "%.1f");
	ImGui::SliderFloat(TL(S_BlastPlaceRange), placeRange, 1.0f, 8.0f, "%.1f");
	ImGui::SliderInt(TL(S_BlastProximity), proximity, 1, 5);
	Tip(S_TipBlastProximity);
	ImGui::SliderFloat(TL(S_BlastEnemyDamage), enemyDamage, 0.0f, 100.0f, "%.0f");
	Tip(S_TipBlastEnemyDamage);
	ImGui::SliderFloat(TL(S_BlastSelfDamage), selfDamage, 0.0f, 100.0f, "%.0f");
	Tip(S_TipBlastSelfDamage);
	static const StrId priorities[] = {S_BlastPriDamage, S_BlastPriDistance};
	ComboT(TL(S_BlastPriority), priority, priorities, IM_ARRAYSIZE(priorities));
	ImGui::SliderInt(TL(S_SurroundDelay), delay, 0, 10);
	DrawSwitchCombo(switchMode);
	ImGui::Checkbox(TL(S_SurroundEatStop), eatStop);
	Tip(S_TipSurroundEatStop);
}

// Ajustes de AutoAnchor (pestaña Explosivos de Combate y panel del ClickGUI).
void DrawAutoAnchorSettings(float width) {
	ImGui::PushID("autoanchor");
	ImGui::PushItemWidth(width);
	if (autoAnchor) MutedText(TF(S_SurroundStatus, AutoAnchorStatusText().c_str()).c_str());
	MutedText(T(S_TipAutoAnchor));
	DrawBlastCommon(&aaTargetRange, &aaPlaceRange, &aaProximity, &aaEnemyDamage, &aaSelfDamage, &aaPriority, &aaDelay, &aaSwitch, &aaEatStop);
	ImGui::Checkbox(TL(S_AcRotate), &aaRotate);
	ImGui::Checkbox(TL(S_SurroundRender), &aaRender);
	if (aaRender) {
		ImGui::Checkbox(TL(S_SurroundFade), &aaFade);
		DrawFxStyleNode();
	}
	ImGui::PopItemWidth();
	ImGui::PopID();
}

// Ajustes de AutoBed (pestaña Explosivos de Combate y panel del ClickGUI).
void DrawAutoBedSettings(float width) {
	ImGui::PushID("autobed");
	ImGui::PushItemWidth(width);
	if (autoBed) MutedText(TF(S_SurroundStatus, AutoBedStatusText().c_str()).c_str());
	MutedText(T(S_TipAutoBed));
	DrawBlastCommon(&abTargetRange, &abPlaceRange, &abProximity, &abEnemyDamage, &abSelfDamage, &abPriority, &abDelay, &abSwitch, &abEatStop);
	ImGui::Checkbox(TL(S_AcRotate), &abRotate);
	Tip(S_TipAbRotate);
	ImGui::Checkbox(TL(S_SurroundRender), &abRender);
	if (abRender) {
		ImGui::Checkbox(TL(S_SurroundFade), &abFade);
		DrawFxStyleNode();
	}
	ImGui::PopItemWidth();
	ImGui::PopID();
}

// Pestaña Explosivos de Combate: AutoAnchor, AutoBed y AutoCity con el color compartido.
void DrawBlastTab() {
	float w = UiUnit() * 300;
	// mismo separador que PageSeparator (menu.h, que se incluye despues)
	auto separator = []() {
		ImGui::Dummy(ImVec2(0.0f, 4.0f * scaleGlobal));
		ImGui::Separator();
		ImGui::Dummy(ImVec2(0.0f, 2.0f * scaleGlobal));
	};
	ModToggle(MOD_autoAnchor);
	if (autoAnchor) MsDraw(MOD_autoAnchor, w);
	separator();
	ModToggle(MOD_autoBed);
	if (autoBed) MsDraw(MOD_autoBed, w);
	separator();
	ModToggle(MOD_autoCity);
	if (autoCity) MsDraw(MOD_autoCity, w);
	separator();
	ModToggle(MOD_pistonAura);
	if (pistonAura) MsDraw(MOD_pistonAura, w);
	separator();
	ModToggle(MOD_pistonCrystal);
	if (pistonCrystal || pcAutoSwitch) MsDraw(MOD_pistonCrystal, w);
	separator();
	MutedText(T(S_BlastColors));
	DrawBlastColors();
	separator();
	MutedText(T(S_FxStyle));
	ImGui::PushID("fxstyle");
	DrawFxStyle();
	ImGui::PopID();
}

// Ajustes de CrystalChams (pagina Visuals y panel del ClickGUI).
void DrawCrystalChamsSettings(float width) {
	ImGui::PushItemWidth(width);
	ImGui::SliderFloat(TL(S_ChamsRotateSpeed), &crystalChamsRotateSpeed, 0.0f, 10.0f, "%.2f");
	ImGui::SliderFloat(TL(S_ChamsBobSpeed), &crystalChamsBobSpeed, 0.0f, 10.0f, "%.2f");
	ImGui::SliderFloat(TL(S_ChamsBobAmount), &crystalChamsBobAmount, 0.0f, 1.0f, "%.2f");
	ImGui::SliderFloat(TL(S_ChamsScale), &crystalChamsScale, 0.1f, 3.0f, "%.2f");
	ImGui::Checkbox(TL(S_ChamsFancy), &crystalChamsFancy);
	ImGui::Checkbox(TL(S_ChamsFade), &crystalChamsFade);
	ImGui::SliderInt(TL(S_ChamsFadeDuration), &crystalChamsFadeDuration, 1, 40);
	ImGui::ColorEdit4(TL(S_ChamsFillColor), crystalChamsFillColor, ImGuiColorEditFlags_NoInputs);
	ImGui::ColorEdit4(TL(S_ChamsLineColor), crystalChamsLineColor, ImGuiColorEditFlags_NoInputs);
	ImGui::PopItemWidth();
}

// Pestañas "AutoCrystal" y "AutoCrystalX" de Combate. El placer y el helper
// viven en la seccion Otros; el AntiCrystal y el CrystalChams acompanan a sus
// ajustes en sus paginas.
void DrawAutoCrystalTab() {
	ModToggle(MOD_autoCrystal);
	DrawAutoCrystalSettings(UiUnit() * 300);
}

void DrawAutoCrystalXTab() {
	ModToggle(MOD_autoCrystalX);
	DrawAutoCrystalXSettings(UiUnit() * 300);
}

// Ultimo tfail del registro del Offhand (offhand_engines_gatyo.h): la causa y
// la linea de tiempo de los segundos antes de morir.
void DrawOffhandReport() {
	if (!offhandLog) return;
	std::string report = OffhandLastReport();
	MutedText(report.empty() ? MsText("Sin tfails registrados todavía.|No tfails logged yet.") : MsText("Último tfail:|Last tfail:"));
	if (!report.empty()) {
		ImGui::PushTextWrapPos(0.0f);
		ImGui::TextUnformatted(report.c_str());
		ImGui::PopTextWrapPos();
	}
	if (ImGui::Button(MsText("Borrar registro##offclear|Clear log##offclear"))) OffhandClearStats();
}

// Ajustes de Offhand (pestaña Otros de Combate y fila del ClickGUI).
void DrawOffhandSettings(float width) {
	static const StrId items[] = {S_OffhandTotem, S_OffhandShield};
	ImGui::PushItemWidth(width);
	if (!offhandSmart) ComboT(TL(S_OffhandItem), &offhandItem, items, IM_ARRAYSIZE(items));
	ImGui::SliderInt(TL(S_OffhandDelay), &offhandDelay, 0, 20);
	if (offhandEngine == 0) {  // los otros motores siempre mandan al popear
		ModToggle(MOD_offhandInstantPop);
		ImGui::SameLine();
	}
	ModToggle(MOD_offhandSmart);
	if (offhandSmart) {
		ImGui::SliderFloat(TL(S_OffhandSwapTotem), &offhandSwapTotem, 0.0f, 20.0f, "%.0f");
		Tip(S_TipOffhandSwapTotem);
		ImGui::SliderFloat(TL(S_OffhandSwapShield), &offhandSwapShield, 0.0f, 20.0f, "%.0f");
		Tip(S_TipOffhandSwapShield);
		ModToggle(MOD_offhandSurroundOnly);
	}
	// Debug: la vida que ve AutoTotem (la del modo Smart)
	ImGui::Checkbox("Debug##offhandDebug", &offhandDebug);
	if (offhandDebug && localPlayer) MutedText(TF(S_OffhandHealth, localPlayer->getHealth()).c_str());
	ImGui::PopItemWidth();
	MsDraw(MOD_offhand, width);  // motor, mano y diagnostico (offhand_engines_gatyo.h)
	DrawOffhandReport();
}

// Pestaña "Vuelo" de Movimiento: Fly y BypassFly de GatoClient.
void DrawFlyTab() {
	float u = UiUnit();
	SectionTitle(S_SectionFly);
	MutedText(T(S_TipFlyControls));
	ModToggle(MOD_gatoFly);
	ImGui::SameLine();
	ModToggle(MOD_bypassFly);
	ModToggle(MOD_flyLookControl);
	ImGui::PushItemWidth(u * 300);
	if (gatoFly) {
		SectionTitle(S_SectionGatoFly);
		ImGui::SliderFloat(TL(S_FlyHSpeed), &flyHSpeed, 0.2f, 3.0f, "%.2f");
		ImGui::SliderFloat(TL(S_FlyVSpeed), &flyVSpeed, 0.2f, 3.0f, "%.2f");
		ModToggle(MOD_flyAntiKick);
		ImGui::SameLine();
		ModToggle(MOD_flyDynamic);
		if (flyAntiKick) {
			ImGui::SliderFloat(TL(S_FlyKickInterval), &flyKickInterval, 0.5f, 3.0f, "%.2f");
			ImGui::SliderFloat(TL(S_FlyKickAmount), &flyKickAmount, 0.01f, 0.3f, "%.2f");
		} else {
			ImGui::SliderFloat(TL(S_FlyGlide), &flyGlide, -0.15f, 0.0f, "%.3f");
		}
		if (flyDynamic) {
			ImGui::SliderFloat(TL(S_FlyHDynamic), &flyHDynamic, 0.5f, 2.0f, "%.2f");
			ImGui::SliderFloat(TL(S_FlyVDynamic), &flyVDynamic, 0.5f, 2.0f, "%.2f");
		}
	}
	if (bypassFly) {
		SectionTitle(S_SectionBypassFly);
		MutedText(T(S_TipBfBlend));
		ImGui::SliderFloat(TL(S_BfInitialH), &bfInitialH, 0.1f, 3.0f, "%.4f");
		ImGui::SliderFloat(TL(S_BfInitialV), &bfInitialV, 0.1f, 3.0f, "%.4f");
		ImGui::SliderFloat(TL(S_BfInitBypH), &bfInitBypH, 0.1f, 3.0f, "%.4f");
		ImGui::SliderFloat(TL(S_BfInitBypV), &bfInitBypV, 0.1f, 3.0f, "%.4f");
		ImGui::SliderFloat(TL(S_BfFinalH), &bfFinalH, 0.1f, 3.0f, "%.4f");
		ImGui::SliderFloat(TL(S_BfFinalV), &bfFinalV, 0.1f, 3.0f, "%.4f");
		ImGui::SliderFloat(TL(S_BfFinalBypH), &bfFinalBypH, 0.1f, 3.0f, "%.4f");
		ImGui::SliderFloat(TL(S_BfFinalBypV), &bfFinalBypV, 0.1f, 3.0f, "%.4f");
		ImGui::SliderFloat(TL(S_FlyGlide), &bfGlide, -0.2f, 0.2f, "%.4f");
		ImGui::SliderFloat(TL(S_BfReleaseDelay), &bfReleaseDelay, 0.0f, 0.5f, "%.2f");
		ImGui::SliderFloat(TL(S_BfDescentSpeed), &bfDescentSpeed, 0.1f, 5.0f, "%.4f");
		ImGui::SliderFloat(TL(S_BfDescentHorizontal), &bfDescentHorizontal, 0.0f, 3.0f, "%.2f");
		ImGui::SliderFloat(TL(S_BfOnlyShift), &bfOnlyShift, 0.0f, 5.0f, "%.2f");
	}
	ImGui::PopItemWidth();
}

void DrawVisualHudSettings(float u);  // visuals_gatyo.h
void DrawArrayListSettings(float width, bool narrow);  // hudextra_gatyo.h
void DrawEffectsHudSettings(float width, bool narrow);
void DrawArmorHudSettings(float width, bool narrow);
static void ChatTextField(StrId label, std::string* value, float width);  // chat_gatyo.h

void DrawHudPage() {
	float u = UiUnit();
	SectionTitle(S_SectionEditor);
	if (AccentButton(TL(S_OpenHudEditor))) g_hudEditor = true;
	Tip(S_TipHudEditor);
	ImGui::SameLine();
	if (ImGui::Button(TL(S_ResetPositions))) {
		HudResetPositions();
		Notify(T(S_NotifyPositionsReset), NOTIFY_INFO);
	}

	SectionTitle(S_SectionWatermark);
	ImGui::PushItemWidth(u * 260);
	ModToggle(MOD_watermark);
	if (watermark) {
		ImGui::SameLine();
		static const StrId styles[] = {S_StyleCompact, S_StyleExtended, S_StyleText};
		ComboT(TL(S_WatermarkStyle), &watermarkStyle, styles, IM_ARRAYSIZE(styles));
		ModToggle(MOD_watermarkFps);
		ImGui::SameLine();
		ModToggle(MOD_watermarkTps);
		ModToggle(MOD_watermarkCoords);
		ImGui::SameLine();
		ModToggle(MOD_watermarkVersion);
		ChatTextField(S_WatermarkText, &watermarkText, u * 260);
	}
	ImGui::PopItemWidth();

	SectionTitle(S_SectionCoords);
	ModToggle(MOD_showPosition);
	ImGui::SameLine();
	ModToggle(MOD_hudCoordsDecimals);

	SectionTitle(S_SectionNear);
	ModToggle(MOD_playerNear);

	SectionTitle(S_SectionFps);
	ImGui::PushItemWidth(u * 260);
	ModToggle(MOD_hudFpsGraph);
	if (hudFpsGraph) {
		ImGui::SameLine();
		ImGui::SliderInt(TL(S_FpsWindow), &hudFpsGraphSeconds, 5, 30, "%d s");
	}
	ImGui::PopItemWidth();

	SectionTitle(S_SectionArrayList);
	ModToggle(MOD_hudArrayList);
	if (hudArrayList) DrawArrayListSettings(u * 260, false);

	SectionTitle(S_SectionEffects);
	ModToggle(MOD_effectsHud);
	if (effectsHud) DrawEffectsHudSettings(u * 260, false);

	SectionTitle(S_SectionArmor);
	ModToggle(MOD_armorHud);
	if (armorHud) DrawArmorHudSettings(u * 260, false);

	DrawVisualHudSettings(u);
}

// Pestaña "Paleta" de Visuales: color compartido por los modulos visuales.
void DrawPaletteTab() {
	float u = UiUnit();
	ImGui::PushItemWidth(u * 300);
	static const StrId modes[] = {S_PaletteStatic, S_PaletteFlow, S_PaletteRgb};
	ComboT(TL(S_PaletteMode), &visualColorMode, modes, IM_ARRAYSIZE(modes));
	Tip(S_TipPalette);
	if (visualColorMode == 1) {
		ColorEditT(S_FlowColorA, flowColorA);
		ImGui::SameLine();
		ColorEditT(S_FlowColorB, flowColorB);
	}
	if (visualColorMode != 0) ImGui::SliderFloat(TL(S_FlowSpeed), &flowSpeed, 0.0f, 5.0f, "%.2f");
	ImGui::PopItemWidth();

	// muestra del color en vivo
	ImGui::Dummy(ImVec2(0, 4.0f * scaleGlobal));
	MutedText(T(S_PalettePreview));
	ImVec2 min = ImGui::GetCursorScreenPos();
	float width = ImGui::GetContentRegionAvail().x;
	float height = ImGui::GetFrameHeight();
	ImDrawList* dl = ImGui::GetWindowDrawList();
	int start = dl->VtxBuffer.Size;
	int slices = 48;
	for (int i = 0; i < slices; i++) {
		float x0 = min.x + width * i / slices;
		float x1 = min.x + width * (i + 1) / slices;
		dl->AddRectFilled(ImVec2(x0, min.y), ImVec2(x1, min.y + height), GatyoU32(ImVec4(1, 1, 1, 1)));
	}
	GatyoShadeVerts(dl, start, dl->VtxBuffer.Size, true);
	ImGui::Dummy(ImVec2(width, height));
}

void DrawConfigPage() {
	GatyoPalette p = GatyoGetPalette();
	float u = UiUnit();
	static std::string profileName;
	if (g_profilesDirty) RefreshProfiles();

	SectionTitle(S_SectionProfiles);
	// campo de nombre: abre el teclado de Android
	float fieldWidth = u * 360;
	ImVec2 pos = ImGui::GetCursorScreenPos();
	float height = ImGui::GetFrameHeight();
	if (ImGui::InvisibleButton("##profile_name", ImVec2(fieldWidth, height))) RequestTextInput(T(S_ProfileName), &profileName);
	ImDrawList* dl = ImGui::GetWindowDrawList();
	dl->AddRectFilled(pos, ImVec2(pos.x + fieldWidth, pos.y + height), GatyoU32(ImGui::IsItemHovered() ? p.hover : GatyoAlpha(p.panel, 0.85f)));
	dl->AddRect(pos, ImVec2(pos.x + fieldWidth, pos.y + height), GatyoU32(GatyoAlpha(p.border, 0.9f)));
	dl->PushClipRect(pos, ImVec2(pos.x + fieldWidth, pos.y + height), true);
	dl->AddText(ImVec2(pos.x + ImGui::GetStyle().FramePadding.x, pos.y + ImGui::GetStyle().FramePadding.y),
	            GatyoU32(profileName.empty() ? p.muted : p.text), profileName.empty() ? T(S_ProfileNameHint) : profileName.c_str());
	dl->PopClipRect();
	ImGui::SameLine();
	if (AccentButton(TL(S_Save))) SaveProfile(profileName);

	if (g_profiles.empty()) {
		MutedText(T(S_NoProfiles));
	} else {
		ImGui::BeginChild("##profiles", ImVec2(0, ImMin((float)g_profiles.size(), 4.0f) * (ImGui::GetFrameHeightWithSpacing() + 2.0f) + ImGui::GetStyle().WindowPadding.y * 2.0f), true);
		for (const std::string& name : g_profiles) {
			ImGui::PushID(name.c_str());
			ImGui::AlignTextToFramePadding();
			ImGui::TextUnformatted(name.c_str());
			float buttons = ImGui::CalcTextSize(T(S_Load)).x + ImGui::CalcTextSize(T(S_Delete)).x + ImGui::GetStyle().FramePadding.x * 4.0f + ImGui::GetStyle().ItemSpacing.x;
			buttons += ImGui::CalcTextSize(T(S_ExportShort)).x + ImGui::GetStyle().FramePadding.x * 2.0f + ImGui::GetStyle().ItemSpacing.x;
			ImGui::SameLine(ImMax(ImGui::GetCursorPosX(), ImGui::GetWindowContentRegionMax().x - buttons));
			if (ImGui::Button(TL(S_Load))) {
				LoadProfile(name);
				profileName = name;
			}
			ImGui::SameLine();
			if (ImGui::Button(TL(S_ExportShort))) {
				RequestFile(FILE_PROFILE_EXPORT, true, "application/json", name + ".json", ProfilesDir() + "/" + name + ".json");
			}
			Tip(S_TipFilePicker);
			ImGui::SameLine();
			if (ImGui::Button(TL(S_Delete))) {
				g_confirmProfile = name;
				ConfirmRequest(CONFIRM_DELETE_PROFILE, TF(S_ConfirmDelete, name.c_str()));
			}
			ImGui::PopID();
		}
		ImGui::EndChild();
	}
	if (ImGui::Button(TL(S_ImportProfile))) RequestFile(FILE_PROFILE_IMPORT, false, "*/*", "", FileTempPath("profile.json"));
	Tip(S_TipFilePicker);
	MutedText(TF(S_FolderPath, ProfilesDir().c_str()).c_str());

	SectionTitle(S_SectionFile);
	if (ImGui::Button(TL(S_ExportFile))) RequestExportConfig();
	Tip(S_TipFilePicker);
	ImGui::SameLine();
	if (ImGui::Button(TL(S_ImportFile))) RequestImportConfig();
	Tip(S_TipFilePicker);
	MutedText(T(S_TipFilePicker));

	SectionTitle(S_SectionReset);
	static int resetPage = PAGE_MOVEMENT;
	StrId sections[PAGE_COUNT];
	int pages[PAGE_COUNT];
	int count = 0, selected = 0;
	for (int page = 0; page < PAGE_COUNT; page++) {
		if (!GetSectionKeys(page).keys) continue;
		if (page == resetPage) selected = count;
		sections[count] = kPageNames[page];
		pages[count++] = page;
	}
	ImGui::PushItemWidth(u * 300);
	ComboT(TL(S_ResetWhich), &selected, sections, count);
	resetPage = pages[selected];
	ImGui::PopItemWidth();
	ImGui::SameLine();
	if (ImGui::Button(TL(S_ResetSection))) RequestResetSection(resetPage);
	ImGui::PushStyleColor(ImGuiCol_Button, GatyoAlpha(GatyoState::Danger, 0.55f));
	ImGui::PushStyleColor(ImGuiCol_ButtonHovered, GatyoAlpha(GatyoState::Danger, 0.8f));
	if (ImGui::Button(TL(S_ResetAll))) ConfirmRequest(CONFIRM_RESET_ALL, T(S_ResetConfirmAll));
	ImGui::PopStyleColor(2);
}

// ---------------------------------------------------------------------------
// Discord oficial: logo, enlace y un boton que abre la invitacion con el
// navegador o la app de Discord (Intent VIEW con el contexto de la app, desde
// un hilo propio: FindClass solo ve clases del sistema, que es lo unico que
// hace falta).
// ---------------------------------------------------------------------------
#include <thread>
#include "Images/discord_gatyo.h"
static const char* const kGatyoDiscordUrl = "https://discord.gg/Hpzua3uQmV";
static std::atomic<int> g_discordOpenState{0};  // 0 nada, 1 abriendo, 2 fallo

static bool GatyoOpenUrlJni(const char* url) {
	if (!g_telVm) return false;
	JNIEnv* env = nullptr;
	bool attached = false;
	if (g_telVm->GetEnv((void**)&env, JNI_VERSION_1_6) != JNI_OK) {
		if (g_telVm->AttachCurrentThread(&env, nullptr) != JNI_OK) return false;
		attached = true;
	}
	bool ok = false;
	do {
		jclass threadCls = env->FindClass("android/app/ActivityThread");
		if (!threadCls || env->ExceptionCheck()) break;
		jmethodID current = env->GetStaticMethodID(threadCls, "currentApplication", "()Landroid/app/Application;");
		if (!current || env->ExceptionCheck()) break;
		jobject app = env->CallStaticObjectMethod(threadCls, current);
		if (!app || env->ExceptionCheck()) break;
		jclass uriCls = env->FindClass("android/net/Uri");
		jmethodID parse = uriCls ? env->GetStaticMethodID(uriCls, "parse", "(Ljava/lang/String;)Landroid/net/Uri;") : nullptr;
		if (!parse || env->ExceptionCheck()) break;
		jobject uri = env->CallStaticObjectMethod(uriCls, parse, env->NewStringUTF(url));
		if (!uri || env->ExceptionCheck()) break;
		jclass intentCls = env->FindClass("android/content/Intent");
		jmethodID ctor = intentCls ? env->GetMethodID(intentCls, "<init>", "(Ljava/lang/String;Landroid/net/Uri;)V") : nullptr;
		jmethodID addFlags = intentCls ? env->GetMethodID(intentCls, "addFlags", "(I)Landroid/content/Intent;") : nullptr;
		if (!ctor || !addFlags || env->ExceptionCheck()) break;
		jobject intent = env->NewObject(intentCls, ctor, env->NewStringUTF("android.intent.action.VIEW"), uri);
		if (!intent || env->ExceptionCheck()) break;
		env->CallObjectMethod(intent, addFlags, (jint)0x10000000);  // FLAG_ACTIVITY_NEW_TASK
		jclass ctxCls = env->FindClass("android/content/Context");
		jmethodID start = ctxCls ? env->GetMethodID(ctxCls, "startActivity", "(Landroid/content/Intent;)V") : nullptr;
		if (!start || env->ExceptionCheck()) break;
		env->CallVoidMethod(app, start, intent);
		ok = !env->ExceptionCheck();
	} while (false);
	if (env->ExceptionCheck()) env->ExceptionClear();
	if (attached) g_telVm->DetachCurrentThread();
	return ok;
}

static void GatyoOpenDiscord() {
	if (g_discordOpenState.exchange(1) == 1) return;
	std::thread([] { g_discordOpenState = GatyoOpenUrlJni(kGatyoDiscordUrl) ? 0 : 2; }).detach();
}

// Fila con el logo, el enlace y el boton Unirse.
static void DrawDiscordRow() {
	static GLuint icon = 0;
	if (!icon) icon = CreateTextureFromMemoryPNG(kDiscordIconPng, (int)sizeof(kDiscordIconPng));
	float size = ImGui::GetFrameHeight();
	if (icon) {
		ImGui::Image((ImTextureID)(intptr_t)icon, ImVec2(size, size));
		ImGui::SameLine();
	}
	ImGui::AlignTextToFramePadding();
	ImGui::TextUnformatted(kGatyoDiscordUrl);
	ImGui::SameLine();
	if (AccentButton(TL(S_DiscordJoin))) GatyoOpenDiscord();
	if (g_discordOpenState.load() == 2) MutedText(TF(S_DiscordOpenFailed, kGatyoDiscordUrl).c_str());
}

// Texto con onda animada de negro a blanco (RGB en escala de grises).
static void DrawBlackWhiteRgbText(const char* text) {
	ImDrawList* dl = ImGui::GetWindowDrawList();
	ImVec2 pos = ImGui::GetCursorScreenPos();
	float t = (float)ImGui::GetTime();
	float x = pos.x;
	for (const char* c = text; *c; c++) {
		char buf[2] = {*c, 0};
		float w = 0.5f + 0.5f * sinf(t * 2.4f - (float)(c - text) * 0.55f);
		int g = (int)(w * 255.0f);
		dl->AddText(ImVec2(x - 1.0f, pos.y), IM_COL32(128, 128, 128, 110), buf);
		dl->AddText(ImVec2(x + 1.0f, pos.y), IM_COL32(128, 128, 128, 110), buf);
		dl->AddText(ImVec2(x, pos.y - 1.0f), IM_COL32(128, 128, 128, 110), buf);
		dl->AddText(ImVec2(x, pos.y + 1.0f), IM_COL32(128, 128, 128, 110), buf);
		dl->AddText(ImVec2(x, pos.y), IM_COL32(g, g, g, 255), buf);
		x += ImGui::CalcTextSize(buf).x;
	}
	ImGui::Dummy(ImVec2(x - pos.x, ImGui::GetTextLineHeight() + 2.0f));
}

void DrawInfoPage() {
	GatyoPalette p = GatyoGetPalette();
	ImDrawList* dl = ImGui::GetWindowDrawList();
	float brandSize = ImGui::GetFontSize() * 2.4f;
	ImVec2 pos = ImGui::GetCursorScreenPos();
	GatyoFlowText(dl, pos, "Savage", brandSize);
	ImGui::Dummy(ImVec2(0, brandSize + 4.0f * scaleGlobal));

	auto row = [&](StrId label, const char* value) {
		ImGui::PushStyleColor(ImGuiCol_Text, p.muted);
		ImGui::TextUnformatted(T(label));
		ImGui::PopStyleColor();
		ImGui::SameLine(UiUnit() * 220);
		ImGui::TextUnformatted(value);
	};
	char build[64];
	snprintf(build, sizeof(build), "%d (%s)", GATYO_BUILD, GATYO_BUILD_DATE);
	row(S_InfoVersion, GATYO_VERSION);
	row(S_InfoBuild, build);
	row(S_InfoGame, "");
	row(S_InfoArch, kArchName);
	ImGui::Separator();
	ImGui::PushTextWrapPos(0.0f);
	ImGui::TextUnformatted(T(S_IntroBody));
	ImGui::PopTextWrapPos();
	ImGui::Dummy(ImVec2(0, 4.0f * scaleGlobal));
	if (ImGui::Button(TL(S_InfoShowIntro))) readMe = false;
	ImGui::Separator();
	DrawBlackWhiteRgbText("By libhope.so");
	ImGui::Separator();
	MutedText(T(S_Credits));
}

// Ventana de presentacion (la primera vez, o desde Informacion).
void DrawIntroWindow(ImVec2 center) {
	GatyoPalette p = GatyoGetPalette();
	ImVec2 size(ImMin(screenWidth / 2.0f * uiScale, screenWidth * 0.95f), ImMin(screenHeight / 1.25f * uiScale, screenHeight * 0.95f));
	ImGui::SetNextWindowPos(center, ImGuiCond_Always, ImVec2(0.5f, 0.5f));
	ImGui::SetNextWindowSize(size, ImGuiCond_Always);
	if (ImGui::Begin("Savage###GatyoIntro", NULL, ImGuiWindowFlags_NoCollapse | ImGuiWindowFlags_NoResize | ImGuiWindowFlags_NoMove)) {
		g_window = ImGui::GetCurrentWindow();
		DrawMenuBackground();
		DrawLanguageButtons();
		ImGui::Dummy(ImVec2(0, 6.0f * scaleGlobal));

		ImDrawList* dl = ImGui::GetWindowDrawList();
		float brandSize = ImGui::GetFontSize() * 2.6f;
		GatyoFlowText(dl, ImGui::GetCursorScreenPos(), "Savage", brandSize);
		ImGui::Dummy(ImVec2(0, brandSize));
		ImGui::SetWindowFontScale(1.25f);
		ImGui::TextUnformatted(T(S_IntroTitle));
		ImGui::SetWindowFontScale(1.0f);
		ImGui::PushTextWrapPos(0.0f);
		ImGui::TextUnformatted(T(S_IntroBody));
		ImGui::PopTextWrapPos();

		SectionTitle(S_IntroNewTitle);
		static const StrId news[] = {S_IntroNew1, S_IntroNew2, S_IntroNew3, S_IntroNew4, S_IntroNew5};
		for (StrId item : news) {
			ImVec2 bullet = ImGui::GetCursorScreenPos();
			float s = ImGui::GetFontSize() * 0.3f;
			float cy = bullet.y + ImGui::GetTextLineHeight() * 0.5f;
			dl->AddRectFilled(ImVec2(bullet.x, cy - s * 0.5f), ImVec2(bullet.x + s, cy + s * 0.5f), GatyoU32(p.accent));
			ImGui::Indent(s * 3.0f);
			ImGui::PushTextWrapPos(0.0f);
			ImGui::TextUnformatted(T(item));
			ImGui::PopTextWrapPos();
			ImGui::Unindent(s * 3.0f);
		}
		SectionTitle(S_DiscordTitle);
		DrawDiscordRow();
		ImGui::Separator();
		MutedText(T(S_Credits));
		ImGui::Dummy(ImVec2(0, 6.0f * scaleGlobal));
		GatyoSwitch(TL(S_DontShowAgain), &uiSkipIntro);
		ImGui::SameLine();
		if (AccentButton(TL(S_GotIt))) readMe = true;
	}
	ImGui::End();
}
