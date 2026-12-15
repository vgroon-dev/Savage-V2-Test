#pragma once
// Ajustes declarativos de los modulos nuevos (suite cpvp, CounterRotation,
// Ambience, Skybox, KillAura y CrystalAura portados). Cada modulo declara una
// tabla de MsItem y la registra con su ModId; de esa tabla salen el panel, el
// ClickGUI, el guardado y la carga de la config y el reset de su pagina, sin
// tocar storeConfig/applyConfig ni las listas de claves por cada ajuste.
//
// Textos: "Español|English" (sin '|' es el mismo en los dos idiomas). Las
// opciones de un enum van separadas por ';' y cada una puede llevar su '|'.
//
// Este archivo va despues de variables.h (usa cfg y el registro de modulos) y
// antes de los modulos; el dibujo de las tablas (MsDraw) vive en
// modsettings_ui_gatyo.h, despues de gatyo_ui.h.

#include <unordered_map>
#include <array>

enum MsType : uint8_t { MS_BOOL, MS_INT, MS_FLOAT, MS_ENUM, MS_COLOR, MS_LABEL };

struct MsItem {
	const char* key;          // clave de la config (unica en todo el cliente)
	MsType type;
	void* ptr;
	float min, max;
	const char* label;
	const char* tip;          // nullptr = sin ayuda
	const char* opts;         // enum: "A;B|b;C"
	bool (*show)();           // nullptr = siempre visible
	const char* fmt;          // formato de los sliders
};

static MsItem MsBool(const char* key, bool* p, const char* label, const char* tip = nullptr, bool (*show)() = nullptr) {
	return {key, MS_BOOL, p, 0, 1, label, tip, nullptr, show, nullptr};
}
static MsItem MsInt(const char* key, int* p, int min, int max, const char* label, const char* tip = nullptr, bool (*show)() = nullptr, const char* fmt = "%d") {
	return {key, MS_INT, p, (float)min, (float)max, label, tip, nullptr, show, fmt};
}
static MsItem MsFloat(const char* key, float* p, float min, float max, const char* fmt, const char* label, const char* tip = nullptr, bool (*show)() = nullptr) {
	return {key, MS_FLOAT, p, min, max, label, tip, nullptr, show, fmt};
}
static MsItem MsEnum(const char* key, int* p, const char* opts, const char* label, const char* tip = nullptr, bool (*show)() = nullptr) {
	return {key, MS_ENUM, p, 0, 0, label, tip, opts, show, nullptr};
}
// Color RGBA (4 floats 0..1).
static MsItem MsColor(const char* key, float* p, const char* label, bool (*show)() = nullptr) {
	return {key, MS_COLOR, p, 0, 1, label, nullptr, nullptr, show, nullptr};
}
// Titulo de un grupo de ajustes (no se guarda).
static MsItem MsLabel(const char* label, bool (*show)() = nullptr) {
	return {nullptr, MS_LABEL, nullptr, 0, 0, label, nullptr, nullptr, show, nullptr};
}

struct MsModule {
	int mod;                       // ModId del interruptor
	const MsItem* items;
	int count;
	std::string (*status)();       // linea de estado arriba de los ajustes (opcional)
};

static std::vector<MsModule>& MsModules() {
	static std::vector<MsModule> modules;
	return modules;
}

struct MsRegistrar {
	MsRegistrar(int mod, const MsItem* items, int count, std::string (*status)() = nullptr) {
		MsModules().push_back({mod, items, count, status});
	}
};
#define MS_REGISTER(mod, items, ...) static MsRegistrar g_msReg_##mod(MOD_##mod, items, IM_ARRAYSIZE(items), ##__VA_ARGS__)
// Solo el interruptor (se guarda con la config, sin ajustes propios).
#define MS_REGISTER_TOGGLE(mod) static MsRegistrar g_msReg_##mod(MOD_##mod, nullptr, 0)

void MsDraw(int mod, float width);  // modsettings_ui_gatyo.h

static const MsModule* MsFind(int mod) {
	for (const MsModule& m : MsModules()) {
		if (m.mod == mod) return &m;
	}
	return nullptr;
}

// Texto en el idioma del menu: "es|en".
static const char* MsText(const char* s) {
	if (!s) return "";
	static std::unordered_map<const char*, std::array<std::string, 2>> cache;
	auto it = cache.find(s);
	if (it == cache.end()) {
		const char* bar = strchr(s, '|');
		std::array<std::string, 2> pair;
		pair[0] = bar ? std::string(s, bar - s) : std::string(s);
		pair[1] = bar ? std::string(bar + 1) : std::string(s);
		it = cache.emplace(s, pair).first;
	}
	return it->second[uiLang == 1 ? 1 : 0].c_str();
}

