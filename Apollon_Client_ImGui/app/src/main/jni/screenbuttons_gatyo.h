#pragma once
// Botones en pantalla: atajos flotantes que activan o desactivan un modulo,
// como un keybind tactil, o que mandan un comando rapido. Se ven en el HUD del juego (no en el chat ni en el
// inventario), se mueven arrastrandolos y se guardan en la config.
//
// Cada boton necesita su propia zona tactil en Java (el resto de la pantalla
// sigue siendo del juego): getExtraRects() le pasa los rectangulos de este
// frame y Platform1 mantiene una vista tactil por boton.

static std::mutex g_extraRectsMutex;
static std::string g_extraRects;  // "x|y|w|h;x|y|w|h;..."
static bool g_screenButtonDragged = false;

// Acciones que no son modulos: funcionan mientras se mantiene el boton.
enum ScreenAction { ACTION_NONE = -1, ACTION_FLY_UP, ACTION_FLY_DOWN, ACTION_COUNT };
static const char* const kScreenActionKeys[ACTION_COUNT] = {"!fly_up", "!fly_down"};
static const StrId kScreenActionNames[ACTION_COUNT] = {S_ActionFlyUp, S_ActionFlyDown};

static int ScreenButtonAction(const std::string& key) {
	for (int i = 0; i < ACTION_COUNT; i++) {
		if (key == kScreenActionKeys[i]) return i;
	}
	return ACTION_NONE;
}

// Comando rapido: la clave es "!cmd " y el texto, que se manda al tocarlo.
static const std::string kScreenCommandPrefix = "!cmd ";

static bool ScreenButtonCommand(const std::string& key, std::string* text) {
	if (key.compare(0, kScreenCommandPrefix.size(), kScreenCommandPrefix) != 0) return false;
	*text = key.substr(kScreenCommandPrefix.size());
	return true;
}

static int ScreenButtonModule(const std::string& key) {
	for (int i = 0; i < MOD_COUNT; i++) {
		if (key == kModules[i].key) return i;
	}
	return -1;
}

static void ScreenButtonToggle(int mod) {
	if (ModuleBlocked(mod)) {
		errorFunctionSound = true;
		Notify(T(S_NotifyAntiCheat), NOTIFY_ERROR);
		return;
	}
	ToggleModuleFromShortcut(mod);
	if (*kModules[mod].value) {
		onFunctionSound = true;
		Notify(TF(S_NotifyModuleOn, ModName(mod)), NOTIFY_ON);
	} else {
		offFunctionSound = true;
		Notify(TF(S_NotifyModuleOff, ModName(mod)), NOTIFY_OFF);
	}
}

// Texto del boton sin texto propio: el modulo, la accion o el comando.
static std::string ScreenButtonDefaultLabel(const std::string& key) {
	int mod = ScreenButtonModule(key);
	if (mod >= 0) return ModName(mod);
	int action = ScreenButtonAction(key);
	if (action != ACTION_NONE) return T(kScreenActionNames[action]);
	std::string command;
	if (ScreenButtonCommand(key, &command)) return command;
	return key;
}

static float ScreenButtonRadius(int shape, float height) {
	switch (shape) {
		case SB_SHAPE_PILL:
		case SB_SHAPE_CIRCLE: return height * 0.5f;
		case SB_SHAPE_ROUNDED: return height * 0.25f;
		case SB_SHAPE_SQUARE: return 0.0f;
	}
	return uiLiquidGlass ? height * 0.5f : 0.0f;  // automatica: como antes
}

// Medidas de un boton con su estilo propio (tamaño, forma y opacidad).
struct ScreenButtonLook {
	float width, height, fontSize, textWidth, pad, radius, alpha;
};

static ScreenButtonLook ScreenButtonMeasure(const ScreenButton& button, const char* label) {
	ScreenButtonLook look;
	float scale = screenButtonScale * ImClamp(button.scale, 0.5f, 2.5f);
	look.height = 52.0f * scaleGlobal * scale;
	look.fontSize = ImGui::GetFontSize() * 0.82f * scale;
	look.pad = 12.0f * scaleGlobal * scale;
	look.alpha = ImClamp(screenButtonOpacity * ImClamp(button.opacity, 0.2f, 1.0f), 0.1f, 1.0f);
	look.textWidth = ImGui::GetFont()->CalcTextSizeA(look.fontSize, FLT_MAX, 0.0f, label).x;
	if (button.shape == SB_SHAPE_CIRCLE) {
		// circulo: tan ancho como alto; el texto se achica un poco para entrar
		look.width = look.height;
		float room = look.height - look.pad;
		if (look.textWidth > room && look.textWidth > 0.0f) {
			float k = ImMax(0.55f, room / look.textWidth);
			look.fontSize *= k;
			look.textWidth *= k;
		}
	} else {
		look.width = ImClamp(look.textWidth + look.pad * 2.0f, look.height * 1.2f, look.height * 4.5f);
	}
	look.radius = ScreenButtonRadius(button.shape, look.height);
	return look;
}

