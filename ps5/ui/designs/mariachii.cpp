/*
 * PS5 Vulkan Template - Mariachii, an interactive library design for the gallery.
 * Home, Library and Favorites follow the layout of Mihawk's PS5_Mariachii.
 * All the titles and cover art come from the UI kit's demonstration catalogue.
 *
 * Copyright (C) 2026 Mihawk
 * SPDX-License-Identifier: GPL-3.0-or-later
 */
#include "app/concept.hpp"
#include "ps5_samples.h"
#include "designs/mariachii/visuals.hpp"
#include "ui/components/input_prompt.hpp"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <ctime>

namespace hui::concepts {
namespace {

using namespace ps5ui::maria;
using audio::Cue;
using gfx::Align;
using ui::text;
using ui::paragraph;
const Color white = Color::rgb(0xffffff);
const Color gold = Color::rgb(0xffb02e);
constexpr const char *tabs[] = { "Home", "Library", "Favorites" };
constexpr const char *orders[] = { "Library order", "Title", "Most played", "Favorites first" };

enum class Panel { none, theme, artwork, details, diary, profile };
enum class Focus { covers, actions, header };

class Mariachii final : public app::Concept
{
	app::Context &context;
	const demo::Catalog &games;
	std::vector<bool> stars;
	std::vector<int> order;
	int tab = 0, sort = 0, index = 0, first = 0;
	int theme = 0, preview = 0, action = 0, header = 0;
	Focus focus = Focus::covers;
	Panel panel = Panel::none;
	ui::InputPrompt search;
	std::string query;
	std::string clockText;
	float time = 0, age = 0, change = 0;
	int outgoing = -1;
	int volume = 4;
	ui::SpringRect cursor;
	tween::Spring underline;

	int selected() const { return order.empty() ? -1 : order[index]; }
	int count() const { return (int)order.size(); }
	const Palette &colors() const { return palettes[panel == Panel::theme ? preview : theme]; }

	Rect tile(int position) const
	{
		const int i = position - first;
		Rect box = tab ? Rect{ 104 + 348.0f * (i % 5), 265 + 352.0f * (i / 5), 302, 302 }
		               : Rect{ 104 + 248.0f * i, 713, 224, 224 };
		if (position == index && focus == Focus::covers) {
			box = box.inset(tab ? -1.8f : -2.7f);
			box.y -= tab ? 2 : 4;
		}
		return box;
	}

	void reveal(bool snap)
	{
		const int step = tab ? 5 : 1, visible = tab ? 10 : 7;
		const int end = std::max(0, ((count() + step - 1) / step * step - visible));
		first = std::clamp(first, 0, end);
		while (index < first) first -= step;
		while (index >= first + visible) first += step;
		if (snap || context.settings.reduced_motion) cursor.snap(tile(index));
		cursor.target(tile(index));
	}

	void rebuild(int keep)
	{
		order.clear();
		const std::string filter = ui::upper(query);
		for (int i = 0; i < (int)games.size(); i++) {
			if (tab == 2 && !stars[i]) continue;
			if (!filter.empty() && ui::upper(games[i].title).find(filter) == std::string::npos) continue;
			order.push_back(i);
		}
		if (tab && sort) {
			std::stable_sort(order.begin(), order.end(), [&](int a, int b) {
				if (sort == 1) return std::string_view(games[a].title) < games[b].title;
				if (sort == 2) return games[a].hours > games[b].hours;
				return stars[a] && !stars[b];
			});
		}
		const auto found = std::find(order.begin(), order.end(), keep);
		index = found == order.end() ? std::clamp(index, 0, std::max(0, count() - 1)) : (int)(found - order.begin());
		reveal(true);
	}

	void switchTab(int target, app::Feedback &feedback)
	{
		const int keep = selected();
		tab = (target + 3) % 3;
		query.clear();
		focus = Focus::covers;
		first = index = 0;
		outgoing = -1;
		rebuild(keep);
		feedback.play(Cue::tab);
	}

	void open(Panel target, app::Feedback &feedback)
	{
		panel = target;
		age = 0;
		preview = theme;
		feedback.play(target == Panel::none ? Cue::back : Cue::open);
	}

