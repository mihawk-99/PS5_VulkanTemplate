// PS5 Vulkan Template
// Copyright (C) 2026 Mihawk
// SPDX-License-Identifier: MIT
#include "vulkanexamplebase.h"
#include "ps5_samples.h"
#include <chrono>
#include <memory>

double now()
{
	return std::chrono::duration<double>(std::chrono::steady_clock::now().time_since_epoch()).count();
}

Result ps5_run_program(VulkanExampleBase *example, uint32_t frameBudget, const std::string &capture,
	const int *selection)
{
	const double start = now();
	Result result;
	std::unique_ptr<VulkanExampleBase> owner(example);
	try {
		if (!example) throw std::runtime_error("program factory returned null");
		example->benchmark.active = frameBudget > 0;
		example->ps5.frameBudget = frameBudget;
		example->ps5.screenshotPath = capture;
		if (!example->initVulkan()) {
			throw std::runtime_error("initVulkan failed");
		}
		say("renderer: %s", example->vulkanDevice->properties.deviceName);
		example->prepare();
		const double loopStart = now();
		example->renderLoop();
		const double end = now();
		result.frames = example->ps5.framesDrawn;
		result.seconds = end - start;
		// The frame rate once the first frames (pipeline compiles, uploads) are
		// behind it, up to the last frame (whose screenshot takes its time)
		const auto &times = example->ps5;
		if (times.halfwayTime > 0.0 && times.lastFrameTime > times.halfwayTime) {
			result.steadyFps = (frameBudget - 1 - frameBudget / 2) / (times.lastFrameTime - times.halfwayTime);
		} else if (end > loopStart) {
			result.steadyFps = result.frames / (end - loopStart);
		}
		if (frameBudget && result.frames != frameBudget) throw std::runtime_error("incomplete frame budget");
		result.ok = true;
	} catch (const std::exception &e) {
		result.error = e.what();
		result.seconds = now() - start;
	}
	if (example && example->vulkanDevice && example->vulkanDevice->logicalDevice) {
		vkDeviceWaitIdle(example->vulkanDevice->logicalDevice);
	}
	if (result.ok && selection && !frameBudget) result.selection = *selection;
	return result;
}

int ps5_screen_result(const Result &result)
{
	if (!result.ok) {
		if (ps5_run_config().frames) throw std::runtime_error(result.error);
		say("screen: %s", result.error.c_str());
	}
	return result.selection;
}
