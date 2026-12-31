/*
 * PS5 Vulkan Template - browse the title's themes. Preview follows focus,
 * the check follows CROSS and CIRCLE leaves the last confirmed choice in use.
 *
 * Copyright (C) 2026 Mihawk
 * SPDX-License-Identifier: GPL-3.0-or-later
 */

#include "shell.hpp"

#include <cmath>

namespace {

using hui::gfx::Align;
using hui::gfx::Color;
using hui::gfx::Rect;
using hui::ui::Button;
using hui::ui::Theme;
using hui::ui::text;
using hui::audio::Cue;

constexpr int columns = 4, perPage = columns * 3;

class ThemePicker : public ps5ui::KitExample
{
public:
	bool done{ false };
	const std::span<const Theme> themes = ps5ui::title_themes();
	int current = ps5ui::active_theme_index();
	int focus = current;
	hui::gfx::DrawList scene;
	hui::ui::Feedback feedback;
	float clock{ 0.0f };
	float applied{ 0.0f };
	bool saved{ true };
	hui::tween::Spring lift[perPage];

	ThemePicker()
	{
		title = PS5_TITLE_NAME;
		name = "themes";
		settings.overlay = false;
		ps5.ownOverlay = true;
	}

	void prepare() override
	{
		VulkanExampleBase::prepare();
		prepareKit({ .music = false, .covers = false });
		lift[focus % perPage].snap(1);
		prepared = true;
	}

	void update(float dt)
	{
		feedback.clear();
		const auto input = ps5.frameBudget ? kit.scripted("themes", ps5.framesDrawn) : kit.input();
		clock += dt;
		applied = std::max(0.0f, applied - dt);
		int next = focus;
		const int count = (int)themes.size();
		if (input.is_pressed(hui::Action::back)) {
			done = true;
			feedback.play(Cue::back);
		} else if (input.is_pressed(hui::Action::confirm)) {
			saved = ps5ui::set_active_theme(focus);
			current = focus;
			applied = 2.0f;
			feedback.play(saved ? Cue::saved : Cue::error);
		} else if (input.is_pressed(hui::Action::page_prev)) {
			next = focus >= perPage ? focus - perPage : focus;
		} else if (input.is_pressed(hui::Action::page_next)) {
			if ((focus / perPage + 1) * perPage < count) {
				next = std::min(focus + perPage, count - 1);
			}
		} else if (input.nav == hui::Direction::left) {
			next--;
		} else if (input.nav == hui::Direction::right) {
			next++;
		} else if (input.nav == hui::Direction::up) {
			next -= columns;
		} else if (input.nav == hui::Direction::down) {
			next += columns;
		}
		if (next < 0 || next >= count) {
			if (!input.nav_repeat) {
				feedback.play(Cue::error, 1, 0, 0.5f);
			}
		} else if (next != focus) {
			const bool page = next / perPage != focus / perPage;
			feedback.play(page ? Cue::tab : Cue::focus, 1, (next % columns - 1.5f) * 0.21f);
			focus = next;
			applied = 0;
			if (page) {
				for (auto &spring : lift) {
					spring.snap(0);
				}
			}
		}
		for (int i = 0; i < perPage; i++) {
			lift[i].target = i == focus % perPage ? 1 : 0;
			lift[i].update(dt, themes[focus].omega);
		}
		kit.play(feedback, themes[focus].sounds);
		kit.tick(dt);
	}

