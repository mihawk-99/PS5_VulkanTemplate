/*
 * PS5 Vulkan Template - Mariachii's seven palettes, independent of the title theme.
 *
 * Copyright (C) 2026 Mihawk
 * SPDX-License-Identifier: GPL-3.0-or-later
 */
#include "visuals.hpp"

#include <cmath>

namespace ps5ui::maria {

using hui::gfx::Align;
using hui::ui::text;

static Palette palette(const char *id, const char *name, bool dark, uint32_t ink, uint32_t muted, uint32_t base,
	uint32_t paper, uint32_t soft, uint32_t accent, uint32_t button, uint32_t primary, uint32_t secondary)
{
	return { id, name, dark, Color::rgb(ink), Color::rgb(muted), Color::rgb(base), Color::rgb(paper), Color::rgb(soft),
		Color::rgb(accent), Color::rgb(button), Color::rgb(primary), Color::rgb(secondary) };
}

// Match the swatches in Mihawk's PS5_Mariachii Home. The kit's other designs
// and the Vulkan sample windows keep their own palette choices.
const std::array<Palette, 7> palettes = {
	palette("light", "Light", false, 0x11263f, 0x475f7d, 0xf2f7fc, 0xfcfdff, 0xeef3fa, 0x1a558f, 0x142b47, 0xff4c64, 0xff9640),
	palette("dark", "Dark", true, 0xf4f8ff, 0xb8c8df, 0x10192b, 0x1e2c42, 0x2d3c55, 0x88c5ff, 0xf3f7ff, 0xff6584, 0xffaf50),
	palette("horchata", "Horchata", false, 0x50271e, 0x89533b, 0xffefd8, 0xfffaf0, 0xf9e6cc, 0xa93c20, 0x983018, 0xe55b32, 0xefab4c),
	palette("noche", "Noche Azul", true, 0xfff6ce, 0xc0cce6, 0x06163e, 0x11285d, 0x1d3974, 0xffcc64, 0xffd174, 0xffce55, 0xff9135),
	palette("jardin", "Jardín", false, 0x123f35, 0x386459, 0xe3f5e7, 0xf7fff2, 0xd9f0df, 0x146348, 0x115843, 0xd34d79, 0x42ae74),
	palette("festival", "Festival", false, 0x3d193f, 0x764765, 0xffefe9, 0xfffbef, 0xffdfd9, 0xa5215c, 0xa91451, 0xfb165d, 0xff9122),
	palette("obsidian", "Obsidian", true, 0xffffff, 0xd1d1d6, 0, 0x0c0c0e, 0x1e1e21, 0xdad9fe, 0xf9f9ff, 0xc3c1ff, 0xffffff)
};

void ring(DrawList &list, Rect bounds, float radius, const Palette &p)
{
	const Color clear{ 0, 0, 0, 0 };
	list.bordered_rect(bounds.inset(-5), radius + 5, clear, 5, p.paper);
	list.bordered_rect(bounds.inset(-9), radius + 9, clear, 4, p.ink);
}

void shoulder(Canvas &canvas, const Palette &p, const char *label, float cx, float cy, float width)
{
	canvas.list.bordered_rect({ cx - width / 2, cy - 13, width, 26 }, 7, p.paper.with_alpha(0.58f), 1.35f, p.muted.with_alpha(0.58f));
	text(canvas.list, canvas.fonts.semibold, label, cx, cy + 5, 15, p.ink, Align::center);
}

float hint(Canvas &canvas, const Palette &p, Button button, const char *label, float right, float cy)
{
	const float x = right - text(canvas.list, canvas.fonts.regular, label, right, cy + 7, 21, p.muted, Align::right) - 28;
	const auto color = Color::rgb(button == Button::cross ? 0x3387ed : button == Button::circle ? 0xf04662 :
		button == Button::square ? 0xe051a1 : 0x00988a);
	auto style = hui::ui::GlyphStyle::mono(color, p.ink.with_alpha(0.065f));
	style.edge = style.body;
	hui::ui::draw_button(canvas.list, canvas.fonts, style, button, x - 17, cy, 34);
	return x - 55;
}

namespace {

void paletteName(Canvas &canvas, const Palette &p, float x, float baseline, float size, Align align)
{
	const auto &font = canvas.fonts.semibold;
	if (std::string_view(p.id) != "jardin" || font.font->has_glyph(0xed)) {
		text(canvas.list, font, p.name, x, baseline, size, p.ink, align);
		return;
	}
	// The kit's small Latin atlas lacks í. Draw the stem and accent in
	// the advance of a regular i so the name stays centred in both uses.
	if (align == Align::center) x -= font.measure("Jardin", size) * 0.5f;
	x += text(canvas.list, font, "Jard", x, baseline, size, p.ink);
	const float advance = font.measure("i", size);
	const float stem = x + advance / 2;
	canvas.list.rounded_rect({ stem - size * 0.064f, baseline - size * 0.545f, size * 0.128f, size * 0.545f }, 0, p.ink);
	canvas.list.line(stem - size * 0.03f, baseline - size * 0.67f, stem + size * 0.09f, baseline - size * 0.80f, size * 0.10f, p.ink);
	text(canvas.list, font, "n", x + advance, baseline, size, p.ink);
}

void moon(DrawList &list, float x, float y, Color colour)
{
	list.arc(x, y, 23, 4, 1.55f, 4.31f, colour);
	list.arc(x + 12, y - 17, 23, 4, 2.70f, 2.11f, colour);
	list.line(x + 5, y - 16, x + 16, y - 18, 3.8f, colour);
	list.line(x + 9.5f, y - 22.5f, x + 11.5f, y - 11.5f, 3.8f, colour);
}

void nightSky(DrawList &list, float x, float y, Color colour)
{
	for (int i = 0; i < 6; i++) {
		const float cx = x + 92 + i * 23, cy = y + 30 + (i * 57) % 79;
		for (float side : { -1.0f, 1.0f }) {
			list.line(cx, cy - 5, cx + side * 4, cy, 1.2f, colour);
			list.line(cx, cy + 5, cx + side * 4, cy, 1.2f, colour);
		}
		list.line(cx + 4, cy - 6, cx + 4, cy - 3, 1, colour);
		list.line(cx + 2.5f, cy - 4.5f, cx + 5.5f, cy - 4.5f, 1, colour);
	}
}

void leaves(DrawList &list, float x, float y, Color flower, Color leaf)
{
	// Two curved edges meet at the ends of the vein.
	for (int i = 0; i < 9; i++) {
		const float cx = x + 142 + i * 14, cy = y + 123 + (i % 2) * 15;
		const float c = std::cos(1.4f * i), s = std::sin(1.4f * i);
		float points[32];
		for (int j = 0; j < 16; j++) {
			const float u = 1 - std::abs(j - 8) * 0.25f;
			const float w = (j < 8 ? 17 : -17) * (1 - u * u);
			points[j * 2] = cx + c * w - s * 27 * u;
			points[j * 2 + 1] = cy + s * w + c * 27 * u;
		}
		list.polygon(points, 16, (i % 3 ? leaf : flower).with_alpha(0.8f));
		list.line(cx - 26 * s, cy + 26 * c, cx + 26 * s, cy - 26 * c, 2.5f, Color::rgb(0xfff5ce, 0.34f));
	}
}

void flags(DrawList &list, float x, float y, float clock)
{
	constexpr uint32_t colours[] = { 0xe6415c, 0x009988, 0xffa12a, 0xdf287c, 0x6452c4 };
	const auto height = [](float i) { return 41.5f - 1.7f * (i - 3.5f) * (i - 3.5f); };
	for (int i = 0; i < 7; i++) {
		const float cx = x + 34 + i * 36.5f, cy = y + height(i + 0.5f);
		const float h = 23 + std::sin(1.7f * clock + i);
		const Color dye = Color::rgb(colours[i % 5]);
		list.line(cx - 18.25f, y + height(i), cx + 18.25f, y + height(i + 1), 2, Color::rgb(0x475f7d, 0.6f));
		list.rounded_rect({ cx - 15, cy, 30, h }, 1.8f, dye);
		for (int j = -2; j <= 2; j++) {
			list.circle(cx + 6 * j, cy + h, 2.9f, dye);
		}
		for (int j = 0; j < 6; j++) {
			list.circle(cx + 7 * std::sin(j * 1.0472f), cy + h * 0.52f + 7 * std::cos(j * 1.0472f), 1.7f, Color::rgb(0xffffff, 0.84f));
		}
		list.circle(cx, cy + h * 0.52f, 2.6f, Color::rgb(0xffffff));
	}
}

void tile(Canvas &canvas, int index, int focus)
{
	auto &scene = canvas.list;
	const auto &p = palettes[index];
	const std::string_view id = p.id;
	const int slot = index;
	const float x = 340 + 317 * (slot % 4), y = 257 + 277 * (slot / 4);
	const Rect card{ x, y, 288, 244 }, art{ x + 11, y + 11, 266, 157 };
	scene.shadow({ x, y + 8, card.w, card.h }, 24, 20, Color::rgb(0x0b1534, 0.17f));
	scene.bordered_rect(card, 24, p.paper, 1, p.ink.with_alpha(0.12f));
	// Half horizontal, half vertical makes the diagonal wash of each sky.
	const Color end = id == "obsidian" ? p.base : mix(p.base, p.secondary, 0.22f);
	scene.gradient_rect(art, 16, p.base, end);
	scene.gradient_rect_h(art, 16, p.base.with_alpha(0.5f), end.with_alpha(0.5f));
	if (p.dark && id != "obsidian") {
		moon(scene, x + 216, y + 64, p.secondary);
	} else {
		scene.circle(x + 216, y + 64, 30, p.secondary);
	}
	if (id == "noche" || id == "obsidian") {
		nightSky(scene, x, y, p.primary);
	} else if (id == "festival") {
		flags(scene, x, y, canvas.time);
	} else if (id == "jardin") {
		leaves(scene, x, y, p.primary, p.secondary);
	}
	logo(scene, x + 62, y + 83, 53, p.dark ? Color::rgb(0xffffff) : p.ink);
	scene.rounded_rect({ x + 43, y + 124, 89, 24 }, 12, p.button);
	scene.circle(x + 150, y + 136, 11.5f, p.primary);
	const auto &font = canvas.fonts.semibold;
	const float size = std::min(24.0f, 23700.0f / font.measure(p.name, 100));
	paletteName(canvas, p, x + 25, y + 204 + size * 0.36f, size, Align::left);
	if (index == focus) {
		ring(scene, card, 24, p);
	}
}

} // namespace

void themePanel(Canvas &canvas, int focus, float age)
{
	auto &scene = canvas.list;
	const auto &font = canvas.fonts.semibold;
	const auto &p = palettes[focus];
	const Rect screen{ 0, 0, 1920, 1080 };
	scene.glass(canvas.glass, screen, 0, Color::rgb(0xffffff));
	scene.rounded_rect(screen, 0, Color::rgb(0x0b1b34, p.dark ? 0.57f : 0.25f));
	const float enter = hui::tween::smoothstep(std::min(1.0f, age / 0.182f));
	scene.push_transform(0.96f + 0.04f * enter, 960, 540, 0, 19 * (1 - enter));
	scene.push_opacity(0.83f + 0.17f * enter);
	scene.shadow({ 283, 151, 1354, 828 }, 36, 83, Color::rgb(0x02162b, 0.3f));
	scene.gradient_rect({ 283, 126, 1354, 828 }, 36, p.paper, mix(p.paper, p.base, 0.51f));
	text(scene, font, "Theme", 329, 204, 37, p.ink);
	scene.circle(1574, 191, 24, p.soft);
	scene.ring(1574, 191, 9, 4, Color::rgb(0xf04662));

	for (int i = 0; i < (int)palettes.size(); i++) {
		tile(canvas, i, focus);
	}
	text(scene, font, "Preview", 1435, 611, 20, p.muted, Align::center);
	scene.circle(1373, 664, 25, p.primary);
	scene.circle(1435, 664, 25, p.secondary);
	scene.circle(1497, 664, 25, p.accent);
	paletteName(canvas, p, 1435, 736, 25, Align::center);
	credits(canvas, p, 336, 882);
	const float right = hint(canvas, p, Button::circle, "Cancel", 1579, 882);
	hint(canvas, p, Button::cross, "Select", right, 882);
	scene.pop_opacity();
	scene.pop_transform();
}

} // namespace ps5ui::maria
