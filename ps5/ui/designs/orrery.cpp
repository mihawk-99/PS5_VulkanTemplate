/*
 * PS5 Vulkan Template - Orrery, a field atlas of five imaginary worlds.
 *
 * Copyright (C) 2026 Mihawk
 * SPDX-License-Identifier: GPL-3.0-or-later
 */
#include "app/concept.hpp"
#include "core/tween.hpp"
#include "ui/glyphs.hpp"

#include <algorithm>
#include <cmath>
#include <cstdio>

namespace hui::concepts {
namespace {

using gfx::Align;
using gfx::Color;
using gfx::DrawList;
using ui::text;

constexpr float pi = 3.14159265f;
const Color paper = Color::rgb(0xfff9ec);
const Color silver = Color::rgb(0xbac9dc);
const Color gold = Color::rgb(0xffce8e);

enum class Climate { volcanic, ocean, giant, ice, dusk };

struct World {
	Climate climate;
	const char *name;
	const char *kind;
	const char *summary;
	const char *notes;
	const char *radius;
	const char *year;
	const char *moon;
	Color low, high;
	float scale;
};

const World worlds[] = {
	{ Climate::volcanic, "PYRA", "Volcanic world",
		"Rivers of molten rock follow the same channels around the equator for centuries.",
		"From the little moon of Ember, the lava glows through the long night. The brightest river "
		"runs east from a chain of volcanoes nearly a thousand kilometres long.",
		"5,370 km", "84 days", "Ember", Color::rgb(0xb12729), Color::rgb(0xffb54d), 0.78f },
	{ Climate::ocean, "MIRA", "Ocean world",
		"A single ocean stretches from pole to pole. Only the highest peaks break the surface.",
		"The white arcs over the sea are clouds of salt. At high tide, storms lift spray so far "
		"above the water that the winds carry it halfway around the world.",
		"7,156 km", "212 days", "Tide", Color::rgb(0x12648d), Color::rgb(0x84f5db), 0.89f },
	{ Climate::giant, "VELA", "Ringed giant",
		"Billions of ice fragments catch the light of Calyx and cast a veil across the clouds.",
		"The dark gap in the outer rings traces the orbit of a shepherd moon. Seen from the cloud tops, "
		"the ice above it would fill half the sky. A shadow sweeps the equator twice each year.",
		"58,240 km", "12.4 years", "Rhea", Color::rgb(0xbe6346), Color::rgb(0xffdb9e), 1.0f },
	{ Climate::ice, "NIVAL", "Ice giant",
		"At the winter pole, pale blue ribbons of light drift above a sea of frozen methane.",
		"A storm four times wider than Pyra circles the northern pole. Through the haze its clouds "
		"look almost still, even as they pass the speed of sound.",
		"26,350 km", "31.7 years", "Frost", Color::rgb(0x3552b6), Color::rgb(0xb0eaff), 0.94f },
	{ Climate::dusk, "IRIS", "Twilight world",
		"The same face always points toward Calyx. Along the horizon, the sunset never ends.",
		"High ridges divide the warm and cold hemispheres. Winds flow through the passes, carving "
		"deep grooves in the rock that are visible from orbit.",
		"3,914 km", "76.2 years", "Veil", Color::rgb(0x704191), Color::rgb(0xffb6cb), 0.73f },
};
constexpr int count = (int)std::size(worlds);

// Project a rotating sphere onto horizontal chords. Sampling at equal
// angles concentrates the gradients along the limb, where the lighting
// changes fastest. The same projection draws the tiny worlds on the dial.
Color terrain(const World &world, float x, float y, float z, float time)
{
	const float u = x * 0.94f - y * 0.34f + 0.12f * time;
	const float v = x * 0.34f + y * 0.94f - 0.22f * z;
	const float wind = v + 0.016f * std::sin(11 * u + 5 * v) + 0.01f * std::sin(20 * v - 3 * u);
	const float noise = std::sin(17 * wind + 4 * u) + std::sin(39 * wind - 6 * u) * 0.4f;
	float level = 0.5f;
	switch (world.climate) {
	case Climate::volcanic:
		level = 0.22f + 0.15f * noise + 0.75f * tween::smoothstep(1 - 6 * std::fabs(noise));
		break;
	case Climate::ocean:
		level = 0.22f + 0.22f * std::sin(7 * u + 8 * v) + 0.55f * tween::smoothstep(noise);
		break;
	case Climate::giant:
		level = 0.64f + 0.2f * std::sin(19 * wind) + 0.08f * std::sin(56 * wind)
			+ 0.05f * std::sin(132 * wind) + 0.1f * noise;
		break;
	case Climate::ice:
		level = 0.45f + 0.26f * std::sin(wind * 7) + 0.06f * noise + 0.09f * std::sin(63 * wind);
		break;
	case Climate::dusk:
		level = 0.45f + 0.27f * std::sin(u * 14 + noise + 4 * v) + 0.1f * noise;
		break;
	}
	const float sun = -0.76f * x - 0.54f * y + (world.climate == Climate::dusk ? -0.35f : 0.26f) * z;
	const float light = tween::smoothstep((sun + 0.2f) * 1.14f);
	const Color stone = mix(world.low, world.high, tween::clamp01(level));
	Color surface = mix(Color::rgb(0x080d20), stone, light + (1 - light) * (0.03f + 0.09f * level));
	if (world.climate == Climate::giant) {
		// Under the rings a second, much narrower terminator crosses the disc.
		const float shade = tween::smoothstep((0.12f - std::fabs(v - 0.27f)) * 18);
		surface = mix(surface, Color::rgb(0x130f25), shade * 0.55f);
	}
	const float rim = (1 - z) * (1 - z);
	return mix(surface, mix(Color::rgb(0x54749e), paper, light), rim * (0.25f + 0.58f * light));
}

void globe(DrawList &list, const World &world, float r, float time, bool small)
{
	const int rows = small ? 20 : 360;
	const int steps = small ? 5 : 16;
	const float pitch = 2 * r / rows;
	const float overlap = small ? 0.85f : 0.55f;
	list.circle(0, 0, r, Color::rgb(0x080d20));
	for (int row = 0; row < rows; row++) {
		const float y = (row + 0.5f) * 2 / rows - 1;
		const float width = std::sqrt(1 - y * y);
		float left = -width * r;
		Color start = terrain(world, -width, y, 0, time);
		for (int j = 1; j <= steps; j++) {
			const float angle = pi * j / steps;
			const float x = -std::cos(angle) * width;
			const Color end = terrain(world, x, y, std::sin(angle) * width, time);
			list.gradient_rect_h({ left, row * pitch - r, r * x - left + overlap, pitch + overlap }, 0, start, end);
			left = x * r;
			start = end;
		}
	}
	list.ring(0, 0, r + 0.5f, small ? 1 : 2, world.high.with_alpha(0.25f));
	list.arc(0, 0, r + 0.5f, small ? 1 : 2, 4.4f, 2.2f, paper.with_alpha(0.65f));
}

// Split each inclined orbit at the nodes so the planet can occlude its far
// half. The strips share radial edges and leave real gaps between the bands.
void rings(DrawList &list, float r, bool front, bool small)
{
	struct Band {
		float inner, outer, opacity;
	};
	constexpr Band belts[] = {
		{ 1.19f, 1.33f, 0.19f }, { 1.33f, 1.39f, 0.39f }, { 1.39f, 1.43f, 0.72f },
		{ 1.44f, 1.61f, 0.83f }, { 1.61f, 1.64f, 0.92f }, { 1.68f, 1.79f, 0.55f },
		{ 1.80f, 1.81f, 0.81f }, { 1.82f, 1.87f, 0.32f }, { 1.94f, 1.95f, 0.55f },
	};
	const int steps = small ? 24 : 96;
	const auto point = [r](float angle) {
		const float a = r * std::cos(angle);
		const float b = r * std::sin(angle) * 0.22f;
		return std::pair{ a * 0.94f + b * 0.34f, -a * 0.34f + b * 0.94f };
	};
	const float start = front ? 0.0f : pi;
	auto [x, y] = point(start);
	for (int i = 1; i <= steps; i++) {
		const auto [nx, ny] = point(start + pi * i / steps);
		const Color dust = mix(Color::rgb(0x847389), Color::rgb(0xffe4b8),
			tween::smoothstep(0.7f - y / r * 0.4f - x / r * 0.5f));
		for (const auto &band : belts) {
			const float a = band.inner;
			const float b = band.outer;
			const float quad[] = { x * a, y * a, x * b, y * b, nx * b, ny * b, nx * a, ny * a };
			list.polygon(quad, 4, dust.with_alpha(band.opacity));
		}
		x = nx;
		y = ny;
	}
}

void planet(DrawList &list, const World &world, float x, float y, float r, float time, bool small)
{
	list.push_transform(1, 0, 0, x, y);
	const bool ringed = world.climate == Climate::giant;
	if (!small) {
		list.glow({ -r, -r, 2 * r, 2 * r }, r, 110, world.low.with_alpha(0.35f));
		list.glow({ -r, -r, 2 * r, 2 * r }, r, 22, world.high.with_alpha(0.32f));
	}
	if (ringed) {
		rings(list, r, false, small);
	}
	globe(list, world, r, time, small);
	if (ringed) {
		rings(list, r, true, small);
	}
	list.pop_transform();
}

class Orrery final : public app::Concept
{
	app::Context &context;
	int index{ 2 };
	bool marked[count]{};
	bool notes{ false };
	float time{ 0 };
	float age{ 0 };
	tween::Spring zoom;
	tween::Spring cursor;