static void ScreenButtonPaint(ImDrawList* dl, const ScreenButton& button, const ScreenButtonLook& look, const char* label,
                              ImVec2 pos, bool on, bool held) {
	GatyoPalette p = GatyoGetPalette();
	ImVec2 max(pos.x + look.width, pos.y + look.height);
	float alpha = look.alpha, radius = look.radius;
	ImVec4 accent = button.customColor ? ImVec4(button.color[0], button.color[1], button.color[2], 1.0f) : p.accent;
	bool liquid = GatyoLiquid::Paint(dl, pos, max, GatyoU32(GatyoAlpha(on ? GatyoMix(p.panel, accent, .3f) : p.bg, alpha)), radius, GatyoMaterial::Control);
	if (!liquid) dl->AddRectFilled(pos, max, GatyoU32(GatyoAlpha(p.bg, alpha * 0.85f)), radius);
	if (on && !liquid) dl->AddRectFilled(pos, max, GatyoU32(GatyoAlpha(accent, alpha * 0.55f)), radius);
	if (held) dl->AddRectFilled(pos, max, GatyoU32(GatyoAlpha(p.hover, 0.35f)), radius);
	float border = ImMax(1.5f, 2.0f * scaleGlobal * screenButtonScale * ImClamp(button.scale, 0.5f, 2.5f));
	if (on && !button.customColor) {
		int start = dl->VtxBuffer.Size;
		dl->AddRect(pos, max, GatyoU32(ImVec4(1, 1, 1, alpha)), radius, 0, border);
		GatyoShadeVerts(dl, start, dl->VtxBuffer.Size, false);
	} else if (on) {
		dl->AddRect(pos, max, GatyoU32(GatyoAlpha(accent, alpha)), radius, 0, border);
	} else {
		ImVec4 line = button.customColor ? GatyoMix(p.border, accent, 0.5f) : p.border;
		dl->AddRect(pos, max, GatyoU32(GatyoAlpha(line, alpha)), radius, 0, border);
	}
	ImVec4 textColor = on ? p.text : p.muted;
	textColor.w *= ImMax(alpha, 0.6f);
	float pad = button.shape == SB_SHAPE_CIRCLE ? look.pad * 0.5f : look.pad;
	float textX = pos.x + ImMax(pad, (look.width - look.textWidth) * 0.5f);
	float textY = pos.y + (look.height - look.fontSize) * 0.5f;
	dl->PushClipRect(ImVec2(pos.x + pad * 0.5f, pos.y), ImVec2(max.x - pad * 0.5f, max.y), true);
	dl->AddText(NULL, look.fontSize, ImVec2(textX, textY), GatyoU32(textColor), label);
	dl->PopClipRect();
}

void AddScreenButton(const char* key) {
	ScreenButton button;
	button.module = key;
	// los nuevos aparecen a la derecha, uno debajo del otro
	float step = 64.0f * scaleGlobal * screenButtonScale;
	button.x = screenWidth * 0.72f;
	button.y = screenHeight * 0.22f + step * (float)(screenButtons.size() % 8);
	// push_back puede mover los textos que el teclado esta editando
	std::lock_guard<std::mutex> lock(g_textMutex);
	ForgetTextTargetIn(screenButtons.data(), screenButtons.data() + screenButtons.size());
	screenButtons.push_back(button);
}

static void PublishExtraRects(const std::vector<ImRect>& rects) {
	std::string out;
	char buffer[64];
	for (const ImRect& r : rects) {
		snprintf(buffer, sizeof(buffer), "%s%d|%d|%d|%d", out.empty() ? "" : ";", (int)r.Min.x, (int)r.Min.y, (int)r.GetWidth(), (int)r.GetHeight());
		out += buffer;
	}
	std::lock_guard<std::mutex> lock(g_extraRectsMutex);
	g_extraRects = out;
}

