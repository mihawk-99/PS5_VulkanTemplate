# The UI module

Console-grade interfaces for a title, drawn with Vulkan: the kit of
BlackBearReloaded's [ps5-homebrew-ui](https://github.com/blackbearreloaded/ps5-homebrew-ui)
(an instanced signed-distance-field renderer, springs, a 32-voice mixer with two
sets of recorded cues, thirty themes, a component library and twenty-one complete
designs), through my fork
[PS5_VKHomebrewUI](https://github.com/mihawk-99/PS5_VKHomebrewUI), which adds the
Vulkan backend (`gfx::VkRenderer`) beside upstream's OpenGL one. BlackBearReloaded
made the kit's designs, themes, components and sounds. I added three more designs
and a browser in the template.

## Licence: GPL-3.0-or-later, and only where it is used

The kit is GPL-3.0-or-later, so this module is too: everything in `ps5/ui/`, the
programs that draw with it (`examples/uikit/`), and the kit's assets
(`ps5/assets.json` lists each with its licence: OFL-1.1 and Bitstream Vera for the
fonts, GPL-3.0-or-later for the sounds and music). The rest of the template stays
MIT. A title made without the module (`new-title.py` without `--ui`) has none of
these files and builds none of the kit, so its source stays MIT; a built title is
GPL-3.0-or-later as a whole either way, since every title links the platform
layer (`skills/ps5-release/references/licensing.md`).

## What is here

| File | What it does |
| --- | --- |
| `setup-kit.sh` | exports the pinned PS5_VKHomebrewUI revision into `.deps/hui` (from `../PS5_VKHomebrewUI`, or GitHub) |
| `ui.cmake` | included by `ps5/CMakeLists.txt` when this folder exists: compiles the kit (not its OpenGL backend or its own console layer) into the title, defines `PS5_UI`, and tells `build-assets.py` to lay the kit's assets into `/app0/assets/hui/` |
| `kit.hpp`, `kit.cpp` | `ps5ui::Kit` (the renderer, the six fonts, the mixer on the console's audio output, the cues, the music, the pad as the kit's input frames, the sample covers) and `ps5ui::KitExample`, the base class a program that draws with the kit derives from |
| `hui_platform.cpp` | the kit's five system calls (`hui::sys::log`, the clock...) on the template's `platform.h` |
| `start.cpp`, `samples_menu.cpp`, `theme_picker.cpp` | the samples title's start screen (Samples, Designs, Themes), its Samples menu (`ps5_run_launcher` hands over to it) and its Themes picker |
| `shell.hpp`, `shell.cpp` | the title's palette list, masthead, focus ring and pad hints |
| `landscape.cpp`, `sample_art.cpp` | the animated landscape on Home and in Themes, and the sample illustrations I draw once into textures as the menu opens |
| `designs.json` | stable registry order, categories, source ownership, controls and starter choices |
| `gallery.cpp` | filter by task, inspect source and preview thumbnails in a separate context |
| `patterns.hpp`, `library.cpp`, `states.json` | reusable interaction models, five working screens and named controller sequences |
| `designs/` | Mariachii, Atelier and Orrery, each with its own layout, controls and tour |
| `overlay_theme.cpp` | the samples' ImGui settings windows in the title's theme: `ps5StyleOverlay` and `ps5OverlayFont`, which the base class's overlay calls (weak defaults in `ps5/src/example_ps5.cpp` keep upstream's look without the module) |

**The title's theme** comes from `ps5ui::title_themes()`. I save its ID in
`/app0/hui/theme.txt` so changing the order keeps existing choices intact.
`ps5ui::active_theme()` falls back to `tiles` and always uses it in a test run.
Scripted CROSS updates the preview's check mark for that run without writing the file.
The Designs browser uses the title theme. Its screens have their own settings.

The title's Tiles uses midnight blue. Daybreak and Lagoon put a sailboat on the
lake, Dune has a sunburst, Orchid has stars, and Grove and Petal have drifting
leaves and petals. The artwork uses the kit's drawing primitives throughout.

**Leaving** a kit program is OPTIONS held for a second (`ps5ui::HoldToLeave`, which
shows the hold as it fills); a press is the program's.