	void favorite(app::Feedback &feedback)
	{
		const int game = selected();
		if (game < 0) return;
		stars[game] = !stars[game];
		feedback.play(stars[game] ? Cue::favorite_on : Cue::favorite_off);
		rebuild(game);
	}

	void move(int next, app::Feedback &feedback)
	{
		if (next < 0 || next >= count() || next == index) return;
		outgoing = selected();
		change = 0;
		index = next;
		reveal(false);
		feedback.play(Cue::focus);
	}

	void dialog(const InputFrame &input, app::Feedback &feedback)
	{
		if (input.is_pressed(Action::back)) {
			open(Panel::none, feedback);
		} else if (panel == Panel::theme) {
			if (input.is_pressed(Action::confirm)) {
				theme = preview;
				panel = Panel::none;
				feedback.play(Cue::saved);
				return;
			}
			const int was = preview;
			if (input.nav == Direction::left) preview = (preview + 6) % 7;
			if (input.nav == Direction::right) preview = (preview + 1) % 7;
			if (input.nav == Direction::up && preview >= 4) preview -= 4;
			if (input.nav == Direction::down && preview < 4) preview = std::min(6, preview + 4);
			if (was != preview) feedback.play(Cue::focus);
		} else if (panel == Panel::artwork) {
			if (input.nav == Direction::left) move(index - 1, feedback);
			if (input.nav == Direction::right) move(index + 1, feedback);
			if (input.is_pressed(Action::confirm)) open(Panel::none, feedback);
		} else if (input.is_pressed(Action::confirm)) {
			open(panel == Panel::details ? Panel::artwork : Panel::none, feedback);
		}
	}

	void activate(app::Feedback &feedback)
	{
		if (focus == Focus::header) {
			switch (header) {
			case 0:
				search.style.theme = ui::default_theme();
				search.style.theme.surface = colors().paper;
				search.style.theme.surface_high = colors().soft;
				search.style.theme.text = colors().ink;
				search.style.theme.text_muted = colors().muted;
				search.style.theme.primary = colors().button;
				search.style.theme.on_primary = colors().base;
				search.style.theme.secondary = colors().soft;
				search.style.theme.on_secondary = colors().ink;
				search.style.theme.dark = colors().dark;
				search.open(feedback, query);
				break;
			case 1:
				if (context.settings.music_volume) {
					volume = context.settings.music_volume;
					context.settings.music_volume = 0;
				} else {
					context.settings.music_volume = volume;
				}
				context.settings_changed = true;
				feedback.play(Cue::toggle);
				break;
			case 2: open(Panel::theme, feedback); break;
			case 3: open(Panel::profile, feedback); break;
			}
		} else if (focus == Focus::actions && tab) {
			sort = (sort + 1) % 4;
			rebuild(selected());
			feedback.play(Cue::tab);
		} else if (order.empty()) {
			switchTab(1, feedback);
		} else if (focus == Focus::actions && action == 1) {
			favorite(feedback);
		} else {
			open(focus == Focus::actions && action == 2 ? Panel::details : Panel::artwork, feedback);
		}
	}

