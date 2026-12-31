// SPDX-License-Identifier: GPL-3.0-or-later
// Export the title's own theme registry without linking a Vulkan renderer.
#include "ui/theme.hpp"
#include <cmath>
#include <cstdio>
#include <cstring>
#include "registry.inc"

int main()
{
	using namespace hui::gfx;
	for (const auto &t : ps5ui::title_themes()) {
		std::printf("%s\t%s\t%s\t%d\t%.1f\t%.1f", t.id, t.name, t.family, t.dark, t.radius, t.radius_card);
		for (const Color c : {t.page, t.surface, t.text, t.primary, t.accent, t.on_primary,
		                       t.page_text.a ? t.page_text : t.text}) {
			std::printf("\t#%02x%02x%02x", int(std::round(c.r * 255)), int(std::round(c.g * 255)),
			            int(std::round(c.b * 255)));
		}
		std::puts("");
	}
}
