#include <cassert>
#include <iostream>
#include <numeric>
#include <set>
#include <chrono>
#include "automapart_core.h"
using namespace Mapart;
int main() {
    assert(std::abs(deltaE({50, 2.6772, -79.7751}, {50, 0, -82.7485}) - 2.0425) < .0001);
    assert(std::abs(deltaE({50, 3.1571, -77.2803}, {50, 0, -82.7485}) - 2.8615) < .0001);
    assert(deltaE({0, 0, 0}, {0, 0, 0}) == 0);
    assert(std::abs(lab({255, 255, 255}).l - 100) < .001);
    Options o;
    o.enabled.resize(palette().size());
    o.enabled[16] = 1;
    o.dither = 0;
    Image image{1, 1, {220, 220, 220, 255}};
    auto p = convert(image, o);
    assert(p.w == 128 && p.h == 128 && p.counts[16] == 16384 && p.meanError < 1e-8);
    for (auto id : p.blocks)
        assert(id == 16);
    image.rgba = {255, 0, 255, 0};
    o.background = {220, 220, 220};
    p = convert(image, o);
    assert(p.meanError < 1e-8);
    bool caught = false;
    o.enabled.assign(palette().size(), 0);
    try {
        convert(image, o);
    } catch (...) {
        caught = true;
    }
    assert(caught);
    o.enabled.assign(palette().size(), 1);
    o.background = {0, 0, 0};
    image = {2, 1, {255, 0, 0, 255, 0, 0, 255, 255}};
    o.fit = 0;
    p = convert(image, o);
    assert(p.original[0] == 0 && p.original[1] == 0 && p.original[2] == 0);
    o.fit = 1;
    p = convert(image, o);
    assert(p.original[0] == 255 && p.original[2] == 0 && p.original[127 * 4 + 2] == 255);
    o.fit = 2;
    p = convert(image, o);
    assert(p.original[0] == 255);
    image = {256, 256, {}};
    image.rgba.resize(256 * 256 * 4);
    for (int y = 0; y < 256; ++y)
        for (int x = 0; x < 256; ++x) {
            size_t k = (y * 256 + x) * 4;
            image.rgba[k] = x;
            image.rgba[k + 1] = y;
            image.rgba[k + 2] = (x + y) / 2;
            image.rgba[k + 3] = 255;
        }
    auto start = std::chrono::steady_clock::now();
    for (int d = 0; d < 3; ++d) {
        o.dither = d;
        p = convert(image, o);
        auto again = convert(image, o);
        assert(p.blocks == again.blocks);
        assert(p.preview == again.preview);
        assert(std::accumulate(p.counts.begin(), p.counts.end(), 0) == 128 * 128);
        for (auto id : p.blocks)
            assert(id < palette().size());
    }
    std::set<size_t> cells;
    for (size_t i = 0; i < 256; ++i)
        cells.insert(serpentine(i, 128));
    assert(cells.size() == 256 && serpentine(128, 128) == 255 && serpentine(255, 128) == 128);
    assert(mapOrigin(-65) == -192 && mapOrigin(-64) == -64 && mapOrigin(-1) == -64 && mapOrigin(63) == -64 &&
           mapOrigin(64) == 64);
    // Grid cell index and distance to the nearest corner (the grid indicator).
    assert(mapIndex(-65) == -1 && mapIndex(-64) == 0 && mapIndex(63) == 0 && mapIndex(64) == 1 && mapIndex(-192) == -1 &&
           mapIndex(-193) == -2);
    assert(cornerOffset(-64) == 0 && cornerOffset(64) == 0 && cornerOffset(-192) == 0 && cornerOffset(-60) == 4 &&
           cornerOffset(63) == -1 && cornerOffset(0) == -64 && cornerOffset(-65) == -1 && cornerOffset(-300) == 20);
    o.mapsX = 0;
    caught = false;
    try {
        convert(image, o);
    } catch (...) {
        caught = true;
    }
    assert(caught);
    std::cout << "AutoMapart: CIEDE2000, alpha, fit/crop/stretch, exact palette counts, deterministic "
                 "dithering, serpentine and negative map alignment OK ("
              << std::chrono::duration<double>(std::chrono::steady_clock::now() - start).count() << "s)\n";
}