	void navigate(const InputFrame &input, app::Feedback &feedback)
	{
		const int dx = (input.nav == Direction::right) - (input.nav == Direction::left);
		const bool up = input.nav == Direction::up, down = input.nav == Direction::down;
		if (input.is_pressed(Action::back)) {
			if (focus != Focus::covers) {
				focus = Focus::covers;
				feedback.play(Cue::back);
			} else if (tab || !query.empty()) {
				switchTab(query.empty() ? 0 : 1, feedback);
			}
			return;
		}
		if (input.is_pressed(Action::menu)) return open(Panel::theme, feedback);
		if (input.is_pressed(Action::jump_next) || input.is_pressed(Action::page_next)) return switchTab(tab + 1, feedback);
		if (input.is_pressed(Action::jump_prev) || input.is_pressed(Action::page_prev)) return switchTab(tab - 1, feedback);
		if (input.is_pressed(Action::r3)) return open(Panel::diary, feedback);
		if (input.is_pressed(Action::l3) && !order.empty()) return open(Panel::artwork, feedback);
		if (input.is_pressed(Action::confirm)) return activate(feedback);
		if (input.is_pressed(Action::north)) return favorite(feedback);
		if (input.is_pressed(Action::west) && !order.empty()) return open(Panel::details, feedback);
		if (focus == Focus::covers) {
			if (up && (!tab || index < 5)) {
				focus = Focus::actions;
				action = 0;
				feedback.play(Cue::focus);
			} else if (tab && down && (index / 5 + 1) * 5 < count()) {
				move(std::min(count() - 1, index + 5), feedback);
			} else {
				move(index + dx - (up ? 5 : 0), feedback);
			}
		} else if (up || down || dx) {
			if (focus == Focus::actions) {
				if (!tab) action = std::clamp(action + dx, 0, 2);
				if (down) focus = Focus::covers;
				if (up) focus = Focus::header;
			} else {
				header = std::clamp(header + dx, 0, 3);
				if (down) focus = Focus::actions;
			}
			feedback.play(Cue::focus);
		}
	}

public:
	explicit Mariachii(app::Context &ctx) : context(ctx), games(ctx.catalog), stars(games.size(), false)
	{
		search.set_title("Search library");
		search.field.set_placeholder("Game title");
		search.style.done_label = "Search";
		search.style.max_length = 28;
		search.style.allow_empty = true;
		search.style.frosted = false;
		search.keyboard.style.bindings = ui::KeyboardBindings::standard();
		rebuild(0);
	}

	const app::ConceptInfo &info() const override
	{
		static const char *const techniques[] = {
			"L2 / R2 change tabs. Up twice reaches Search, Music, Theme and Profile.",
			"Triangle stars a title. Square opens details. Cross previews artwork.",
			"OPTIONS previews seven palettes over a blurred copy of the live library."
		};
		static const app::ConceptInfo data{ "mariachii", "Mariachii", "A console library with a cover shelf, favorites and seven palettes",
			"ps5/ui/designs/mariachii.cpp", audio::SoundSet::glass, Color::rgb(0xff5962), techniques };
		return data;
	}

	void enter() override
	{
		panel = Panel::none;
		focus = Focus::covers;
		search.dismiss();
		reveal(true);
	}

	std::span<const app::TourStep> tour() const override
	{
		static const app::TourStep steps[] = {
			{ 0.2f, 0, Direction::right }, { 0.3f, action_bit(Action::jump_next) },
			{ 0.5f, action_bit(Action::jump_prev) }, { 0.4f, action_bit(Action::menu) },
			{ 0.52f, action_bit(Action::back) }, { 0.3f, 0, Direction::left }
		};
		return steps;
	}

