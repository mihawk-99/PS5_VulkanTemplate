/*
 * PS5 Vulkan Template - visual index of the kit and template designs.
 *
 * Copyright (C) 2026 Mihawk
 * SPDX-License-Identifier: GPL-3.0-or-later
 */
#include "shell.hpp"
#include "core/save_file.hpp"
#ifndef PS5_APP_ROOT
#define PS5_APP_ROOT "/app0"
#endif

#include "designs.inc"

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
	for (bool local : { true, false }) {
		for (size_t i = 0; i < designs.size(); i++) {
			const auto &d = designInfo[i];
			if (d.local != local) continue;
			if (std::string_view(shell.concept_at(i).info().id) != d.id)
				vks::tools::exitFatal(std::string("Design ID mismatch: ") + d.id, -1);
			if (std::find(categories.begin(), categories.end(), d.category) == categories.end())
				categories.emplace_back(d.category);
			entries.push_back({ i, 0 });
		}
	}
	applyFilter(0);
	if (!ps5_run_config().frames) {
		std::string saved;
		if (hui::save::read_file(PS5_APP_ROOT "/hui/design.txt", &saved, 64)) {
			for (size_t i = 0; i < designs.size(); i++) if (saved == designInfo[i].id) open(i);
		} else {
			// Earlier versions only saved the kit's registry index. Shell has
			// already decoded it. A new install starts on the first tile.
			struct stat legacy{};
			if (stat(PS5_APP_ROOT "/hui/settings.bin", &legacy) == 0) open(shell.current());
		}
	}
	// Prepare the first visible page only. Other pages cache their images on demand.
	const double began = now();
	bool eager = false;
#if defined(PS5_HOST_REFERENCE)
	eager = std::getenv("PS5_EAGER_GALLERY") != nullptr;
#endif
	for (int i = 0; i < (int)entries.size(); ++i) {
		if (!eager && i / pageSize != focus / pageSize) continue;
		auto &entry = entries[i];
		entry.texture = preview(kit, designs[entry.index]);
		if (!entry.texture) vks::tools::exitFatal("Gallery preview failed", -1);
		++loaded;
	}
	say("gallery: first page %.2f ms, %zu preview bytes", (now() - began) * 1000, size_t(loaded) * 736 * 414 * 4);
}

void Gallery::applyFilter(int group)
{
	filter = (group + (int)categories.size()) % (int)categories.size();
	focus = 0;
	visible.clear();
	for (int i = 0; i < (int)entries.size(); ++i) {
		if (!filter || categories[filter] == designInfo[entries[i].index].category) visible.push_back(i);
	}
}

