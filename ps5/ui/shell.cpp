/*
 * PS5 Vulkan Template - colours and navigation shared by Home, Samples and Themes.
 *
 * Copyright (C) 2026 Mihawk
 * SPDX-License-Identifier: GPL-3.0-or-later
 */
#include "shell.hpp"

namespace ps5ui {

using hui::gfx::Align;
using hui::gfx::Color;
using hui::gfx::Rect;
using hui::ui::Theme;
using hui::ui::text;

namespace {

Theme palette(const char *id, const char *name, const char *family, bool dark,
	uint32_t page, uint32_t surface, uint32_t ink, uint32_t primary, uint32_t accent)
{
	Theme t{};
	t.id = id;
	t.name = name;
	t.family = family;
	t.summary = family;
	t.dark = dark;
	t.page = Color::rgb(page);
	t.surface = Color::rgb(surface);
	t.text = Color::rgb(ink);
	t.text_muted = mix(t.surface, t.text, 0.72f);
	t.primary = Color::rgb(primary);
	t.on_primary = dark ? t.page : Color::rgb(0xffffff);
	t.accent = Color::rgb(accent);
	t.surface_high = mix(t.surface, t.text, dark ? 0.12f : 0.075f);
	t.secondary = t.surface_high;
	t.on_secondary = t.text;
	t.outline = t.text.with_alpha(0.14f);
	t.focus = t.primary;
	t.shadow = Color::rgb(0x040d20, dark ? 0.34f : 0.13f);
	t.light = Color::rgb(0xffffff, 0.3f);
	t.success = Color::rgb(dark ? 0x86efc2 : 0x087054);
	t.danger = Color::rgb(dark ? 0xff94a4 : 0xb32a47);
	t.radius = 16.0f;
	t.radius_card = 30.0f;
	t.shadow_offset = 9.0f;
	t.shadow_blur = 27.0f;
	t.heading = hui::ui::FontRole::semibold;
	t.omega = 22.0f;
	t.backdrop.mode = hui::gfx::BackdropMode::gradient;
	t.backdrop.colors[0] = mix(t.page, t.primary, dark ? 0.085f : 0.045f);
	t.backdrop.colors[1] = t.page;
	return t;
}

std::vector<Theme> makeThemes()
{
	std::vector<Theme> all = {
		palette("tiles", "Tiles", "Midnight blue", true, 0x0d162b, 0x1c2b48, 0xf4f8ff, 0x8ad8ff, 0xff8a72),
		palette("daybreak", "Daybreak", "Sky and coral", false, 0xedf5ff, 0xffffff, 0x122949, 0x195da5, 0xe84d52),
		palette("grove", "Grove", "Mint and pine", false, 0xe2f5eb, 0xfbfffa, 0x103c36, 0x066455, 0xd74460),
		palette("orchid", "Orchid", "Purple twilight", true, 0x221338, 0x392455, 0xfff4ff, 0xd2acff, 0xff98c6),
		palette("dune", "Dune", "Ochre and sand", false, 0xfcebd3, 0xfffaf2, 0x4e281f, 0x9a3d27, 0xb95922),
		palette("lagoon", "Lagoon", "Deep teal", true, 0x051f2d, 0x103946, 0xe1fffd, 0x67ebd9, 0xffc364),
		palette("petal", "Petal", "Blossom pink", false, 0xffecf0, 0xfffafc, 0x461e3c, 0xa72e63, 0xd54264),
	};
	for (const Theme &theme : hui::ui::themes()) {
		if (strcmp(theme.id, "tiles") != 0) {
			all.push_back(theme);
		}
	}
	return all;
}

} // namespace

std::span<const Theme> title_themes()
{
	static const auto all = makeThemes();
	return all;
}

void masthead(hui::ui::Canvas &canvas, const Theme &page, const Theme &saved)
{
	auto &list = canvas.list;
	const auto &fonts = canvas.fonts;
	const Color ink = page.page_text.a ? page.page_text : page.text;
	// A folded V with the sunset from the landscape in its notch.
	const float left[] = { 100, 58, 118, 58, 140, 98, 122, 98 };
	const float right[] = { 122, 98, 144, 58, 162, 58, 140, 98 };
	list.polygon(left, 4, Color::rgb(0xff525c));
	list.polygon(right, 4, Color::rgb(0xff8253));
	list.circle(131, 62, 6, Color::rgb(0xffbc56));
	text(list, fonts.semibold, PS5_TITLE_NAME, 178, 89, 32, ink, Align::left, -0.8f);

	const float start = 1820 - text(list, fonts.semibold, saved.name, 1820, 87, 25, ink, Align::right);
	const Color dyes[] = { saved.primary, saved.accent, saved.text };
	for (int i = 0; i < 3; i++) {
		const float x = start - 72 + 19 * i;
		list.circle(x, 78, 15, page.page);
		list.circle(x, 78, 12, dyes[i]);
		list.ring(x, 78, 12, 1.5f, ink.with_alpha(0.32f));
	}
}

void footer(hui::ui::Canvas &canvas, const Theme &page, std::initializer_list<hui::ui::Hint> hints)
{
	const Color ink = page.page_text.a ? page.page_text : page.text;
	canvas.list.rounded_rect({ 100, 968, 1720, 2 }, 1, ink.with_alpha(0.14f));
	draw_hints(canvas.list, canvas.fonts, page, hints, 100, 1020, -1, 38);
}

void focus_frame(hui::gfx::DrawList &list, Rect bounds, float radius, Color page, Color ink, float amount)
{
	if (amount <= 0.001f) {
		return;
	}
	list.push_opacity(amount);
	list.shadow(bounds.inset(-6), radius + 6, 26, ink.with_alpha(0.18f));
	list.bordered_rect(bounds.inset(-11), radius + 11, page, 4.5f, ink);
	list.pop_opacity();
}

} // namespace ps5ui
