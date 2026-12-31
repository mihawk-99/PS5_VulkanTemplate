// PS5 Vulkan Template - Atelier, an exhibition of four original screenprints.
// Copyright (C) 2026 Mihawk
// SPDX-License-Identifier: GPL-3.0-or-later

#include "app/concept.hpp"
#include "core/tween.hpp"
#include "ui/glyphs.hpp"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdio>
#include <initializer_list>

namespace hui::concepts {
namespace {

using gfx::Align;
using gfx::Color;
using gfx::DrawList;
using gfx::Rect;
using ui::text;

constexpr float pi = 3.14159265f;
const Color black = Color::rgb(0x20221f);
const Color red = Color::rgb(0xc93321);
const Color paper = Color::rgb(0xf9f5e8);

struct Inks {
	const char *name;
	Color deep, middle, bright, ground;
};

const Inks inks[] = {
	{ "Vermilion", Color::rgb(0x122d40), Color::rgb(0x388589), Color::rgb(0xee452a), Color::rgb(0xf3dfb4) },
	{ "Jade", Color::rgb(0x0c312f), Color::rgb(0x52977c), Color::rgb(0xf6a31d), Color::rgb(0xe3e5c3) },
	{ "Persimmon", Color::rgb(0x422236), Color::rgb(0xb33b3d), Color::rgb(0xff8a26), Color::rgb(0xffdfbe) },
	{ "Ultramarine", Color::rgb(0x172145), Color::rgb(0x385ab3), Color::rgb(0xffbe47), Color::rgb(0xdeddee) },
};

void shape(DrawList &list, Color colour, std::initializer_list<float> xy)
{
	list.polygon(xy.begin(), (int)xy.size() / 2, colour);
}

// Each plate fills the same 3:2 sheet. The little proofs in the index are
// impressions of the very same blocks, including any change of inks.
void tide(DrawList &list, const Inks &p)
{
	list.rounded_rect({ 0, 0, 1080, 720 }, 0, p.ground.with_alpha(0.86f));
	list.circle(731, 275, 202, p.bright);
	for (int i = 0; i < 3; i++) {
		const float y = 158 + i * 94;
		const float x = i == 1 ? 386 : 853;
		list.line(x, y, x + 292, y, 9, p.ground);
		list.line(x + 78, y - 15, x + 206, y - 15, 5, p.ground);
	}
	for (int i = 0; i < 6; i++) {
		const float x = 135 + 51 * i, y = 107 + 13 * (i % 3) + 4 * i;
		list.line(x - 13, y - 9, x, y, 4, p.deep);
		list.line(x, y, x + 16, y - 6, 4, p.deep);
	}
	shape(list, mix(p.middle, p.ground, 0.29f), { 0, 439, 193, 343, 388, 413, 557, 378,
		676, 395, 1053, 264, 1080, 274, 1080, 550, 0, 550 });
	shape(list, p.middle, { 0, 393, 209, 318, 365, 199, 399, 199, 552, 322, 822, 453, 1080, 362, 1080, 540, 0, 540 });
	shape(list, paper, { 233, 300, 365, 199, 399, 199, 536, 310, 426, 258, 445, 293,
		391, 250, 363, 271, 370, 247, 320, 291, 329, 263 });
	shape(list, p.deep, { 0, 321, 140, 377, 200, 361, 468, 469, 713, 432, 798, 449, 1080, 345, 1080, 591, 0, 591 });
	list.rounded_rect({ 0, 474, 1080, 246 }, 0, p.ground);
	for (int i = 0; i < 7; i++) {
		const float y = 476 + i * 10;
		list.line(622 + i * 8, y, 849 - i * 7, y, 6, p.bright);
	}
	// Overlapping fans leave just the engraved crests of the distant waves.
	const auto wave = [&list](float x, float y, float radius, Color sea, Color edge) {
		list.circle(x, y, radius, sea);
		for (float r = radius; r > 16; r -= 17) {
			list.ring(x, y, r, 3.5f, edge);
		}
	};
	wave(331, 687, 286, p.middle, p.ground);
	wave(903, 745, 238, p.middle, p.ground);
	wave(622, 823, 266, p.deep, p.ground);
	wave(5, 736, 322, p.deep, p.ground);
	wave(315, 858, 263, p.deep, p.middle);
	wave(1080, 749, 308, p.deep, p.ground);
}

void grove(DrawList &list, const Inks &p)
{
	list.rounded_rect({ 0, 0, 1080, 720 }, 0, p.ground);
	list.circle(425, 340, 292, p.bright);
	for (int i = 0; i < 17; i++) {
		const float x = i * 71 - 29, tilt = 149 * std::sin(i * 1.8f);
		const bool near = (i % 5 == 0 || i % 4 == 1);
		const Color wood = near ? p.deep : p.middle.with_alpha(0.64f);
		const float w = near ? 38 : 19;
		list.line(x, -10, x + tilt, 730, w, wood);
		for (int j = 0; j < 3; j++) {
			const float y = 39 + 231 * j + (i * 73) % 175;
			const float cx = x + tilt * (y + 10) / 740;
			list.line(cx - w * 0.6f, y, cx + w * 0.6f, y - 2, 6, wood);
			if (near && (i + j) % 2) {
				const float dx = i % 2 ? -1 : 1;
				list.line(cx, y, cx + dx * 152, y - 73, 5, wood);
				for (int k = 1; k < 6; k++) {
					const float a = cx + dx * 29 * k, b = y - 14 * k;
					shape(list, wood, { a, b, a + dx * 25, b - 65, a + dx * 67, b - 112, a + dx * 48, b - 51 });
					shape(list, wood, { a, b, a + dx * 66, b + 5, a + dx * 104, b + 47, a + dx * 50, b + 28 });
				}
			}
		}
	}
	for (int i = 0; i < 107; i++) {
		const float x = (i * 347) % 1121, y = (i * 127) % 825;
		list.line(x, y - 84, x - 31, y, 2, paper.with_alpha(0.54f));
	}
}

void solar(DrawList &list, const Inks &p)
{
	list.rounded_rect({ 0, 0, 1080, 720 }, 0, p.ground);
	list.rounded_rect({ 0, 0, 360, 360 }, 0, p.deep);
	list.circle(360, 360, 360, p.middle);
	list.circle(360, 360, 180, p.bright);
	for (int j = 0; j < 18; j++) {
		list.arc(360, 360, 360 - j * 10.0f, 4, pi, pi, p.ground, false);
	}
	list.rounded_rect({ 360, 360, 720, 360 }, 0, p.deep);
	for (int i = 0; i < 4; i++) {
		list.arc(450 + i * 180, 360, 89, 89, pi * 0.5f, pi, i % 2 ? p.bright : p.ground, false);
	}
	list.circle(900, 179, 136, p.bright);
	list.circle(939, 146, 85, p.deep);
	for (int i = 0; i < 24; i++) {
		const float x = 363 + i * 30;
		list.line(x, 492, x, 720, 7, i % 3 ? p.middle : p.ground);
	}
}

void flight(DrawList &list, const Inks &p)
{
	list.rounded_rect({ 0, 0, 1080, 720 }, 0, p.deep);
	for (int i = 0; i < 82; i++) {
		list.circle((i * 311) % 1080, (i * i * 7) % 685, 1.6f + i % 3, p.ground);
	}
	list.circle(353, 325, 244, p.bright);
	for (int i = 0; i < 14; i++) {
		list.arc(353, 325, 270 + i * 16, 1.7f, 4.4f, 3.6f, p.bright);
	}
	const auto crane = [&list, &p](float scale, float x, float y) {
		list.push_transform(scale, 0, 0, x, y);
		shape(list, p.middle, { 184, 197, 455, 0, 367, 219 });
		shape(list, p.ground, { 0, 245, 105, 174, 288, 203, 596, 106, 346, 290 });
		shape(list, p.middle, { 0, 245, 288, 203, 346, 290 });
		shape(list, paper, { 244, 217, 35, 29, 288, 125, 346, 290 });
		shape(list, p.ground, { 244, 217, 346, 290, 296, 428 });
		shape(list, paper, { 346, 290, 452, 123, 506, 148, 469, 152 });
		list.pop_transform();
	};
	crane(0.28f, 93, 349);
	crane(0.52f, 135, 503);
	crane(1.0f, 432, 147);
}

struct Plate {
	const char *first, *second;
	const char *note, *continuation;
	void (*draw)(DrawList &, const Inks &);
};

constexpr Plate prints[] = {
	{ "Tidal", "Echoes", "The tide folds into a fan. Beyond the", "last wave, the mountain holds still.", tide },
	{ "Quiet", "Grove", "A shower passes through the bamboo.", "The leaves keep the rhythm.", grove },
	{ "Solar", "Cycle", "A circle slips behind the horizon", "and reappears in four pieces.", solar },
	{ "Paper", "Flight", "Three cranes cross the moon, each", "fold catching a little more light.", flight },
};

class Atelier final : public app::Concept
{
	app::Context &context;
	std::array<int, std::size(prints)> colour{ 0, 1, 2, 3 };
	int focus{ 0 }, previous{ 0 }, oldInk{ 0 }, direction{ 1 };
	tween::Spring underline;
	tween::Spring zoom;
	tween::Timer wipe;
	float age{ 0 };

