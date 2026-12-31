/*
 * PS5 Vulkan Template - the Mariachii design's drawing primitives.
 *
 * Copyright (C) 2026 Mihawk
 * SPDX-License-Identifier: GPL-3.0-or-later
 */
#pragma once
#include "ui/components/component.hpp"
#include "ui/glyphs.hpp"

#include <array>

namespace ps5ui::maria {

using hui::gfx::Color;
using hui::gfx::DrawList;
using hui::gfx::Rect;
using hui::ui::Button;
using hui::ui::Canvas;

struct Palette {
	const char *id, *name;
	bool dark;
	Color ink, muted, base, paper, soft, accent, button, primary, secondary;
};

extern const std::array<Palette, 7> palettes;
enum class Symbol { github, search, music, muted, settings, star, favorite, more, play, left, right, down, sort };
void logo(DrawList &list, float cx, float cy, float size, Color color);
void avatar(DrawList &list, float cx, float cy, float size, float time);
void symbol(DrawList &list, Symbol glyph, float cx, float cy, float size, Color color);
void credits(Canvas &canvas, const Palette &theme, float x, float y);
void decor(DrawList &list, const Palette &theme, float time, bool home);
void race(DrawList &list, float time);
void coast(DrawList &list, float time, Color accent);
void ring(DrawList &list, Rect bounds, float radius, const Palette &palette);
float hint(Canvas &canvas, const Palette &theme, Button button, const char *label, float right, float cy);
void shoulder(Canvas &canvas, const Palette &theme, const char *label, float cx, float cy, float width = 38);
void themePanel(Canvas &canvas, int focus, float age);

} // namespace ps5ui::maria
