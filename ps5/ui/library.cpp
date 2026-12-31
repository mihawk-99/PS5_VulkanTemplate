// PS5 Vulkan Template - an interactive pattern library for title authors.
// Copyright (C) 2026 Mihawk
// SPDX-License-Identifier: GPL-3.0-or-later
#include "shell.hpp"
#include "core/save_file.hpp"

#ifndef PS5_APP_ROOT
#define PS5_APP_ROOT "/app0"
#endif

namespace ps5ui {
namespace {
using namespace hui;
using gfx::Align;
using gfx::Color;
using gfx::Rect;
using ui::Button;
using ui::text;

constexpr char setupPath[] = PS5_APP_ROOT "/hui/setup-demo.txt";
constexpr const char *pages[] = { "Photo shelf", "Photo grid", "Components", "Download queue", "First run" };
constexpr const char *states[] = { "Ready", "Empty", "Loading", "Error", "Disabled", "Long caption", "Missing art" };
constexpr const char *accessModes[] = { "Default", "Large type", "High contrast", "Reduced motion" };
constexpr const char *actions[] = { "Pause", "Resume", "Retry", "Restart" };
constexpr const char *statuses[] = { "Downloading", "Paused", "Connection lost", "Complete" };
constexpr const char *steps[] = { "Choose the appearance", "Select a text size", "Choose motion", "Setup complete" };
constexpr const char *options[][2] = { { "Midnight", "Daybreak" }, { "Standard", "Large" }, { "Full", "Reduced" } };
}

void Library::setPhotos(std::vector<Photo> collection)
{
	supplied = true;
	photos = std::move(collection);
	browser.move(photos, 0);
	state = photos.empty() ? empty : ready;
}

void Library::prepare(Kit &kit)
{
	if (!demo.empty()) return;
	std::string data;
	if (!ps5_run_config().frames && save::read_file(setupPath, &data, 16)) wizard.restore(data);
	for (auto photo : { Photo{ "starter", "The last light" }, Photo{ "instancing", "A distant ring" },
		Photo{ "bloom", "Close encounter" }, Photo{ "gltfloading", "Signal from orbit" },
		Photo{ "deferred", "Seven moons" }, Photo{ "computeparticles", "Stardust" } }) {
		gfx::DrawList list;
		sample_art(list, photo.id);
		kit.renderer.begin();
		kit.renderer.draw(list);
		photo.texture = kit.renderer.render_to_texture(960, 480, 960, 480);
		if (!photo.texture) vks::tools::exitFatal("Missing pattern artwork", -1);
		demo.push_back(photo);
	}
	if (!supplied) setPhotos(demo);
}

bool Library::update(const InputFrame &in, ui::Feedback &feedback)
{
	const bool ok = in.is_pressed(Action::confirm);
	const int direction = (in.nav == Direction::right) - (in.nav == Direction::left);
	const int vertical = (in.nav == Direction::down) - (in.nav == Direction::up);
	const int turn = in.is_pressed(Action::page_next) - in.is_pressed(Action::page_prev);
	const int jump = in.is_pressed(Action::jump_next) - in.is_pressed(Action::jump_prev);
	if (in.is_pressed(Action::back)) {
		feedback.play(audio::Cue::back);
		if (!browser.full) {
			access = palette = state = 0;
			return false;
		}
		browser.full = false;
		return true;
	}
	if (in.is_pressed(Action::west)) {
		access = (access + 1) % 4;
	} else if (in.is_pressed(Action::north)) {
		palette = (palette + 1) % title_themes().size();
	} else if (turn) {
		page = (page + pageCount + turn) % pageCount;
		state = ready;
		browser.full = false;
	} else if (jump && page <= controls) {
		const int total = page == controls ? disabled + 1 : stateCount;
		state = (state + total + jump) % total;
		browser.full = false;
	} else if (direction || vertical || ok) {
		if (page == setup) {
			if (ok) wizard.step = (wizard.step + 1) % 4;
			else if (wizard.step < 3) wizard.choices[wizard.step] ^= 1;
			if (!ps5_run_config().frames) saveFailed = !save_preference(setupPath, wizard.encode()).empty();
		} else if (page == downloads) {
			job = (job + 3 + vertical + direction) % 3;
			if (ok) jobs[job].activate();
		} else if (state == disabled || state == loading) {
			feedback.play(audio::Cue::error);
			return true;
		} else if (state == error || state == empty) {
			if (ok) state = ready;
		} else if (page == controls) {
			if (vertical) control = (control + 4 + vertical) % 4;
			else if (control == 1) level = ok ? 5 : std::clamp(level + direction, 0, 10);
			else if (control && (ok || direction)) checked = !checked;
			else if (ok) button.press();
		} else {
			browser.move(photos, direction + vertical * (page == grid && !browser.full ? 3 : 1));
			if (ok) browser.toggle(photos);
		}
	} else return true;
	age = 0;
	feedback.play(ok ? audio::Cue::select : audio::Cue::focus);
	return true;
}

void Library::draw(ui::Canvas &c, float dt, bool reducedMotion)
{
	auto &list = c.list;
	const auto &f = c.fonts;
	auto t = title_themes()[palette];
	if (page == setup && !palette) {
		for (const auto &candidate : title_themes()) {
			if (candidate.dark == !wizard.choices[0]) { t = candidate; break; }
		}
	}
	if (page <= grid && photos.empty()) state = empty;
	if (access == 2) {
		t.page = Color::rgb(0);
		t.surface = t.surface_high = Color::rgb(0x161616);
		t.page_text = t.text = t.text_muted = t.page_text_muted = Color::rgb(0xffffff);
		t.primary = Color::rgb(0xffe543);
		t.on_primary = Color::rgb(0);
		t.dark = true;
	}
	const float size = access == 1 || (page == setup && wizard.choices[1]) ? 34 : 26;
	const bool still = access == 3 || reducedMotion || (page == setup && wizard.choices[2]);
	age += dt;
	c.time = still ? 0 : age;
	ui::Painter paint(list, f, t);
	const Color ink = paint.page_text(), muted = paint.page_text_muted();
	const Color accent = t.primary;
	const int current = browser.index(photos);
	auto label = [&](std::string_view value, float x, float y, float width, float pixels, Color color) {
		text(list, f.semibold, f.semibold.font->fit(value, pixels, width), x, y, pixels, color);
	};
	auto art = [&](int i, Rect box, bool focus, bool example = false) {
		const auto &photo = example ? demo[i] : photos[i];
		if (focus) focus_frame(list, box, 18, t.page, ink, 1);
		if ((state == missing && i == current) || !photo.texture) {
			list.rounded_rect(box, 18, t.surface_high);
			text(list, f.semibold, "No artwork", box.cx(), box.cy() + 8, 22, t.text, Align::center);
		} else {
			list.image(photo.texture, box, gfx::kCanvasUv, Color::rgb(0xffffff), 18);
		}
	};
	list.rounded_rect({ 0, 0, 1920, 1080 }, 0, t.page);
	if (browser.full) {
		art(current, { 60, 40, 1800, 900 }, false);
		footer(c, t, { { Button::dpad, "Browse" }, { Button::circle, "Return to collection" } });
		return;
	}
	text(list, f.mono, "PATTERNS   /   0" + std::to_string(page + 1) + "   OF   05", 102, 91, 22, muted);
	text(list, f.semibold, pages[page], 98, 185, 66, ink);
	text(list, f.regular, std::string(t.name) + "     /     " + accessModes[access], 1814, 91, 25, muted, Align::right);
	const char *status = page == downloads ? "Simulation" : page == setup ? "Resumable" : states[state];
	text(list, f.semibold, status, 1814, 185, 34, ink, Align::right);
	list.line(102, 229, 1816, 229, 2, ink.with_alpha(0.16f));
	list.push_transform(1, 0, 0, 0, still ? 0 : 12 * (1 - tween::cubic_out(age / 0.16f)));
	const char *action = "Full view";
	if (page == downloads) {
		action = actions[jobs[job].status];
		for (int i = 0; i < 3; i++) {
			auto &item = jobs[i];
			item.advance(dt * 0.022f);
			const float y = 287 + 212 * i;
			const Rect box{ 105, y, 1708, 175 };
			if (job == i) focus_frame(list, box, 24, t.page, ink, 1);
			list.rounded_rect(box, 24, t.surface);
			art(i, { 128, y + 20, 270, 135 }, false, true);
			label(demo[i].caption, 445, y + 64, 720, size + 6, t.text);
			text(list, f.regular, statuses[item.status], 1582, y + 63, size, t.text, Align::right);
			text(list, f.mono, std::to_string((int)(item.progress * 100)) + "%", 1760, y + 63, size, t.text, Align::right);
			paint.progress({ 445, y + 106, 1315, 18 }, item.progress);
		}
	} else if (page == setup) {
		action = wizard.step == 3 ? "Start over" : "Continue";
		art(wizard.step, { 102, 324, 890, 445 }, false, true);
		text(list, f.semibold, steps[wizard.step], 1070, 438, 48, ink);
		if (wizard.step < 3) {
			paint.tabs({ 1070, 520, 692, 88 }, options[wizard.step], wizard.choices[wizard.step], { 1 });
		} else {
			for (int i = 0; i < 3; i++) text(list, f.regular, options[i][wizard.choices[i]], 1070, 507 + i * 54, size, ink);
		}
		paint.progress({ 1070, 693, 692, 15 }, wizard.step / 3.0f);
		if (saveFailed) text(list, f.regular, "Could not save progress", 1070, 778, size, ink);
	} else if (page == controls) {
		constexpr const char *names[] = { "Push button", "Slider", "Toggle", "Checkbox" };
		button.style.theme = t;
		button.style.reduced_motion = still;
		button.set_bounds({ 1100, 534, 560, 96 });
		button.style.text_size = size;
		button.label = state == error ? "Retry" : state == empty ? "Add item" : "Save changes";
		action = control == 1 ? "Reset" : control ? "Toggle" : "Activate";
		button.set_active(true);
		button.set_disabled(state == disabled);
		button.set_loading(state == loading);
		button.update(dt);
		text(list, f.semibold, names[control], 106, 386, 60, ink);
		text(list, f.mono, control ? "ui/widgets.hpp" : "ui/components/button.hpp", 109, 449, 26, muted);
		for (int i = 0; i < 5; i++) {
			list.circle(131, 538 + i * 68, i == state ? 12 : 4, i == state ? ink : muted);
			text(list, f.regular, states[i], 164, 548 + i * 68, size, ink);
		}
		list.rounded_rect({ 956, 318, 848, 519 }, 32, t.surface);
		text(list, f.regular, "Up / Down to switch controls", 1380, 778, 25, t.text, Align::center);
		const ui::Look look{ 1, 0, state == disabled };
		if (!control) button.draw(c);
		else if (state == loading) paint.progress({ 1100, 552, 560, 24 }, 0.45f);
		else if (state == error || state == empty)
			text(list, f.semibold, button.label, 1380, 585, size, t.text, Align::center);
		else if (control == 1) {
			paint.slider({ 1100, 546, 560, 64 }, level / 10.0f, look);
			text(list, f.mono, std::to_string(level * 10) + "%", 1380, 482, size, t.text, Align::center);
		} else if (control == 2) paint.toggle({ 1300, 535, 160, 86 }, checked, look);
		else paint.checkbox({ 1337, 535, 86, 86 }, checked, look);
	} else if (state == empty || state == error || state == loading) {
		action = state == empty ? "Show collection" : state == error ? "Retry" : "Please wait";
		art(3, { 720, 330, 480, 240 }, false, true);
		text(list, f.semibold, state == empty ? "No photos yet" : state == error ? "Could not load photos" :
			"Loading photos...", 960, 695, 52, ink, Align::center);
	} else {
		const std::string_view caption = state == longText ?
			"Evening on the northern shore, just before the last ferry crosses the bay and the lights come on" :
			std::string_view(photos[current].caption);
		if (state == disabled) {
			list.push_opacity(0.48f);
			action = "Unavailable";
		}
		if (page == shelf) {
			art(current, { 104, 274, 882, 441 }, false);
			text(list, f.mono, "COLLECTION    /    " + std::to_string(current + 1) + " OF " + std::to_string(photos.size()), 1060, 404, 24, muted);
			ui::paragraph(list, f.semibold, caption, 1056, 494, size + 24, 740, size + 36, ink, 4);
		}
		const int first = current / 6 * 6;
		for (int i = first; i < std::min(first + 6, (int)photos.size()); i++) {
			const float x = 106 + (page == shelf ? (i % 6) * 289 : (i % 3) * 583);
			const float y = page == shelf ? 770 : 274 + (i % 6 / 3) * 344;
			const float w = page == shelf ? 260 : 540;
			art(i, { x, y, w, w / 2 }, i == current);
			if (page == grid) label(i == current ? caption : photos[i].caption, x, y + 320, w, size, ink);
		}
		if (state == disabled) list.pop_opacity();
	}
	list.pop_transform();
	if (page >= downloads) {
		footer(c, t, { { Button::l1, "Pattern", Button::r1 }, { Button::dpad, "Choose" },
			{ Button::triangle, "Palette" }, { Button::square, "Access" }, { Button::cross, action }, { Button::circle, "Back" } });
		return;
	}
	if (state == loading || state == disabled || (page <= grid && photos.empty())) {
		footer(c, t, { { Button::l1, "Pattern", Button::r1 }, { Button::l2, "State", Button::r2 },
			{ Button::triangle, "Palette" }, { Button::square, "Access" }, { Button::circle, "Back" } });
		return;
	}
	footer(c, t, { { Button::l1, "Pattern", Button::r1 }, { Button::l2, "State", Button::r2 },
		{ Button::triangle, "Palette" }, { Button::square, "Access" }, { Button::cross, action }, { Button::circle, "Back" } });
}

} // namespace ps5ui