The template's platform layer gives the module what the kit's own console layer
gave it: every pad reading of the frame (`pad_readings`, so a tap shorter than a
frame counts), rumble (`pad_vibrate`), the light bar (`pad_light_bar`) and a 48 kHz
output thread (`audio_start`). They are MIT and any title may use them. The kit reads
player 0, the user who started the title; the other signed-in users' controllers
are there through the `pad_player` calls.

## Browsing designs

In **Designs** I use the D-pad to pick a screen, L1/R1 to turn pages and
CROSS to open it. L2/R2 switch between All, Library, Media, Games,
HUD, Utilities, Setup and Settings. SQUARE shows the source and starter flag. TRIANGLE
opens the pattern library. I remember the last design I opened by ID in
`/app0/hui/design.txt`. The gallery lists the template designs first
without changing the order the kit uses internally.

Once I open a design, L1/R1 switch designs and the touch pad shows details.
CIRCLE backs out of a panel or, when the design leaves it free, returns to
the browser. Holding OPTIONS always takes me home.

* [Mariachii](designs/mariachii.cpp) follows the layout of my PS5_Mariachii.
  L2/R2 switch between Home, Library and Favorites. TRIANGLE marks a favorite,
  CROSS previews artwork and a tap on OPTIONS opens seven palettes. The titles
  and covers are the kit's fictional collection. I draw the city, coast and
  decorations with the kit's primitives. Favorites and palettes last for the session.
* [Atelier](designs/atelier.cpp) shows a collection of screenprints. SQUARE
  changes the inks and CROSS toggles a full-screen view.
* [Orrery](designs/orrery.cpp) lets me move between five planets with the
  D-pad. CROSS opens the field notes and TRIANGLE marks the current planet.

`python3 ps5/tools/new-title.py --ui list` shows the 23 standalone choices.
The Component Library is a set of pages for the gallery. A generated title
gets its own screen in `examples/<id>/kit/screen.cpp`. Mariachii's drawing
helpers are in `ps5/ui/designs/mariachii/`.

## Reusable patterns

From Designs, press TRIANGLE. L1/R1 switch examples. L2/R2 cycle the states
of a photo layout or control. TRIANGLE previews a palette. SQUARE cycles
large type, high contrast, reduced motion and the default. CIRCLE closes
the full view first, then returns to the gallery and drops the preview.
The examples leave the saved title theme alone.

| Example | Input and result | Host preview |
| --- | --- | --- |
| Photo shelf | Right, CROSS, CIRCLE returns to the second photo. Move in full view to change the selection. | `./ps5v preview uikit --state return` |
| Photo grid | Up and down move three positions. L1 switches back to the same ID on the shelf. | `--state grid` |
| Components | Up and down switch between button, slider, toggle and checkbox. Left and right adjust, CROSS activates or resets. | `--state slider` |
| Download queue | Up and down select a transfer. CROSS pauses, resumes, retries from retained progress or restarts a completed transfer. This is a simulation. | `--state retry` |
| First run | Choose appearance, text size and motion with the D-pad. CROSS advances. Reopening the example resumes the current step. | `--state resume` |

| Inspect a control | Pause and retry | Resume setup |
| --- | --- | --- |
| ![Slider](../screenshots/patterns/slider.png) | ![Queue](../screenshots/patterns/queue.png) | ![Setup](../screenshots/patterns/resume.png) |

These PC captures use the input sequences in [states.json](states.json).
I run `python3 tests/patterns.py` to replay them and compare the results.
I inspect the full-size images under `klog/patterns/` before changing
any of the 480×270 references in `ps5/screenshots/patterns/`.

### Replace the photo collection

I use [PhotoBrowser](patterns.hpp) independently or pass content to
[Library](kit.hpp) before drawing it. Each texture is a renderer handle
I own. The library copies the captions and IDs. A zero handle draws
a missing-art placeholder. I give each item a distinct stable ID.

```cpp
ps5ui::Library library;
// Once the renderer has my artwork
library.setPhotos({ {"north", "North shore", northTexture},
                    {"harbour", "Looking back", 0} });
library.prepare(kit);
```

Each frame I call `library.update(input, feedback)` and
`library.draw(canvas, dt, reducedMotion)` as [Gallery](gallery.cpp) does.
A false return requests Back. `PhotoBrowser::selected` is the selected
ID and `full` is the full-view flag. A replacement list retains that ID,
falls back to its first item if necessary, and safely accepts an empty list.
The shelf and three-column grid page through six items at a time. Artwork
uses a 2:1 area on a 1920×1080 canvas. The body starts about 100 pixels
from the edge. The shelf limits captions to four lines and the grid fits
one line. [Library](library.cpp) handles the input, focus frame and hints.

