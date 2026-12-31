/*
 * PS5 Vulkan Template - the Samples menu, drawn with the UI kit in the title's theme.
 *
 * With the UI module, ps5_run_launcher (launcher.cpp) hands over to this menu:
 * the samples proven on the console in a themed list, the focused one described
 * beside it, and Back (to the start screen) or Quit at the foot. Like the menu it
 * replaces, it is a program on the base class that ends once a choice is made.
 *
 * Copyright (C) 2026 Mihawk
 * SPDX-License-Identifier: GPL-3.0-or-later
 */

#include "shell.hpp"

namespace {

using hui::gfx::Align;
using hui::gfx::Color;
using hui::gfx::Rect;
using hui::ui::Button;
using hui::ui::text;

class SamplesMenu : public ps5ui::KitExample
{
public:
	int chosen{ -2 }; // -2: still choosing, -1: the last row, else an index in ps5Samples
	int selected;
	std::string message;
	const char *leave;
	std::vector<int> entries; // ps5Samples indices, in menu order
	const hui::ui::Theme &theme = ps5ui::active_theme();
	hui::ui::ListView list;
	hui::gfx::DrawList scene;
	hui::ui::Feedback feedback;
	std::vector<uint32_t> covers;
	float clock{ 0.0f };
	float age{ 0.0f };

	SamplesMenu(int selected, const std::string &message, const char *leave)
		: selected(selected), message(message), leave(leave)
	{
		title = PS5_TITLE_NAME;
		name = "samplesmenu";
		settings.overlay = false;
		ps5.ownOverlay = true;
		for (size_t i = 0; i < ps5SampleCount; i++) {
			if (ps5Samples[i].inMenu) {
				entries.push_back((int)i);
			}
		}
	}

	void prepare() override
	{
		VulkanExampleBase::prepare();
		prepareKit({ .music = false, .covers = false });
		std::vector<hui::ui::ListItem> rows;
		int focus = 0;
		for (size_t row = 0; row < entries.size(); row++) {
			const Ps5Sample &sample = ps5Samples[entries[row]];
			hui::ui::ListItem item;
			item.title = sample.title;
			item.subtitle = sample.description;
			item.tag = entries[row];
			rows.push_back(item);
			if (entries[row] == selected) {
				focus = (int)row;
			}
		}
		hui::ui::ListItem last;
		last.title = leave;
		last.tag = -1;
		rows.push_back(last);
		// Bake the art once, before the first frame. The list thumbnails and
		// the large preview share the same textures, owned by the renderer.
		for (const int entry : entries) {
			scene.clear();
			ps5ui::sample_art(scene, ps5Samples[entry].id);
			kit.renderer.begin();
			kit.renderer.draw(scene);
			const auto image = kit.renderer.render_to_texture(1440, 720, 960, 480);
			if (!image) {
				vks::tools::exitFatal("Could not draw a sample cover", -1);
			}
			covers.push_back(image);
		}
		list.style.theme = theme;
		list.style.row_height = 87;
		list.style.gap = 9;
		list.style.entrance_step = 0.012f;
		list.style.highlight.kind = hui::ui::HighlightKind::fill;
		list.style.highlight.radius = 19;
		list.content = [this](hui::ui::Canvas &canvas, const Rect &r, const hui::ui::ListItem &item, int index, float f) {
			const Color ink = theme.page_text.a ? theme.page_text : theme.text;
			const Color color = mix(ink, theme.on_primary, f);
			const float x = r.x + 18 + 5 * f;
			if (item.tag >= 0) {
				canvas.list.image(covers[index], { x, r.cy() - 30, 120, 60 }, hui::gfx::kCanvasUv, Color::rgb(0xffffff), 11);
			} else {
				canvas.list.line(x + 42, r.cy(), x + 78, r.cy(), 4, color);
				canvas.list.line(x + 42, r.cy(), x + 54, r.cy() - 12, 4, color);
				canvas.list.line(x + 42, r.cy(), x + 54, r.cy() + 12, 4, color);
			}
			const auto &font = kit.fonts.semibold;
			text(scene, font, font.font->fit(item.title, 27, r.w - 240), x + 144, r.cy() + 9, 27, color);
			if (item.tag >= 0) {
				char number[16];
				snprintf(number, sizeof(number), "%02d", index + 1);
				text(scene, kit.fonts.mono, number, r.x + r.w - 29, r.cy() + 8, 22, color.with_alpha(0.67f), Align::right);
			}
		};
		list.set_items(rows);
		list.set_bounds({ 100, 264, 710, 663 });
		list.set_focus(focus);
		list.enter();
		prepared = true;
	}