void Gallery::open(size_t index)
{
	if (filter && categories[filter] != designInfo[index].category) applyFilter(0);
	for (int i = 0; i < (int)visible.size(); i++) {
		if (entries[visible[i]].index == index) {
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
	const int count = (int)visible.size();
	if (exploring) {
		exploring = library.update(input, feedback);
		return Event::none;
	}
	if (input.is_pressed(Action::west) || (inspect && input.is_pressed(Action::back))) {
		inspect = !inspect;
		feedback.play(inspect ? Cue::open : Cue::back);
		return Event::none;
	}
	if (input.is_pressed(Action::north)) {
		exploring = true;
		feedback.play(Cue::open);
		return Event::none;
	}
	if (input.is_pressed(Action::jump_next) || input.is_pressed(Action::jump_prev)) {
		applyFilter(filter + (input.is_pressed(Action::jump_next) ? 1 : -1));
		feedback.play(Cue::tab);
		return Event::moved;
	}
	int next = focus;
	if (input.is_pressed(Action::back)) {
		return Event::cancelled;
	}
	if (input.is_pressed(Action::confirm)) {
		feedback.play(Cue::open);
		inspect = false;
		if (!ps5_run_config().frames) {
			const auto error = save_preference(PS5_APP_ROOT "/hui/design.txt", designInfo[selection()].id);
			if (!error.empty()) say("design preference: %s", error.c_str());
		}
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
	const int count = (int)visible.size();
	scene.clear();
	hui::ui::Canvas canvas{ scene, fonts };
	if (exploring) {
		library.prepare(kit);
		library.draw(canvas, dt, shell.settings().reduced_motion);
		kit.renderer.begin();
		kit.renderer.draw(scene);
		return;
	}
	hui::ui::Painter paint(scene, fonts, theme);
	const auto ink = paint.page_text();
	scene.rounded_rect({ 0, 0, 1920, 1080 }, 0, theme.page);
	scene.glow({ 1060, -200, 600, 320 }, 160, 500, selected.accent.with_alpha(theme.dark ? 0.14f : 0.09f));
	masthead(canvas, theme, theme);
	paint.heading(filter ? categories[filter].c_str() : "Designs", 98, 214, 64, ink);
	char number[32];
	snprintf(number, sizeof(number), "%02d  /  %02d", focus + 1, count);
	text(scene, fonts.mono, number, 1820, 210, 23, paint.page_text_muted(), Align::right);
	text(scene, fonts.regular, fonts.regular.font->fit(selected.tagline, 25, 1100), 490, 209, 25, paint.page_text_muted());

	const double began = now();
	auto ensure = [&](Entry &entry) {
		if (!entry.texture) {
			entry.texture = preview(kit, hui::app::concept_registry()[entry.index]);
			if (!entry.texture) vks::tools::exitFatal("Gallery preview failed", -1);
			++loaded;
		}
	};
	// Warm one neighbouring thumbnail per settled frame, outside the active draw.
	if (age > 0.25f && loaded < (int)entries.size()) {
		for (int i = std::max(0, first - pageSize); i < std::min(first + pageSize * 2, count); ++i) {
			auto &other = entries[visible[i]];
			if (!other.texture) { ensure(other); break; }
		}
	}
	for (int i = first; i < std::min(first + pageSize, count); i++) {
		auto &entry = entries[visible[i]];
		ensure(entry);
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
	if (lastPage != first) {
		say("gallery: page %d %.2f ms, %d preview bytes", first / pageSize + 1, (now() - began) * 1000, loaded * 736 * 414 * 4);
		lastPage = first;
	}
	footer(canvas, theme, { { Button::dpad, "Browse" }, { Button::l1, "Page", Button::r1 },
		{ Button::l2, "Filter", Button::r2 }, { Button::square, "Details" }, { Button::triangle, "Patterns" },
		{ Button::cross, "Open" }, { Button::circle, "Back" } });
	const int pages = (count + pageSize - 1) / pageSize;
	for (int i = 0; i < pages; i++) {
		const bool here = i == focus / pageSize;
		scene.rounded_rect({ 1810 - (pages - i - 1) * 49.0f - (here ? 29 : 6), 1014, here ? 39.0f : 12.0f, 12 },
			6, ink.with_alpha(here ? 1.0f : 0.32f));
	}
	if (inspect) {
		const auto &d = designInfo[selection()];
		scene.rounded_rect({ 0, 0, 1920, 1080 }, 0, Color::rgb(0x030918, 0.78f));
		scene.rounded_rect({ 190, 198, 1540, 684 }, 35, theme.page);
		scene.image(entries[visible[focus]].texture, { 244, 288, 736, 414 }, hui::gfx::kCanvasUv, Color::rgb(0xffffff), 22);
		text(scene, fonts.mono, d.category, 1040, 300, 24, paint.page_text_muted());
		text(scene, fonts.semibold, fonts.semibold.font->fit(selected.name, 52, 630), 1038, 383, 52, ink);
		hui::ui::paragraph(scene, fonts.regular, selected.tagline, 1040, 447, 26, 600, 37, paint.page_text_muted(), 3);
		text(scene, fonts.semibold, d.custom, 1040, 588, 28, ink);
		text(scene, fonts.mono, d.source, 1040, 646, 21, paint.page_text_muted());
		text(scene, fonts.mono, d.starter ? std::string("--ui ") + d.id : "Gallery only", 1040, 701, 24, ink);
		draw_hints(scene, fonts, theme, { { Button::cross, "Open" }, { Button::circle, "Close" } }, 244, 794, -1, 38);
	}
	kit.renderer.begin();
	kit.renderer.draw(scene);
}

} // namespace ps5ui
