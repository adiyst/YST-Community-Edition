// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include "crosshair.hpp"
#include <vector>
static void draw_crosshair(ImDrawList *dl, ImVec2 c, const Crosshair &x, float k)
{
	const ImU32 col = IM_COL32((x.rgb >> 16) & 255, (x.rgb >> 8) & 255, x.rgb & 255, int(255 * x.opacity)), out = IM_COL32(0, 0, 0, int(220.0f * x.opacity));
	const float t = x.thick * k, s = x.size * k, g = x.gap * k, o = x.outline * k;
	const float a0 = std::floor(c.y - t * 0.5f), a1 = a0 + t; // horizontal arms
	const float b0 = std::floor(c.x - t * 0.5f), b1 = b0 + t; // vertical arms
	const float d = x.dot_size * k;
	for (int pass = 0; pass < 2; ++pass) {
		const bool outline = pass == 0;
		if (outline && o <= 0) continue;
		auto rect = [&](float x0, float y0, float x1, float y1) {
			if (outline) dl->AddRectFilled(ImVec2(x0 - o, y0 - o), ImVec2(x1 + o, y1 + o), out);
			else dl->AddRectFilled(ImVec2(x0, y0), ImVec2(x1, y1), col);
		};
		switch (x.style) {
		case CS_CROSS:
		case CS_T:
			rect(c.x + g, a0, c.x + g + s, a1);
			rect(c.x - g - s, a0, c.x - g, a1);
			rect(b0, c.y + g, b1, c.y + g + s);
			if (x.style == CS_CROSS) rect(b0, c.y - g - s, b1, c.y - g);
			break;
		case CS_CIRCLE:
			dl->AddCircle(c, s, outline ? out : col, 0, outline ? t + o * 2 : t);
			break;
		}
		if (x.dot || x.style == CS_DOT) {
			if (outline) dl->AddCircleFilled(c, d + o, out, 0);
			else dl->AddCircleFilled(c, d, col, 0);
		}
	}
}

struct CrossPreset { const char *name; Crosshair c; };
static std::vector<CrossPreset> cross_presets()
{
	auto make = [](int style, float size, float thick, float gap, uint32_t rgb, bool dot, float dot_size, float outline) {
		Crosshair c; c.style = style; c.size = size; c.thick = thick; c.gap = gap; c.rgb = rgb; c.dot = dot; c.dot_size = dot_size; c.outline = outline;
		return c;
	};
	return {
		{ "Classic", make(CS_CROSS, 8, 2, 4, 0x00FF66, false, 1, 1) },
		{ "Dot",     make(CS_DOT, 8, 2, 4, 0xFFFFFF, false, 2.5f, 1) },
		{ "Circle",  make(CS_CIRCLE, 10, 1.5f, 0, 0x00E5FF, true, 1, 1) },
		{ "T-shape", make(CS_T, 7, 2, 3, 0xFF3DF2, false, 1, 1) },
		{ "Tiny",    make(CS_CROSS, 4, 1, 2, 0xFFFFFF, true, 0.5f, 1) },
		{ "Bold",    make(CS_CROSS, 10, 3, 5, 0xFFE600, false, 1, 1) },
	};
}
