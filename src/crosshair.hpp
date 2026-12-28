// SPDX-License-Identifier: GPL-3.0-only
#pragma once
// Crosshair settings and the share code players paste to each other. Pure (no ImGui/ReShade) so tests can check it.
#include <algorithm>
#include <charconv>
#include <string_view>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <optional>
#include <string>

enum CrossStyle { CS_CROSS, CS_T, CS_CIRCLE, CS_DOT, CS_COUNT };

struct Crosshair
{
	int style = CS_CROSS;
	float size = 8, thick = 2, gap = 4;  // pixels; for Circle, size is the radius
	float opacity = 1, outline = 1;      // outline in pixels, 0 = none
	uint32_t rgb = 0x00FF66;             // 0xRRGGBB
	bool dot = false;
	float dot_size = 2;
	float off_x = 0, off_y = 0;          // move away from the screen center, in pixels

	// Keeps every value in the range the menu offers. Share codes come from other players, so this always runs on them.
	void clamp()
	{
		if (!std::isfinite(size) || !std::isfinite(thick) || !std::isfinite(gap) ||
		    !std::isfinite(opacity) || !std::isfinite(outline) || !std::isfinite(dot_size) ||
		    !std::isfinite(off_x) || !std::isfinite(off_y)) { *this = Crosshair{}; return; }
		auto half = [](float v, float lo, float hi) { return std::clamp(std::round(v * 2.0f) / 2.0f, lo, hi); };
		style = std::clamp(style, 0, CS_COUNT - 1);
		size = std::clamp(std::round(size), 1.0f, 40.0f);
		thick = half(thick, 0.5f, 10.0f);
		gap = std::clamp(std::round(gap), 0.0f, 30.0f);
		opacity = std::clamp(opacity, 0.1f, 1.0f);
		outline = half(outline, 0.0f, 3.0f);
		rgb &= 0xFFFFFF;
		dot_size = half(dot_size, 0.5f, 6.0f);
		off_x = std::clamp(std::round(off_x), -100.0f, 100.0f);
		off_y = std::clamp(std::round(off_y), -100.0f, 100.0f);
	}
	bool operator==(const Crosshair &) const = default;
};

// Integers only, so the code reads the same whatever decimal separator the game's locale uses.
// YSTX1;style;size;thick*2;gap;opacity%;outline*2;RRGGBB;dot;dot_size*2;off_x;off_y
inline std::string encode_crosshair(Crosshair c)
{
	c.clamp();
	char buf[128];
	std::snprintf(buf, sizeof(buf), "YSTX1;%d;%d;%d;%d;%d;%d;%06X;%d;%d;%d;%d", c.style, int(c.size), int(c.thick * 2), int(c.gap),
	              int(std::lround(c.opacity * 100)), int(c.outline * 2), unsigned(c.rgb), c.dot ? 1 : 0, int(c.dot_size * 2), int(c.off_x), int(c.off_y));
	return buf;
}

inline std::optional<Crosshair> decode_crosshair(std::string_view code)
{
    if (code.size() > 127 || !code.starts_with("YSTX1;")) return {};
    code.remove_prefix(6);
    int v[11]{};
    for (int i = 0; i < 11; ++i) {
        auto sep = code.find(';');
        if ((i == 10) != (sep == code.npos)) return {};
        auto field = code.substr(0, sep);
        if (field.empty() || (i == 6 && (field.size() != 6 || field.front() == '-'))) return {};
        auto end = field.data() + field.size();
        auto parsed = std::from_chars(field.data(), end, v[i], i == 6 ? 16 : 10);
        if (parsed.ec != std::errc{} || parsed.ptr != end) return {};
        if (sep != code.npos) code.remove_prefix(sep + 1);
    }
    if (v[7] != 0 && v[7] != 1) return {};
    Crosshair c;
    c.style = v[0]; c.size = float(v[1]); c.thick = v[2] / 2.f; c.gap = float(v[3]);
    c.opacity = v[4] / 100.f; c.outline = v[5] / 2.f; c.rgb = unsigned(v[6]);
    c.dot = v[7] != 0; c.dot_size = v[8] / 2.f; c.off_x = float(v[9]); c.off_y = float(v[10]);
    c.clamp();
    return c;
}
