/*
 * PS5 Vulkan Template - the start screen: Samples, Designs or Themes, drawn with the UI kit.
 *
 * The samples title opens on it when it has the UI module. Samples leads to the
 * menu of Vulkan samples, Designs to the kit's gallery of designs (uikit), Themes
 * to the picker of the title's theme, and each comes back here. Like the menu,
 * it is a program on the base class that ends once a choice is made, so what
 * runs next starts on a device of its own. It wears the title's theme; its
 * cards' artwork is drawn by the kit at start-up (render_to_texture).
 *
 * Copyright (C) 2026 Mihawk
 * SPDX-License-Identifier: GPL-3.0-or-later
 */

#include "shell.hpp"

#include <cmath>

namespace {

using hui::gfx::Color;
using hui::gfx::Rect;

enum Item { samplesItem, designsItem, themesItem, quitItem, itemCount };
constexpr int cardCount = 3;

using hui::gfx::Align;
using hui::gfx::DrawList;
using hui::ui::Button;
using hui::ui::text;

constexpr const char *titles[] = { "Samples", "Designs", "Themes" };
constexpr uint32_t backgrounds[] = { 0x962846, 0x075568, 0x472583 };
constexpr uint32_t highlights[] = { 0xff9553, 0x39dbc6, 0xbb82ff };

void sparkle(DrawList &list, float x, float y, float r, Color ink)
{
	const float points[] = { x, y - r, x + r * 0.24f, y - r * 0.24f, x + r * 0.8f, y,
		x + r * 0.24f, y + r * 0.24f, x, y + r, x - r * 0.24f, y + r * 0.24f,
		x - r * 0.8f, y, x - r * 0.24f, y - r * 0.24f };
	list.polygon(points, 8, ink);
}

// The three shelf illustrations share a 600 x 420 canvas. The two studio
// illustrations also float in the large preview above their cards.
void illustration(DrawList &list, int item, float time)
{
	const Color white = Color::rgb(0xfff8ed), night = Color::rgb(0x182340);
	const Color yellow = Color::rgb(0xffc65b), coral = Color::rgb(0xff6265);
	const Color mint = Color::rgb(0x6aefd3);
	const float bob = 7 * std::sin(1.4f * time);
	list.push_transform(1, 0, 0, 0, bob);
	if (item == samplesItem) {
		for (int i = 0; i < 3; i++) {
			const float y = 269 - i * 79.0f;
			const float top[] = { 110,y, 300,y-94, 490,y, 300,y+94 };
			const float left[] = { 110,y, 300,y+94, 300,y+135, 110,y+41 };
			const float right[] = { 490,y, 300,y+94, 300,y+135, 490,y+41 };
			const Color layer[] = { Color::rgb(0xec4162), Color::rgb(0xff8542), yellow };
			list.polygon(left, 4, layer[i]);
			list.polygon(right, 4, mix(layer[i], night, 0.46f));
			list.polygon(top, 4, mix(layer[i], white, i == 2 ? 0.62f : 0.18f));
		}
	} else if (item == designsItem) {
		list.rotated_rect({ 65, 75, 342, 282 }, 34, -0.25f, mint);
		list.rotated_rect({ 150, 65, 348, 294 }, 34, 0.20f, yellow);
		list.shadow({ 122, 84, 350, 280 }, 36, 38, night.with_alpha(0.42f));
		list.rounded_rect({ 122, 70, 350, 280 }, 36, white);
		for (int i = 0; i < 3; i++) {
			list.circle(157 + 23 * i, 100, 7, i == 0 ? coral : i == 1 ? yellow : mint);
		}
		list.gradient_rect({ 146, 126, 302, 131 }, 18, Color::rgb(0xff6656), yellow);
		list.circle(297, 196, 45, white);
		list.triangle({ 284, 177, 34, 38 }, coral, 0, 1.5708f);
		list.line(156, 290, 294, 290, 14, night);
		list.line(156, 318, 241, 318, 10, night.with_alpha(0.28f));
		list.rounded_rect({ 365, 282, 83, 40 }, 20, Color::rgb(0x12b79a));
		list.circle(426, 302, 14, white);
	} else {
		list.ring(300, 210, 193, 1.8f, white.with_alpha(0.46f));
		list.gradient_rect({ 146, 56, 308, 308 }, 154, Color::rgb(0xffbd7b), Color::rgb(0xf43282));
		list.arc(300, 210, 137, 8, 5.12f, 0.83f, white.with_alpha(0.72f));
		// A tilted orbital band passes behind the planet on its upper half.
		for (int i = 0; i < 80; i++) {
			const float a = i * 0.07854f;
			const float x = 247 * std::cos(a), y = 65 * std::sin(a);
			if (y < 0 && x * x + y * y < 151 * 151) {
				continue;
			}
			const float u = 247 * std::cos(a + 0.07854f), v = 65 * std::sin(a + 0.07854f);
			list.line(300 + x, 210 + y - 0.28f * x, 300 + u, 210 + v - 0.28f * u, 16, white);
		}
		list.circle(119, 117 + bob, 30, mint);
		list.circle(481, 308 - bob, 24, yellow);
	}
	sparkle(list, 80, 222, 24, white);
	sparkle(list, 504, 67, 31, white);
	sparkle(list, 521, 352, 14, white);
	list.pop_transform();
}

class StartScreen : public ps5ui::KitExample
{
public:
	int chosen{ -2 }; // -2: still choosing, -1: Quit, else samplesItem, designsItem or themesItem
	int focus;
	int lastCard; // where the focus goes back to from Quit
	hui::tween::Spring shown[itemCount];
	uint32_t art[cardCount]{};
	char counts[cardCount][48]{};
	const hui::ui::Theme &theme = ps5ui::active_theme();
	hui::gfx::DrawList scene;
	hui::ui::Feedback feedback;
	float clock{ 0.0f };

