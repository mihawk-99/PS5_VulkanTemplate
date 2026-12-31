/*
 * PS5 Vulkan Template - Lumen Drift, the opening artwork in Mariachii.
 *
 * Copyright (C) 2026 Mihawk
 * SPDX-License-Identifier: GPL-3.0-or-later
 */

#include "visuals.hpp"

namespace ps5ui::maria {
namespace {

void skyline(DrawList &list, float time)
{
	const auto pink = Color::rgb(0xff438f), ice = Color::rgb(0x62faff), pearl = Color::rgb(0xfff6dc);
	list.gradient_rect({ 0, 0, 1920, 411 }, 0, Color::rgb(0x08072f), Color::rgb(0x872492));
	list.gradient_rect({ 0, 241, 1920, 170 }, 0, pink.with_alpha(0), Color::rgb(0xff896b));
	list.glow({ 1064, 141, 466, 465 }, 232, 310, pink.with_alpha(0.78f));
	for (int i = 0; i < 139; i++) {
		const float x = 516 + i * 379 % 1404, y = 36 + i * i * 37 % 290;
		const auto light = pearl.with_alpha(0.64f + 0.3f * std::sin(i + time * 1.6f));
		list.circle(x, y, 0.65f + (i % 4) * 0.4f, light);
		if (i % 19 == 1) {
			list.line(x - 7, y, x + 7, y, 1, light);
			list.line(x, y - 10, x, y + 10, 1, light);
		}
	}
	// A pair of fine orbits and a setting disc echo the mark on the square cover.
	for (float r : { 194, 217 }) list.ring(1297, 314, r, 1.6f, pearl.with_alpha(0.29f));
	list.gradient_rect({ 1133, 150, 328, 328 }, 164, Color::rgb(0xfff1aa), pink);
	for (int i = 0; i < 8; i++) {
		const float y = 295 + 15 * i;
		const float half = std::sqrt(164 * 164 - (y - 314) * (y - 314));
		list.line(1297 - half, y, 1297 + half, y, 1.5f + i, Color::rgb(0xd42e89));
	}
	for (int i = 0; i < 16; i++) {
		const float x = 713 + i * 277 % 1211, y = 225 + i * 67 % 143;
		list.line(x - 110, y, x + 34, y, 2 + i % 4, Color::rgb(0xffbdc7, 0.26f));
	}
	// Three planes of towers. Keep a low saddle under the sun.
	for (int layer = 0; layer < 3; layer++) {
		const int pitch = 20 + layer * 21;
		for (int i = 0; i * pitch < 1920; i++) {
			const float x = i * pitch - layer * 8, w = pitch - 2 - i * 5 % 9;
			const float edge = std::min(1.0f, std::abs(x - 1275) / 348.0f);
			const float h = 17 + (i * 37 + layer * 19) % 39 + edge * (47 + (i * 139 + 61 * layer) % 137) - layer * 7;
			const float y = 411 - h;
			const auto neon = i % 3 ? ice : pink;
			const auto body = layer == 2 ? Color::rgb(0x110c36) : layer ? Color::rgb(0x391659) : Color::rgb(0x982979);
			list.rounded_rect({ x + w * 0.19f, y - 13, w * 0.63f, 19 }, 0, body);
			list.gradient_rect({ x, y, w, h }, 0, body, mix(body, Color::rgb(0x541270), 0.42f));
			if (!layer) continue;
			list.line(x + 4, y + 3, x + 4, 408, 2.5f, neon.with_alpha(0.62f));
			if (i % 3 == 1) {
				list.line(x + w / 2, y - 11, x + w / 2, y - 50, 3, body);
				list.circle(x + w / 2, y - 50, 3, pearl);
				list.glow({ x + w / 2 - 4, y - 54, 8, 8 }, 4, 10, pink);
			}
			for (int floor = 0; floor * 11 + 12 < h; floor++) {
				const float line = y + 7 + 11 * floor;
				const auto window = (floor + i) % 5 ? neon : pearl;
				list.line(x + 11, line, x + w - 5, line, 2, window.with_alpha((floor + 2 * i) % 4 ? 0.27f : 0.79f));
			}
		}
	}
	list.glow({ 878, 405, 879, 9 }, 4, 32, pink);
}

void highway(DrawList &list, float time)
{
	const auto cyan = Color::rgb(0x27f3ff), pink = Color::rgb(0xff357b);
	list.gradient_rect({ 0, 410, 1920, 566 }, 0, Color::rgb(0x461269), Color::rgb(0x030b2b));
	list.gradient_rect({ 0, 410, 1920, 77 }, 0, pink.with_alpha(0.61f), pink.with_alpha(0));
	// d measures the distance below the vanishing point. Lane widths, rails
	// and the pitch of the cats' eyes grow together on the bend.
	const auto x = [](float d, float lane) { return 1300 + d * (lane - 2.7f + 5.4f * d / (d + 120)); };
	for (float side : { -1.0f, 1.0f }) {
		const auto light = side < 0 ? cyan : pink;
		for (int i = 1; i <= 19; i++) {
			const float a = (i - 1) * (i - 1) * 1.6f, b = i * i * 1.6f;
			for (float lane : { 1.8f, 4.5f, 5.3f, 6.2f, 9.0f }) {
				const float l = lane * side;
				const bool rail = lane == 5.3f;
				list.line(x(a, l), 410 + a, x(b, l), 410 + b, 1 + b * (rail ? 0.084f : 0.025f),
					light.with_alpha(rail ? 0.92f : 0.47f));
				if (rail) list.line(x(a, l), 410 + a, x(b, l), 410 + b, 1 + b * 0.02f, Color::rgb(0xffffff));
			}
		}
		for (int i = 0; i < 14; i++) {
			const float u = std::fmod(i + time * 3.3f, 14.0f);
			const float a = u * u * 2, b = a * 1.08f;
			list.line(x(a, side * 4), 410 + a, x(b, side * 4), 410 + b, 1 + a * 0.031f, Color::rgb(0xffe9c2));
		}
	}
}

void racer(DrawList &list, float time)
{
	const auto body = Color::rgb(0x0b0826), chrome = Color::rgb(0x8072fa), ice = Color::rgb(0x66f8ff);
	const auto brake = Color::rgb(0xff144d), coral = Color::rgb(0xff5c9e);
	const auto panel = [&list](Color fill, std::initializer_list<float> xy) {
		list.polygon(xy.begin(), (int)xy.size() / 2, fill);
	};
	list.push_transform(1, 0, 0, 1440 + 11 * std::sin(time * 0.8f), 464 + 2 * std::sin(time * 3));
	list.shadow({ -154, 57, 318, 26 }, 13, 29, ice);
	list.rounded_rect({ -152, 33, 304, 48 }, 10, body);
	panel(chrome, { -144, -15, -77, -72, -53, -77, 62, -77, 86, -71, 146, -14 });
	panel(body, { -122, -17, -69, -66, 72, -66, 125, -17 });
	panel(Color::rgb(0x512c87), { -97, -33, -64, -63, 63, -63, 20, -46 });
	list.line(-64, -76, 63, -76, 4, coral);
	for (float s : { -1.0f, 1.0f }) {
		panel(brake.with_alpha(0.48f), { 75 * s, 15, 138 * s, 15, 530 * s + 415, 427, 326 * s + 415, 427 });
		list.line(109 * s, 6, 374 * s + 237, 340, 6, coral);
		list.line(96 * s, -37, 148 * s, -44, 9, body);
		list.line(135 * s, -45, 158 * s, -45, 10, chrome);
		panel(body, { 95 * s, -26, 155 * s, -34, 170 * s, -8, 149 * s, 59, 85 * s, 65 });
		list.line(158 * s, -28, 169 * s, -8, 5, ice);
		list.line(85 * s, -18, 116 * s, -52, 8, body);
	}
	list.rounded_rect({ -146, -54, 292, 10 }, 2, body);
	list.line(-146, -54, 146, -54, 2, coral);
	panel(body, { -166, -10, -121, -25, 121, -25, 166, -10, 133, 60, -133, 60 });
	list.line(-140, -12, 140, -12, 3, chrome);
	for (float s : { -1.0f, 1.0f }) {
		list.glow({ 105 * s - 51, -2, 102, 15 }, 7, 24, brake);
		list.line(146 * s, 0, 55 * s, 6, 14, brake);
		list.line(146 * s, 0, 55 * s, 6, 5, Color::rgb(0xfff0c3));
		list.line(146 * s, 0, 132 * s, 20, 6, coral);
		list.line(132 * s, 46, 83 * s, 51, 4, ice);
		for (int i = 0; i < 5; i++) list.line((54 + i * 15) * s, 25, (63 + i * 15) * s, 33, 4, chrome);
	}
	list.line(-47, 6, 47, 6, 3, coral);
	list.rounded_rect({ -28, 24, 56, 16 }, 3, chrome);
	list.line(-110, 66, 110, 66, 5, ice);
	list.pop_transform();
}

} // namespace

void race(DrawList &list, float time)
{
	list.push_clip({ 0, 0, 1920, 976 });
	skyline(list, time);
	highway(list, time);
	racer(list, time);
	list.pop_clip();
}

} // namespace ps5ui::maria
