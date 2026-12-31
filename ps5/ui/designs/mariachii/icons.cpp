/*
 * PS5 Vulkan Template - the title's mark, profile and navigation glyphs.
 *
 * Copyright (C) 2026 Mihawk
 * SPDX-License-Identifier: GPL-3.0-or-later
 */
#include "visuals.hpp"

#include <cmath>

namespace ps5ui::maria {

using hui::gfx::Color;
using hui::gfx::DrawList;

namespace {

void shape(DrawList &list, Color ink, std::initializer_list<float> points)
{
	list.polygon(points.begin(), (int)points.size() / 2, ink);
}

} // namespace

void logo(DrawList &list, float cx, float cy, float size, Color color)
{
	// A white tint requests the full-colour mark. In the small palette
	// previews the same silhouette takes its ink from the theme.
	const bool full = color.r == 1 && color.g == 1 && color.b == 1;
	const Color gold = full ? Color::rgb(0xffd44e) : color;
	const Color red = full ? Color::rgb(0xff3d57) : color;
	const Color orange = full ? Color::rgb(0xff783b) : color;
	const Color plum = full ? Color::rgb(0x480d3d) : color;
	list.push_transform(size / 100, 0, 0, cx, cy);
	list.push_opacity(full ? color.a : 1);
	list.line(5, 30, 12, 37, 4, red);
	list.line(11, 28, 5, 39, 4, orange);
	list.circle(6, 12, 21, gold);
	list.circle(6, 12, 17, plum);

	// The turned-up brim hides the bottom of the crown.
	list.rotated_rect({ -23, -38, 39, 57 }, 19, -0.24f, orange);
	shape(list, red, { -23, 3, -22, -17, 11, -26, 24, -9, 22, 0 });
	list.rotated_rect({ -48, -9, 96, 17 }, 8, -0.245f, plum);
	shape(list, red, { -50, 7, -44, 10, -30, 10, 30, -10, 49, -15, 46, -3, 38, 7, 22, 17,
		-1, 23, -23, 25, -37, 22, -45, 17 });
	shape(list, orange, { 2, -2, 31, -11, 49, -15, 46, -3, 38, 7, 22, 17, 10, 20 });
	if (full) {
		list.arc(-6, -19, 14, 3, 4.85f, 0.9f, gold);
		// The V on the crown and the braid follow the same slope.
		shape(list, plum, { -22, -12, 16, -22, 20, -16, -23, -5 });
		list.line(-14, -18, -4, -10, 4, gold);
		list.line(-4, -10, 3, -24, 4, gold);
		list.line(-47, 9, -41, 11, 3, gold);
		list.line(-41, 11, -29, 10, 3, gold);
		list.line(-29, 10, 32, -10, 3, gold);
		list.line(32, -10, 48, -14, 3, gold);
		for (int i = 0; i < 5; i++) {
			const float x = -39.0f + i * 16;
			const float y = 9.0f - 0.26f * x - 0.0036f * x * x;
			list.line(x, y, x + 9, y + 4, 3, Color::rgb(0xffffef));
			list.line(x + 9, y + 4, x + 16, y - 4, 3, Color::rgb(0xffffef));
		}
	}
	list.pop_opacity();
	list.pop_transform();
}

void avatar(DrawList &list, float cx, float cy, float size, float time)
{
	const Color white = Color::rgb(0xffffff);
	const Color cream = Color::rgb(0xfff4de);
	const Color dark = Color::rgb(0x3f1b24);
	const Color ginger = Color::rgb(0xf36c20);
	list.push_transform(size / 100, 0, 0, cx, cy);
	list.shadow({ -50, -44, 100, 100 }, 50, 14, Color::rgb(0x061d38, 0.35f));
	list.gradient_rect({ -46, -46, 92, 92 }, 46, Color::rgb(0x70f3df), Color::rgb(0x009999));
	list.arc(0, 0, 47, 24, 2.43f, 1.42f, Color::rgb(0xd62d42), false);
	list.line(-20, 34, 3, 43, 2, Color::rgb(0xff8772));
	list.line(3, 43, 21, 32, 2, Color::rgb(0xff8772));
	for (float side : { -1.0f, 1.0f }) {
		shape(list, dark, { 6 * side, -22, 20 * side, -36, 25 * side, -38, 29 * side, -34,
			34 * side, -18, 33 * side, 0 });
		shape(list, ginger, { 5 * side, -20, 26 * side, -35, 31 * side, -17, 32 * side, 0 });
		shape(list, Color::rgb(0xffc39c), { 10 * side, -15, 24 * side, -32, 29 * side, -12, 26 * side, -4 });
		shape(list, ginger, { 29 * side, -10, 41 * side, 4, 36 * side, 3, 44 * side, 14,
			26 * side, 22, 0, 22 });
	}
	list.gradient_rect({ -36, -28, 72, 62 }, 31, Color::rgb(0xffac43), ginger);
	list.circle(0, 18, 17, cream);
	for (float side : { -1.0f, 1.0f }) {
		shape(list, cream, { 0, 20, 15 * side, 12, 30 * side, 13, 44 * side, 9, 36 * side, 22,
			24 * side, 30, 0, 35 });
		list.circle(side * 20, 18, 13, cream);
		list.circle(side * 26, 16, 5, Color::rgb(0xff9070, 0.56f));
		list.line(side * 12, -4, side * 17, -6, 3, Color::rgb(0xffd381));
		// One quick blink, independent of the presentation rate.
		const float eye = side * 16;
		const float open = std::min(1.0f, std::fabs(std::fmod(time, 4.3f) - 3.6f) * 10);
		list.line(eye - 5, 6, eye + 5, 6, 2.5f, dark);
		list.push_opacity(open);
		list.circle(eye, 6, 6.5f, dark);
		list.arc(eye, 6, 5, 1.5f, 2.15f, 2.2f, Color::rgb(0xa84b29));
		list.circle(eye - 2, 4, 2, white);
		list.circle(eye + 2, 7, 1, white);
		list.pop_opacity();
	}
	list.rounded_rect({ -5, 15, 10, 10 }, 5, Color::rgb(0xed5960));
	list.circle(0, 11, 8, cream);
	for (float side : { -1.0f, 1.0f }) {
		list.arc(5 * side, 13, 6, 1.8f, 1.9f, 2.48f, dark);
	}
	list.line(-2, 11, 2, 11, 5, dark);
	list.circle(0, 13, 2.5f, dark);
	list.ring(0, 0, 50, 4.5f, white);
	list.pop_transform();
}

void symbol(DrawList &list, Symbol glyph, float cx, float cy, float size, Color color)
{
	// Common 24-unit grid. Open outlines leave the underlying gradient visible.
	list.push_transform(size / 24, 0, 0, cx, cy);
	switch (glyph) {
	case Symbol::github:
		shape(list, color, { -3, 11.5f, -6, 10.4f, -8.5f, 8.5f, -10.4f, 6, -11.6f, 3, -12, 0, -11.6f, -3,
			-10.4f, -6, -8.5f, -8.5f, -6, -10.4f, -3, -11.6f, 0, -12, 3, -11.6f, 6, -10.4f, 8.5f, -8.5f,
			10.4f, -6, 11.6f, -3, 12, 0, 11.6f, 3, 10.4f, 6, 8.5f, 8.5f, 6, 10.4f, 3, 11.5f,
			3, 7, 2, 5, 5, 4, 6.5f, 2, 7, -1, 5.7f, -4, 5.7f, -7, 2.5f, -5.5f, 0, -5.8f, -2.5f, -5.5f,
			-5.7f, -7, -5.7f, -4, -7, -1, -6.5f, 2, -5, 4, -2, 5, -3, 6.5f, -5, 6.5f, -7, 4.5f,
			-9, 4, -7.5f, 5.5f, -6, 8, -3, 8 });
		break;
	case Symbol::search:
		list.ring(-2, -2, 9.5f, 2, color);
		list.line(4, 4, 10, 10, 2, color);
		break;
	case Symbol::music:
	case Symbol::muted:
		list.ring(-7, 7, 4, 2, color);
		list.ring(6, 5, 4, 2, color);
		list.line(-4, 7, -4, -8, 2, color);
		list.line(-4, -8, 9, -10, 2, color);
		list.line(-4, -3, 9, -5, 2, color);
		list.line(9, -10, 9, 5, 2, color);
		if (glyph == Symbol::muted) {
			list.line(-10, -10, 10, 10, 2.5f, color);
		}
		break;
	case Symbol::settings:
		list.ring(0, 0, 4.3f, 2, color);
		for (int i = 0; i < 6; i++) {
			const float turn = i * 1.047198f;
			const float angles[] = { -0.52f, -0.29f, -0.17f, 0.17f, 0.29f, 0.52f };
			const float radii[] = { 8.6f, 9, 11, 11, 9, 8.6f };
			for (int j = 0; j < 5; j++) {
				const float a = turn + angles[j];
				const float b = turn + angles[j + 1];
				list.line(radii[j] * std::sin(a), radii[j] * std::cos(a),
					radii[j + 1] * std::sin(b), radii[j + 1] * std::cos(b), 1.9f, color);
			}
		}
		break;
	case Symbol::star:
	case Symbol::favorite:
		list.star(0, 0, 12, color, glyph == Symbol::star ? 1.8f : 0);
		break;
	case Symbol::more:
		for (float x : { -9, 0, 9 }) {
			list.circle(x, 0, 2.5f, color);
		}
		break;
	case Symbol::play:
		shape(list, color, { -8, -11, 9, 0, -8, 11 });
		break;
	case Symbol::left:
	case Symbol::right: {
		const float tip = glyph == Symbol::left ? -4.5f : 4.5f;
		list.line(-tip, -9, tip, 0, 2.5f, color);
		list.line(-tip, 9, tip, 0, 2.5f, color);
		break;
	}
	case Symbol::down:
		list.line(-9, -4, 0, 5, 2.5f, color);
		list.line(9, -4, 0, 5, 2.5f, color);
		break;
	case Symbol::sort:
		list.line(-10, -6, 10, -6, 2, color);
		list.line(-6, 0, 6, 0, 2, color);
		list.line(-2, 6, 2, 6, 2, color);
		break;
	}
	list.pop_transform();
}

void credits(hui::ui::Canvas &canvas, const Palette &theme, float x, float y)
{
	auto &list = canvas.list;
	const Color ink = theme.ink;
	symbol(list, Symbol::github, x + 16, y, 32, ink);
	x += 46;
	x += hui::ui::text(list, canvas.fonts.semibold, "github.com/mihawk-99", x, y + 8, 21, ink);
	list.line(x + 28, y - 16, x + 28, y + 16, 1.5f, ink.with_alpha(0.22f));
	list.push_transform(1, 0, 0, x + 68, y);
	shape(list, ink, { -15, -14, -5, -14, 15, 14, 10, 11, -6, -11, -10, -11 });
	shape(list, ink, { 15, 14, 5, 14, -15, -14, -10, -11, 6, 11, 10, 11 });
	shape(list, ink, { -15, 14, -3, 0, -1, 3, -10, 14 });
	shape(list, ink, { 15, -14, 3, 0, 1, -3, 10, -14 });
	list.pop_transform();
	hui::ui::text(list, canvas.fonts.semibold, "@Mihawk9_9", x + 94, y + 8, 21, ink);
}

} // namespace ps5ui::maria