	void sheet(DrawList &list, int plate, int ink, float scale, float x, float y) const
	{
		list.push_transform(scale, 0, 0, x, y);
		list.push_clip({ 0, 0, 1080, 720 });
		prints[plate].draw(list, inks[ink]);
		list.pop_clip();
		list.pop_transform();
	}

	void gallery(DrawList &list) const
	{
		const auto &f = context.fonts;
		const auto &print = prints[focus];
		const auto &p = inks[colour[focus]];
		const Color muted = black.with_alpha(0.74f);
		// The seal repeats the sun and three crests in the first print.
		list.rounded_rect({ 96, 47, 64, 64 }, 3, red);
		list.circle(128, 67, 9, paper);
		for (int i = 0; i < 3; i++) {
			list.arc(128, 102, 21 - i * 6, 3, -pi / 2, pi, paper, false);
		}
		text(list, f.semibold, "Atelier", 178, 101, 60, black, Align::left, -2.5f);
		text(list, f.semibold, "SCREENPRINT COLLECTION", 1824, 88, 20, black, Align::right, 3.3f);
		list.line(96, 141, 1824, 141, 2, black);
		list.line(96, 955, 1824, 955, 1.5f, black);

		const float shown = wipe.running ? tween::cubic_out(wipe.progress()) : 1;
		list.push_opacity(shown);
		list.push_transform(1, 0, 0, 0, (1 - shown) * 22);
		text(list, f.semibold, print.first, 1235, 304, 133, black, Align::left, -6);
		text(list, f.display, print.second, 1235, 430, 125, black, Align::left, -6);
		text(list, f.regular, print.note, 1244, 522, 28, muted);
		text(list, f.regular, print.continuation, 1244, 564, 28, muted);
		list.pop_transform();
		list.pop_opacity();
		list.line(1244, 622, 1824, 622, 1.3f, black.with_alpha(0.4f));
		text(list, f.semibold, "INKS", 1244, 690, 19, muted, Align::left, 3);
		text(list, f.semibold, p.name, 1340, 692, 27, black);
		float x = 1648;
		for (const Color ink : { p.deep, p.middle, p.bright, p.ground }) {
			list.circle(x, 682, 23, ink);
			x += 51;
		}
		for (int i = 0; i < (int)std::size(prints); i++) {
			sheet(list, i, colour[i], 0.12f, 1244 + i * 150, 807);
		}
		list.rounded_rect({ 1244 + underline.value * 150, 907, 130, 5 }, 0, red);

		char position[16];
		std::snprintf(position, sizeof(position), "%02d", focus + 1);
		text(list, f.mono, position, 96, 1021, 28, black);
		std::snprintf(position, sizeof(position), "%02zu", std::size(prints));
		text(list, f.mono, position, 435, 1021, 28, muted);
		list.line(156, 1011, 408, 1011, 2, black.with_alpha(0.28f));
		list.line(156, 1011, 156 + 63 * (underline.value + 1), 1011, 4, red);
	}

public:
	explicit Atelier(app::Context &context) : context(context) {}