	void sky(DrawList &list, const World &world) const
	{
		const float x = 1260;
		const float y = 444;
		const float r = 296 * world.scale;
		// The graduated orbit is a scale for the moving satellite.
		const float orbit = 343;
		list.ring(x, y, orbit, 1.2f, silver.with_alpha(0.22f));
		for (int i = 0; i < 120; i++) {
			const float a = pi * i / 60;
			const float length = i % 10 == 0 ? 17 : i % 5 == 0 ? 10 : 5;
			const float dx = std::cos(a);
			const float dy = std::sin(a);
			list.line(x + orbit * dx, y + orbit * dy, x + (orbit - length) * dx,
				y + (orbit - length) * dy, 1.2f, silver.with_alpha(i % 5 == 0 ? 0.6f : 0.3f));
		}
		const float angle = 3.6f + 0.08f * std::sin(time * 0.38f);
		const float mx = x + orbit * std::cos(angle);
		const float my = y + orbit * std::sin(angle);
		list.line(mx - 19, my - 19, mx - 68, my - 68, 1, silver.with_alpha(0.66f));
		list.line(mx - 68, my - 68, mx - 164, my - 68, 1, silver.with_alpha(0.66f));
		text(list, context.fonts.mono, ui::upper(world.moon), mx - 164, my - 80, 17, silver, Align::left, 3);
		list.glow({ mx - 21, my - 21, 42, 42 }, 21, 22, silver.with_alpha(0.28f));
		list.gradient_rect({ mx - 21, my - 21, 42, 42 }, 21, paper, Color::rgb(0x596781));
		list.circle(mx + 4, my + 4, 17, Color::rgb(0x192039));
		list.circle(mx - 15, my - 5, 3, Color::rgb(0x64647d));
		const float scale = 1 + zoom.value * 0.085f - (1 - tween::cubic_out(age / 0.48f)) * 0.12f;
		planet(list, world, x, y, r * scale, time, false);
	}

