#pragma once
// Portable, deterministic image conversion. No game, UI or GL calls.
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <stdexcept>
#include <string>
#include <vector>
#include <unordered_map>
namespace Mapart {
struct RGB {
    double r = 0, g = 0, b = 0;
};
struct Lab {
    double l, a, b;
};
inline double clamp(double x) { return std::clamp(x, 0.0, 255.0); }
inline Lab lab(RGB c) {
    auto linear = [](double v) {
        v = clamp(v) / 255.;
        return v <= .04045 ? v / 12.92 : std::pow((v + .055) / 1.055, 2.4);
    };
    double r = linear(c.r), g = linear(c.g), b = linear(c.b);
    auto f = [](double v) { return v > .008856 ? std::cbrt(v) : 7.787 * v + 16. / 116.; };
    double x = f((.4124564 * r + .3575761 * g + .1804375 * b) / .95047);
    double y = f(.2126729 * r + .7151522 * g + .0721750 * b);
    double z = f((.0193339 * r + .1191920 * g + .9503041 * b) / 1.08883);
    return {116 * y - 16, 500 * (x - y), 200 * (y - z)};
}
// CIEDE2000, including hue wraparound and achromatic pairs.
inline double deltaE(Lab x, Lab y) {
    constexpr double pi = 3.14159265358979323846;
    auto sq = [](double v) { return v * v; };
    double c1 = std::hypot(x.a, x.b), c2 = std::hypot(y.a, y.b), cm = (c1 + c2) / 2;
    double p = std::pow(cm, 7), G = .5 * (1 - std::sqrt(p / (p + 6103515625.)));
    double a1 = (1 + G) * x.a, a2 = (1 + G) * y.a;
    c1 = std::hypot(a1, x.b);
    c2 = std::hypot(a2, y.b);
    auto hue = [&](double b, double a) {
        double h = std::atan2(b, a);
        return h < 0 ? h + 2 * pi : h;
    };
    double h1 = hue(x.b, a1), h2 = hue(y.b, a2), dh = h2 - h1;
    if (c1 * c2 == 0)
        dh = 0;
    else if (dh > pi)
        dh -= 2 * pi;
    else if (dh < -pi)
        dh += 2 * pi;
    double dH = 2 * std::sqrt(c1 * c2) * std::sin(dh / 2), L = (x.l + y.l) / 2, C = (c1 + c2) / 2,
           H = h1 + h2;
    if (c1 * c2 != 0) {
        if (std::abs(h1 - h2) <= pi)
            H /= 2;
        else
            H = (H + (H < 2 * pi ? 2 * pi : -2 * pi)) / 2;
    }
    double T = 1 - .17 * std::cos(H - pi / 6) + .24 * std::cos(2 * H) + .32 * std::cos(3 * H + pi / 30) -
               .20 * std::cos(4 * H - 63 * pi / 180);
    double sl = 1 + .015 * sq(L - 50) / std::sqrt(20 + sq(L - 50)), sc = 1 + .045 * C, sh = 1 + .015 * C * T;
    p = std::pow(C, 7);
    double rt =
        -2 * std::sqrt(p / (p + 6103515625.)) * std::sin(pi / 3 * std::exp(-sq((H * 180 / pi - 275) / 25)));
    double dl = (y.l - x.l) / sl, dc = (c2 - c1) / sc, hh = dH / sh;
    return std::sqrt(std::max(0., dl * dl + dc * dc + hh * hh + rt * dc * hh));
}
struct Material {
    std::string id;
    RGB color;
    int family = 0;
};
inline const std::vector<Material> &palette() {
    static const std::vector<Material> v = [] {
        std::vector<Material> p;
        const char *names[] = {"white", "orange", "magenta",    "light_blue", "yellow", "lime",
                               "pink",  "gray",   "light_gray", "cyan",       "purple", "blue",
                               "brown", "green",  "red",        "black"};
        const uint32_t dye[] = {0xffffff, 0xd87f33, 0xb24cd8, 0x6699d8, 0xe5e533, 0x7fcc19,
                                0xf27fa5, 0x4c4c4c, 0x999999, 0x4c7f99, 0x7f3fb2, 0x334cb2,
                                0x664c33, 0x667f33, 0x993333, 0x191919};
        const uint32_t terra[] = {0xd1b1a1, 0x9f5224, 0x95576c, 0x706c8a, 0xba8524, 0x677535,
                                  0xa04d4e, 0x392923, 0x876b62, 0x575c5c, 0x7a4958, 0x4c3e5c,
                                  0x4c3223, 0x4c522a, 0x8e3c2e, 0x251610};
        auto add = [&](std::string id, uint32_t c, int f) {
            p.push_back({id, {double(c >> 16), double((c >> 8) & 255), double(c & 255)}, f});
        };
        for (int f = 0; f < 3; ++f)
            for (int i = 0; i < 16; ++i)
                add(std::string(names[i]) + (f == 0   ? "_wool"
                                             : f == 1 ? "_concrete"
                                                      : "_terracotta"),
                    f == 2 ? terra[i] : dye[i], f);
        add("stone", 0x707070, 3);
        add("dirt", 0x976d4d, 3);
        add("cobblestone", 0x707070, 3);
        add("oak_planks", 0x8f7748, 3);
        add("birch_planks", 0xf7e9a3, 3);
        add("spruce_planks", 0x815631, 3);
        add("gold_block", 0xfaee4d, 3);
        add("diamond_block", 0x5cdbd5, 3);
        add("emerald_block", 0x00d93a, 3);
        add("lapis_block", 0x4a80ff, 3);
        add("redstone_block", 0xff0000, 3);
        add("quartz_block", 0xfffcf5, 3);
        add("netherrack", 0x700200, 3);
        add("snow", 0xffffff, 3);
        add("obsidian", 0x191919, 3);
        return p;
    }();
    return v;
}
struct Options {
    int mapsX = 1, mapsZ = 1, fit = 0, dither = 1,
        metric = 1; // fit: contain/crop/stretch; dither: none/FS/Atkinson
    double brightness = 0, contrast = 1, saturation = 1, gamma = 1, ditherStrength = 1;
    RGB background{255, 255, 255};
    std::vector<uint8_t> enabled;
};
struct Image {
    int w = 0, h = 0;
    std::vector<uint8_t> rgba;
};
struct Plan {
    int w = 0, h = 0;
    std::vector<uint16_t> blocks;
    std::vector<uint8_t> preview, original;
    std::vector<int> counts;
    double meanError = 0;
};
inline RGB adjusted(RGB c, const Options &o) {
    double lum = .2126 * c.r + .7152 * c.g + .0722 * c.b;
    auto f = [&](double v) {
        v = lum + (v - lum) * o.saturation;
        v = (v - 127.5) * o.contrast + 127.5 + o.brightness;
        return 255 * std::pow(clamp(v) / 255., 1 / o.gamma);
    };
    return {f(c.r), f(c.g), f(c.b)};
}
inline Plan convert(const Image &img, const Options &o) {
    if (img.w <= 0 || img.h <= 0 || img.w > 4096 || img.h > 4096 ||
        img.rgba.size() != size_t(img.w) * img.h * 4)
        throw std::runtime_error("Imagen invalida");
    if (o.mapsX < 1 || o.mapsX > 4 || o.mapsZ < 1 || o.mapsZ > 4 || !std::isfinite(o.gamma) || o.gamma < .1 ||
        o.gamma > 5 || !std::isfinite(o.brightness) || !std::isfinite(o.contrast) ||
        !std::isfinite(o.saturation) || !std::isfinite(o.ditherStrength))
        throw std::runtime_error("Ajustes invalidos");
    const auto &pal = palette();
    std::vector<int> ids;
    std::vector<RGB> colors;
    std::vector<Lab> labs;
    for (size_t i = 0; i < pal.size(); ++i)
        if (i < o.enabled.size() && o.enabled[i]) {
            RGB c = pal[i].color;
            // Flat map shade (220/255); never match photographs against block textures.
            c = {std::floor(c.r * 220 / 255), std::floor(c.g * 220 / 255), std::floor(c.b * 220 / 255)};
            ids.push_back(int(i));
            colors.push_back(c);
            labs.push_back(lab(c));
        }
    if (ids.empty())
        throw std::runtime_error("Selecciona al menos un bloque");
    Plan p;
    p.w = o.mapsX * 128;
    p.h = o.mapsZ * 128;
    p.counts.resize(pal.size());
    p.blocks.resize(p.w * p.h);
    p.preview.resize(p.w * p.h * 4);
    p.original.resize(p.w * p.h * 4);
    double sx = double(img.w) / p.w, sy = double(img.h) / p.h;
    if (o.fit != 2)
        sx = sy = o.fit == 1 ? std::min(sx, sy) : std::max(sx, sy);
    double ox = (img.w - p.w * sx) / 2, oy = (img.h - p.h * sy) / 2;
    // Box/area filtering preserves thin detail when downscaling; alpha is composited before averaging.
    auto sample = [&](int x, int y) {
        double x0 = ox + x * sx, y0 = oy + y * sy, x1 = x0 + sx, y1 = y0 + sy;
        RGB sum{};
        double total = sx * sy, covered = 0;
        for (int j = std::max(0, int(std::floor(y0))); j < std::min(img.h, int(std::ceil(y1))); ++j)
            for (int i = std::max(0, int(std::floor(x0))); i < std::min(img.w, int(std::ceil(x1))); ++i) {
                double weight = std::max(0., std::min(x1, double(i + 1)) - std::max(x0, double(i))) *
                                std::max(0., std::min(y1, double(j + 1)) - std::max(y0, double(j)));
                const uint8_t *s = &img.rgba[(j * img.w + i) * 4];
                double a = s[3] / 255.;
                sum.r += weight * (s[0] * a + o.background.r * (1 - a));
                sum.g += weight * (s[1] * a + o.background.g * (1 - a));
                sum.b += weight * (s[2] * a + o.background.b * (1 - a));
                covered += weight;
            }
        return adjusted({(sum.r + (total - covered) * o.background.r) / total,
                         (sum.g + (total - covered) * o.background.g) / total,
                         (sum.b + (total - covered) * o.background.b) / total},
                        o);
    };
    std::vector<RGB> errors(size_t(p.w) * 3);
    std::unordered_map<uint32_t, int> cache;
    for (int y = 0; y < p.h; ++y) {
        int dir = (y & 1) ? -1 : 1;
        for (int col = 0; col < p.w; ++col) {
            int x = dir == 1 ? col : p.w - 1 - col, k = y * p.w + x;
            RGB src = sample(x, y), e = errors[(y % 3) * p.w + x];
            RGB c{clamp(src.r + e.r), clamp(src.g + e.g), clamp(src.b + e.b)};
            // 24-bit cache: no coarse quantization that loses near-identical colours.
            uint32_t key = (uint32_t(std::lround(c.r)) << 16) | (uint32_t(std::lround(c.g)) << 8) |
                           uint32_t(std::lround(c.b));
            c = {double(key >> 16), double((key >> 8) & 255), double(key & 255)};
            auto found = cache.find(key);
            int best = 0;
            if (found != cache.end())
                best = found->second;
            else {
                double score = 1e100;
                Lab l = lab(c);
                for (size_t i = 0; i < ids.size(); ++i) {
                    double d = o.metric ? deltaE(l, labs[i])
                                        : std::hypot(std::hypot(c.r - colors[i].r, c.g - colors[i].g),
                                                     c.b - colors[i].b);
                    if (d < score) {
                        score = d;
                        best = int(i);
                    }
                }
                cache.emplace(key, best);
            }
            RGB q = colors[best];
            p.blocks[k] = ids[best];
            ++p.counts[ids[best]];
            p.meanError += deltaE(lab(src), labs[best]);
            for (int ch = 0; ch < 3; ++ch) {
                p.preview[k * 4 + ch] = uint8_t(ch == 0 ? q.r : ch == 1 ? q.g : q.b);
                p.original[k * 4 + ch] = uint8_t(ch == 0 ? src.r : ch == 1 ? src.g : src.b);
            }
            p.preview[k * 4 + 3] = p.original[k * 4 + 3] = 255;
            RGB err{(c.r - q.r) * o.ditherStrength, (c.g - q.g) * o.ditherStrength,
                    (c.b - q.b) * o.ditherStrength};
            auto spread = [&](int dx, int dy, double w) {
                int xx = x + dir * dx, yy = y + dy;
                if (xx < 0 || xx >= p.w || yy >= p.h)
                    return;
                RGB &v = errors[(yy % 3) * p.w + xx];
                v.r += err.r * w;
                v.g += err.g * w;
                v.b += err.b * w;
            };
            if (o.dither == 1) {
                spread(1, 0, 7. / 16);
                spread(-1, 1, 3. / 16);
                spread(0, 1, 5. / 16);
                spread(1, 1, 1. / 16);
            }
            if (o.dither == 2) {
                spread(1, 0, .125);
                spread(2, 0, .125);
                spread(-1, 1, .125);
                spread(0, 1, .125);
                spread(1, 1, .125);
                spread(0, 2, .125);
            }
        }
        std::fill(errors.begin() + (y % 3) * p.w, errors.begin() + (y % 3 + 1) * p.w, RGB{});
    }
    p.meanError /= p.blocks.size();
    return p;
}
inline int mapIndex(int coordinate) { return int(std::floor((double(coordinate) + 64) / 128)); }
inline int mapOrigin(int coordinate) { return mapIndex(coordinate) * 128 - 64; }
// Blocks the coordinate lies east/south of the nearest map-grid corner, in [-64, 63]: 0 means aligned.
inline int cornerOffset(int coordinate) {
    int d = ((coordinate + 64) % 128 + 128) % 128;
    return d >= 64 ? d - 128 : d;
}
inline size_t serpentine(size_t cursor, int width) {
    size_t z = cursor / width, x = cursor % width;
    return z * width + ((z & 1) ? width - 1 - x : x);
}
// FNV-1a over the block grid: saved progress only applies to the same design.
inline uint32_t planHash(const std::vector<uint16_t> &blocks, int w, int h) {
    uint32_t hash = 2166136261u;
    auto mix = [&](uint32_t v) {
        for (int i = 0; i < 4; ++i) {
            hash ^= (v >> (i * 8)) & 0xff;
            hash *= 16777619u;
        }
    };
    mix(uint32_t(w));
    mix(uint32_t(h));
    for (uint16_t b : blocks)
        mix(b);
    return hash;
}
// Map colour of a palette block in the flat shade, as the converter shows it.
inline RGB mapShade(const Material &m) {
    return {std::floor(m.color.r * 220 / 255), std::floor(m.color.g * 220 / 255), std::floor(m.color.b * 220 / 255)};
}
// A plan rebuilt from saved blocks (no image needed): preview from the palette, counts recomputed. `original`
// starts as the preview and is replaced when the image is converted again.
inline Plan planFromBlocks(int w, int h, const std::vector<uint16_t> &blocks, double meanError = 0) {
    const auto &pal = palette();
    if (w <= 0 || h <= 0 || w > 512 || h > 512 || blocks.size() != size_t(w) * h)
        throw std::runtime_error("Diseno guardado invalido");
    Plan p;
    p.w = w;
    p.h = h;
    p.blocks = blocks;
    p.counts.assign(pal.size(), 0);
    p.preview.resize(size_t(w) * h * 4);
    for (size_t k = 0; k < blocks.size(); ++k) {
        if (blocks[k] >= pal.size())
            throw std::runtime_error("Bloque fuera de la paleta");
        ++p.counts[blocks[k]];
        RGB c = mapShade(pal[blocks[k]]);
        p.preview[k * 4] = uint8_t(c.r);
        p.preview[k * 4 + 1] = uint8_t(c.g);
        p.preview[k * 4 + 2] = uint8_t(c.b);
        p.preview[k * 4 + 3] = 255;
    }
    p.original = p.preview;
    p.meanError = meanError;
    return p;
}
inline std::string base64Encode(const uint8_t *data, size_t n) {
    static const char *abc = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";
    std::string out;
    out.reserve((n + 2) / 3 * 4);
    for (size_t i = 0; i < n; i += 3) {
        uint32_t v = uint32_t(data[i]) << 16;
        if (i + 1 < n)
            v |= uint32_t(data[i + 1]) << 8;
        if (i + 2 < n)
            v |= data[i + 2];
        out += abc[(v >> 18) & 63];
        out += abc[(v >> 12) & 63];
        out += i + 1 < n ? abc[(v >> 6) & 63] : '=';
        out += i + 2 < n ? abc[v & 63] : '=';
    }
    return out;
}
inline std::string base64Encode(const std::string &s) { return base64Encode((const uint8_t *)s.data(), s.size()); }
inline std::string base64Decode(const std::string &s) {
    auto value = [](char c) -> int {
        if (c >= 'A' && c <= 'Z')
            return c - 'A';
        if (c >= 'a' && c <= 'z')
            return c - 'a' + 26;
        if (c >= '0' && c <= '9')
            return c - '0' + 52;
        if (c == '+')
            return 62;
        if (c == '/')
            return 63;
        return -1;
    };
    std::string out;
    out.reserve(s.size() / 4 * 3);
    uint32_t acc = 0;
    int bits = 0;
    for (char c : s) {
        if (c == '=')
            break;
        if (c == '\n' || c == '\r' || c == ' ')
            continue;
        int v = value(c);
        if (v < 0)
            throw std::runtime_error("base64 invalido");
        acc = (acc << 6) | uint32_t(v);
        bits += 6;
        if (bits >= 8) {
            bits -= 8;
            out += char((acc >> bits) & 0xff);
        }
    }
    return out;
}
// One bit per cell, LSB first.
inline std::string packBits(const std::vector<uint8_t> &flags) {
    std::string out((flags.size() + 7) / 8, '\0');
    for (size_t i = 0; i < flags.size(); ++i)
        if (flags[i])
            out[i / 8] = char(uint8_t(out[i / 8]) | (1u << (i % 8)));
    return out;
}
inline std::vector<uint8_t> unpackBits(const std::string &bytes, size_t n) {
    if (bytes.size() != (n + 7) / 8)
        throw std::runtime_error("Progreso guardado de otro tamano");
    std::vector<uint8_t> flags(n);
    for (size_t i = 0; i < n; ++i)
        flags[i] = (uint8_t(bytes[i / 8]) >> (i % 8)) & 1;
    return flags;
}
} // namespace Mapart