	void update(const InputFrame &input, float dt, app::Feedback &feedback) override
	{
		if (clockText.empty() || int(time + dt) != int(time)) {
			clockText = "10:08 AM";
			if (!ps5TestRun) {
				const time_t now = std::time(nullptr);
				if (const auto *local = std::localtime(&now)) {
					char value[24];
					snprintf(value, sizeof(value), "%d:%02d %s", (local->tm_hour + 11) % 12 + 1, local->tm_min,
						local->tm_hour < 12 ? "AM" : "PM");
					clockText = value;
				}
			}
		}
		time += dt;
		age += dt;
		change += dt;
		if (search.is_open()) {
			if (search.handle(input, feedback) == ui::Event::activated) {
				switchTab(1, feedback);
				query = search.text();
				index = first = 0;
				rebuild(-1);
			}
		} else if (panel != Panel::none) {
			dialog(input, feedback);
		} else {
			navigate(input, feedback);
		}
		search.update(dt);
		underline.target = (float)tab;
		if (context.settings.reduced_motion) underline.snap((float)tab);
		underline.update(dt, 24);
		cursor.target(tile(index));
		cursor.update(dt, 29);
	}

private:
	void top(Canvas &c) const
	{
		const auto &p = colors();
		auto &list = c.list;
		const auto &font = c.fonts.semibold;
		logo(list, 143, 71, 76, white);
		text(list, font, "Mariachii", 195, 77, 36, p.ink);
		symbol(list, Symbol::github, 208, 109, 22, p.ink);
		text(list, font, "by mihawk-99", 226, 115, 18, p.ink);
		shoulder(c, p, "L2", 727, 79);
		shoulder(c, p, "R2", 1193, 79);
		constexpr float centers[] = { 817, 948, 1092 };
		for (int i = 0; i < 3; i++) {
			text(list, tab == i ? font : c.fonts.regular, tabs[i], centers[i], 87, 23, p.ink, Align::center);
		}
		const float x = std::clamp(underline.value, 0.0f, 2.0f);
		const int l = std::min((int)x, 1);
		const float mid = centers[l] + (x - l) * (centers[l + 1] - centers[l]);
		const float w = font.measure(tabs[tab], 23);
		list.gradient_rect_h({ mid - w / 2, 108, w, 4 }, 2, p.secondary, p.primary);
		const Symbol icons[] = { Symbol::search, context.settings.music_volume ? Symbol::music : Symbol::muted, Symbol::settings };
		for (int i = 0; i < 3; i++) {
			const bool on = focus == Focus::header && header == i;
			const float center = 1370 + i * 70;
			if (on) list.circle(center, 79, 26, p.ink);
			symbol(list, icons[i], center, 79, 24, on ? p.base : p.ink);
		}
		list.line(1563, 60, 1563, 98, 1.5f, p.muted.with_alpha(0.43f));
		text(list, c.fonts.regular, clockText, 1694, 86, 21, p.ink, Align::right);
		avatar(list, 1770, 79, 90, c.time);
		if (focus == Focus::header && header == 3) ring(list, { 1728, 37, 84, 84 }, 42, p);
	}

	void bottom(Canvas &c) const
	{
		const auto &p = colors();
		c.list.line(104, 977, 1816, 977, 1.5f, p.ink.with_alpha(0.14f));
		credits(c, p, 104, 1025);
		float right = 1815;
		const bool browse = focus == Focus::covers && !order.empty();
		if (tab || !browse) right = hint(c, p, Button::circle, "Back", right, 1025);
		if (browse) {
			right = hint(c, p, Button::triangle, stars[selected()] ? "Unfavorite" : "Favorite", right, 1025);
			right = hint(c, p, Button::square, "Game details", right, 1025);
		}
		right = hint(c, p, Button::cross, browse ? "Preview" : "Select", right, 1025);
		right -= text(c.list, c.fonts.regular, "Theme", right, 1032, 21, p.muted, Align::right);
		shoulder(c, p, "OPTIONS", right - 60, 1025, 91);
	}

	void cards(Canvas &c) const
	{
		auto &list = c.list;
		const auto &p = colors();
		for (int i = first; i < std::min(count(), first + (tab ? 10 : 7)); i++) {
			const auto &item = games[order[i]];
			const Rect box = tile(i);
			const bool on = index == i && focus == Focus::covers;
			Rect shadow = box;
			shadow.y += 11;
			list.shadow(shadow, 23, 26, Color::rgb(0x051737, p.dark ? 0.55f : 0.24f));
			if (on) list.shadow(shadow, 25, 34, item.accent.with_alpha(0.35f));
			list.image(item.cover, box, gfx::kCanvasUv, white, 23);
			if (stars[order[i]]) {
				const float x = box.x + box.w - 35, y = box.y + box.h - 35;
				list.circle(x, y, 24.5f, Color::rgb(0x0d2039, 0.91f));
				symbol(list, Symbol::favorite, x, y, 27, gold);
			}
			if (tab) {
				const auto &font = on ? c.fonts.semibold : c.fonts.regular;
				text(list, font, font.font->fit(item.title, 21, 301), box.x + 1, box.y + box.h + 36, 21, p.ink);
			}
		}
		if (count() && focus == Focus::covers) {
			const auto box = cursor.value();
			ring(list, box, 23, p);
			list.bordered_rect(box.inset(-12), 35, white.with_alpha(0), 2.5f, games[selected()].accent.with_alpha(0.9f));
		}
	}

