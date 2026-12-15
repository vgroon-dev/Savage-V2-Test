#pragma once
#include <cmath>
#include <limits>

namespace GatyoConfig {
using Json = nlohmann::json;

inline bool compatible(const Json& value, const Json& model) {
	if (model.is_boolean()) return value.is_boolean();
	if (model.is_number_integer()) {
		return value.is_number_integer() && value.get<double>() >= std::numeric_limits<int>::min() &&
		       value.get<double>() <= std::numeric_limits<int>::max();
	}
	if (model.is_number()) return value.is_number() && std::isfinite(value.get<double>()) &&
		std::abs(value.get<double>()) <= std::numeric_limits<float>::max();
	if (model.is_string()) return value.is_string();
	if (model.is_array()) {
		if (!value.is_array()) return false;
		if (!model.empty()) for (size_t i = 0; i < value.size(); ++i) {
			if (!compatible(value[i], model[std::min(i, model.size() - 1)])) return false;
		}
		return true;
	}
	if (model.is_object()) return value.is_object();
	return value.type() == model.type();
}

// Un JSON valido puede ser una lista, null o un documento de otra app.
// Validar antes de tocar variables evita aplicar media config y fallar luego.
inline bool parse(const std::string& text, const Json& defaults, Json& out) {
	out = Json::parse(text, nullptr, false);
	if (!out.is_object() || out.empty()) return false;
	bool recognized = false;
	for (auto it = out.begin(); it != out.end(); ++it) {
		auto model = defaults.find(it.key());
		if (model == defaults.end()) continue;
		if (!compatible(it.value(), *model)) return false;
		if (it.key() != "cfgVersion") recognized = true;
	}
	return recognized;
}
}
