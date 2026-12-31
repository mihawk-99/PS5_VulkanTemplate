# Interactive showcase

![PS5 Vulkan Template at sunset](../docs/artwork/vulkan-template.webp)

I use the showcase to run all 24 layouts in a browser, compare
[PS5 captures](../GALLERY.md) against [Linux references](../CATALOGUE.md)
and choose a starter.
The site builds to static files. It needs no PS5, SDK, Vulkan driver or database.

## Run locally

From the repository root, on Linux with Node 24, npm, Python 3.10+, Bash,
Git, CMake, Ninja and a C++20 compiler installed, run

```bash
git clone https://github.com/emscripten-core/emsdk.git .deps/emsdk
.deps/emsdk/emsdk install 4.0.23
.deps/emsdk/emsdk activate 4.0.23
cd website
npm ci
npm run dev
```

Open the local URL printed by Astro, including `/PS5_VulkanTemplate/`.
The first build uses [setup-kit.sh](../ps5/ui/setup-kit.sh) to export
the pinned UI kit from a sibling checkout or GitHub. If you already have
Emscripten 4.0.23 on PATH, skip the three SDK commands. The incremental
WebAssembly build uses `build/website` and defaults to six jobs.
Set `JOBS=2` on a smaller machine.

## Play a layout

Select a layout or **Try live demo**. The first launch loads the WebAssembly
module, six fonts and two sound banks. Subsequent layouts share the same
shell while the tab stays open. **Captures** opens the image viewer, source
and starter command. **Play layout** returns to the live screen.

| Controller | Keyboard | Action |
| --- | --- | --- |
| D-pad | Arrows | Move focus, including hold and repeat |
| Cross / Circle | Enter / Backspace | Confirm / back by default |
| Square / Triangle | F / T | Layout actions shown on screen |
| L1 / R1 | Q / E | Switch layouts in the console’s registry order |
| L2 / R2 | Z / C | Triggers, including Mariachii’s tabs |
| Left / right stick | WASD / JUKL (U up, K down) | Analogue controls |
| L3 / R3 | 1 / 2 | Stick clicks |
| Touchpad click | I | Open the kit’s information panel |
| Options | O | Layout menu. Hold one second to exit |
| | Escape | Leave full screen or close the player |

On touchscreens, hold the on-screen buttons or drag the left or right half of
the canvas for the corresponding stick. For example, open Mariachii, move
right to Tidewater, press Square for details and Circle to return to the shelf.

The player runs the same C++ layouts, input tracker, shell and sound mixer as
the PS5 title. The [browser adapter](native/browser.cpp) uses the kit’s GL
renderer through WebGL 2, with the [same pinned source](../ps5/ui/setup-kit.sh).
The adapter supports standard browser gamepads and sends rumble to compatible
devices. Browser mappings and autoplay restrictions vary. A click or key
press can unlock audio. The browser plays UI effects only. The light bar and
the console’s display settings stay on the console. The kit’s settings are
saved in local storage where available. Demonstration content stays in memory.

## Explore

- **Themes** previews the title’s real colour and radius values on browser
  controls. Use Compare themes for a second palette. Copy a swatch, the
  palette JSON or a shareable link. The heart saves items on this device.
- **Components** lets you try sizes, colour, opacity, blur and navigation.
  Apply keeps the changes for that theme while the tab stays open.
- **Samples** links to C++ and GLSL. The figures come from the
  [3 October 2026 sample measurements](../ps5/README.md#the-samples).
- **New project** generates a command to run from the repository root.
  Check that the example ID is free on your console. The palette export is
  separate because [new-title.py](../ps5/tools/new-title.py) accepts a design
  and display settings but has no palette argument.

In the gallery, Tab or use a standard gamepad’s D-pad to move between controls. Enter or
the bottom face button selects. Escape or the right face button goes back.
Left and right switch captures in the still image viewer.

## Build and verify

```bash
npm run build
npm test
npm run preview
```

`npm test` uses Chromium at `/usr/bin/chromium`. Set `CHROME` for another
installation. The check serves the built files to an isolated browser under
the repository path. It fails on missing assets, browser errors, horizontal
overflow and broken interactions. [The frame test](native/compare.mjs)
runs the kit’s own input tours for 300 steps at 1/60 s, renders the last
frame at 960 × 540 and compares it at 480 × 270 against the Linux Vulkan
reference. The limit is 12 levels of mean absolute RGB difference out of 255.
This checks rendered output separately from the browser’s input tests. To keep desktop and phone screenshots,
run `SHOTS=../klog/showcase npm test`.

[The workflow](../.github/workflows/pages.yml) builds and tests pull requests
and pushes to `main`. To publish, select **Settings → Pages → GitHub Actions**
in the repository, then run **Interface showcase** on `main`. The workflow
skips deployment when Pages is unconfigured. The project path is
`/PS5_VulkanTemplate/`. For a root deployment, set `SITE_BASE=/` for both
build and test. Publish only `website/dist/`.

## Keep the catalogue in sync

[The generator](catalogue.py) reads [designs](../ps5/ui/designs.json),
[programs](../ps5/programs.json) and the generator’s reserved title IDs.
It compiles [a small exporter](themes.cpp) with the registry in
[shell.cpp](../ps5/ui/shell.cpp) and the pinned kit’s theme implementation.
The data and copied images are build products. Restart the dev server
after changing those inputs.

I use the recent PS5 images in [docs/artwork/screens](../docs/artwork/screens)
first, then the [archive](../ps5/screenshots), then a labelled
[PC reference](../ps5/reference). Add a reference for each new entry.

The showcase and its adaptation of BlackBearReloaded’s [UI kit](https://github.com/blackbearreloaded/ps5-homebrew-ui)
use [GPL-3.0-or-later](../ps5/licenses/GPL-3.0.txt). The site includes
the Inter font licence and links to the [asset notices](../ps5/ASSETS.md).
The landscape is an AI-assisted adaptation of the README artwork.