// Opciones de un enum ya traducidas.
static const std::vector<const char*>& MsOptions(const char* opts) {
	static std::unordered_map<const char*, std::array<std::vector<std::string>, 2>> parsed;
	static std::unordered_map<const char*, std::array<std::vector<const char*>, 2>> views;
	auto it = parsed.find(opts);
	if (it == parsed.end()) {
		std::array<std::vector<std::string>, 2> lists;
		std::string all = opts ? opts : "";
		size_t start = 0;
		while (start <= all.size()) {
			size_t end = all.find(';', start);
			if (end == std::string::npos) end = all.size();
			std::string one = all.substr(start, end - start);
			size_t bar = one.find('|');
			lists[0].push_back(bar == std::string::npos ? one : one.substr(0, bar));
			lists[1].push_back(bar == std::string::npos ? one : one.substr(bar + 1));
			start = end + 1;
		}
		it = parsed.emplace(opts, lists).first;
		std::array<std::vector<const char*>, 2> v;
		for (int l = 0; l < 2; l++) {
			for (const std::string& s : it->second[l]) v[l].push_back(s.c_str());
		}
		views.emplace(opts, v);
	}
	return views[opts][uiLang == 1 ? 1 : 0];
}

static int MsOptionCount(const char* opts) {
	return (int)MsOptions(opts).size();
}

// ---------------------------------------------------------------------------
// Config: lo llaman storeConfig y applyConfig (variables.h)
// ---------------------------------------------------------------------------
void MsStoreAll(json& c) {
	for (const MsModule& m : MsModules()) {
		c[kModules[m.mod].key] = *kModules[m.mod].value;
		for (int i = 0; i < m.count; i++) {
			const MsItem& it = m.items[i];
			if (!it.key) continue;
			switch (it.type) {
				case MS_BOOL: c[it.key] = *(bool*)it.ptr; break;
				case MS_INT: case MS_ENUM: c[it.key] = *(int*)it.ptr; break;
				case MS_FLOAT: c[it.key] = *(float*)it.ptr; break;
				case MS_COLOR: {
					const float* f = (const float*)it.ptr;
					c[it.key] = json::array({f[0], f[1], f[2], f[3]});
					break;
				}
				default: break;
			}
		}
	}
}

void MsLoadAll(const json& c) {
	for (const MsModule& m : MsModules()) {
		const char* modKey = kModules[m.mod].key;
		if (c.contains(modKey) && c[modKey].is_boolean()) *kModules[m.mod].value = c[modKey].get<bool>();
		for (int i = 0; i < m.count; i++) {
			const MsItem& it = m.items[i];
			if (!it.key || !c.contains(it.key)) continue;
			const json& v = c[it.key];
			switch (it.type) {
				case MS_BOOL:
					if (v.is_boolean()) *(bool*)it.ptr = v.get<bool>();
					break;
				case MS_INT:
					if (v.is_number()) *(int*)it.ptr = ImClamp(v.get<int>(), (int)it.min, (int)it.max);
					break;
				case MS_ENUM:
					if (v.is_number()) *(int*)it.ptr = ImClamp(v.get<int>(), 0, MsOptionCount(it.opts) - 1);
					break;
				case MS_FLOAT:
					if (v.is_number()) *(float*)it.ptr = ImClamp(v.get<float>(), it.min, it.max);
					break;
				case MS_COLOR:
					if (v.is_array() && v.size() >= 3) {
						float* f = (float*)it.ptr;
						for (int k = 0; k < (int)v.size() && k < 4; k++) {
							if (v[k].is_number()) f[k] = ImClamp(v[k].get<float>(), 0.0f, 1.0f);
						}
					}
					break;
				default: break;
			}
		}
	}
}

// Claves de una pagina (interruptores y ajustes), para el reset por seccion.
static std::vector<const char*> MsKeysForPage(int page) {
	std::vector<const char*> keys;
	for (const MsModule& m : MsModules()) {
		if (kModules[m.mod].page != page) continue;
		keys.push_back(kModules[m.mod].key);
		for (int i = 0; i < m.count; i++) {
			if (m.items[i].key) keys.push_back(m.items[i].key);
		}
	}
	return keys;
}