	explicit StartScreen(int selected)
		: focus(selected >= samplesItem && selected < cardCount ? selected : samplesItem), lastCard(focus)
	{
		title = PS5_TITLE_NAME;
		name = "start";
		settings.overlay = false;
		ps5.ownOverlay = true;
		defaultClearColor = { { 0.0f, 0.0f, 0.0f, 1.0f } };
	}

	void prepare() override
	{
		VulkanExampleBase::prepare();
		prepareKit({ .music = false, .covers = false });
		int programs = 0;
		for (size_t i = 0; i < ps5SampleCount; i++) {
			programs += ps5Samples[i].inMenu;
		}
		snprintf(counts[0], sizeof(counts[0]), "%d PROGRAMS", programs);
		snprintf(counts[1], sizeof(counts[1]), "%zu DESIGNS", hui::app::concept_registry().size());
		snprintf(counts[2], sizeof(counts[2]), "%zu THEMES", ps5ui::title_themes().size());
		makeArt();
		for (int i = 0; i < itemCount; i++) {
			shown[i].snap(i == focus ? 1.0f : 0.0f);
		}
		prepared = true;
	}

	void makeArt()
	{
		DrawList list;
		for (int i = 0; i < cardCount; i++) {
			list.clear();
			const Color base = Color::rgb(backgrounds[i]);
			const Color light = Color::rgb(highlights[i]);
			list.gradient_rect_h({ 0, 0, 540, 226 }, 0, base, light);
			for (int j = 0; j < 4; j++) {
				list.ring(411, 113, 122 + 31 * j, 1.7f, Color::rgb(0xffffff, 0.15f));
			}
			list.push_transform(0.45f, 0, 0, 272, 19);
			illustration(list, i, 0);
			list.pop_transform();
			kit.renderer.begin();
			kit.renderer.draw(list);
			art[i] = kit.renderer.render_to_texture(1080, 452, 540, 226);
			if (!art[i]) {
				vks::tools::exitFatal("Could not draw the start screen artwork", -1);
			}
		}
	}

	void move(int to)
	{
		if (to == focus) {
			return;
		}
		feedback.play(hui::audio::Cue::focus, 1.0f, to < cardCount ? 0.35f * (float)(to - 1) : 0.0f);
		focus = to;
		if (focus < cardCount) {
			lastCard = focus;
		}
	}

