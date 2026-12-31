// SPDX-License-Identifier: GPL-3.0-or-later
// Browser platform for the same Concept factories, shell and input tracker as uikit.
#include "app/tour.hpp"
#include "ps5_samples.h"
#include "concepts/concepts.hpp"
#include "core/save_file.hpp"
#include "gfx/gl_program.hpp"
#include "gfx/gl_renderer.hpp"
#include "platform/ps5/system.hpp"
#include <emscripten.h>
#include <emscripten/html5.h>
#include <algorithm>
#include <cstdarg>
#include <cstdio>

namespace ps5ui {
struct DesignInfo {
	const char *id, *category, *source, *custom;
	bool starter, local;
};
}
#include "designs.inc"

namespace hui::sys {
std::int64_t monotonic_us() { return static_cast<std::int64_t>(emscripten_get_now() * 1000); }
void log(const char *format, ...)
{
	va_list args;
	va_start(args, format);
	vprintf(format, args);
	va_end(args);
	puts("");
}
}

namespace {
using namespace hui;
gfx::GlRenderer renderer;
gfx::Font faces[6];
ui::Fonts fonts;
demo::Catalog catalog;
audio::SoundBank sounds;
audio::Mixer mixer;
std::unique_ptr<app::Shell> shell;
InputTracker tracker;
std::vector<PadSample> events;

void settings()
{
	const auto &s = shell->settings();
	tracker.set_settings({s.swap_confirm});
	mixer.set_bus_gain(audio::Bus::ui, Settings::gain(s.ui_volume));
	mixer.set_bus_gain(audio::Bus::sfx, Settings::gain(s.sfx_volume));
}
}

extern "C" {
EMSCRIPTEN_KEEPALIVE int initLayouts()
{
	EmscriptenWebGLContextAttributes attr;
	emscripten_webgl_init_context_attributes(&attr);
	attr.majorVersion = 2;
	attr.alpha = attr.depth = attr.antialias = false;
	const auto gl = emscripten_webgl_create_context("#layout-canvas", &attr);
	if (gl <= 0 || emscripten_webgl_make_context_current(gl) != EMSCRIPTEN_RESULT_SUCCESS) return 1;
	gfx::set_glsl_prefix("#version 300 es\nprecision highp float;\nprecision highp int;\n");
	if (!renderer.init()) return 2;
	ui::FontRef *refs[] = {&fonts.regular, &fonts.semibold, &fonts.display, &fonts.mono, &fonts.pixel, &fonts.hand};
	const char *names[] = {"inter-regular", "inter-semibold", "montserrat-medium", "dejavu-sans-mono",
	                       "press-start-2p", "patrick-hand"};
	for (size_t i = 0; i < std::size(faces); ++i) {
		std::string bytes;
		if (!save::read_file(std::string("/fonts/") + names[i] + ".huifont", &bytes) || !faces[i].load(bytes)) return 3;
		*refs[i] = {&faces[i], renderer.create_font_texture(faces[i])};
	}
	if (!catalog.build_covers(renderer, fonts)) return 4;
	sounds.load("/sfx");
	shell = std::make_unique<app::Shell>(fonts, catalog, "/tmp", renderer.glass_texture());
	shell->set_version("PS5 Vulkan Template");
	for (size_t i = 0; i < shell->concept_count(); ++i) {
		if (std::string_view(shell->concept_at(i).info().id) != ps5ui::designInfo[i].id) return 5;
	}
	settings();
	return 0;
}

EMSCRIPTEN_KEEPALIVE void pad(unsigned buttons, int lx, int ly, int rx, int ry, int l2, int r2)
{
	PadSample sample;
	sample.connected = true;
	sample.timestamp_us = sys::monotonic_us();
	sample.buttons = buttons;
	sample.left_x = lx;
	sample.left_y = ly;
	sample.right_x = rx;
	sample.right_y = ry;
	sample.l2 = l2;
	sample.r2 = r2;
	events.push_back(sample);
}

EMSCRIPTEN_KEEPALIVE void openLayout(int index)
{
	shell->set_info_open(false);
	shell->show(index, false);
	shell->hide_banner();
	events.clear();
	tracker = {};
	settings();
	pad(0,128,128,128,128,0,0);
	tracker.update(events, sys::monotonic_us());
	events.clear();
}

EMSCRIPTEN_KEEPALIVE int animate(float dt, int width, int height)
{
	const auto input = tracker.update(events, sys::monotonic_us());
	events.clear();
	auto &stats = shell->telemetry();
	stats.push(dt * 1000);
	stats.average_ms += (dt * 1000 - stats.average_ms) * .1f;
	stats.fps = 1000 / std::max(1.f, stats.average_ms);
	stats.voices = mixer.active_voices();
	shell->update(input, dt);
	const auto &feedback = shell->feedback();
	if (input.is_pressed(Action::back) && feedback.cues.empty()) return -1;
	if (shell->take_settings_changed()) settings();
	for (const auto &cue : feedback.cues)
		sounds.play(mixer, cue.set == audio::SoundSet::count ? shell->sound_set() : cue.set, cue);
	shell->compose(renderer);
	renderer.present(0, width, height);
	stats.draw_calls = renderer.last_draw_calls();
	stats.instances = renderer.last_instances();
	return shell->current();
}

EMSCRIPTEN_KEEPALIVE void storeSettings()
{
	save::write_atomic("/tmp/settings.bin", save::encode(save::Kind::settings, 1, encode_settings(shell->settings())));
}

EMSCRIPTEN_KEEPALIVE int rumble()
{
	const auto &feedback = shell->feedback();
	return shell->settings().haptics ? int(feedback.rumble_seconds * 1000) * 256
	                                   + int(feedback.rumble_strength * 255) : 0;
}

EMSCRIPTEN_KEEPALIVE int16_t *mixAudio()
{
	static int16_t samples[2048];
	mixer.render(samples, 1024);
	return samples;
}
}

// Repeat the same scripted input and timing as examples/uikit for the browser
// regression check. Only present the last frame, as in the kit's host tour.
extern "C" EMSCRIPTEN_KEEPALIVE void replay(int index, int width, int height)
{
	ps5_run_config().frames = 300;
	app::Shell test(fonts, catalog, "/tmp", renderer.glass_texture());
	test.set_version("PS5 Vulkan Template");
	app::Tour tour(test, ps5ui::designInfo[index].id);
	for (int i = 0; i < 300; ++i) {
		auto &stats = test.telemetry();
		const float jitter = float((i * 7919) % 97) / 97.0f;
		stats.push(16.3f + jitter * .8f + (i % 211 == 0 ? 5.5f : 0.0f));
		stats.fps = 59.9f;
		stats.average_ms = 16.7f;
		stats.voices = i / 40 % 4;
		test.update(tour.step(1.f / 60), 1.f / 60);
		tour.capture_done();
		if (i < 299) test.rehearse();
	}
	test.compose(renderer);
	renderer.present(0, width, height);
	ps5_run_config().frames = 0;
}
