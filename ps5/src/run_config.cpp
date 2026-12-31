// PS5 Vulkan Template
// Copyright (C) 2026 Mihawk
// SPDX-License-Identifier: MIT
#include "ps5_samples.h"
#include <fstream>
#include <sstream>
#ifndef PS5_APP_ROOT
#define PS5_APP_ROOT "/app0"
#endif

namespace {
const RunConfig defaults;
const RunConfig *active = &defaults;
const char *const testRunPath = PS5_APP_ROOT "/test-run.txt";
}

const RunConfig &ps5_run_config() { return *active; }
RunScope::RunScope(const RunConfig &config) : previous(active) { active = &config; }
RunScope::~RunScope() { active = previous; }

bool readTestRun(RunConfig &run)
{
	std::ifstream file(testRunPath);
	if (!file) {
		return false;
	}
	std::string line;
	while (std::getline(file, line)) {
		std::istringstream words(line);
		std::string key;
		if (!(words >> key)) {
			continue;
		}
		if (key == "frames") {
			words >> run.frames;
		} else if (key == "screenshot") {
			run.screenshot = true;
		} else if (key == "samples") {
			for (std::string id; words >> id;) {
				run.samples.push_back(id);
			}
		} else if (key == "press") {
			Ps5Press press;
			if (words >> press.program >> press.frame >> press.action) {
				run.presses.push_back(press);
			}
		} else if (key == "beat") {
			words >> run.beat;
		} else if (key == "orbit") {
			// "orbit 20" for every program, "orbit deferred 8" for one
			std::string first, second;
			words >> first;
			if (words >> second) {
				run.orbits[first] = std::stof(second);
			} else {
				run.orbit = std::stof(first);
			}
		} else if (key == "overlay") {
			std::string value;
			words >> value;
			run.hideOverlay = value == "off";
		} else {
			say("test run: unknown line \"%s\"", line.c_str());
		}
	}
	file.close();
	remove(testRunPath);
	if (run.frames == 0) {
		run.frames = 300;
	}
	return true;
}
