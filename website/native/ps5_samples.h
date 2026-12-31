// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
// Mariachii reads this to select its clock. Interactive sessions use local time.
struct WebRunConfig { int frames = 0; };
inline WebRunConfig &ps5_run_config() { static WebRunConfig config; return config; }