	void tile(int index, Color ink)
	{
		const int slot = index % perPage;
		const Theme &t = themes[index];
		const float amount = lift[slot].value;
		const float x = 108 + 273 * (slot % columns), y = 270 + 232 * (slot / columns);
		const Rect card{ x, y, 239, 190 };
		const float radius = t.corner == hui::ui::Corner::round ? std::min(t.radius_card, 19.0f) : 0.0f;
		scene.push_transform(1 + 0.016f * amount, card.cx(), card.cy(), 0, -3 * amount);
		scene.shadow({ x, y + 6, card.w, card.h }, radius, 17, Color::rgb(0x060e23, 0.15f));
		ps5ui::focus_frame(scene, card, radius, themes[focus].page, ink, amount);
		// The page, a raised surface and the primary action, at miniature scale.
		// Flatten transparent panels onto their own page, not the one behind the grid.
		scene.rounded_rect(card, radius, t.page);
		scene.rounded_rect(card, radius, t.surface);
		scene.push_clip({ x, y, card.w, 123 });
		scene.gradient_rect({ x, y, card.w, 157 }, radius, t.page, mix(t.page, t.primary, 0.78f));
		const float sun = x + 152 + (index * 29 % 47);
		const Color light = t.dark ? Color::rgb(0xffefbc) : t.accent;
		scene.circle(sun, y + 49, 25, light);
		const std::string_view id = t.id;
		if (id == "dune") {
			for (int i = 0; i < 16; i++) {
				const float a = i * 0.392699f;
				scene.line(sun + 30 * std::cos(a), y + 49 + 30 * std::sin(a),
					sun + 38 * std::cos(a), y + 49 + 38 * std::sin(a), 3, light);
			}
		}
		if (t.dark) {
			scene.circle(sun - 10, y + 40, 21, mix(t.page, t.primary, 0.18f));
			for (int i = 0; i < 12; i++) {
				scene.circle(x + 18 + i * 41 % 196, y + 13 + (i * 37 + index) % 59, 1.8f, light.with_alpha(0.8f));
			}
		}
		const float peak = x + 60 + (index * 41 % 64);
		scene.triangle({ peak - 111, y + 33, 222, 99 }, t.primary);
		scene.triangle({ peak - 34, y + 33, 68, 31 }, t.on_primary);
		scene.triangle({ x + 68, y + 73, 222, 74 }, mix(t.primary, t.text, 0.38f));
		scene.triangle({ x - 67, y + 72, 222, 85 }, mix(t.primary, t.text, 0.71f));
		if (id == "grove") {
			for (int i = 0; i < 11; i++) {
				const float h = 18 + (i * 17) % 31;
				scene.triangle({ x + 22.0f * i, y + 124 - h, 27, h }, t.text);
			}
		} else if (id == "petal") {
			for (int i = 0; i < 24; i++) {
				scene.rotated_rect({ x + 8 + (i * 53) % 217, y + 9 + (i * 31) % 106, 11, 6 }, 3,
					1.2f * i, Color::rgb(i % 2 ? 0xffacc5 : 0xff6590, 0.9f));
			}
		}
		scene.pop_clip();
		scene.bordered_rect(card, radius, ink.with_alpha(0), 1.6f, ink.with_alpha(0.14f));
		const auto &font = kit.fonts.semibold;
		const float size = std::min(24.0f, 18400.0f / font.measure(t.name, 100));
		text(scene, font, t.name, x + 17, y + 165, size, t.text);
		if (index == current) {
			scene.circle(x + 210, y + 156, 16, t.text);
			scene.line(x + 203, y + 156, x + 208, y + 161, 3.2f, t.page);
			scene.line(x + 208, y + 161, x + 218, y + 151, 3.2f, t.page);
		}
		scene.pop_transform();
	}

