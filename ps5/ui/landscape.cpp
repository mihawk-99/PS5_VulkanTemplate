/*
 * PS5 Vulkan Template - a volcanic lake, drawn in the current theme.
 *
 * Copyright (C) 2026 Mihawk
 * SPDX-License-Identifier: GPL-3.0-or-later
 */
#include "shell.hpp"

#include <cmath>

namespace ps5ui {

using hui::gfx::Color;
using hui::gfx::DrawList;
using hui::gfx::Rect;

namespace {

void pine(DrawList &list, float x, float y, float h, Color color)
{
	for (int i = 0; i < 4; i++) {
		const float w = h * (0.16f + 0.059f * i);
		list.triangle({ x - w / 2, y - h + h * 0.19f * i, w, h * 0.44f }, color);
	}
}

// The six title palettes each change the scene as well as the controls.
void drift(DrawList &list, bool flowers, float time)
{
	const Color leaf = Color::rgb(flowers ? 0xff80ad : 0x42ba78);
	for (int i = 0; i < 27; i++) {
		const float t = std::fmod(i * 0.371f + time * 0.055f, 1.0f);
		const float x = 250 + (i * 107 % 910) + 48 * std::sin(t * 9 + i);
		const float y = t * 620;
		const float r = 5.0f + i % 6;
		const float angle = 5 * t + i;
		const auto tint = mix(leaf, Color::rgb(0xfff3cb), (i % 5) * 0.17f);
		list.rotated_rect({ x - r, y - r * 0.5f, r * 2, r }, r * 0.5f, angle,
			tint.with_alpha(0.92f * std::sin(3.14159f * t)));
	}
}

} // namespace

void landscape(DrawList &list, Rect bounds, const hui::ui::Theme &theme, float time)
{
	// Centre-crop the same 1200 x 660 scene for the home screen and smaller previews.
	const float scale = std::max(bounds.w / 1200, bounds.h / 660);
	list.push_clip(bounds);
	list.push_transform(scale, 0, 0, bounds.cx() - 600 * scale, bounds.cy() - 330 * scale);
	const auto shape = [&list](Color color, std::initializer_list<float> points) {
		list.polygon(points.begin(), (int)points.size() / 2, color);
	};
	const std::string_view id = theme.id;
	const bool night = id == "orchid" || id == "lagoon";
	const Color warm = night ? theme.primary : mix(Color::rgb(0xff794b), theme.accent, 0.38f);
	const Color sky = mix(theme.page, theme.primary, theme.dark ? 0.35f : 0.5f);
	const Color haze = night ? mix(theme.page, warm, 0.56f) : mix(Color::rgb(0xffb967), warm, 0.52f);
	const Color ridge = mix(Color::rgb(0x263363), theme.primary, theme.dark ? 0.25f : 0.61f);
	const Color near = mix(Color::rgb(0x0b1430), theme.dark ? theme.page : theme.text, 0.65f);
	const Color ice = Color::rgb(0xfff5da);
	list.gradient_rect({ 0, 0, 1200, 205 }, 0, theme.page, sky);
	list.gradient_rect({ 0, 204, 1200, 230 }, 0, sky, haze);
	list.glow({ 682, 131, 294, 294 }, 147, 170, haze.with_alpha(0.52f));
	list.gradient_rect({ 682, 131, 294, 294 }, 147, ice, night ? theme.primary : Color::rgb(0xffbc5a));
	if (night) {
		list.circle(781, 248, 130, mix(sky, haze, 0.33f));
	} else if (id == "dune") {
		for (int i = 0; i < 40; i++) {
			const float a = i * 0.15708f + time * 0.014f;
			const float end = i % 2 ? 210 : 236;
			list.line(829 + 177 * std::cos(a), 278 + 177 * std::sin(a),
				829 + end * std::cos(a), 278 + end * std::sin(a), 4, ice.with_alpha(0.52f));
		}
	}
	list.ring(829, 278, 166, 1.5f, ice.with_alpha(0.38f));
	list.ring(829, 278, 190, 1.0f, ice.with_alpha(0.21f));

	for (int i = 0; i < 45; i++) {
		const float x = (i * 307) % 1191, y = (i * 53) % 192;
		const float r = 0.9f + 0.5f * (i % 4);
		const float pulse = 0.5f + 0.35f * std::sin(time * 1.3f + i);
		if (id == "orchid" && i % 4 == 0) {
			list.star(x, y, r * 5, ice.with_alpha(pulse));
		} else {
			list.circle(x, y, r, ice.with_alpha(pulse));
		}
	}
	for (int i = 0; i < 12; i++) {
		const float x = (i * 449) % 1200 + 18 * std::sin(time * 0.25f + i);
		const float y = 181 + i * 67 % 148;
		const float w = 72 + i * 59 % 195;
		list.gradient_rect_h({ x, y, w, 5.0f + 3 * (i % 3) }, 8, ice.with_alpha(0.03f), ice.with_alpha(0.36f));
		list.rounded_rect({ x + w * 0.58f, y + 16, w * 0.52f, 3 }, 1.5f, ice.with_alpha(0.28f));
	}
	// Two distant shores and the steep, split face of the summit.
	shape(mix(haze, ridge, 0.35f), { 0,320, 184,276, 314,354, 382,307, 602,402, 777,367,
		818,338, 859,344, 941,309, 968,314, 1109,246, 1200,292, 1200,441, 0,441 });
	shape(mix(haze, ridge, 0.58f), { 0,337, 167,298, 400,388, 770,416, 919,378, 956,357,
		988,361, 1062,327, 1080,330, 1200,276, 1200,443, 0,443 });
	shape(ridge, { 74,438, 254,366, 352,333, 428,296, 478,261, 514,247, 588,165,
		636,165, 718,255, 770,295, 909,372, 1100,438 });
	shape(mix(ridge, warm, 0.70f), { 636,165, 718,255, 770,295, 909,372, 984,398,
		782,346, 695,294, 726,340, 615,244, 618,203 });
	shape(mix(ridge, near, 0.32f), { 573,198, 501,306, 523,301, 307,406, 377,355, 458,304 });
	shape(mix(ice, sky, 0.53f), { 458,276, 478,261, 514,247, 588,165, 636,165, 630,198,
		665,252, 623,227, 590,271, 600,229, 552,266, 574,225, 503,284, 521,258 });
	shape(ice, { 588,165, 636,165, 718,255, 770,295, 705,268, 675,241, 693,276, 619,204, 607,180 });
	shape(mix(ridge, near, 0.65f), { 0,310, 121,346, 195,340, 327,384, 434,397, 511,416,
		665,435, 984,410, 1200,347, 1200,449, 0,449 });
	list.gradient_rect({ 0, 327, 1200, 111 }, 0, warm.with_alpha(0), warm.with_alpha(0.54f));
	list.gradient_rect({ 0, 438, 1200, 222 }, 0, mix(sky, haze, 0.62f), ridge);
	for (int i = 0; i < 56; i++) {
		const float y = 440 + i * 37 % 177;
		const float x = 829 + (i % 2 ? -1 : 1) * (i * 47 % 84) + 12 * std::sin(time + i);
		const float w = 18 + i * 31 % 81;
		list.rounded_rect({ x - w / 2, y, w, 3 }, 1.5f, ice.with_alpha(0.12f + 0.44f * (617 - y) / 177));
	}
	if (id == "lagoon" || id == "daybreak") {
		list.push_transform(1, 0, 0, 722 + 32 * std::sin(time * 0.28f), 513 + 2 * std::sin(1.7f * time));
		shape(near, { -58,0, 53,0, 39,14, -40,14 });
		list.line(0, 0, 0, -86, 3.0f, near);
		shape(ice, { -5,-84, -5,-6, -45,-6 });
		shape(theme.accent, { 5,-71, 43,-6, 5,-6 });
		list.pop_transform();
	}
	for (int i = 0; i < 8; i++) {
		const float x = 400 + 24 * i, y = 159 - 14 * (i * 3 % 5) + 5 * std::sin(time + i);
		const float w = 6 + 2 * (i % 4), wing = w * (0.46f + 0.25f * std::sin(2 * time + i));
		list.line(x - w, y - wing, x, y, 2.5f, near);
		list.line(x, y, x + w, y - wing, 2.5f, near);
	}

	// A near bank on each side leaves open water around the reflection.
	for (int side = 0; side < 2; side++) {
		const float edge = side ? 1200 : 0, step = side ? -7.0f : 12.0f;
		const Color bank = mix(near, ridge, 0.29f);
		shape(bank, { edge,370, edge + step*14,401, edge + step*28,455, edge + step*44,490, edge,490 });
		for (int i = 0; i < 43; i++) {
			pine(list, edge + i * step, 399 + 2.15f * i, (1.0f - i / 52.0f) * (50 + (i * 47 % 69)), bank);
		}
		shape(near, { edge,426, edge + step*9,472, edge + step*28,523, edge + step*52,574,
			edge + step*72,660, edge,660 });
		for (int i = 0; i < 27; i++) {
			pine(list, edge + i * step * 1.35f, 462 + i * 4.8f,
				(1.0f - i / 29.0f) * (87 + i * 83 % 185), near);
		}
	}
	if (id == "grove" || id == "petal") {
		drift(list, id == "petal", time);
	}
	list.pop_transform();
	list.pop_clip();
}

} // namespace ps5ui