	void chart(DrawList &list) const
	{
		const auto &fonts = context.fonts;
		const World &world = worlds[index];
		const float offset = context.settings.reduced_motion ? 0 : (1 - tween::cubic_out(age / 0.4f)) * 24;
		list.push_transform(1, 0, 0, 0, offset);
		list.line(108, 253, 154, 253, 2, world.high);
		text(list, fonts.semibold, ui::upper(world.kind), 172, 260, 19, world.high, Align::left, 4);
		text(list, fonts.display, world.name, 98, 410, 146, paper, Align::left, 5);
		ui::paragraph(list, fonts.regular, notes ? world.notes : world.summary, 108, 483,
			26, 556, 40, silver);
		if (!notes) {
			const char *labels[] = { "RADIUS", "ORBITAL PERIOD" };
			const char *values[] = { world.radius, world.year };
			for (int i = 0; i < 2; i++) {
				const float x = 108.0f + 280 * i;
				text(list, fonts.mono, labels[i], x, 638, 17, silver, Align::left, 2);
				text(list, fonts.display, values[i], x, 687, 34, paper);
			}
			list.line(351, 625, 351, 685, 1, silver.with_alpha(0.32f));
		}
		list.pop_transform();
	}

	void dial(DrawList &list) const
	{
		const auto &fonts = context.fonts;
		const float pitch = 310;
		const float left = 960 - pitch * (count - 1) / 2;
		const float cy = 866;
		for (int i = 0; i < count; i++) {
			const float cx = left + pitch * i;
			const float amount = tween::clamp01(1 - std::fabs(cursor.value - i));
			if (i) {
				list.line(cx - pitch + 80, cy, cx - 80, cy, 1, silver.with_alpha(0.32f));
			}
			planet(list, worlds[i], cx, cy, (34 + 5 * amount) * worlds[i].scale, 0, true);
			text(list, fonts.semibold, worlds[i].name, cx, 953, 18, i == index ? gold : silver, Align::center, 4);
			if (marked[i]) {
				list.star(cx + 56, cy - 42, 10, gold);
			}
		}
		const float cx = left + pitch * cursor.value;
		list.ring(cx, cy, 60, 1.5f, gold.with_alpha(0.62f));
		list.arc(cx, cy, 61, 3, -0.36f, 0.72f, gold);
		list.arc(cx, cy, 61, 3, pi - 0.36f, 0.72f, gold);
		for (float side : { -1.0f, 1.0f }) {
			const float x = 960 + side * 808;
			list.line(x, cy, x - side * 12, cy - 12, 2, paper);
			list.line(x, cy, x - side * 12, cy + 12, 2, paper);
		}
	}

public:
	explicit Orrery(app::Context &context) : context(context) {}

