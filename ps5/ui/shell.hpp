/*
 * PS5 Vulkan Template - the samples title's shared screen furniture and artwork.
 *
 * Copyright (C) 2026 Mihawk
 * SPDX-License-Identifier: GPL-3.0-or-later
 */
#pragma once

#include "kit.hpp"

namespace ps5ui {

// Stable ids go in theme.txt. Positions are only for navigation in this title.
// Designs persist their catalogue ID separately from the filtered display order.
std::span<const hui::ui::Theme> title_themes();

void masthead(hui::ui::Canvas &canvas, const hui::ui::Theme &page, const hui::ui::Theme &saved);
void footer(hui::ui::Canvas &canvas, const hui::ui::Theme &page, std::initializer_list<hui::ui::Hint> hints);
void focus_frame(hui::gfx::DrawList &list, hui::gfx::Rect bounds, float radius, hui::gfx::Color page,
	hui::gfx::Color ink, float amount);

// Full bleed within the supplied rectangle. The ridge and the sun use the
// palette of the preview, even when the surrounding screen uses another.
void landscape(hui::gfx::DrawList &list, hui::gfx::Rect bounds, const hui::ui::Theme &theme, float time);
void sample_art(hui::gfx::DrawList &list, std::string_view id);

} // namespace ps5ui