// Una vez por frame, despues del menu.
void DrawScreenButtons() {
	std::vector<ImRect> rects;
	bool holdUp = false, holdDown = false;
	if (panic || !inHudScreen || g_hudEditor || screenButtons.empty()) {
		g_flyHoldUp = g_flyHoldDown = false;
		PublishExtraRects(rects);
		return;
	}
	if (ImGui::IsMouseClicked(ImGuiMouseButton_Left)) g_screenButtonDragged = false;

	ImGuiIO& io = ImGui::GetIO();

	for (size_t i = 0; i < screenButtons.size(); i++) {
		ScreenButton& button = screenButtons[i];
		int mod = ScreenButtonModule(button.module);
		int action = ScreenButtonAction(button.module);
		std::string command;
		bool isCommand = ScreenButtonCommand(button.module, &command);
		if (mod < 0 && action == ACTION_NONE && !isCommand) continue;
		const char* label = !button.label.empty() ? button.label.c_str() : mod >= 0 ? ModName(mod) :
		                    isCommand ? command.c_str() : T(kScreenActionNames[action]);
		ScreenButtonLook look = ScreenButtonMeasure(button, label);
		float width = look.width, height = look.height;
		button.x = ImClamp(button.x, 0.0f, screenWidth - width);
		button.y = ImClamp(button.y, 0.0f, screenHeight - height);
		ImVec2 pos(button.x, button.y), max(pos.x + width, pos.y + height);

		char name[32];
		snprintf(name, sizeof(name), "##screenbtn_%d", (int)i);
		ImGui::SetNextWindowPos(pos, ImGuiCond_Always);
		ImGui::SetNextWindowSize(ImVec2(width, height), ImGuiCond_Always);
		ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(0, 0));
		ImGuiWindowFlags flags = ImGuiWindowFlags_NoDecoration | ImGuiWindowFlags_NoSavedSettings | ImGuiWindowFlags_NoBackground |
		                         ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoFocusOnAppearing | ImGuiWindowFlags_NoNav |
		                         ImGuiWindowFlags_NoScrollWithMouse;
		if (ImGui::Begin(name, NULL, flags)) {
			ImDrawList* dl = ImGui::GetWindowDrawList();
			ImGui::SetCursorScreenPos(pos);
			ImGui::InvisibleButton("##hit", ImVec2(width, height));
			bool held = ImGui::IsItemActive();
			if (held && !ImGui::IsMouseClicked(ImGuiMouseButton_Left) && !screenButtonsLocked) {
				// las acciones se mantienen con el pulgar, que se corre un poco: umbral mas grande
				float threshold = (action != ACTION_NONE ? 48.0f : 14.0f) * scaleGlobal;
				if (ImGui::IsMouseDragging(ImGuiMouseButton_Left, threshold)) g_screenButtonDragged = true;
				if (g_screenButtonDragged) {
					button.x += io.MouseDelta.x;
					button.y += io.MouseDelta.y;
				}
			}
			bool on;
			if (mod >= 0 || isCommand) {
				if (ImGui::IsItemDeactivated() && !g_screenButtonDragged && ImGui::IsItemHovered(ImGuiHoveredFlags_AllowWhenBlockedByActiveItem)) {
					if (isCommand) SendQuickCommand(command);
					else ScreenButtonToggle(mod);
				}
				// un comando no queda encendido: se ilumina mientras se toca
				on = isCommand ? held && !g_screenButtonDragged : *kModules[mod].value;
			} else {
				// accion: activa mientras se mantiene, aunque el dedo se corra del boton
				on = held && !g_screenButtonDragged;
				if (on && action == ACTION_FLY_UP) holdUp = true;
				if (on && action == ACTION_FLY_DOWN) holdDown = true;
			}
			ScreenButtonPaint(dl, button, look, label, pos, on, held);
		}
		ImGui::End();
		ImGui::PopStyleVar();
		rects.push_back(ImRect(pos, max));
	}
	g_flyHoldUp = holdUp;
	g_flyHoldDown = holdDown;
	PublishExtraRects(rects);
}

