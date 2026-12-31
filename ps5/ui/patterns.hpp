// PS5 Vulkan Template - reusable pattern state, independent of the renderer.
// Copyright (C) 2026 Mihawk
// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include <algorithm>
#include <array>
#include <cstdint>
#include <span>
#include <string>
#include <string_view>

namespace ps5ui {

// Textures belong to the caller. Keep IDs stable across content changes.
struct Photo {
	std::string id, caption;
	uint32_t texture = 0;
};

struct PhotoBrowser {
	std::string selected;
	bool full = false;

	int index(std::span<const Photo> photos) const
	{
		for (size_t i = 0; i < photos.size(); ++i) {
			if (photos[i].id == selected) return (int)i;
		}
		return photos.empty() ? -1 : 0;
	}

	void move(std::span<const Photo> photos, int delta)
	{
		if (photos.empty()) {
			full = false;
			return;
		}
		selected = photos[std::clamp(index(photos) + delta, 0, (int)photos.size() - 1)].id;
	}

	bool toggle(std::span<const Photo> photos)
	{
		move(photos, 0);
		full = !full && !photos.empty();
		return full;
	}
};

struct Transfer {
	enum Status { running, paused, failed, finished };
	Status status = running;
	float progress = 0;

	void activate()
	{
		if (status == finished) progress = 0;
		status = status == running ? paused : running;
	}

	void advance(float amount)
	{
		if (status != running) return;
		progress = std::min(1.0f, progress + amount);
		if (progress >= 1) status = finished;
	}
};

struct Setup {
	int step = 0;
	std::array<int, 3> choices{};

	std::string encode() const
	{
		std::string data(1, char('0' + step));
		for (int value : choices) data += char('0' + value);
		return data;
	}

	bool restore(std::string_view data)
	{
		if (data.size() != 4 || data[0] < '0' || data[0] > '3' ||
			data.substr(1).find_first_not_of("01") != std::string_view::npos) return false;
		step = data[0] - '0';
		for (int i = 0; i < 3; i++) choices[i] = data[i + 1] - '0';
		return true;
	}
};

} // namespace ps5ui