	const app::ConceptInfo &info() const override
	{
		static constexpr const char *techniques[] = {
			"Each miniature uses the same clipped geometry as the large print.",
			"Square changes the four inks independently for each print.",
			"A moving stencil reveals the next print. The underline follows on a spring.",
			"Full view enlarges the sheet itself, preserving the proportions of the print.",
		};
		static const app::ConceptInfo info{ "atelier", "Atelier", "Four screenprints in changing colours",
			"ps5/ui/designs/atelier.cpp", audio::SoundSet::paper, red, techniques };
		return info;
	}

	void enter() override
	{
		age = 0;
		zoom.snap(0);
		underline.snap((float)focus);
		wipe.running = false;
	}

	void update(const InputFrame &input, float dt, app::Feedback &feedback) override
	{
		const bool calm = context.settings.reduced_motion;
		age = calm ? 1.0f : std::min(1.0f, age + dt);
		if (input.is_pressed(Action::back) && zoom.target > 0) {
			zoom.target = 0;
			feedback.play(audio::Cue::back);
		} else if (input.is_pressed(Action::confirm)) {
			zoom.target = 1 - zoom.target;
			feedback.play(zoom.target > 0 ? audio::Cue::open : audio::Cue::back);
		} else if (input.nav != Direction::none || input.is_pressed(Action::west)) {
			previous = focus;
			oldInk = colour[focus];
			if (input.is_pressed(Action::west)) {
				colour[focus] = (oldInk + 1) % std::size(inks);
				direction = 1;
				feedback.play(audio::Cue::mark);
			} else {
				direction = input.nav == Direction::left || input.nav == Direction::up ? -1 : 1;
				const int count = (int)std::size(prints);
				focus = (focus + direction + count) % count;
				feedback.play(audio::Cue::flip, 1, direction * 0.25f);
			}
			wipe.start(0.35f);
		}
		underline.target = (float)focus;
		if (calm) {
			zoom.snap(zoom.target);
			underline.snap(underline.target);
			wipe.running = false;
		} else {
			zoom.update(dt, 16);
			underline.update(dt, 23);
			wipe.update(dt);
		}
	}

