<a id="top"></a>
<h1 align="center">
  <img src="docs/artwork/vulkan-template.webp" width="100%" alt="PS5 Vulkan Template">
</h1>

<p align="center">
  <strong>Build PS5 homebrew with Vulkan.</strong><br>
  Preview a 3D scene or interface on Linux, then compare the same frame on PlayStation 5.
</p>

<p align="center">
  <a href="#architecture"><img src="docs/artwork/badges/vulkan.svg" alt="Vulkan 1.4 on RADV"></a>
  <a href="#the-samples"><img src="docs/artwork/badges/samples.svg" alt="16 Vulkan samples"></a>
  <a href="#the-designs"><img src="docs/artwork/badges/designs.svg" alt="24 interface designs"></a>
  <a href="#the-themes"><img src="docs/artwork/badges/themes.svg" alt="36 title themes"></a>
</p>

<p align="center">
  <a href="https://mihawk-99.github.io/PS5_VulkanTemplate/"><img src="docs/artwork/try-live.svg" width="560" alt="Try it live on your browser"></a><br>
  Play all 24 layouts with a controller, keyboard or touch.
</p>

<p align="center">
  <a href="#preview-on-linux"><strong>Preview&nbsp;on&nbsp;Linux</strong></a> &nbsp;·&nbsp;
  <a href="#make-a-homebrew">Create&nbsp;a&nbsp;title</a> &nbsp;·&nbsp;
  <a href="#quick-start">Build&nbsp;for&nbsp;PS5</a> &nbsp;·&nbsp;
  <a href="CATALOGUE.md">Visual&nbsp;catalogue</a> &nbsp;·&nbsp;
  <a href="#validation">Test&nbsp;results</a>
</p>

<a href="docs/artwork/screens/start.webp">
  <img src="docs/artwork/screens/start.webp" width="100%" alt="Vulkan Template on PS5. A sunset over a mountain lake sits above three choices, Samples, Designs and Themes.">
</a>

<p align="center">
  <sub>Tiles on PS5 · <a href="GALLERY.md">Earlier gallery</a> · <a href="ps5/screenshots/vulkan-template.mp4">Original video</a></sub>
</p>