`Transfer::activate()` changes the requested state. My application supplies
progress through `advance()` and marks failures. `Setup::encode()` stores a
step and three binary choices. `restore()` rejects invalid data. The example
saves to `/app0/hui/setup-demo.txt` after each choice. Scripted runs keep
that state in memory. The choices only style this example.

### Components and visual foundations

I draw with `hui::ui::Painter` on the kit canvas. For example, when my
model has a normalized value and a focus state I use
`paint.slider(bounds, value, {focused ? 1.f : 0.f, 0.f, disabled})`.
The [live state viewer](library.cpp) uses the same painter and the kit's
`PushButton`. For tabs, cards, dialogs, fields and lists I start with
`./ps5v preview components` and inspect `.deps/hui/src/concepts/components/`.

| Role | Where I change it |
| --- | --- |
| Surface, ink, emphasis and contrast | `Theme::page`, `surface`, `text`, `text_muted`, `primary`, `on_primary` in `.deps/hui/src/ui/theme.hpp` |
| Corner, elevation and type | `Corner`, `SurfaceStyle`, `FontRole` and the six faces in `kit.fonts` |
| Focus and spacing | `focus_frame`, `masthead` and `footer` in [shell.cpp](shell.cpp) |
| Motion and sound | `Theme::omega`, `Theme::sounds`, `ui::Feedback` and `audio::Cue`. Reduced motion skips entrance movement while transfer time advances. |
| Icons and actions | `.deps/hui/src/ui/glyphs.hpp`, `ui::Button` and the hints passed to `footer` |

### Register one design

1. Add `designs/<id>.cpp` exporting `hui::concepts::make_<id>(app::Context &)`.
   The concept's ID must match. Use [Atelier](designs/atelier.cpp) as a small example.
2. Append one entry to [designs.json](designs.json) with `origin` set to `template`,
   its name, category, controls, customization and starter flag. Put additional
   drawing sources in `helpers`. Keep older entries in order for existing settings.
   CMake regenerates the registry and test variants. Leave the exported kit untouched.
3. Render `FRAMES=299 ./ps5v preview uikit.<id>` for initial inspection. After
   review, save frame 300 with `ps5/tools/host-reference.sh --save uikit.<id>`
   and regenerate the visual catalogue. The title generator reads committed records.

## A program that draws with the kit

```cpp
class VulkanExample : public ps5ui::KitExample
{
	std::unique_ptr<hui::app::Shell> shell; // or a design, or your own draw lists
public:
	VulkanExample() { settings.overlay = false; ps5.ownOverlay = true; }
	void prepare() override
	{
		VulkanExampleBase::prepare();
		prepareKit(); // fonts, covers, sound
		shell = std::make_unique<hui::app::Shell>(kit.fonts, kit.catalog, PS5_APP_ROOT "/hui",
			kit.renderer.glass_texture());
		prepared = true;
	}
	void render() override
	{
		prepareFrame();
		shell->update(kit.input(), std::min(frameTimer, 0.05f));
		kit.play(shell->feedback(), shell->sound_set());
		kit.tick(frameTimer);
		shell->compose(kit.renderer);  // queue the layers
		buildKitCommandBuffer();       // off-screen work, then the pass; a lambda adds a 3D scene under the UI
		submitFrame();
	}
};
```

`examples/uikit/uikit.cpp` connects the browser to the kit's shell. The kit's own
guides say how to build a screen from its components and themes:
`.deps/hui/` has the source, and the fork's `docs/` (COMPONENTS.md, THEMES.md,
KIT.md, CRAFT.md) the rest; `docs/VULKAN.md` there describes the backend.

## Moving the pin

1. In PS5_VKHomebrewUI: merge upstream, then check both backends on the PC
   (`tools/host-snapshots.sh`, `tools/host-snapshots-vk.sh`,
   `tools/compare-backends.py`), commit and push.
2. Here: the new revision in `setup-kit.sh`, `ps5/tools/build.sh`, then
   `ps5/tools/host-reference.sh uikit $(python3 ps5/tools/check-run.py --resolve all | grep '^uikit\.')`
   and the same on the console with `ps5/tools/run.sh`.
3. New pictures on purpose get new references (`host-reference.sh --save`), named in
   the commit.
