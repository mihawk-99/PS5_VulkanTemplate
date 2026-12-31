# Interactive showcase

![PS5 Vulkan Template at sunset](../docs/artwork/vulkan-template.webp)

I use the showcase to compare [PS5 captures](../GALLERY.md) against
[Linux references](../CATALOGUE.md), try the UI colours and choose a starter.
The site builds to static files. It needs no PS5, SDK, Vulkan driver or database.

## Run locally

From the repository root, on Linux with Node 24, npm, Python 3.10+, Bash,
Git and a C++20 compiler installed, run

```bash
cd website
npm ci
npm run dev
```

Open the local URL printed by Astro, including `/PS5_VulkanTemplate/`.
The first build uses [setup-kit.sh](../ps5/ui/setup-kit.sh) to export
the pinned UI kit from a sibling checkout or GitHub.

## Explore

- **Layouts** opens a full-screen viewer with a Linux reference and a PS5
  capture where available. Use the arrows or swipe between entries. The
  controller hints describe what the native program does. These are still frames.
- **Try live demo** opens a browser version of Home. Choose a palette and
  select a tile to open that section of the site.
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

Tab or use a standard gamepad’s D-pad to move between controls. Enter or
the bottom face button selects. Escape or the right face button goes back.
Left and right switch captures in the viewer.

## Build and verify

```bash
npm run build
npm test
npm run preview
```

`npm test` uses Chromium at `/usr/bin/chromium`. Set `CHROME` for another
installation. The check serves the built files to an isolated browser under
the repository path. It fails on missing assets, browser errors, horizontal
overflow and broken interactions. To keep desktop and phone screenshots,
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