	void preview(hui::ui::Painter &paint)
	{
		const Theme &t = themes[focus];
		paint.panel({ 1220, 264, 600, 663 });
		ps5ui::landscape(scene, { 1244, 288, 552, 248 }, t, clock);
		const float size = std::min(43.0f, 50400.0f / paint.heading_width(t.name, 100));
		paint.heading(t.name, 1261, 602, size, t.text);
		paint.body(kit.fonts.regular.font->fit(t.family, 22, 510), 1263, 641, 22, t.text_muted);
		scene.line(1264, 668, 1776, 668, 1.5f, t.text.with_alpha(0.14f));
		paint.label("Shadows", 1262, 724, 25, t.text);
		paint.toggle({ 1697, 692, 78, 42 }, 1, {});
		paint.label("Exposure", 1262, 793, 25, t.text);
		paint.slider({ 1456, 767, 318, 36 }, 0.63f, {});
		const bool selected = focus == current;
		const char *label = !selected ? "Apply theme" : !saved ? "Session only" : applied > 0 ? "Applied" : "In use";
		paint.button({ 1262, 834, 254, 60 }, label, hui::ui::ButtonKind::primary, {});
		const Color swatches[] = { t.page, t.surface_high, t.primary, t.accent, t.text };
		for (int i = 0; i < 5; i++) {
			scene.circle(1583 + i * 44, 864, 18, swatches[i]);
			scene.ring(1583 + i * 44, 864, 18, 1.6f, t.text.with_alpha(0.28f));
		}
	}

	void compose()
	{
		const Theme &theme = themes[focus];
		const auto glass = kit.renderer.glass_texture();
		scene.clear();
		hui::ui::Canvas canvas{ scene, kit.fonts, glass, clock };
		hui::ui::Painter paint(scene, kit.fonts, theme, glass);
		ps5ui::masthead(canvas, theme, themes[current]);
		paint.heading("Themes", 98, 210, 70, paint.page_text());
		char count[48];
		snprintf(count, sizeof(count), "%02d / %02zu", focus + 1, themes.size());
		text(scene, kit.fonts.mono, count, 1166, 204, 23, paint.page_text_muted(), Align::right);
		text(scene, kit.fonts.semibold, "LIVE PREVIEW", 1222, 204, 21, paint.page_text_muted(), Align::left, 2);
		const int first = focus / perPage * perPage;
		for (int i = first; i < std::min(first + perPage, (int)themes.size()); i++) {
			tile(i, paint.page_text());
		}
		preview(paint);
		ps5ui::footer(canvas, theme, { { Button::dpad, "Preview" }, { Button::l1, "Page", Button::r1 },
			{ Button::cross, "Apply" }, { Button::circle, "Back" } });
		const int pages = ((int)themes.size() + perPage - 1) / perPage;
		for (int i = 0; i < pages; i++) {
			const bool here = i == focus / perPage;
			scene.rounded_rect({ 1810 - (pages - i - 1) * 49.0f - (here ? 29 : 6), 1014, here ? 39.0f : 12.0f, 12 },
				6, paint.page_text().with_alpha(here ? 1.0f : 0.32f));
		}
		hui::gfx::BackdropSpec backdrop = theme.backdrop;
		backdrop.time = clock;
		kit.renderer.begin();
		kit.renderer.backdrop(backdrop);
		if (theme.style == hui::ui::SurfaceStyle::glass) {
			kit.renderer.glass();
		}
		kit.renderer.draw(scene);
	}

	void render() override
	{
		if (!prepared) {
			return;
		}
		prepareFrame();
		update(std::min(frameTimer, 0.05f));
		compose();
		buildKitCommandBuffer();
		submitFrame();
		if (done) {
			quit = true;
		}
	}

	~ThemePicker() override
	{
		if (device) {
			vkDeviceWaitIdle(device);
		}
	}
};

} // namespace

void ps5_run_theme_picker(uint32_t frameBudget, const std::string &screenshotPath)
{
	ThemePicker *picker = new ThemePicker();
	picker->benchmark.active = frameBudget > 0;
	picker->ps5.frameBudget = frameBudget;
	picker->ps5.screenshotPath = screenshotPath;
	try {
		picker->initVulkan();
		picker->prepare();
		picker->renderLoop();
	} catch (const std::exception &e) {
		say("themes: %s", e.what());
	}
	if (picker->vulkanDevice) {
		vkDeviceWaitIdle(picker->vulkanDevice->logicalDevice);
	}
	delete picker;
}