	void update(float dt)
	{
		feedback.clear();
		const auto input = ps5.frameBudget ? kit.scripted("start", ps5.framesDrawn) : kit.input();
		clock += dt;
		const bool onCards = focus < cardCount;
		if ((input.nav == hui::Direction::left || input.is_pressed(hui::Action::page_prev)) && onCards && focus > 0) {
			move(focus - 1);
		} else if ((input.nav == hui::Direction::right || input.is_pressed(hui::Action::page_next)) && onCards && focus < cardCount - 1) {
			move(focus + 1);
		} else if (input.nav == hui::Direction::down && onCards) {
			move(quitItem);
		} else if (input.nav == hui::Direction::up && !onCards) {
			move(lastCard);
		} else if (input.nav != hui::Direction::none && !input.nav_repeat) {
			feedback.play(hui::audio::Cue::error, 1.0f, 0.0f, 0.5f);
		}
		if (input.is_pressed(hui::Action::confirm)) {
			feedback.play(hui::audio::Cue::select);
			chosen = focus == quitItem ? -1 : focus;
		}
		for (int i = 0; i < itemCount; i++) {
			shown[i].target = i == focus ? 1.0f : 0.0f;
			shown[i].update(dt, theme.omega);
		}
		kit.play(feedback, theme.sounds);
		kit.tick(dt);
	}

	void hero(hui::ui::Painter &paint, int index, float amount)
	{
		if (amount < 0.001f && index != lastCard) {
			return;
		}
		const Color ink = paint.page_text();
		const Color page = theme.page;
		const Color highlight = Color::rgb(highlights[index]);
		scene.push_opacity(amount);
		if (index == samplesItem) {
			ps5ui::landscape(scene, { 610, 0, 1310, 720 }, theme, clock);
			scene.gradient_rect_h({ 610, 0, 584, 720 }, 0, page, page.with_alpha(0));
			scene.gradient_rect({ 610, 470, 1310, 203 }, 0, page.with_alpha(0), page);
			scene.rounded_rect({ 610, 672, 1310, 48 }, 0, page);
			scene.gradient_rect({ 610, 0, 1310, 158 }, 0, page, page.with_alpha(0));
		} else {
			scene.glow({ 1130, 180, 494, 382 }, 191, 312, highlight.with_alpha(0.33f));
			for (int i = 0; i < 45; i++) {
				const float x = 915 + i * 199 % 911, y = 139 + i * 277 % 458;
				sparkle(scene, x, y, 3 + i % 9, ink.with_alpha(0.18f + 0.12f * std::sin(i + clock)));
			}
			scene.push_transform(1.24f, 0, 0, 978 + (1 - amount) * 50, 114);
			illustration(scene, index, clock);
			scene.pop_transform();
		}
		scene.pop_opacity();
		// Cross-fade the pictures, but never superimpose two sets of lettering.
		if (index != lastCard) {
			return;
		}
		scene.push_opacity(0.45f + 0.55f * amount);
		scene.push_transform(1, 0, 0, 0, 18 * (1 - amount));
		const char *descriptions[] = {
			"Explore Vulkan 1.4 in motion, from real-time shadows to ray queries.",
			"Try interactive layouts, from a music player to a full-screen dashboard.",
			"Choose a look for Home, the sample browser and your settings windows."
		};
		const char *actions[] = { "Browse samples", "Open gallery", "Choose theme" };
		const auto &fonts = kit.fonts;
		scene.gradient_rect_h({ 104, 218, 60, 6 }, 3, Color::rgb(0xff505b), highlight);
		text(scene, fonts.semibold, counts[index], 181, 229, 22, ink, Align::left, 2.5f);
		const float size = std::min(112.0f, 61500.0f / paint.heading_width(titles[index], 100));
		paint.heading(titles[index], 98, 349, size, ink);
		hui::ui::paragraph(scene, fonts.regular, descriptions[index], 105, 420, 32, 627, 45, paint.page_text_muted(), 2);
		const char *action = focus == quitItem ? "Quit title" : actions[index];
		const float w = fonts.semibold.measure(action, 26) + 114;
		scene.push_opacity(1 - 0.62f * shown[quitItem].value);
		scene.rounded_rect({ 104, 519, w, 76 }, 38, ink);
		hui::ui::draw_button(scene, fonts, hui::ui::GlyphStyle::mono(ink, page), Button::cross, 128, 557, 37);
		text(scene, fonts.semibold, action, 181, 566, 26, page);
		scene.pop_opacity();
		scene.pop_transform();
		scene.pop_opacity();
	}

