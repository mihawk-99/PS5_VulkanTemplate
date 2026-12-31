/*
 * PS5 Vulkan Template - illustrated borders for the title's themes.
 *
 * Copyright (C) 2026 Mihawk
 * SPDX-License-Identifier: GPL-3.0-or-later
 */

#include "visuals.hpp"

#include <cmath>
#include <string_view>

namespace ps5ui::maria {
namespace {

using hui::gfx::Color;
using hui::gfx::DrawList;

constexpr float turn = 6.2831853f;

void sparkle(DrawList &list, float x, float y, float r, Color color)
{
	// Four concave sides leave the picture visible through the middle.
	for (int corner = 0; corner < 4; corner++) {
		const float cx = corner < 2 ? x - r : x + r;
		const float cy = corner == 0 || corner == 3 ? y + r : y - r;
		list.arc(cx, cy, r + 0.65f, 1.3f, corner * turn / 4, turn / 4, color);
	}
	list.line(x + r, y - r - 2, x + r, y - r + 2, 1.2f, color);
	list.line(x + r - 2, y - r, x + r + 2, y - r, 1.2f, color);
}

void night_sky(DrawList &list, Color gold, float time)
{
	list.arc(761, 192, 30, 5, 1.56f, 4.31f, gold);
	list.arc(777, 167, 30, 5, 2.73f, 1.97f, gold);
	list.line(773, 162, 776, 178, 4, gold);
	list.line(767, 172, 782, 169, 4, gold);
	sparkle(list, 801, 162, 7, gold);
	for (int i = 0; i < 8; i++) {
		const float x = 657 + (i * 37) % 67;
		const float y = 167 + i * 49;
		const auto star = gold.with_alpha(0.6f + 0.3f * std::sin(time + i));
		if (i % 3 == 0) {
			sparkle(list, x, y, 6 + i * 0.4f, star);
		} else {
			list.circle(x + 190, y, 2 + i % 2, star);
		}
	}
}

void sun(DrawList &list, Color disk, Color ray, float time)
{
	list.circle(60, 611, 49, disk.with_alpha(0.25f));
	for (int i = 0; i < 32; i++) {
		const float angle = i * turn / 32 + time * 0.024f;
		const float dx = std::cos(angle), dy = std::sin(angle);
		const float length = i % 2 ? 86 : 110;
		list.line(60 + 60 * dx, 611 + 60 * dy, 60 + length * dx, 611 + length * dy,
			4, ray.with_alpha(0.16f));
	}
}

void garland(DrawList &list, float x, float time)
{
	constexpr uint32_t dyes[] = { 0xe94361, 0x00958c, 0xffa02b, 0xdb2682, 0x6953c5 };
	for (int i = 0; i < 9; i++) {
		const Color dye = Color::rgb(dyes[i % 5]);
		const float cx = x + 57 * i;
		const float top = 1 - 1.7f * (i - 4) * (i - 4);
		const float bottom = top + 34 + std::sin(time * 1.5f + i);
		list.line(cx - 29, top + (i - 4) * 1.7f, cx + 29, top - (i - 4) * 1.7f,
			2, Color::rgb(0x7f4457, 0.56f));
		list.rounded_rect({ cx - 23, top, 46, bottom - top }, 3, dye);
		for (int j = -2; j <= 2; j++) {
			list.circle(cx + j * 9, bottom, 4.5f, dye);
		}
		const Color paper = Color::rgb(0xfff8eb, 0.94f);
		list.circle(cx, top + 17, 4, paper);
		for (int j = 0; j < 6; j++) {
			const float angle = j * turn / 6;
			list.circle(cx + 10 * std::sin(angle), top + 17 + 10 * std::cos(angle), 2.6f, paper);
		}
	}
}

void leaf(DrawList &list, float x, float y, float dx, float dy, Color color)
{
	// Sample two quadratic curves along the vein from stem to tip.
	float points[32];
	for (int i = 0; i < 16; i++) {
		const float u = i <= 8 ? i / 8.0f : (16 - i) / 8.0f;
		const float v = u * (1 - u) * (i <= 8 ? 1.18f : -1.18f);
		points[i * 2] = x + u * dx - v * dy;
		points[i * 2 + 1] = y + u * dy + v * dx;
	}
	list.polygon(points, 16, color);
	if (std::abs(dx) > 24) {
		list.line(x, y, x + dx, y + dy, 3, Color::rgb(0xfffad7, 0.28f));
	}
}

void garden(DrawList &list, Color green, Color pink, float time)
{
	for (int side : { -1, 1 }) {
		const float edge = side < 0 ? 1920 : 0;
		for (int row = 0; row < 5; row++) {
			const float phase = row * 2.5f + time * 0.48f;
			const float cx = edge + side * (11 + 13 * std::sin(phase));
			const float cy = 143 + row * 192;
			const float base = edge - side * 27;
			leaf(list, base, cy + 84, cx - base + side * 37, -71, green.with_alpha(0.32f));
			if (row < 4) {
				leaf(list, base, cy + 78, cx - base + side * 51, 26, green.with_alpha(0.37f));
				leaf(list, base, cy + 170, cx - base + side * 46, -64, green.with_alpha(0.28f));
			}
			for (int i = 0; i < 6; i++) {
				const float angle = turn * i / 6 + 0.08f * std::cos(phase);
				list.circle(cx + 19 * std::cos(angle), cy + 19 * std::sin(angle), 12.5f, pink.with_alpha(0.53f));
			}
			list.circle(cx, cy, 9.5f, Color::rgb(0xffcb43));
		}
	}
}

} // namespace

void decor(DrawList &list, const Palette &theme, float time, bool home)
{
	const std::string_view id(theme.id);
	if (id == "obsidian") {
		return;
	}
	const auto &p = theme;
	if (id == "festival") {
		garland(list, 3, time);
		garland(list, 1460, time);
		for (int i = 0; i < 52; i++) {
			const Color dye = i % 3 ? p.primary : Color::rgb(0x008988);
			leaf(list, i * 37 + 10, 1086, i % 2 ? 15 : -15, -18, dye.with_alpha(0.76f));
		}
	} else if (id == "horchata") {
		if (home) {
			sun(list, p.secondary, p.primary, time);
		}
		for (int x = 0; x < 1920; x += 64) {
			const auto thread = p.primary.with_alpha(0.42f);
			list.line(x, 1067, x + 32, 1079, 4, thread);
			list.line(x + 32, 1079, x + 64, 1067, 4, thread);
		}
	} else if (id == "jardin") {
		garden(list, p.accent, p.primary, time);
	} else {
		const bool night = id == "noche";
		if (night && home) {
			night_sky(list, p.primary, time);
		}
		const Color glint = night ? p.primary : p.accent;
		for (int i = 0; i < 24; i++) {
			const float phase = time * 0.45f + i * 1.75f;
			const float inset = 39 + 22 * std::sin(phase);
			const float y = 136 + i * 33 + 9 * std::cos(phase);
			sparkle(list, i % 2 ? inset : 1920 - inset, y, 4 + i % 5,
				glint.with_alpha((night ? 0.68f : 0.34f) + 0.14f * std::cos(phase)));
		}
	}
	// Keep drifting highlights clear of the title, the action row and the shelf.
	if (home) {
		const bool petals = id == "jardin" || id == "festival" || id == "horchata" || id == "noche";
		for (int i = 0; i < 31; i++) {
			const float t = std::fmod(0.413f * i + time * (0.019f + 0.004f * (i % 4)), 1.0f);
			const float x = 711 + (i * 717) % 1160 + 22 * std::cos(time * 0.5f + i);
			const float y = 112 + 530 * t;
			const float opacity = std::sin(t * turn / 2);
			if (petals) {
				const float angle = time * 0.65f + i * 2.4f;
				leaf(list, x, y, 11 * std::cos(angle), 11 * std::sin(angle),
					Color::rgb(0xffc0d4, 0.64f * opacity));
			} else {
				list.circle(x, y, 5 + i % 3, p.secondary.with_alpha(0.10f * opacity));
				list.circle(x, y, 2 + i % 3, Color::rgb(0xffffff, 0.65f * opacity));
			}
		}
	}
}

} // namespace ps5ui::maria