// Estilo de un boton: texto, tamaño, opacidad, forma y color, con una vista
// previa (el menu tapa la pantalla del juego mientras se edita).
static void DrawScreenButtonStyle(ScreenButton& button, float width) {
	static const StrId shapes[] = {S_SbShapeAuto, S_SbShapePill, S_SbShapeRounded, S_SbShapeSquare, S_SbShapeCircle};
	ImGui::Indent();
	std::string fallback = ScreenButtonDefaultLabel(button.module);
	std::string label;
	{
		std::lock_guard<std::mutex> lock(g_textMutex);  // el dialogo de texto lo escribe
		label = button.label;
	}
	const std::string& shown = label.empty() ? fallback : label;

	// vista previa, en el estado actual del modulo
	int mod = ScreenButtonModule(button.module);
	ScreenButtonLook look = ScreenButtonMeasure(button, shown.c_str());
	ImVec2 at = ImGui::GetCursorScreenPos();
	ImGui::Dummy(ImVec2(look.width, look.height));
	ScreenButtonPaint(ImGui::GetWindowDrawList(), button, look, shown.c_str(), at, mod >= 0 && *kModules[mod].value, false);

	std::string text = label.empty() ? fallback + " " + T(S_ScreenButtonDefaultTag) : label;
	text += "###sblabel";
	if (ImGui::Button(text.c_str(), ImVec2(width, 0))) RequestTextInput(T(S_ScreenButtonLabel), &button.label);
	ImGui::SameLine();
	ImGui::AlignTextToFramePadding();
	ImGui::TextUnformatted(T(S_ScreenButtonLabel));
	ImGui::PushItemWidth(width);
	ImGui::SliderFloat(TL(S_ScreenButtonOwnScale), &button.scale, 0.5f, 2.5f, "%.2fx");
	ImGui::SliderFloat(TL(S_ScreenButtonOwnOpacity), &button.opacity, 0.2f, 1.0f, "%.2f");
	ComboT(TL(S_ScreenButtonShape), &button.shape, shapes, IM_ARRAYSIZE(shapes));
	ImGui::PopItemWidth();
	ImGui::Checkbox(TL(S_ScreenButtonColor), &button.customColor);
	if (button.customColor) {
		ImGui::SameLine();
		ImGui::ColorEdit3("##sbcolor", button.color, ImGuiColorEditFlags_NoInputs);
	}
	ImGui::BeginDisabled(button.DefaultStyle());
	if (ImGui::Button(TL(S_ScreenButtonResetStyle))) {
		std::lock_guard<std::mutex> lock(g_textMutex);
		ForgetTextTargetIn(&button, &button + 1);
		ScreenButton fresh;
		fresh.module = button.module;
		fresh.x = button.x;
		fresh.y = button.y;
		button = fresh;
	}
	ImGui::EndDisabled();
	ImGui::Unindent();
}

