// Copyright (C) 2026 Mihawk
// SPDX-License-Identifier: GPL-3.0-or-later
#include "../ps5/ui/patterns.hpp"
#include "../ps5/src/ps5_samples.h"
#include <cassert>

void say(const char *, ...) {}

int main()
{
	using namespace ps5ui;
	std::vector<Photo> photos{ {"a", "Clouds", 1}, {"b", "Moon", 0} };
	PhotoBrowser browser;
	browser.move(photos, 1);
	assert(browser.toggle(photos));
	std::reverse(photos.begin(), photos.end());
	assert(!browser.toggle(photos) && browser.selected == "b" && browser.index(photos) == 0);
	photos.erase(photos.begin());
	browser.move(photos, 0);
	assert(browser.selected == "a");
	assert(!browser.toggle({}) && browser.index({}) == -1);
	Transfer transfer{ Transfer::failed, 0.25f };
	transfer.activate();
	transfer.advance(0.25f);
	transfer.activate();
	transfer.advance(1);
	assert(transfer.progress == 0.5f && transfer.status == Transfer::paused);
	transfer.activate();
	transfer.advance(1);
	assert(transfer.status == Transfer::finished && transfer.progress == 1);
	transfer.activate();
	assert(transfer.progress == 0 && transfer.status == Transfer::running);
	Setup setup;
	assert(setup.restore("2110") && setup.step == 2);
	for (auto data : { "", "000", "3102", "9000", "10000", "a001" })
		assert(!setup.restore(data) && setup.encode() == "2110");
	RunConfig run;
	run.frames = 50;
	run.presses.push_back({ "themes", 3, "right" });
	{
		RunScope scope(run);
		assert(ps5_run_config().frames == 50);
	}
	assert(!ps5_run_config().frames && ps5_run_config().presses.empty());
}
