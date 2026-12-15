#pragma once
// Dibujo de las tablas de modsettings_gatyo.h. En el panel (width > 0) cada
// control lleva la etiqueta al costado, como los demas modulos; en el ClickGUI
// (width < 0) la etiqueta va arriba y los sliders usan la guarda tactil de
// las ventanas (CgSliderInt/CgSliderFloat).

static void MsCgLabel(const char* text) {
	ImGui::PushStyleColor(ImGuiCol_Text, GatyoGetPalette().muted);
	ImGui::PushTextWrapPos(0.0f);
	ImGui::TextUnformatted(text);
	ImGui::PopTextWrapPos();
	ImGui::PopStyleColor();
	GatyoMaterial::NoteLabel(text);  // modo Tarjetas: el slider de abajo pone su valor en esta linea
}

void MsDraw(int mod, float width) {
	const MsModule* m = MsFind(mod);
	if (!m) return;
	bool cg = width < 0.0f;
	ImGui::PushID(kModules[mod].key);
	ImGui::PushItemWidth(cg ? -1.0f : width);
	if (m->status && *kModules[mod].value) {
		// La linea de estado nunca achica su lugar (minimo una linea, despues el
		// mayor alto visto): si aparecia/desaparecia o cambiaba de alto, los
		// controles de abajo saltaban bajo el dedo mientras se arrastraba un slider.
		static std::unordered_map<int, float> s_statusHeight;
		float& keep = s_statusHeight[mod];
		float startY = ImGui::GetCursorPosY();
		std::string status = m->status();
		if (!status.empty()) MutedText(status.c_str());
		float used = ImGui::GetCursorPosY() - startY;
		keep = ImMax(keep, ImMax(used, ImGui::GetTextLineHeightWithSpacing()));
		float gap = keep - used, spacing = ImGui::GetStyle().ItemSpacing.y;
		if (gap > spacing + 0.5f) ImGui::Dummy(ImVec2(0.0f, gap - spacing));
		else if (gap > 0.5f) ImGui::SetCursorPosY(startY + keep);  // el control siguiente lo cubre
	}
	for (int i = 0; i < m->count; i++) {
		const MsItem& it = m->items[i];
		if (it.show && !it.show()) continue;
		const char* label = MsText(it.label);
		char id[192];
		snprintf(id, sizeof(id), "%s##%s", cg ? "" : label, it.key ? it.key : label);
		bool labelAbove = cg && it.type != MS_BOOL && it.type != MS_LABEL && it.type != MS_COLOR;
		if (labelAbove) MsCgLabel(label);
		switch (it.type) {
			case MS_LABEL:
				ImGui::Dummy(ImVec2(0, 2.0f * scaleGlobal));
				MsCgLabel(label);
				ImGui::Separator();
				break;
			case MS_BOOL: {
				char boolId[192];
				snprintf(boolId, sizeof(boolId), "%s##%s", label, it.key);
				ImGui::Checkbox(boolId, (bool*)it.ptr);
				break;
			}
			case MS_INT:
				if (cg) CgSliderInt(id, (int*)it.ptr, (int)it.min, (int)it.max, it.fmt ? it.fmt : "%d");
				else ImGui::SliderInt(id, (int*)it.ptr, (int)it.min, (int)it.max, it.fmt ? it.fmt : "%d");
				break;
			case MS_FLOAT:
				if (cg) CgSliderFloat(id, (float*)it.ptr, it.min, it.max, it.fmt ? it.fmt : "%.2f");
				else ImGui::SliderFloat(id, (float*)it.ptr, it.min, it.max, it.fmt ? it.fmt : "%.2f");
				break;
			case MS_ENUM: {
				const std::vector<const char*>& opts = MsOptions(it.opts);
				int* v = (int*)it.ptr;
				*v = ImClamp(*v, 0, (int)opts.size() - 1);
				ImGui::Combo(id, v, opts.data(), (int)opts.size());
				break;
			}
			case MS_COLOR: {
				char colorId[192];
				snprintf(colorId, sizeof(colorId), "%s##%s", label, it.key);
				ImGui::ColorEdit4(colorId, (float*)it.ptr, ImGuiColorEditFlags_NoInputs | ImGuiColorEditFlags_AlphaBar);
				break;
			}
		}
		if (it.tip) Tip(MsText(it.tip));
	}
	ImGui::PopItemWidth();
	ImGui::PopID();
}

// Interruptor del modulo y, si esta prendido, su tabla (panel).
static void MsModuleBlock(int mod, float width) {
	ModToggle(mod);
	if (*kModules[mod].value) MsDraw(mod, width);
}