	void library(Canvas &c) const
	{
		const auto &p = colors();
		auto &list = c.list;
		const auto &font = c.fonts.semibold;
		list.gradient_rect({ 0, 0, 1920, 1080 }, 0, p.base, p.paper);
		list.gradient_rect({ 0, 0, 1920, 626 }, 0, p.accent.with_alpha(0.065f), p.accent.with_alpha(0));
		decor(list, p, c.time, false);
		const auto title = query.empty() ? tabs[tab] : "Search";
		const float cx = 148 + text(list, font, title, 104, 224, 47, p.ink);
		list.rounded_rect({ cx - 29, 186, 58, 42 }, 21, p.ink.with_alpha(0.08f));
		text(list, font, std::to_string(count()), cx, 214, 20, p.ink, Align::center);
		text(list, c.fonts.regular, font.font->fit(query, 27, 540), cx + 53, 216, 27, p.muted);
		shoulder(c, p, "L3", 1022, 207, 50);
		text(list, font, "Artwork", 1062, 214, 21, p.ink);
		list.shadow({ 1510, 184, 306, 58 }, 29, 17, Color::rgb(0x081327, 0.16f));
		const Rect sortButton{ 1510, 178, 306, 58 };
		list.rounded_rect(sortButton, 29, p.paper);
		if (focus == Focus::actions) ring(list, sortButton, 29, p);
		symbol(list, Symbol::sort, 1548, 207, 20, p.muted);
		text(list, c.fonts.regular, orders[sort], 1580, 214, 19, p.ink);
		symbol(list, Symbol::down, 1780, 207, 16, p.ink);
		if (order.empty()) {
			list.circle(960, 441, 67.5f, p.ink.with_alpha(0.055f));
			symbol(list, query.empty() ? Symbol::star : Symbol::search, 960, 441, 60, p.ink);
			text(list, font, query.empty() ? "No favorites yet" : "No games found", 960, 576, 40, p.ink, Align::center);
			text(list, c.fonts.regular, query.empty() ? "Press Triangle on a game to add it here." : "Press Cross to show the full library.",
				960, 634, 24, p.muted, Align::center);
		} else if (count() > 10) {
			const float row = 669.0f / ((count() + 4) / 5);
			list.rounded_rect({ 1852, 265, 5, 669 }, 2, p.ink.with_alpha(0.14f));
			list.rounded_rect({ 1852, 265 + (first / 5) * row, 5, row * 2 }, 2, p.muted);
		}
	}

	void artwork(Canvas &c, int game) const
	{
		const auto &item = games[game];
		auto &list = c.list;
		if (std::string_view(item.title) == "Lumen Drift") {
			return race(list, c.time);
		}
		if (std::string_view(item.title) == "Tidewater" || std::string_view(item.title) == "Saltwind") {
			return coast(list, c.time, item.accent);
		}
		const float x = 460 + 12 * std::sin(0.22f * c.time);
		list.rounded_rect({ 0, 0, 1920, 976 }, 0, item.dark);
		// Frame the illustration between the studio credit and the title on
		// the original square cover. Its lettering stays on the shelf.
		list.image(item.cover, { x, 0, 1676, 939 }, { 0, 0.878f, 1, -0.56f }, white);
		list.gradient_rect_h({ x, 0, 220, 939 }, 0, item.dark, item.dark.with_alpha(0));
	}

