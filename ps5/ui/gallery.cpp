/*
 * PS5 Vulkan Template - visual index of the kit and template designs.
 *
 * Copyright (C) 2026 Mihawk
 * SPDX-License-Identifier: GPL-3.0-or-later
 */
#include "shell.hpp"

namespace hui::concepts {
std::unique_ptr<app::Concept> make_mariachii(app::Context &context);
std::unique_ptr<app::Concept> make_atelier(app::Context &context);
std::unique_ptr<app::Concept> make_orrery(app::Context &context);
} // namespace hui::concepts

namespace hui::app {

// ui.cmake gives the kit's own registry a separate symbol. Append to keep
// existing settings.bin indices stable, even though the index shows new work first.
std::span<const ConceptFactory> kit_concept_registry();

std::span<const ConceptFactory> concept_registry()
{
	static const auto all = [] {
		const auto kit = kit_concept_registry();
		std::vector<ConceptFactory> designs(kit.begin(), kit.end());
		designs.insert(designs.end(), { concepts::make_mariachii, concepts::make_atelier, concepts::make_orrery });
		return designs;
	}();
	return all;
}

} // namespace hui::app

namespace ps5ui {

namespace {

using hui::gfx::Align;
using hui::gfx::Color;
using hui::gfx::Rect;
using hui::ui::Button;
using hui::ui::Event;
using hui::ui::text;

constexpr int columns = 4, pageSize = 8;

// Draw the design itself after its entrance settles. A disposable context
// keeps the thumbnail from advancing the live design or editing user settings.
uint32_t preview(Kit &kit, hui::app::ConceptFactory make)
{
	hui::app::Telemetry telemetry;
	hui::Settings settings;
	hui::app::Context context{ kit.fonts, kit.catalog, telemetry, settings };
	hui::ui::Feedback feedback;
	auto design = make(context);
	design->enter();
	hui::InputFrame idle;
	idle.connected = true;
	for (int i = 0; i < 100; i++) {
		telemetry.push(16.7f);
		telemetry.uptime += 1.0 / 60;
		feedback.clear();
		design->update(idle, 1 / 60.0f, feedback);
	}
	hui::app::Frame frame;
	frame.glass_texture = kit.renderer.glass_texture();
	design->draw(frame);
	kit.renderer.begin();
	kit.renderer.backdrop(frame.backdrop);
	kit.renderer.draw(frame.scene);
	if (frame.glass) {
		kit.renderer.glass();
	}
	kit.renderer.draw(frame.overlay);
	kit.renderer.backdrop(frame.post);
	return kit.renderer.render_to_texture(736, 414, 1920, 1080);
}

} // namespace

void Gallery::prepare(Kit &kit, const hui::app::Shell &shell)
{
	const auto designs = hui::app::concept_registry();
	const auto first = hui::app::kit_concept_registry().size();
	for (size_t i = 0; i < designs.size(); i++) {
		const size_t index = (i + first) % designs.size();
		const auto texture = preview(kit, designs[index]);
		if (!texture) {
			vks::tools::exitFatal(std::string("Preview failed for ") + shell.concept_at(index).info().id, -1);
		}
		entries.push_back({ index, texture });
	}
}

void Gallery::open(size_t index)
{
	for (int i = 0; i < (int)entries.size(); i++) {
		if (entries[i].index == index) {
			focus = i;
			break;
		}
	}
	age = 0;
}

Event Gallery::update(const hui::InputFrame &input, hui::ui::Feedback &feedback)
{
	using hui::Action;
	using hui::Direction;
	using hui::audio::Cue;
	const int count = (int)entries.size();
	int next = focus;
	if (input.is_pressed(Action::back)) {
		return Event::cancelled;
	}
	if (input.is_pressed(Action::confirm)) {
		feedback.play(Cue::open);
		return Event::activated;
	}
	if (input.is_pressed(Action::page_prev) || input.is_pressed(Action::page_next)) {
		const int pages = (count + pageSize - 1) / pageSize;
		const int delta = input.is_pressed(Action::page_prev) ? -1 : 1;
		next = std::min(count - 1, (focus / pageSize + pages + delta) % pages * pageSize + focus % pageSize);
	} else if (input.nav == Direction::left) {
		next--;
	} else if (input.nav == Direction::right) {
		next++;
	} else if (input.nav == Direction::down) {
		next += columns;
	} else if (input.nav == Direction::up) {
		next -= columns;
	}
	if (next < 0 || next >= count || next == focus) {
		return Event::none;
	}
	const bool page = next / pageSize != focus / pageSize;
	feedback.play(page ? Cue::tab : Cue::focus);
	focus = next;
	age = 0;
	return Event::moved;
}

void Gallery::draw(Kit &kit, const hui::app::Shell &shell, float dt)
{
	age += dt;
	const auto &theme = active_theme();
	const auto &fonts = kit.fonts;
	const auto &selected = shell.concept_at(selection()).info();
	const float ease = shell.settings().reduced_motion ? 1 : hui::tween::cubic_out(age / 0.18f);
	const int first = focus / pageSize * pageSize;
	const int count = (int)entries.size();
	scene.clear();
	hui::ui::Canvas canvas{ scene, fonts };
	hui::ui::Painter paint(scene, fonts, theme);
	const auto ink = paint.page_text();
	scene.rounded_rect({ 0, 0, 1920, 1080 }, 0, theme.page);
	scene.glow({ 1060, -200, 600, 320 }, 160, 500, selected.accent.with_alpha(theme.dark ? 0.14f : 0.09f));
	masthead(canvas, theme, theme);
	paint.heading("Designs", 98, 214, 70, ink);
	char number[32];
	snprintf(number, sizeof(number), "%02d  /  %02d", focus + 1, count);
	text(scene, fonts.mono, number, 1820, 210, 23, paint.page_text_muted(), Align::right);
	text(scene, fonts.regular, fonts.regular.font->fit(selected.tagline, 25, 1150), 440, 209, 25, paint.page_text_muted());

	for (int i = first; i < std::min(first + pageSize, count); i++) {
		const auto &entry = entries[i];
		const auto &info = shell.concept_at(entry.index).info();
		const int slot = i - first;
		const float x = 106 + (slot % columns) * 436.0f;
		const float y = 274 + (slot / columns) * 341.0f;
		const Rect image{ x, y, 400, 225 };
		if (i == focus) {
			scene.push_transform(1 + 0.014f * ease, image.cx(), image.cy(), 0, -4 * ease);
		}
		scene.shadow({ x, y + 9, image.w, image.h }, 19, 24, Color::rgb(0x030818, 0.27f));
		if (i == focus) {
			focus_frame(scene, image, 19, theme.page, ink, 1);
		}
		scene.image(entry.texture, image, hui::gfx::kCanvasUv, Color::rgb(0xffffff), 19);
		if (i == focus) {
			scene.pop_transform();
			scene.circle(x + 8, y + 268, 7, info.accent);
		}
		const float size = std::min(27.0f, 36500.0f / fonts.semibold.measure(info.name, 100));
		text(scene, fonts.semibold, info.name, x + (i == focus ? 27 : 1), y + 277, size, ink);
	}
	footer(canvas, theme, { { Button::dpad, "Browse" }, { Button::l1, "Page", Button::r1 },
		{ Button::cross, "Open" }, { Button::circle, "Back" } });
	const int pages = (count + pageSize - 1) / pageSize;
	for (int i = 0; i < pages; i++) {
		const bool here = i == focus / pageSize;
		scene.rounded_rect({ 1810 - (pages - i - 1) * 49.0f - (here ? 29 : 6), 1014, here ? 39.0f : 12.0f, 12 },
			6, ink.with_alpha(here ? 1.0f : 0.32f));
	}
	kit.renderer.begin();
	kit.renderer.draw(scene);
}

} // namespace ps5ui
