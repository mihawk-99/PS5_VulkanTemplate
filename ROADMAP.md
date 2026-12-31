# PS5 Vulkan Template modernization roadmap

## Verification

**2026-12-31 · Hardware verification.** I deployed `1f049893` and checked
all 46 cases on PS5. Four more passed after reopening the title, including
scripted theme cancellation and selection restoration. I recorded
[the measurements, the Settings frame interval and the shell and launcher
events](ps5/README.md#the-samples). Physical controller feel, audio quality
and the hosted Actions run remain unverified.

| Project | What I changed | How I checked it |
| --- | --- | --- |
| Architecture | [Shared program lifetime](ps5/src/runner.cpp), [scoped settings](ps5/src/run_config.cpp), optional presentation hooks, independent [object targets](ps5/CMakeLists.txt) and [native factories](ps5/README.md#adding-a-sample) | [Runtime checks](tests/runtime.py) reopened Themes, cancelled a preview and drew another program after injected failures before initialization, preparation and rendering. |
| Design library | [24 designs](CATALOGUE.md), 36 title themes, [five reusable examples](ps5/ui/README.md#reusable-patterns) and seven task filters. The queue simulates transfers. The separate setup example keeps progress locally. | [28 named states](ps5/ui/states.json) rendered at frame 150. Four sampled heading contrasts ranged from 13.3 to 21.0 to one. These checks cover the headings in those frames only. |
| Run reports | [Shared checks](ps5/tools/check-run.py) produce JSON, screenshots and differences. `all` retains its 42 cases. | The PC and PS5 each passed 46 of 46 at frame 300. I also tested stale, missing, flat and changed frames and a missing exit status. |
| Independent PC preview | [ps5v](ps5v) and [host staging](ps5/tools/host-run.py) | On a clean export with cached dependencies, Mariachii took 50.5 s from source, 1.2 s warm and 3.9 s after touching its source. Only that object and the host executable rebuilt. This excludes download time. |
| CI | [Template workflow](.github/workflows/template.yml) for main, PRs and an optional manual Linux GPU run | Locally checked workflow syntax, 45 asset declarations, 69 shader pairs, the catalogue and starter generation. Mesa software Vulkan rendered Home and the gallery and passed the gallery comparison at frame 300. |
| Registration | [Programs](ps5/programs.json) and [designs](ps5/ui/designs.json) feed the [catalogue generator](ps5/tools/catalogue.py). Existing kit indices keep their order. New selections use IDs. | A temporary design reached the build, registry, test selector and starter metadata. Duplicate IDs failed. |
| Generated projects | [Generator](ps5/tools/new-title.py), [foundation receipt and upgrade preview](ps5/tools/foundation.py) | I compiled all 23 screen copies for syntax, generated plain, Settings and Mariachii projects twice, compared source trees, rendered them on Linux and built PS5 packages. I tested both a local edit and a conflict without overwriting either. |
| Documentation | [Start here](README.md#preview-on-linux), [visual catalogue](CATALOGUE.md), [controller examples](ps5/ui/README.md#reusable-patterns) | `python3 tests/visual_catalogue.py --check` checks the generated index against the records and reference paths. |

### Gallery measurements

On my RTX 3080 I opened the gallery three times per mode and turned two
pages on each visit. The median time to generate the first page's previews
fell from 14.97 ms to 7.70 ms. The first page uses 9,750,528 bytes of RGBA
pixels instead of 29,251,584. After all pages have loaded, both modes retain
29,251,584 bytes. These figures exclude driver overhead. The gallery warms
one neighbouring preview per settled frame. A warmed page took about 0.01 ms
to assemble its cards on the CPU. That excludes presentation and GPU time.
I keep individual measurements in `klog/runtime/measurements.json`.

### Repeat the checks

```bash
./ps5v doctor --host
python3 tests/checks.py
python3 tests/visual_catalogue.py --check
./ps5v test --host full
python3 tests/screens.py
python3 tests/patterns.py
python3 tests/runtime.py
python3 tests/starters.py --render
```

On the machine with the PS5 toolchain I can add `--package` to the last
command. The temporary projects reuse the samples ID for local testing
and never deploy. For the actual samples title I build with `./ps5v build --ps5`.
Once I have confirmed the console is idle, I use
`ps5/tools/deploy.sh && ps5/tools/run.sh full` and inspect the returned
frames. The [previous hardware measurements](ps5/README.md#the-samples)
remain historical.

---

## Original plan

I kept the eight goals and acceptance tests below as written at `f8a52aee`.
The verification table above tracks the implementation.

## 1. Modernize the entire architecture

My first change would let the sample runner and the theme picker share the code that starts and stops a Vulkan program. Today [the runner](ps5/src/main.cpp), [Home](ps5/ui/start.cpp), [Samples](ps5/ui/samples_menu.cpp) and [Themes](ps5/ui/theme_picker.cpp) each handle that sequence. A change to initialization or error handling can reach one path and miss the others.

### Give each part one owner

| Part | What I would put there | What I would keep stable |
| --- | --- | --- |
| Platform | Keep clock, pad readings, audio output, logging and shell exit behind [the platform interface](ps5/src/platform.h). Select the PC or PS5 implementation at build time. | The SDK owns the platform layer. PS5_Vulkan owns the RADV build and link recipe. |
| Runtime | Separate launch, menu routing and one program's lifetime from test-file parsing in `ps5/src/main.cpp`. Pass run settings in and return the result, selection and frame count. | A single-program title opens directly. The samples title returns to the right screen with its selection intact. |
| Rendering | Keep the Vulkan base, explicit device feature requests and frame submission together. Keep settings layout behind an optional presentation hook. | Existing render-pass and dynamic-rendering examples remain valid. Each program gets the device features it requested. |
| Programs | Give new template programs ordinary C++ source files and explicit creation functions. Keep [the wrapper](ps5/src/wrap.cpp.in) for unmodified upstream samples. | I can still copy a sample into a title and merge upstream fixes without reorganizing the upstream tree. |
| UI | Separate kit integration, shared controls, reusable screen patterns and individual designs under [ps5/ui/](ps5/ui/). | The GPL UI remains opt-in. The plain starter and core source stay MIT. |
| Build and assets | Split the current [CMake object target](ps5/CMakeLists.txt) into independently buildable parts matching those responsibilities. Give each program explicit shader and asset dependencies. | Keep the existing build scripts, the asset manifest, licence notices and committed GLSL/SPIR-V pairs. |

### Migrate one path at a time

1. **Start with Themes.** Extract a shared runner for initialization, preparation, rendering, capture, error reporting and teardown. Keep theme selection in the picker. Exercise normal return, failed initialization and a fixed-frame run before moving Home and Samples. Share the code while preserving a separate Vulkan instance and device for each program.
2. **Make state ownership visible.** Put frame budget, scripted input, clocks, camera orbit and capture destination in a run configuration. Keep mutable frame state with the running program. An interactive launch after a test must inherit none of its scripted input or timing.
3. **Make resource lifetime explicit.** Pair acquisition with cleanup, including failed preparation. Keep per-frame resources indexed by the in-flight frame and presentation resources by the swapchain image. Measure startup time, frame pacing and memory over repeated open/close cycles before changing caches or sharing textures.
4. **Unify the build inputs.** Give programs stable IDs, creation functions, feature requirements, assets and test selections in one catalogue. Generate the build and runtime lists from those records. Remove the need for CMake and Python to parse C++ macro formatting. Keep UI-only records in the optional module.
5. **Prove both configurations.** Build a plain starter and a UI starter from the same revision. Trace which objects and assets each includes. Compare an incremental screen edit with a clean build and record which targets rebuilt.

**Acceptance test** — I can add a new template program without editing the upstream base or adding its headers to `prelude.h`. I can open Themes twice, cancel a preview, recover from a failed sample and quit through the shell. The existing frames stay within tolerance. I require a full console run before calling the foundation migration proven.

## 2. Turn the UI into a comprehensive design library

The [gallery](ps5/ui/gallery.cpp) already opens 24 interactive designs. I want it to answer a second question for a title author. *Which parts can I reuse, and where do I connect my own content?* A creator should be able to take one control, a complete flow or an entire screen.

### Organize the library by what I can reuse

| Level | Examples | What I would ship with it |
| --- | --- | --- |
| Visual foundations | Colour roles, type scale, spacing, corners, elevation, icons, motion and sound cues | Named values, light and dark examples, contrast checks and reduced-motion behaviour |
| Components | Buttons, tabs, cover cards, lists, sliders, text entry, dialogs and progress indicators | A live state viewer for the existing kit components, with controller bindings, source links and small usage examples |
| Interaction patterns | Shelf to details, grid to full view, search and filters, settings with apply/cancel, pause and resume | A working example with sample data, an input sequence and a documented rule for restoring focus |
| Layouts | Full-width artwork and shelf, sidebar and details, editorial spread, cover grid, dashboard and HUD | Content slots, text limits, safe areas and examples at different content densities |
| Complete designs | Library, media player, file browser, settings, onboarding, gallery and game overlays | A controller tour, screenshots, supported customization, required assets and a starter command where available |

### Keep each interface distinct

| [Mariachii](ps5/ui/designs/mariachii.cpp) | [Atelier](ps5/ui/designs/atelier.cpp) | [Orrery](ps5/ui/designs/orrery.cpp) |
| --- | --- | --- |
| ![Mariachii library](ps5/reference/uikit.mariachii.png) | ![Atelier print gallery](ps5/reference/uikit.atelier.png) | ![Orrery planet explorer](ps5/reference/uikit.orrery.png) |
| Borrow the shelf, favorites and return from details. Supply titles, artwork and actions. | Borrow thumbnail selection and full-screen viewing. Supply a collection, captions and artwork. | Borrow spatial selection, notes and bookmarks. Supply objects, facts and selection state. |

I would keep the **36 title themes** separate from layout choices. Home, Samples and the Designs browser use the title theme. Mariachii has seven local palettes, Atelier has ink choices and Orrery has its own lighting and type. Each design would declare which settings it supports. A shared focus rule can still look like a cover outline in one design and an orbital ring in another.

### Build a working library browser

- **Find by task.** Filter by library, media, settings, utilities, onboarding, HUD or game menu. Show which screens can start a title and which demonstrate components. Keep the current 23 starter choices and the gallery-only Component Library.
- **Inspect a state.** Jump to loading, empty, error, disabled, long translated text and populated states where relevant. Show the focused item, action hints and where Back will return. Reuse those same scenarios for screenshot tests.
- **Try variations.** Preview supported palettes, larger text, high contrast and reduced motion using the same content. Check for clipping, invisible focus and actions conveyed by colour alone. Cancel restores the previous settings.
- **Take it into a title.** Link each example to the source, data it consumes, events it emits, required assets and licence. Keep the screen editable in the generated project. Reuse the pinned kit's controls and send general kit fixes to its owning repository.
- **Expand by use case.** Start with a download queue that can pause, retry and recover, then extend the existing first-run example with resumable setup. Add each as a reusable interaction and as a finished screen with its own visual direction.

**First library milestone** — Use a small photo collection with stable IDs, images and captions. Browse it as a shelf or as a thumbnail grid, open a photo full screen and return to the same item. Draw the shelf from Mariachii and the grid and full-screen interaction from Atelier.

**Acceptance test** — Replace the collection without editing the controls. Test an empty collection, missing artwork, a long caption, reduced motion and focus restoration. The two original designs keep their own appearance and standalone exports.

## 3. Make the test results trustworthy

I checked the test selector against the 46 pictures under `ps5/reference/`. The three existing invocations cover different sets.

| Existing selection | Cases | Screens skipped |
| --- | ---: | --- |
| `all` | 42 | Home, Samples, Themes and the Designs browser |
| `start launcher themes all` | 45 | The Designs browser |
| `start launcher themes all uikit` | 46 | None |

I would add a `full` selection that runs each parent screen and its variants, including only menus a title builds. I would preserve the current meaning of `all` for existing scripts.

The PC capture loop in `ps5/tools/host-reference.sh` accepts the final status line and skips a missing picture. It reads from a shared screenshot folder. I would give each run fresh output, require one picture per requested case, and share the image checks in `ps5/tools/check-run.py`. I would print a verdict for each case, write a JSON result with the revision and renderer, and show the expected frame, actual frame and difference on failure. Updating references stays an explicit operation after visual review.

**Acceptance test** — A stale capture, a missing image, a flat frame and a deliberate change above the existing tolerance each fail. A normal full run accounts for all 46 current cases. A generated single-screen title also passes its own smaller suite.

## 4. Let a PC preview stand alone

The host build already writes its own `samples.txt` and `ui.txt`. I would let `build-assets.py` and `check-run.py` take a build directory, then stage the host's assets in its own app folder. Today the renderer depends on `dist/<title-id>/assets` and the tools read console build metadata.

I would keep the existing scripts callable and add a small command front end to the same functions.

| Proposed command | Result |
| --- | --- |
| `./ps5v doctor --host` | Check host dependencies and show a fix for each missing one |
| `./ps5v preview mariachii` | Build the host target, render a fresh preview and print its location |
| `./ps5v test --host full` | Compare all expected frames and write a report |
| `./ps5v build --ps5` | Use the existing toolchain, link recipe and packaging scripts |

**Acceptance test** — From an empty build folder I can preview a design on Linux without a console address, the PS5 toolchain or a RADV build. After an edit, I can rerender just that design. I measure cold and warm times separately.

## 5. Put the checks on main

The tracked workflow in `.github/workflows/build.yml` targets `master` and builds the upstream desktop project. I would add a dedicated template workflow for `main`. Its first job checks the catalogue, asset notices, shader sources and generated projects. Its second job compiles the host target and renders a small set of scenes on a compatible Vulkan runner. I would run the full suite on a GPU with the necessary features and report unsupported cases separately.

I would keep the console and private configuration local. A hardware report records frame pacing, image differences, klog availability and clean exit separately from host results.

**Acceptance test** — A pull request that drops a design from the build, breaks the plain starter, ships an unlisted asset or changes a reference unexpectedly fails with the affected file and case named.

## 6. Register a design once

I would extend the program catalogue from section 1 with a record for each template-owned design. Each record has a stable ID, name, factory, source files, starter eligibility and test cases. I would derive the build list, gallery entries, variant names, generator choices and documentation table from it. Today these decisions span `ps5/ui/ui.cmake`, `ps5/ui/gallery.cpp`, `ps5/src/samples.cpp` and `ps5/tools/new-title.py`. The pinned kit remains untouched. I would keep existing saved indices stable during migration and store new preferences by ID.

I would measure the time to the first usable page and peak texture memory. The browser currently renders every thumbnail up front. I would compare that with rendering the visible page first and preloading its neighbours, including the time to turn a page.

**Acceptance test** — Register one fixture and see it in the build, browser, tests and eligible starter list. Reject duplicates. Confirm that the Component Library stays gallery-only and previous preferences still load.

## 7. Keep generated titles reproducible and upgradable

I would replace exact comment and macro substitutions in `new-title.py` with explicit file templates. The generator should read the asset manifest and GLM revision from the same committed template revision as the source. Each generated project gets a record of its foundation, SDK and optional kit revisions plus hashes of copied foundation files.

An upgrade preview can then classify unchanged foundation files, local edits and conflicts. The title's own program, screen, assets and identity remain under the author's control. A plain export keeps its MIT source boundary. UI code stays opt-in.

**Acceptance test** — Generate a plain starter, a kit screen and a template screen from the same revision twice. Compare their source trees, build them, and test an upgrade preview against a deliberately customized title. No local edits are overwritten.

## 8. Make the first steps easy to find

I would put three links above the screenshot gallery in the README. They would lead directly to previewing a design, creating a title and building for the console. A generated visual catalogue would link each design to its controls, source, starter command and verified screenshots. Each sample would list the technique, required GPU features, assets and latest hardware evidence. I would keep the upstream examples in place so future merges stay manageable.

**Acceptance test** — A contributor can start from the first screen of the README, choose an interface, find its source and run its smallest relevant test. The docs distinguish PC renders from hardware captures.

## Delivery order

| Milestone | What I would demonstrate |
| --- | --- |
| Shared runtime | Themes uses the same runner as a sample. Fresh captures cover both paths and failures release their resources. |
| Reusable UI | One photo collection works in two layouts, including the return from full view. The library browser shows the source and the same states the tests exercise. |
| Independent development | A clean PC checkout previews a design. One catalogue drives the build, gallery, generator and checks on `main`. |
| Verified migration | Both starter types build, an upgrade preserves local edits, and the console report covers the complete suite, frame pacing and clean exit. |