	void home(Canvas &c) const
	{
		auto &list = c.list;
		const auto &p = colors();
		const auto &item = games[selected()];
		const auto &font = c.fonts.semibold;
		const float fade = context.settings.reduced_motion || outgoing < 0 ? 1.0f : tween::smoothstep(std::min(change / 0.32f, 1.0f));
		list.rounded_rect({ 0, 0, 1920, 1080 }, 0, p.base);
		if (fade < 1) artwork(c, outgoing);
		list.push_opacity(fade);
		artwork(c, selected());
		list.pop_opacity();
		if (p.dark) list.rounded_rect({ 0, 0, 1920, 976 }, 0, Color::rgb(0x03112a, 0.14f));
		list.gradient_rect_h({ 0, 0, 1080, 976 }, 0, p.base, p.base.with_alpha(0));
		list.gradient_rect_h({ 0, 0, 840, 976 }, 0, p.base.with_alpha(0.72f), p.base.with_alpha(0));
		list.gradient_rect({ 0, 0, 1920, 210 }, 0, p.base, p.base.with_alpha(0));
		list.gradient_rect({ 0, 0, 1920, 145 }, 0, p.base.with_alpha(0.58f), p.base.with_alpha(0));
		list.gradient_rect({ 0, 495, 1920, 365 }, 0, p.base.with_alpha(0), p.base);
		list.rounded_rect({ 0, 859, 1920, 221 }, 0, p.base);
		list.gradient_rect({ 0, 780, 1920, 300 }, 0, item.accent.with_alpha(0), item.accent.with_alpha(p.dark ? 0.09f : 0.05f));
		decor(list, p, c.time, true);

		list.push_transform(1, 0, 0, 24 * (1 - fade), 0);
		list.push_opacity(0.55f + 0.45f * fade);
		const float size = std::min(98.0f, 76100.0f / font.measure(item.title, 100));
		// A heavier title than the kit's standard label weight.
		for (int n = 0; n < 4; n++) {
			text(list, font, item.title, 104 + (n % 2) * 2.0f, 292 + size * 0.355f + (n / 2) * 1.8f, size, p.ink);
		}
		list.gradient_rect_h({ 107, 382, 104, 7 }, 3.5f, Color::rgb(0xff9038), Color::rgb(0xff4c64));
		float next = 104 + text(list, font, item.studio, 104, 445, 23, p.ink);
		for (const auto &field : { std::to_string(item.year), std::string(item.genre) }) {
			list.circle(next + 21, 437, 2.5f, p.ink.with_alpha(0.65f));
			next += 42 + text(list, c.fonts.regular, field, next + 42, 445, 23, p.ink);
		}
		list.pop_opacity();
		list.pop_transform();

		const Rect play{ 104, 487, 255, 76 };
		list.shadow({ 104, 499, 255, 76 }, 38, 27, item.accent.with_alpha(0.3f));
		list.rounded_rect(play, 38, p.button);
		symbol(list, Symbol::play, 176, 525, 21, p.base);
		text(list, font, "Preview", 204, 533, 24, p.base);
		for (int i = 0; i < 2; i++) {
			const float cx = 416 + 95 * i;
			list.shadow({ cx - 38, 494, 76, 76 }, 38, 19, Color::rgb(0x06213c, 0.16f));
			list.circle(cx, 525, 38, p.paper.with_alpha(0.95f));
			const bool marked = !i && stars[selected()];
			symbol(list, i ? Symbol::more : marked ? Symbol::favorite : Symbol::star, cx, 525, 28, marked ? gold : p.ink);
		}
		if (focus == Focus::actions) ring(list, action ? Rect{ 378 + (action - 1) * 95.0f, 487, 76, 76 } : play, 38, p);
		text(list, font, "Your games", 104, 673, 32, p.ink);
		float right = 1650;
		for (int i = 0; i < 2; i++) {
			const char *label = i ? "Artwork" : "Play diary";
			const float w = font.measure(label, 20);
			list.rounded_rect({ right - w - 81, 640, w + 81, 46 }, 23, p.paper.with_alpha(0.91f));
			shoulder(c, p, i ? "L3" : "R3", right - w - 50, 663);
			text(list, font, label, right - 16, 670, 20, p.ink, Align::right);
			right -= w + 97;
		}
		for (int i = 0; i < 2; i++) {
			const float cx = 1738 + i * 56;
			list.circle(cx, 663, 22, p.paper.with_alpha(0.9f));
			symbol(list, i ? Symbol::right : Symbol::left, cx, 663, 16, p.ink);
		}
	}

