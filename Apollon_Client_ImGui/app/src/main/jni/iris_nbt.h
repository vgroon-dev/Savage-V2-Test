#pragma once
#include "Includes/nlohmann/json.hpp"
#include <algorithm>
#include <cstdint>
#include <cmath>
#include <cctype>
#include <limits>
#include <stdexcept>
#include <string>
#include <vector>

namespace GatyoIris {
// A typed tree lets Android construct native tags after validating the entire
// clipboard. Types/coercions match IrisNative.cpp in Gato Client 9887d1d.
struct Nbt {
    int type = 0;
    int64_t integer = 0;
    float number = 0;
    std::string text;
    std::vector<uint8_t> bytes;
    std::vector<std::string> keys;
    std::vector<Nbt> children;
};
inline bool inventoryList(const std::string& key) {
    return key == "Items" || key == "Inventory" || key == "ChestItems" || key == "Armor" ||
        key == "Offhand" || key == "Mainhand" || key == "Hotbar" ||
        (key.size() >= 5 && key.compare(key.size() - 5, 5, "Items") == 0) ||
        (key.size() >= 9 && key.compare(key.size() - 9, 9, "Inventory") == 0);
}
inline std::vector<uint8_t> decode64(const std::string& s) {
    const std::string alphabet = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";
    std::vector<uint8_t> result;
    uint32_t accumulator = 0; int bits = 0; bool padding = false;
    for (unsigned char c : s) {
        if (std::isspace(c)) continue;
        if (c == '=') { padding = true; continue; }
        auto digit = alphabet.find(c);
        if (padding || digit == std::string::npos) throw std::runtime_error("base64 invalido");
        accumulator = (accumulator << 6) | uint32_t(digit); bits += 6;
        if (bits >= 8) { bits -= 8; result.push_back(uint8_t(accumulator >> bits)); }
    }
    if (bits == 6 || (bits && (accumulator & ((1u << bits) - 1)))) throw std::runtime_error("base64 incompleto");
    return result;
}
inline Nbt parseField(const std::string& key, const nlohmann::json& value, int depth, size_t& visits) {
    if (depth >= 64 || ++visits > 65536) throw std::runtime_error("NBT demasiado profundo o grande");
    Nbt out;
    if (value.is_null()) return out;
    if (value.is_object()) {
        out.type = 10;
        for (auto it = value.begin(); it != value.end(); ++it) {
            auto child = parseField(it.key(), it.value(), depth + 1, visits);
            if (child.type) { out.keys.push_back(it.key()); out.children.push_back(std::move(child)); }
        }
        return out;
    }
    if (value.is_array()) {
        out.type = 9;
        bool autoSlot = inventoryList(key) && std::none_of(value.begin(), value.end(), [](const auto& item) {
            return item.is_object() && item.contains("Slot");
        });
        int type = 0, index = 0;
        for (auto& item : value) {
            if (item.is_null()) throw std::runtime_error("null en lista NBT");
            auto child = parseField("value", item, depth + 1, visits);
            if (autoSlot && child.type == 10) {
                Nbt slot; slot.type = 1; slot.integer = uint8_t(index);
                child.keys.push_back("Slot"); child.children.push_back(std::move(slot));
            }
            if (type && child.type != type) throw std::runtime_error("la lista NBT mezcla tipos");
            type = child.type; ++index; out.children.push_back(std::move(child));
        }
        return out;
    }
    if (value.is_boolean()) { out.type = 1; out.integer = value.get<bool>(); }
    else if (value.is_number_integer()) { out.type = 3; out.integer = value.get<int64_t>(); }
    else if (value.is_number()) { out.type = 5; out.number = value.get<float>(); }
    else if (value.is_string()) {
        out.text = value.get<std::string>(); out.type = 8;
        if (key != "id" && out.text.rfind("base64:", 0) == 0) { out.type = 7; out.bytes = decode64(out.text.substr(7)); return out; }
        if (out.text.size() > 1) {
            char suffix = out.text.back(); std::string prefix = out.text.substr(0, out.text.size() - 1);
            try {
                size_t used = 0;
                if (suffix == 'f' || suffix == 'F') {
                    out.number = std::stof(prefix, &used); if (used == prefix.size()) out.type = 5;
                } else if (suffix == 'b' || suffix == 'B' || suffix == 's' || suffix == 'S' || suffix == 'L') {
                    out.integer = std::stoll(prefix, &used);
                    if (used == prefix.size()) out.type = suffix == 'L' ? 4 : ((suffix == 's' || suffix == 'S') ? 2 : 1);
                }
            } catch (const std::exception&) { /* ordinary string, as on PC */ }
        }
    } else throw std::runtime_error("tipo JSON no soportado");
    if (key == "id" && out.type == 8) throw std::runtime_error("id debe ser numerico; usa Name para el nombre");
    if (out.type == 5 && !std::isfinite(out.number)) throw std::runtime_error("float NBT no finito");
    if (out.type >= 1 && out.type <= 5) {
        int forced = 0;
        if (key == "Count" || key == "Slot" || key == "WasPickedUp") forced = 1;
        if (key == "Damage" || key == "id" || key == "lvl") forced = 2;
        if (key == "RepairCost") forced = 3;
        if (forced) {
            if (out.type == 5) {
                if (double(out.number) < -9223372036854775808.0 || double(out.number) >= 9223372036854775808.0)
                    throw std::runtime_error("numero NBT fuera de rango");
                out.integer = int64_t(out.number);
            }
            out.type = forced;
        }
    }
    return out;
}
inline Nbt parseNbt(const std::string& text) {
    if (text.empty() || text.size() > 4 * 1024 * 1024) throw std::runtime_error("limite del portapapeles: 4 MiB UTF-8");
    // Bound nesting while parsing too, before nlohmann's recursive destruction.
    int depth = 0;
    auto json = nlohmann::json::parse(text, [&depth](int, nlohmann::json::parse_event_t event, nlohmann::json&) {
        using Event = nlohmann::json::parse_event_t;
        if ((event == Event::object_start || event == Event::array_start) && ++depth > 64) throw std::runtime_error("NBT demasiado profundo");
        if (event == Event::object_end || event == Event::array_end) --depth;
        return true;
    });
    if (!json.is_object()) throw std::runtime_error("la raiz JSON debe ser un objeto");
    size_t visits = 0; return parseField("", json, -1, visits);
}
}
