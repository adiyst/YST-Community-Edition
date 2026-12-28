// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include "crosshair.hpp"
#include <array>
namespace community {
struct Control { const char *key; const char *label; int low, high; };
constexpr Control controls[] = {
    {"Brightness", "Brightness", 50, 160}, {"NightLift", "Night lift", 0, 100},
    {"ShadowLift", "Shadows", 0, 100}, {"Saturation", "Saturation", 0, 160},
    {"Contrast", "Contrast", 60, 140}
};
using Look = std::array<int, std::size(controls)>;
constexpr Look neutral{100,0,0,100,100}, daylight{103,0,10,110,105}, dusk{100,45,25,95,98};
struct State {
    Look values = neutral;
    Crosshair cross;
    bool enabled = false, reticle = false, aim = false, fps = false, compare = false;
    bool active() const { return enabled && !compare && values != neutral; }
    void normalize() {
        for (size_t i=0; i<values.size(); ++i)
            values[i] = std::clamp(values[i], controls[i].low, controls[i].high);
        cross.clamp();
    }
};
}