	const app::ConceptInfo &info() const override
	{
		static constexpr const char *techniques[] = {
			"Curved cloud belts and daylight sampled along chords of a sphere",
			"Near and far halves of each ice ring drawn around the globe",
			"Shared projection for the atlas and the miniature world selector",
			"Spring focus, field notes and session bookmarks",
		};
		static const app::ConceptInfo info{
			"orrery", "Orrery", "A field atlas of five worlds in the Calyx system",
			"ps5/ui/designs/orrery.cpp", audio::SoundSet::glass, gold, techniques,
		};
		return info;
	}

	void enter() override
	{
		age = 0;
		notes = false;
		zoom.snap(0);
		cursor.snap((float)index);
	}

	std::span<const app::TourStep> tour() const override
	{
		static constexpr app::TourStep steps[] = {
			{ 0.30f, 0, Direction::right },
			{ 0.48f, action_bit(Action::confirm) },
			{ 0.66f, action_bit(Action::back), Direction::none, "notes" },
			{ 0.32f, 0, Direction::left },
			{ 0.72f, 0, Direction::none, "rings" },
		};
		return steps;
	}

	void update(const InputFrame &input, float dt, app::Feedback &feedback) override
	{
		if (input.nav == Direction::left || input.nav == Direction::right) {
			const int step = input.nav == Direction::right ? 1 : -1;
			index = (index + step + count) % count;
			if (std::abs(index - cursor.value) > 2) {
				cursor.snap((float)index);
			}
			age = 0;
			feedback.play(audio::Cue::focus, 1, step * 0.38f);
		}
		if (input.is_pressed(Action::confirm) || (notes && input.is_pressed(Action::back))) {
			notes = !notes;
			feedback.play(notes ? audio::Cue::open : audio::Cue::back);
		}
		if (input.is_pressed(Action::north)) {
			marked[index] = !marked[index];
			feedback.play(marked[index] ? audio::Cue::favorite_on : audio::Cue::favorite_off);
		}
		cursor.target = (float)index;
		zoom.target = notes ? 1.0f : 0.0f;
		if (context.settings.reduced_motion) {
			age = 1;
			cursor.snap(cursor.target);
			zoom.snap(zoom.target);
		} else {
			age += dt;
			time += dt;
			cursor.update(dt, 19);
			zoom.update(dt, 11);
		}
	}

