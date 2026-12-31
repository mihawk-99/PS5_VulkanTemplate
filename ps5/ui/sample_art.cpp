/*
 * PS5 Vulkan Template - illustrations for the Samples menu.
 *
 * Copyright (C) 2026 Mihawk
 * SPDX-License-Identifier: GPL-3.0-or-later
 */

#include "shell.hpp"

#include <cmath>
#include <initializer_list>
#include <string_view>

namespace ps5ui {
namespace {

using hui::gfx::Color;
using hui::gfx::DrawList;
using hui::gfx::mix;

void face(DrawList &list, Color colour, std::initializer_list<float> xy)
{
	list.polygon(xy.begin(), (int)xy.size() / 2, colour);
}

void stars(DrawList &list)
{
	for (int i = 0; i < 78; i++) {
		const float x = 25 + (i * 619) % 910;
		const float y = 22 + (i * i * 73 + i * 11) % 436;
		const Color white = Color::rgb(0xfff8dc, 0.35f + (i % 6) * 0.1f);
		list.circle(x, y, 1.2f + (i % 4) * 0.5f, white);
		if (i % 9 == 3) {
			list.line(x, y - 9, x, y + 9, 2, white);
			list.line(x - 6, y, x + 6, y, 2, white);
		}
	}
}

void valley(DrawList &list, Color sky, Color horizon)
{
	list.gradient_rect({ 0, 0, 960, 480 }, 0, sky, horizon);
	stars(list);
	list.glow({ 644, 155, 152, 152 }, 76, 96, Color::rgb(0xffbf86, 0.6f));
	list.gradient_rect({ 644, 155, 152, 152 }, 76, Color::rgb(0xfff7cd), Color::rgb(0xff9959));
	for (int i = 0; i < 9; i++) {
		const float x = (i * 217) % 960;
		const float y = 110 + (i * 59) % 160;
		list.line(x - 84, y, x + 68, y, 6, Color::rgb(0xffded6, 0.32f));
		list.line(x - 40, y - 15, x + 112, y - 15, 3, Color::rgb(0xffded6, 0.32f));
	}
	face(list, mix(sky, horizon, 0.56f), { 0, 192, 104, 255, 167, 222, 390, 340, 583, 234, 680, 278,
		818, 218, 960, 282, 960, 480, 0, 480 });
	face(list, mix(sky, horizon, 0.27f), { 0, 310, 184, 248, 416, 348, 670, 300, 710, 320, 960, 251, 960, 480, 0, 480 });
	face(list, sky, { 0, 280, 370, 412, 666, 368, 960, 324, 960, 480, 0, 480 });
	const Color pine = Color::rgb(0x101e38);
	for (int i = 0; i < 32; i++) {
		const float x = 31.0f * i;
		const float h = 44 + std::abs(x - 480) * 0.26f + (i * 67) % 83;
		list.triangle({ x - h * 0.25f, 480 - h, h * 0.5f, h }, pine);
		list.triangle({ x - h * 0.18f, 480 - h * 1.16f, h * 0.36f, h * 0.7f }, pine);
	}
}

void lantern(DrawList &list)
{
	const Color iron = Color::rgb(0x14233e), steel = Color::rgb(0x345177);
	const Color brass = Color::rgb(0xf8ab60), light = Color::rgb(0xfffbd0);
	list.glow({ 351, 130, 258, 258 }, 129, 136, Color::rgb(0xff9b40, 0.62f));
	list.line(480, -10, 480, 51, 9, iron);
	list.ring(480, 70, 27, 8, iron);
	list.arc(480, 70, 25, 2, 0.3f, 1.8f, brass);
	list.rounded_rect({ 434, 91, 92, 46 }, 13, iron);
	for (int i = 0; i < 5; i++) {
		list.rounded_rect({ 448 + i * 14.0f, 99, 8, 16 }, 4, brass);
	}
	for (float side : { -1.0f, 1.0f }) {
		const float x = 480 + side * 111;
		list.rounded_rect({ x - 21, 191, 42, 175 }, 21, iron);
		list.rounded_rect({ x - 8, 211, 16, 132 }, 8, brass);
		list.line(x - 14, 220, x - 14, 330, 3, steel);
	}
	list.rounded_rect({ 390, 159, 180, 212 }, 62, iron);
	list.gradient_rect({ 399, 168, 162, 191 }, 52, Color::rgb(0xed5a41), Color::rgb(0xffdf62));
	list.glow({ 445, 236, 70, 90 }, 35, 46, light);
	face(list, light, { 480, 327, 446, 309, 443, 283, 458, 245, 465, 271, 490, 212,
		514, 276, 509, 308 });
	list.circle(477, 295, 32, light);
	list.line(414, 224, 414, 274, 7, light.with_alpha(0.8f));
	list.circle(414, 293, 4, light);
	list.line(547, 237, 547, 286, 5, brass);
	list.rounded_rect({ 449, 321, 62, 19 }, 9, iron);
	list.rounded_rect({ 430, 332, 100, 26 }, 10, steel);
	face(list, steel, { 359, 175, 428, 126, 532, 126, 601, 175 });
	face(list, iron, { 434, 175, 469, 126, 532, 126, 601, 175 });
	list.rounded_rect({ 419, 119, 122, 15 }, 8, iron);
	list.rounded_rect({ 350, 168, 260, 22 }, 11, iron);
	list.line(366, 186, 589, 186, 4, brass);
	list.rounded_rect({ 375, 347, 210, 48 }, 20, iron);
	list.line(396, 356, 564, 356, 4, brass);
	list.rounded_rect({ 365, 386, 230, 21 }, 10, iron);
	list.line(387, 391, 523, 391, 4, steel);
	for (float x : { 396, 564 }) {
		list.circle(x, 373, 6, brass);
	}
}

void orb(DrawList &list, float x, float y, float r, Color colour)
{
	const Color white = Color::rgb(0xffffff), dark = Color::rgb(0x131539);
	list.glow({ x - r, y - r, 2 * r, 2 * r }, r, r * 0.45f, colour.with_alpha(0.42f));
	list.gradient_rect({ x - r, y - r, 2 * r, 2 * r }, r, mix(colour, white, 0.3f), mix(colour, dark, 0.77f));
	list.arc(x, y, r * 0.94f, r * 0.045f, 1.4f, 1.7f, colour);
	list.arc(x, y, r * 0.8f, r * 0.09f, 5.1f, 0.72f, white.with_alpha(0.62f));
}

// The same three faces at different heights make tiles, blocks and columns.
void block(DrawList &list, float x, float y, float w, float height, Color colour)
{
	const float d = w * 0.5f;
	face(list, mix(colour, Color::rgb(0xffffff), 0.37f), { x, y - d, x + w, y, x, y + d, x - w, y });
	face(list, colour, { x - w, y, x, y + d, x, y + d + height, x - w, y + height });
	face(list, mix(colour, Color::rgb(0x181847), 0.52f), { x, y + d, x + w, y, x + w, y + height, x, y + d + height });
}

void geometry(DrawList &list, std::string_view id)
{
	const Color coral = Color::rgb(0xff6c69), cyan = Color::rgb(0x40dfc9), gold = Color::rgb(0xffbb45);
	if (id == "texturemipmapgen") {
		for (int i = 0; i < 4; i++) {
			block(list, 480, 326 - i * 84.0f, 224 - i * 55.0f, 19, mix(cyan, coral, i / 3.0f));
		}
	} else if (id == "descriptorindexing" || id == "indirectdraw") {
		const bool forest = id == "indirectdraw";
		const Color tiles[] = { cyan, coral, gold, Color::rgb(0x8582ff) };
		for (int i = 0; i < 16; i++) {
			const float x = 480 + 77.0f * (i % 4 - i / 4);
			const float y = 236 + 38.5f * (i % 4 + i / 4 - 3);
			const float h = 18 + (i * 31) % 51;
			block(list, x, y, 71, h, forest ? cyan : tiles[(i * 3 + i / 4) % 4]);
			if (forest) {
				list.triangle({ x - 25, y - 42 - h, 50, 42 + h }, i % 3 ? Color::rgb(0x165372) : gold);
			}
		}
	} else if (id == "meshshader") {
		const Color colours[] = { cyan, gold, coral };
		for (int row = 0; row < 4; row++) {
			for (int col = 0; col <= row; col++) {
				const float x = 480 + (col - row * 0.5f) * 111;
				const float y = 54 + row * 92.0f;
				list.triangle({ x - 51, y, 102, 86 }, colours[(col + row) % 3]);
				if (col != row) {
					list.triangle({ x + 5, y + 6, 101, 86 }, cyan, 3, 3.1415927f);
				}
			}
		}
	} else {
		const bool rays = id == "rayquery";
		block(list, 480, 281, 302, 27, cyan);
		face(list, Color::rgb(0x205781), { 380, 284, 463, 237, 659, 250, 572, 305 });
		if (rays) {
			list.line(204, 87, 401, 159, 5, gold);
			list.line(401, 159, 683, 60, 5, gold);
			list.line(536, 111, 685, 301, 4, gold);
		}
		block(list, 419, 157, 101, 111, coral);
		orb(list, 576, 249, 72, gold);
		orb(list, 209, 89, 33, rays ? gold : coral);
	}
}

} // namespace

// Draw once into a 960 x 480 canvas. The generic block scene also covers a
// new program before it has an illustration of its own.
void sample_art(hui::gfx::DrawList &list, std::string_view id)
{
	const Color ink = Color::rgb(0x131e44), cyan = Color::rgb(0x53f4dd);
	const Color peach = Color::rgb(0xffb363), pink = Color::rgb(0xfb5a8c);
	if (id == "starter" || id == "multisampling" || id == "dynamicrendering" || id == "uioverlay") {
		const bool cold = id == "dynamicrendering" || id == "multisampling";
		valley(list, cold ? Color::rgb(0x07315c) : Color::rgb(0x392f6e), cold ? cyan : Color::rgb(0xff8d6e));
		if (id == "multisampling") {
			for (int i = 0; i < 4; i++) {
				list.push_transform(0.63f, 480, 0, (i - 1.5f) * 205, 0);
				lantern(list);
				list.pop_transform();
			}
		} else {
			lantern(list);
		}
		if (id == "uioverlay") {
			list.rounded_rect({ 45, 382, 291, 57 }, 18, ink);
			for (int i = 0; i < 7; i++) {
				list.rounded_rect({ 67 + i * 36.0f, 402, 31, 17 }, 5, i < 5 ? cyan : Color::rgb(0x315382));
			}
		}
		return;
	}

	list.gradient_rect({ 0, 0, 960, 480 }, 0, ink, Color::rgb(0x594492));
	list.glow({ 184, 154, 592, 420 }, 210, 230, Color::rgb(0x008ed9, 0.46f));
	stars(list);
	if (id == "bloom") {
		face(list, cyan.with_alpha(0.22f), { 383, 244, 577, 244, 711, 480, 249, 480 });
		orb(list, 480, 224, 134, pink);
		list.glow({ 227, 204, 506, 77 }, 39, 89, cyan);
		list.gradient_rect({ 227, 204, 506, 77 }, 39, cyan, Color::rgb(0x2264ab));
		for (int i = -4; i <= 4; i++) {
			list.circle(480 + i * 52.0f, 242, 12, Color::rgb(0xffffb6));
		}
		list.line(279, 281, 681, 281, 8, cyan);
	} else if (id == "computeparticles" || id == "instancing") {
		const bool planet = id == "instancing";
		orb(list, 480, 240, planet ? 148 : 33, peach);
		for (int i = 0; i < 420; i++) {
			const float r = planet ? 197 + (i * 17) % 208 : 41 + i * 0.88f;
			const float a = planet ? i * 2.4f : i * 0.023f + (i % 3) * 2.0944f;
			const float x = r * std::cos(a);
			const float y = r * std::sin(a) * (planet ? 0.23f : 0.5f);
			if (planet && y < 0 && x * x + y * y < 153 * 153) {
				continue;
			}
			list.circle(480 + x, 240 + y - 0.22f * x, 1.5f + (i * 53) % 7, i % 3 ? cyan : pink);
		}
	} else if (id == "gltfloading") {
		orb(list, 480, 237, 167, peach);
		list.rounded_rect({ 282, 183, 396, 115 }, 41, cyan);
		list.rounded_rect({ 315, 145, 330, 195 }, 90, ink);
		list.gradient_rect({ 330, 160, 300, 165 }, 79, Color::rgb(0x13609e), ink);
		list.arc(408, 241, 65, 11, 4.95f, 1.22f, cyan);
		list.line(413, 181, 493, 181, 11, cyan);
		for (float x : { 438, 480, 522 }) {
			list.rounded_rect({ x - 13, 354, 26, 11 }, 6, ink);
		}
	} else if (id == "pbrtexture" || id == "deferred") {
		const bool lights = id == "deferred";
		orb(list, 480, 219, 151, lights ? Color::rgb(0x55469b) : peach);
		for (int i = 0; i < (lights ? 7 : 2); i++) {
			const float a = lights ? 0.7854f * (i - 3) : 1.18f * (i ? 1 : -1);
			orb(list, 480 + 262 * std::sin(a), 240 + 137 * std::cos(a), lights ? 41 : 79, i % 2 ? pink : cyan);
		}
	} else if (id == "imgui") {
		orb(list, 326, 246, 158, pink);
		list.bordered_rect({ 366, 98, 377, 284 }, 30, ink.with_alpha(0.9f), 3, cyan);
		for (int i = 0; i < 3; i++) {
			const float y = 161 + 79.0f * i;
			const float x = 512 + (i * 121) % 192;
			list.line(414, y, 695, y, 14, Color::rgb(0x394574));
			list.line(414, y, x, y, 14, i == 1 ? peach : cyan);
			list.circle(x, y, 19, Color::rgb(0xffffff));
		}
	} else {
		geometry(list, id);
	}
}

} // namespace ps5ui