	void draw(app::Frame &frame) const override
	{
		auto &list = frame.scene;
		frame.backdrop.mode = gfx::BackdropMode::paper;
		frame.backdrop.colors[0] = Color::rgb(0xf6f3eb);
		frame.backdrop.colors[1] = Color::rgb(0xebe7db);
		frame.backdrop.colors[2] = Color::rgb(0x0c0905);
		const float view = zoom.value;
		const float enter = tween::cubic_out(age / 0.52f);
		list.push_opacity(enter);
		if (view < 0.999f) {
			list.push_opacity(1 - tween::smoothstep(view * 2));
			gallery(list);
			list.pop_opacity();
		}

		const float scale = 1 + view * 0.32f;
		const float x = tween::lerp(96, 960 - 540 * scale, view);
		const float y = tween::lerp(186, 510 - 360 * scale, view) + 30 * (1 - enter);
		if (wipe.running) {
			sheet(list, previous, oldInk, scale, x, y);
			const float w = 1080 * scale * tween::smoothstep(wipe.progress());
			list.push_clip({ direction > 0 ? x : x + 1080 * scale - w, y, w, 720 * scale });
		}
		sheet(list, focus, colour[focus], scale, x, y);
		if (wipe.running) {
			list.pop_clip();
		}

		const auto &settings = context.settings;
		const bool full = zoom.target > 0;
		const ui::Button confirm = settings.swap_confirm ? ui::Button::circle : ui::Button::cross;
		const ui::Button back = settings.swap_confirm ? ui::Button::cross : ui::Button::circle;
		const ui::Hint hints[] = { { ui::Button::dpad, "Browse" }, { ui::Button::square, "Change inks" },
			{ full ? back : confirm, full ? "Gallery" : "Full view" } };
		const float size = 30 + settings.hint_size * 5;
		ui::draw_hints(list, context.fonts, ui::GlyphStyle::mono(black, paper), hints, 3,
			1824, true, { size, size * 0.64f, 1012, 42 });
		list.pop_opacity();
	}

	std::span<const app::TourStep> tour() const override
	{
		static constexpr app::TourStep steps[] = {
			{ 0.20f, 0, Direction::left },
			{ 0.48f, action_bit(Action::west), Direction::none, "flight" },
			{ 0.44f, action_bit(Action::confirm), Direction::none, "ink" },
			{ 0.62f, action_bit(Action::back), Direction::none, "full" },
			{ 0.52f, 0, Direction::right },
			{ 0.64f, 0, Direction::none, "tide" },
		};
		return steps;
	}
};

} // namespace

std::unique_ptr<app::Concept> make_atelier(app::Context &context)
{
	return std::make_unique<Atelier>(context);
}

} // namespace hui::concepts