	void draw(app::Frame &frame) const override
	{
		const auto &fonts = context.fonts;
		const World &world = worlds[index];
		frame.backdrop.mode = gfx::BackdropMode::stars;
		frame.backdrop.colors[0] = Color::rgb(0x070d19);
		frame.backdrop.colors[1] = Color::rgb(0x0b1123);
		// Keep the parallax stars, but light the sky with continuous falloffs.
		// The shader's noise cells were visible in these near-black colours.
		frame.backdrop.colors[2] = frame.backdrop.colors[3] = Color::rgb(0);
		frame.backdrop.params[0] = cursor.value * 0.23f;
		frame.backdrop.time = time;
		auto &list = frame.scene;
		const Color haze = mix(Color::rgb(0x251d48), world.low, 0.46f);
		list.glow({ 1350, -80, 480, 240 }, 120, 620, Color::rgb(0x213d73, 0.28f));
		list.glow({ 710, 250, 320, 180 }, 90, 425, haze.with_alpha(0.22f));
		list.glow({ 195, 420, 360, 100 }, 50, 443, Color::rgb(0x365caa, 0.30f));
		list.gradient_rect_h({ 0, 0, 960, 1080 }, 0, Color::rgb(0x030914, 0.74f), Color::rgb(0x030914, 0));
		list.gradient_rect({ 0, 700, 1920, 380 }, 0, Color::rgb(0x050b18, 0), Color::rgb(0x050b18, 0.97f));
		list.ring(130, 80, 23, 2, gold);
		list.circle(130, 80, 9, gold);
		list.line(97, 92, 163, 68, 2, gold);
		list.circle(146, 64, 4, gold);
		text(list, fonts.display, "ORRERY", 188, 91, 31, paper, Align::left, 7);
		char position[64];
		std::snprintf(position, sizeof(position), "CALYX    /    %02d  OF  %02d", index + 1, count);
		text(list, fonts.mono, position, 1812, 88, 19, silver, Align::right, 2);
		sky(list, world);
		chart(list);
		dial(list);
		const bool swap = context.settings.swap_confirm;
		const auto select = swap ? ui::Button::circle : ui::Button::cross;
		const auto back = swap ? ui::Button::cross : ui::Button::circle;
		const ui::Hint hints[] = {
			{ ui::Button::dpad, "Change world" },
			{ notes ? back : select, notes ? "Overview" : "Field notes" },
			{ ui::Button::triangle, marked[index] ? "Unmark" : "Mark world" },
		};
		const ui::HintLayout layout{ 34, 22, 1020, 56 };
		const float width = ui::measure_hints(fonts, hints, 3, layout);
		ui::draw_hints(list, fonts, ui::GlyphStyle::mono(paper, Color::rgb(0x253349)), hints, 3,
			960 - width / 2, false, layout);
	}
};

} // namespace

std::unique_ptr<app::Concept> make_orrery(app::Context &context)
{
	return std::make_unique<Orrery>(context);
}

} // namespace hui::concepts