**Want to try the samples on your console?** [Download v1.000.000](https://github.com/mihawk-99/PS5_VulkanTemplate/releases/tag/v1.000.000)
for the ready-to-copy title (`PPSA99130`). That release has the earlier menus.
[Build from source](#quick-start) for the screens shown here.

## Preview on Linux

Render your first frame with a Linux Vulkan driver. The first run fetches the
pinned dependencies and builds the assets in `build/ps5-host/app`. You can do
this without a console or a PS5 SDK.

```bash
git clone https://github.com/mihawk-99/PS5_VulkanTemplate.git
cd PS5_VulkanTemplate
git submodule update --init external/glm
./ps5v doctor --host
./ps5v preview atelier
```

The last command prints the path to a PNG. Use `./ps5v list` to find another
screen, or try `./ps5v preview uikit --state grid` to render the photo grid.
Use `themes` for the title picker or `uikit.themes` for the kit’s Theme Lab.

<details>
<summary>Linux prerequisites</summary>

I use a Vulkan loader and driver, Clang 18 or newer, CMake 3.20 or newer,
Ninja, Git, curl, zstd, flock and Python 3 with NumPy and Pillow.
`./ps5v doctor --host` lists anything missing.

</details>

<img src="docs/artwork/ridgeline.svg" width="100%" alt="">

## The samples

Each sample is a single C++ class on the same [Vulkan base](base).
Open a picture to see how it sets up its resources and records a frame.
The matching [shaders](shaders/glsl) live under the same sample name.

<p align="center">
  <a href="examples/instancing"><img src="docs/artwork/screens/instancing.webp" width="49%" alt="Instancing draws an asteroid belt around a volcanic planet"></a>
  <a href="examples/indirectdraw"><img src="docs/artwork/screens/indirectdraw.webp" width="49%" alt="Indirect draws fill a field with flowers"></a><br>
  <a href="examples/deferred"><img src="docs/artwork/screens/deferred.webp" width="49%" alt="Deferred shading lights three figures in red, green and blue"></a>
  <a href="examples/bloom"><img src="docs/artwork/screens/bloom.webp" width="49%" alt="Bloom adds a glow to a flying saucer"></a>
</p>

<p align="center">
  <a href="examples/instancing">Instancing</a> · <a href="examples/indirectdraw">Indirect draws</a> · <a href="examples/deferred">Deferred shading</a> · <a href="examples/bloom">Bloom</a><br>
  <strong><a href="CATALOGUE.md#programs">Explore all 16 samples and the three UI programs</a></strong>
</p>

## The designs

Open **Designs** to try 24 interfaces on the controller. I added Mariachii,
Atelier and Orrery alongside the kit’s 21 designs. Choose any of 23 as a
[starter for your own title](#make-a-homebrew). The Component Library stays
in the gallery so you can inspect individual controls.

<p align="center">
  <a href="ps5/ui/designs/mariachii.cpp"><img src="docs/artwork/screens/mariachii.webp" width="49%" alt="Mariachii, a game library with a cover shelf and favourites"></a>
  <a href="ps5/ui/designs/atelier.cpp"><img src="docs/artwork/screens/atelier.webp" width="49%" alt="Atelier, a screenprint collection with interchangeable inks"></a><br>
  <a href="ps5/ui/designs/orrery.cpp"><img src="docs/artwork/screens/orrery.webp" width="49%" alt="Orrery, an interactive atlas of five worlds"></a>
  <a href="https://github.com/mihawk-99/PS5_VKHomebrewUI/blob/2188642afbcc8d84d36149124f3d9e39dc1b1a05/src/concepts/neon.cpp"><img src="docs/artwork/screens/neon.webp" width="49%" alt="Neon Arcade, a racing menu against a luminous skyline"></a>
</p>

<p align="center">
  <a href="ps5/ui/designs/mariachii.cpp">Mariachii</a> · <a href="ps5/ui/designs/atelier.cpp">Atelier</a> · <a href="ps5/ui/designs/orrery.cpp">Orrery</a> · <a href="https://github.com/mihawk-99/PS5_VKHomebrewUI/blob/2188642afbcc8d84d36149124f3d9e39dc1b1a05/src/concepts/neon.cpp">Neon Arcade</a><br>
  <strong><a href="CATALOGUE.md">Browse all 24 designs with controls, code and starter commands</a></strong>
</p>

Press **Triangle** in Designs to try the [five reusable patterns](ps5/ui/README.md#reusable-patterns).
Browse photos on a shelf or in a grid, resume setup, inspect controls or retry
a simulated transfer. The [UI guide](ps5/ui/README.md#components-and-visual-foundations)
covers the components behind them.

## The themes

<p align="center">
  <a href="docs/artwork/screens/themes.webp"><img src="docs/artwork/screens/themes.webp" width="49%" alt="Themes previews eight palettes at a time with Tiles applied"></a>
  <a href="docs/artwork/screens/launcher.webp"><img src="docs/artwork/screens/launcher.webp" width="49%" alt="The Samples browser in Tiles with the Starter lantern selected"></a>
</p>

Pick one of **36 themes** for Home, the Samples and Designs browsers and the
settings windows. I refreshed Tiles and added Daybreak, Grove, Orchid, Dune,
Lagoon and Petal to the [original 30 palettes](GALLERY.md#themes).
Each design keeps its own artwork and colours when you open it.

<details>
<summary>Controller guide</summary>

| Screen | Controls |
| --- | --- |
| Home | Move with the D-pad and open with **Cross**. |
| Samples | **Cross** starts a sample. **Options** returns to the list. **Circle** takes you home from the list. |
| Designs | **L1 / R1** turn pages or switch designs. **L2 / R2** filter by task. **Square** shows the source and starter. **Cross** opens a design. Hold **Options** for a second to go home. |
| Themes | Preview with the D-pad, turn pages with **L1 / R1** and apply with **Cross**. **Circle** goes home with the last applied theme. |

</details>

## Architecture

<img src="docs/artwork/architecture.svg" width="100%" alt="Your scene or optional UI runs on a shared frame loop with controller input and capture. The PS5 build links RADV and the platform layer into the title.">

I use the same program for both targets. On Linux the system Vulkan driver
draws the reference frame. On PS5, [PS5_Vulkan](https://github.com/mihawk-99/PS5_Vulkan)
builds RADV from [PS5_Mesa](https://github.com/mihawk-99/PS5_Mesa).
The title links that driver and the platform layer from
[PS5_PayloadSDK](https://github.com/mihawk-99/PS5_PayloadSDK).

The [shared runner](ps5/src/runner.cpp) manages each program’s lifetime.
The [PS5 port](ps5/README.md#how-the-port-works) handles the display,
pad, sound, logging and exit through the shell.

## Make a homebrew

Choose a unique title ID on your console, written as `PPSA` and five digits.
Replace the example ID and run **one** of these commands from the template.

**3D starter** · Edit `examples/mygame/mygame.cpp` to replace the lit glTF
model, change the camera or add settings. The starter source uses the MIT licence.

```bash
python3 ps5/tools/new-title.py ../PS5_MyGame --title-id PPSA99121 --name "My Game"
```

**UI starter** · Edit `examples/myapp/kit/screen.cpp` to change your copy
of the design. This includes the GPL-3.0-or-later UI module.

```bash
python3 ps5/tools/new-title.py ../PS5_MyApp --title-id PPSA99122 --name "My App" --ui neon
```

Run `python3 ps5/tools/new-title.py --ui list` for the starter names.
After [setting up the PS5 tools](#quick-start), run `ps5/tools/build.sh`,
`ps5/tools/deploy.sh` and `ps5/tools/run.sh` from the new project.
A normal launch goes straight into your program.

<details>
<summary>Check a generated title for foundation updates</summary>

I generate from a committed revision. Each title records that revision,
dependency pins and hashes of copied files in `foundation.lock.json`.
Run this from the template to see updates, local edits and conflicts
without writing to the title.

```bash
python3 ps5/tools/new-title.py --preview-upgrade ../PS5_MyGame
```

</details>

## Quick start

**Build the samples for PS5.** From the [Linux checkout](#preview-on-linux),
leave room beside the repository for the three [companion projects](#architecture).

```bash
ps5/tools/bootstrap.sh --check
ps5/tools/bootstrap.sh
./ps5v build --ps5
```

Bootstrap clones missing projects, prepares the pinned SDK and builds the
tools and RADV locally. The first driver build takes a while. The packaged
title lands in `dist/PPSA99130/`.

**Prepare the console.** I use an existing homebrew environment with
[etaHEN](https://github.com/etaHEN/etaHEN),
[ShadowMountPlus](https://github.com/drakmor/ShadowMountPlus) for `/data/homebrew`,
[ftpsrv](https://github.com/ps5-payload-dev/ftpsrv) and
[klogsrv](https://github.com/ps5-payload-dev/klogsrv).
Set `PS5_HOST` in the ignored `../PS5_Vulkan/.env`. Once per boot, upload
the control payload and load it with the console’s payload loader.

```bash
(cd ../PS5_Vulkan && python3 tools/ps5_console.py deploy-payload)
```

**Deploy and test.** Check that `PPSA99130` is free or already belongs to
Vulkan Template. Run `ps5/tools/deploy.sh` and wait for ShadowMountPlus to
list the title. With the console idle, run the full suite.

```bash
ps5/tools/run.sh full
```

## Validation

On 31 December 2026, I compared frame 300 of each case on PS5 with the
PC reference. The screenshots above come from that run, reduced for the page.

| PS5 run | [`1f049893`](https://github.com/mihawk-99/PS5_VulkanTemplate/commit/1f049893) | [v1.000.000](https://github.com/mihawk-99/PS5_VulkanTemplate/releases/tag/v1.000.000) |
| --- | --- | --- |
| Date | 31 Dec 2026 | 4 Oct 2026 |
| Passed | **46 / 46** | **42 / 42** |
| Steady fps | 119.8–119.9 | 119.9 |
| Largest mean difference | 4.9 / 255 | 4.5 / 255 |

I reopened the title and checked four more frames, including cancelling a
theme preview and returning to the selected photo. All four passed.
The [hardware report](ps5/README.md#the-samples) covers the Settings frame
spikes, the launcher missing the first exit status and the shell event after
exit. I haven’t assessed sound or rumble by hand.

On Linux, `./ps5v test --host full` passed all 46 cases. I also checked
[28 scripted gallery states](ps5/ui/states.json).
[Repeat the checks](ROADMAP.md#repeat-the-checks) or
[view the earlier console gallery](GALLERY.md).

<img src="docs/artwork/ridgeline.svg" width="100%" alt="">

## Documentation

| Guide | What you’ll find |
| --- | --- |
| [Interactive showcase](website/README.md) | Play the 24 C++ layouts in your browser, compare themes and configure a project |
| [Visual catalogue](CATALOGUE.md) | PC renders, source, controls and Vulkan features |
| [PS5 port](ps5/README.md) | Build tools, runtime, adding samples and console measurements |
| [UI module](ps5/ui/README.md) | Components, patterns, data and design registration |
| [Roadmap](ROADMAP.md) | Architecture, design library and verification |
| [Asset notices](ps5/ASSETS.md) | Authors, licences and sources for packaged assets |
| [Upstream README](README.upstream.md) | Sascha Willems’ examples and credits |

<details>
<summary><strong>Repository layout</strong></summary>

- [`base/`](base) holds the Vulkan example base and PS5 hooks.
- [`examples/`](examples) holds the programs in [`ps5/programs.json`](ps5/programs.json). Their GLSL and SPIR-V live in [`shaders/glsl/`](shaders/glsl).
- [`ps5/src/`](ps5/src) contains the runtime, [`ps5/tools/`](ps5/tools) the build and console tools, and [`ps5/ui/`](ps5/ui) the optional UI module.
- [`external/`](external) contains dependencies including glm and Dear ImGui. The upstream `assets/` submodule is optional.

</details>

### With an agent

Start with [AGENTS.md](AGENTS.md). The five skills cover [architecture](skills/ps5-agent-native/SKILL.md),
[homebrew development](skills/ps5-homebrew/SKILL.md), [console tests](skills/ps5-console/SKILL.md),
[porting](skills/ps5-porting/SKILL.md) and [releases](skills/ps5-release/SKILL.md).

<details>
<summary>Link the skills into an agent’s skills folder</summary>

```bash
mkdir -p ~/.claude/skills
for skill in ps5-agent-native ps5-homebrew ps5-console ps5-porting ps5-release; do
    ln -sfn "$PWD/skills/$skill" ~/.claude/skills/$skill
done
```

</details>

## Fork, credits, licences

I forked [Sascha Willems’ Vulkan examples](https://github.com/SaschaWillems/Vulkan)
and kept their history on `main`. The foundation and 3D starter are
[MIT](LICENSE.md). Changes to upstream files carry a `PS5` comment or a
`VK_EXAMPLE_PS5` guard.

BlackBearReloaded created the [UI kit](https://github.com/blackbearreloaded/ps5-homebrew-ui),
including its designs, themes, components and sounds. My
[PS5_VKHomebrewUI fork](https://github.com/mihawk-99/PS5_VKHomebrewUI)
renders it with Vulkan. The [optional UI module](ps5/ui/README.md)
uses GPL-3.0-or-later. [Assets](ps5/ASSETS.md) keep their own licences.

RADV is MIT. A distributed PS5 title links the GPL-3.0 platform layer and
is therefore [GPL-3.0](ps5/README.md#licences).

## Disclaimer

This independent homebrew project has no affiliation with or endorsement
from Sony Interactive Entertainment. PlayStation and PS5 are trademarks
of Sony Interactive Entertainment Inc. No Sony SDK, firmware, keys or
system modules are included.

Running homebrew requires a modified console and may void its warranty or
breach the platform’s terms of service. Use only hardware and content you own,
at your own risk.

<p align="center"><a href="#top">Back to top</a> · <a href="CATALOGUE.md">Visual catalogue</a> · <a href="ps5/README.md">PS5 port</a></p>