	void compose()
	{
		scene.clear();
		hui::ui::Canvas canvas{ scene, kit.fonts, 0, clock };
		hui::ui::Painter paint(scene, kit.fonts, theme);
		const Color ink = paint.page_text();
		const Color white = Color::rgb(0xffffff);
		scene.rounded_rect({ 0, 0, 1920, 1080 }, 0, theme.page);
		const float enter = hui::tween::cubic_out(clock / 0.44f);
		scene.push_opacity(enter);
		for (int i = 0; i < cardCount; i++) {
			hero(paint, i, shown[i].value + (i == lastCard ? shown[quitItem].value : 0.0f));
		}
		ps5ui::masthead(canvas, theme, theme);
		scene.pop_opacity();

		for (int i = 0; i < cardCount; i++) {
			const float focusAmount = shown[i].value;
			const float rise = hui::tween::cubic_out((clock - 0.06f * i) / 0.4f);
			const Rect r{ 108 + i * 582.0f, 687, 540, 226 };
			scene.push_opacity(rise);
			scene.push_transform(1 + 0.022f * focusAmount, r.cx(), r.cy(), 0, 48 * (1 - rise) - 6 * focusAmount);
			scene.shadow({ r.x, r.y + 9, r.w, r.h }, 28, 28, Color::rgb(0x050c23, 0.22f));
			ps5ui::focus_frame(scene, r, 28, theme.page, ink, focusAmount);
			scene.image(art[i], r, hui::gfx::kCanvasUv, white, 28);
			text(scene, kit.fonts.semibold, titles[i], r.x + 36, r.y + 132, 47, white, Align::left, -1.2f);
			scene.pop_transform();
			scene.pop_opacity();
		}
		if (focus == quitItem) {
			ps5ui::footer(canvas, theme, { { Button::dpad, "Navigate" }, { Button::cross, "Quit" } });
		} else {
			ps5ui::footer(canvas, theme, { { Button::dpad, "Navigate" }, { Button::cross, "Select" },
				{ Button::l1, "Switch section", Button::r1 } });
		}
		const float quitFocus = shown[quitItem].value;
		const Rect quitBounds{ 1650, 990, 170, 60 };
		scene.rounded_rect(quitBounds, 30, ink.with_alpha(0.09f + 0.91f * quitFocus));
		const Color quitInk = mix(ink, theme.page, quitFocus);
		scene.arc(1694, 1021, 13, 3.5f, 0.62f, 5.04f, quitInk);
		scene.line(1694, 1006, 1694, 1018, 3.5f, quitInk);
		text(scene, kit.fonts.semibold, "Quit", 1723, 1029, 26, quitInk);
		kit.renderer.begin();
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
		if (chosen != -2) {
			quit = true;
		}
	}

	~StartScreen() override
	{
		if (device) {
			vkDeviceWaitIdle(device);
		}
	}
};

} // namespace

int ps5_run_start(int selected, uint32_t frameBudget, const std::string &screenshotPath)
{
	StartScreen *start = new StartScreen(selected);
	start->benchmark.active = frameBudget > 0;
	start->ps5.frameBudget = frameBudget;
	start->ps5.screenshotPath = screenshotPath;
	int chosen = -1;
	try {
		start->initVulkan();
		start->prepare();
		start->renderLoop();
		chosen = frameBudget ? -1 : start->chosen;
	} catch (const std::exception &e) {
		say("start screen: %s", e.what());
	}
	if (start->vulkanDevice) {
		vkDeviceWaitIdle(start->vulkanDevice->logicalDevice);
	}
	delete start;
	return chosen;
}