	void update(float dt)
	{
		feedback.clear();
		hui::InputFrame input = kit.input();
		if (ps5.frameBudget) {
			input = kit.scripted("launcher", ps5.framesDrawn);
		}
		clock += dt;
		const hui::ui::Event event = list.handle(input, feedback);
		age = event == hui::ui::Event::moved ? 0.0f : age + dt;
		if (event == hui::ui::Event::activated) {
			chosen = list.items()[list.focus()].tag;
		} else if (event == hui::ui::Event::cancelled || input.is_pressed(hui::Action::back)) {
			chosen = -1;
		}
		list.update(dt);
		kit.play(feedback, theme.sounds);
		kit.tick(dt);
	}

	void compose()
	{
		scene.clear();
		const auto glass = kit.renderer.glass_texture();
		hui::ui::Canvas canvas{ scene, kit.fonts, glass, clock };
		hui::ui::Painter paint(scene, kit.fonts, theme, glass);
		ps5ui::masthead(canvas, theme, theme);
		paint.heading("Samples", 98, 210, 70, paint.page_text());
		char device[200];
		snprintf(device, sizeof(device), "%s    /    Vulkan %u.%u.%u    /    %u x %u", deviceProperties.deviceName,
			VK_API_VERSION_MAJOR(deviceProperties.apiVersion), VK_API_VERSION_MINOR(deviceProperties.apiVersion),
			VK_API_VERSION_PATCH(deviceProperties.apiVersion), width, height);
		paint.body(kit.fonts.regular.font->fit(device, 23, 1060), 1820, 207, 23, paint.page_text_muted(), Align::right);
		list.draw(canvas);

		const auto &item = list.items()[list.focus()];
		const bool sample = item.tag >= 0;
		const Rect panel{ 880, 264, 940, 663 };
		paint.panel(panel);
		const Rect cover{ 900, 284, 900, 420 };
		scene.push_clip(cover);
		if (sample) {
			const float zoom = 1 + 0.04f * (1 - hui::tween::cubic_out(age / 0.36f));
			scene.push_transform(zoom, cover.cx(), cover.cy(), 0, 0);
			scene.image(covers[list.focus()], cover, { 0, 0.96667f, 1, -0.93334f }, Color::rgb(0xffffff),
				std::min(theme.radius_card, 20.0f));
			scene.pop_transform();
		} else {
			ps5ui::landscape(scene, cover, theme, clock);
		}
		scene.pop_clip();
		const float size = std::min(43.0f, 84600.0f / paint.heading_width(item.title, 100));
		paint.heading(item.title, 923, 776, size, theme.text);
		const bool back = strcmp(leave, "Back") == 0;
		const std::string description = sample ? item.subtitle : back ? "Return to the start screen" : "Close the title";
		hui::ui::paragraph(scene, kit.fonts.regular, description, 924, 829, 26, 852, 36, theme.text_muted, 3);

		if (!message.empty()) {
			// Keep the failure visible as I browse without covering the new description.
			scene.rounded_rect({ 922, 501, 856, 180 }, 16, Color::rgb(0x301323, 0.97f));
			text(scene, kit.fonts.semibold, "Sample error", 948, 545, 25, Color::rgb(0xffb8bd));
			hui::ui::paragraph(scene, kit.fonts.regular, message, 948, 584, 22, 802, 31, Color::rgb(0xffffff), 3);
		}
		ps5ui::footer(canvas, theme, { { Button::dpad, "Browse" }, { Button::cross, sample ? "Start" : leave },
			{ Button::circle, leave } });
		if (sample) {
			const bool hold = strcmp(ps5Samples[item.tag].id, "uioverlay") == 0;
			ps5ui::draw_hints(scene, kit.fonts, theme,
				{ { Button::options, hold ? "Hold to return from the sample" : "Return from the sample" } }, 1820, 1020, 1, 38);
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
		if (chosen != -2) {
			quit = true;
		}
	}

	~SamplesMenu() override
	{
		if (device) {
			vkDeviceWaitIdle(device);
		}
	}
};

} // namespace

int ps5_run_kit_launcher(int selected, const std::string &message, uint32_t frameBudget,
	const std::string &screenshotPath, const char *leave)
{
	SamplesMenu *menu = new SamplesMenu(selected, message, leave);
	menu->benchmark.active = frameBudget > 0;
	menu->ps5.frameBudget = frameBudget;
	menu->ps5.screenshotPath = screenshotPath;
	int chosen = -1;
	try {
		menu->initVulkan();
		menu->prepare();
		menu->renderLoop();
		chosen = frameBudget ? -1 : menu->chosen;
	} catch (const std::exception &e) {
		say("samples menu: %s", e.what());
	}
	if (menu->vulkanDevice) {
		vkDeviceWaitIdle(menu->vulkanDevice->logicalDevice);
	}
	delete menu;
	return chosen;
}