	void sheet(Canvas &c) const
	{
		const auto &p = colors();
		const auto &font = c.fonts.semibold;
		auto &list = c.list;
		list.glass(c.glass, { 0, 0, 1920, 1080 }, 0, white);
		list.rounded_rect({ 0, 0, 1920, 1080 }, 0, Color::rgb(0x0b1b34, p.dark ? 0.57f : 0.25f));
		list.shadow({ 430, 234, 1060, 648 }, 36, 74, Color::rgb(0x02162b, 0.28f));
		list.rounded_rect({ 430, 216, 1060, 648 }, 36, p.paper);
		if (panel == Panel::details) {
			const auto &item = games[selected()];
			list.image(item.cover, { 484, 281, 394, 394 }, gfx::kCanvasUv, white, 28);
			text(list, font, item.title, 932, 350, std::min(46.0f, 48900.0f / font.measure(item.title, 100)), p.ink);
			text(list, font, item.studio, 934, 406, 25, p.accent);
			paragraph(list, c.fonts.regular, item.blurb, 934, 478, 26, 478, 39, p.muted);
			text(list, font, std::to_string(item.hours) + " hours played", 934, 652, 23, p.ink);
		} else if (panel == Panel::diary) {
			text(list, font, "Play diary", 491, 312, 45, p.ink);
			std::vector<const demo::Item *> items;
			for (const auto &item : games.items()) items.push_back(&item);
			std::stable_sort(items.begin(), items.end(), [](const auto *a, const auto *b) { return a->hours > b->hours; });
			for (int i = 0; i < std::min(5, (int)items.size()); i++) {
				const auto &item = *items[i];
				const float y = 389 + i * 74;
				list.image(item.cover, { 496, y - 29, 58, 58 }, gfx::kCanvasUv, white, 10);
				text(list, font, item.title, 575, y + 8, 24, p.ink);
				list.rounded_rect({ 900, y - 7, 412, 14 }, 7, p.soft);
				list.rounded_rect({ 900, y - 7, 412.0f * item.hours / std::max(items[0]->hours, 1), 14 }, 7, p.primary);
				text(list, font, std::to_string(item.hours) + " h", 1420, y + 8, 22, p.ink, Align::right);
			}
		} else {
			avatar(list, 960, 393, 202, c.time);
			text(list, font, "Player", 960, 575, 42, p.ink, Align::center);
			const auto totals = std::to_string(games.size()) + " games    /    " +
				std::to_string(std::count(stars.begin(), stars.end(), true)) + " favorites";
			text(list, c.fonts.regular, totals, 960, 637, 25, p.muted, Align::center);
		}
		credits(c, p, 492, 793);
		const auto right = hint(c, p, Button::circle, "Back", 1424, 793);
		if (panel == Panel::details) hint(c, p, Button::cross, "Preview", right, 793);
	}

public:
	void draw(app::Frame &frame) const override
	{
		Canvas c{ frame.scene, context.fonts, 0, context.settings.reduced_motion ? 0 : time };
		if (panel == Panel::artwork) {
			const auto &game = games[selected()];
			c.list.gradient_rect({ 0, 0, 1920, 1080 }, 0, game.mid, game.dark);
			const float y = 102 + 8 * std::sin(c.time * 0.4f);
			c.list.shadow({ 526, y + 25, 868, 868 }, 35, 68, Color::rgb(0, 0.4f));
			c.list.image(game.cover, { 526, y, 868, 868 }, gfx::kCanvasUv, white, 35);
			for (int i = 0; i < 2; i++) {
				if (i ? index + 1 < count() : index > 0)
					symbol(c.list, i ? Symbol::right : Symbol::left, i ? 1530 : 390, 540, 34, white);
			}
			hint(c, palettes[1], Button::circle, "Back", 1815, 1025);
			return;
		}
		if (tab) library(c);
		else home(c);
		cards(c);
		top(c);
		bottom(c);
		if (panel != Panel::none || search.visible()) {
			frame.glass = true;
			Canvas overlay{ frame.overlay, context.fonts, frame.glass_texture, c.time };
			if (search.visible()) search.draw(overlay);
			else if (panel == Panel::theme) themePanel(overlay, preview, context.settings.reduced_motion ? 1 : age);
			else sheet(overlay);
		}
	}
};

} // namespace

std::unique_ptr<app::Concept> make_mariachii(app::Context &context)
{
	return std::make_unique<Mariachii>(context);
}

} // namespace hui::concepts