// Seccion de la pagina Keybinds para agregar, editar y quitar botones.
void DrawScreenButtonsSettings(float width) {
	SectionTitle(S_SectionScreenButtons);
	MutedText(T(S_TipScreenButtons));
	static int picked = -1;
	static std::string pickedCommand;
	ImGui::PushItemWidth(width);
	// picked: 0..MOD_COUNT-1 modulos, MOD_COUNT + accion para las acciones y
	// kPickedCommand para el comando rapido de pickedCommand
	const int kPickedCommand = MOD_COUNT + ACTION_COUNT;
	const char* preview = picked < 0 ? T(S_ScreenButtonPick) : picked < MOD_COUNT ? ModName(picked) :
	                      picked == kPickedCommand ? pickedCommand.c_str() : T(kScreenActionNames[picked - MOD_COUNT]);
	if (ImGui::BeginCombo(TL(S_ScreenButtonModule), preview)) {
		ImGui::PushStyleColor(ImGuiCol_Text, GatyoGetPalette().accent);
		ImGui::TextUnformatted(T(S_ScreenButtonActions));
		ImGui::PopStyleColor();
		for (int a = 0; a < ACTION_COUNT; a++) {
			ImGui::PushID(1000 + a);
			if (ImGui::Selectable(T(kScreenActionNames[a]), picked == MOD_COUNT + a)) picked = MOD_COUNT + a;
			ImGui::PopID();
		}
		bool commandHeader = false;
		for (size_t c = 0; c < quickCommands.size(); c++) {
			if (quickCommands[c].empty()) continue;
			if (!commandHeader) {
				ImGui::PushStyleColor(ImGuiCol_Text, GatyoGetPalette().accent);
				ImGui::TextUnformatted(T(S_ScreenButtonCommands));
				ImGui::PopStyleColor();
				commandHeader = true;
			}
			ImGui::PushID(2000 + (int)c);
			if (ImGui::Selectable(quickCommands[c].c_str(), picked == kPickedCommand && pickedCommand == quickCommands[c])) {
				picked = kPickedCommand;
				pickedCommand = quickCommands[c];
			}
			ImGui::PopID();
		}
		for (int page = 0; page < PAGE_COUNT; page++) {
			bool header = false;
			for (int i = 0; i < MOD_COUNT; i++) {
				if (kModules[i].page != page) continue;
				if (!header) {
					ImGui::PushStyleColor(ImGuiCol_Text, GatyoGetPalette().accent);
					ImGui::TextUnformatted(T(kPageNames[page]));
					ImGui::PopStyleColor();
					header = true;
				}
				ImGui::PushID(i);
				if (ImGui::Selectable(ModName(i), picked == i)) picked = i;
				ImGui::PopID();
			}
		}
		ImGui::EndCombo();
	}
	ImGui::PopItemWidth();
	ImGui::SameLine();
	ImGui::BeginDisabled(picked < 0);
	if (AccentButton(TL(S_ScreenButtonAdd))) {
		if (picked == kPickedCommand) AddScreenButton((kScreenCommandPrefix + pickedCommand).c_str());
		else AddScreenButton(picked < MOD_COUNT ? kModules[picked].key : kScreenActionKeys[picked - MOD_COUNT]);
	}
	ImGui::EndDisabled();

	static int editing = -1;  // boton con el panel de estilo abierto
	if (screenButtons.empty()) {
		MutedText(T(S_ScreenButtonNone));
		editing = -1;
	} else {
		MutedText(T(S_TipScreenButtonEdit));
		int remove = -1;
		for (size_t i = 0; i < screenButtons.size(); i++) {
			ScreenButton& button = screenButtons[i];
			bool open = editing == (int)i;
			ImGui::PushID((int)i);
			if (ImGui::Button(TL(S_ScreenButtonRemove))) remove = (int)i;
			ImGui::SameLine();
			if (open ? AccentButton(TL(S_ScreenButtonDone)) : ImGui::Button(TL(S_ScreenButtonEdit))) editing = open ? -1 : (int)i;
			ImGui::SameLine();
			ImGui::AlignTextToFramePadding();
			std::string name = ScreenButtonDefaultLabel(button.module);
			std::string label;
			{
				std::lock_guard<std::mutex> lock(g_textMutex);
				label = button.label;
			}
			// con texto propio se ve el texto y, en gris, a que corresponde
			ImGui::TextUnformatted(label.empty() ? name.c_str() : label.c_str());
			if (!label.empty()) {
				ImGui::SameLine();
				ImGui::PushStyleColor(ImGuiCol_Text, GatyoGetPalette().muted);
				ImGui::TextUnformatted(("(" + name + ")").c_str());
				ImGui::PopStyleColor();
			}
			if (editing == (int)i) DrawScreenButtonStyle(button, width);
			ImGui::PopID();
		}
		if (remove >= 0) {
			std::lock_guard<std::mutex> lock(g_textMutex);
			ForgetTextTargetIn(screenButtons.data(), screenButtons.data() + screenButtons.size());
			screenButtons.erase(screenButtons.begin() + remove);
			if (editing == remove) editing = -1;
			else if (editing > remove) editing--;
		}
	}

	ImGui::PushItemWidth(width);
	ImGui::SliderFloat(TL(S_ScreenButtonScale), &screenButtonScale, 0.6f, 2.0f, "%.2fx");
	ImGui::SliderFloat(TL(S_ScreenButtonOpacity), &screenButtonOpacity, 0.2f, 1.0f, "%.2f");
	ImGui::PopItemWidth();
	ModToggle(MOD_screenButtonsLocked);
}

extern "C" {
	// Rectangulos de los botones en pantalla para las vistas tactiles de Java.
	JNIEXPORT jstring JNICALL Java_com_mojang_minecraftpe_platforms_Platform2_getExtraRects(JNIEnv* env, jclass) {
		std::lock_guard<std::mutex> lock(g_extraRectsMutex);
		return env->NewStringUTF(panic ? "" : g_extraRects.c_str());
	}
}
