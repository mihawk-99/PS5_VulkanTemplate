# Visual catalogue

These are PC references at frame 300. I keep [console measurements](ps5/README.md#the-samples) separate, including the full PS5 run and the checks after reopening.

[PC setup](README.md#preview-on-linux) · [Create a title](README.md#make-a-homebrew) · [Patterns and data](ps5/ui/README.md#reusable-patterns) · [Vulkan programs](#programs)

## 24 designs

Run `./ps5v preview uikit.mariachii` with any ID below after `uikit.`. In Designs use L2/R2 to filter, Square for details and Triangle for patterns. Cross opens the selection. Hold OPTIONS to leave.

Add the starter flag to `python3 ps5/tools/new-title.py ../MyTitle --name "My Title" --title-id PPSA12345` using your own unique ID. I edit the copy in `examples/mytitle/kit/screen.cpp`. The UI module uses the [kit fonts and sound sets](ps5/ASSETS.md) and is GPL-3.0-or-later.

### Library

| Host frame | Design and source | Try this | Starter |
| --- | --- | --- | --- |
| <a href="ps5/reference/uikit.aurora.png"><img src="ps5/reference/uikit.aurora.png" width="224" alt="Aurora Shelf"></a> | [Aurora Shelf](https://github.com/mihawk-99/PS5_VKHomebrewUI/blob/2188642afbcc8d84d36149124f3d9e39dc1b1a05/src/concepts/aurora.cpp)<br>`aurora` | Cross opens details, Triangle favorites.<br>Cover shelf and actions | `--ui aurora` |
| <a href="ps5/reference/uikit.paper.png"><img src="ps5/reference/uikit.paper.png" width="224" alt="Paper Library"></a> | [Paper Library](https://github.com/mihawk-99/PS5_VKHomebrewUI/blob/2188642afbcc8d84d36149124f3d9e39dc1b1a05/src/concepts/paper.cpp)<br>`paper` | L2/R2 filter, Square sorts, Cross opens details.<br>Filters and sort order | `--ui paper` |
| <a href="ps5/reference/uikit.carousel.png"><img src="ps5/reference/uikit.carousel.png" width="224" alt="Cover Wheel"></a> | [Cover Wheel](https://github.com/mihawk-99/PS5_VKHomebrewUI/blob/2188642afbcc8d84d36149124f3d9e39dc1b1a05/src/concepts/carousel.cpp)<br>`carousel` | Spin with the left stick, Cross opens, Triangle favorites.<br>Covers and selection | `--ui carousel` |
| <a href="ps5/reference/uikit.store.png"><img src="ps5/reference/uikit.store.png" width="224" alt="Storefront"></a> | [Storefront](https://github.com/mihawk-99/PS5_VKHomebrewUI/blob/2188642afbcc8d84d36149124f3d9e39dc1b1a05/src/concepts/store.cpp)<br>`store` | L2/R2 filter, Cross chooses, Square opens the cart.<br>Products and cart | `--ui store` |
| <a href="ps5/reference/uikit.mariachii.png"><img src="ps5/reference/uikit.mariachii.png" width="224" alt="Mariachii"></a> | [Mariachii](ps5/ui/designs/mariachii.cpp)<br>`mariachii` | L2/R2 switch tabs, Square opens details, Triangle favorites, OPTIONS previews palettes.<br>7 palettes | `--ui mariachii` |

### Games

| Host frame | Design and source | Try this | Starter |
| --- | --- | --- | --- |
| <a href="ps5/reference/uikit.neon.png"><img src="ps5/reference/uikit.neon.png" width="224" alt="Neon Arcade"></a> | [Neon Arcade](https://github.com/mihawk-99/PS5_VKHomebrewUI/blob/2188642afbcc8d84d36149124f3d9e39dc1b1a05/src/concepts/neon.cpp)<br>`neon` | D-pad selects a track, Cross confirms.<br>Tracks and menus | `--ui neon` |
| <a href="ps5/reference/uikit.radial.png"><img src="ps5/reference/uikit.radial.png" width="224" alt="Radial Dial"></a> | [Radial Dial](https://github.com/mihawk-99/PS5_VKHomebrewUI/blob/2188642afbcc8d84d36149124f3d9e39dc1b1a05/src/concepts/radial.cpp)<br>`radial` | Aim with the left stick, Cross equips.<br>Slots and equipment | `--ui radial` |
| <a href="ps5/reference/uikit.constellation.png"><img src="ps5/reference/uikit.constellation.png" width="224" alt="Constellation"></a> | [Constellation](https://github.com/mihawk-99/PS5_VKHomebrewUI/blob/2188642afbcc8d84d36149124f3d9e39dc1b1a05/src/concepts/constellation.cpp)<br>`constellation` | D-pad moves, L2/R2 zoom, Cross unlocks, Triangle refunds.<br>Nodes and unlocks | `--ui constellation` |
| <a href="ps5/reference/uikit.trophies.png"><img src="ps5/reference/uikit.trophies.png" width="224" alt="Trophy Room"></a> | [Trophy Room](https://github.com/mihawk-99/PS5_VKHomebrewUI/blob/2188642afbcc8d84d36149124f3d9e39dc1b1a05/src/concepts/trophies.cpp)<br>`trophies` | L2/R2 filter, Square sorts, Triangle earns a trophy.<br>Goals and badges | `--ui trophies` |
| <a href="ps5/reference/uikit.inventory.png"><img src="ps5/reference/uikit.inventory.png" width="224" alt="Satchel"></a> | [Satchel](https://github.com/mihawk-99/PS5_VKHomebrewUI/blob/2188642afbcc8d84d36149124f3d9e39dc1b1a05/src/concepts/inventory.cpp)<br>`inventory` | Cross picks up or equips, Circle puts back.<br>Items and slots | `--ui inventory` |

### Media

| Host frame | Design and source | Try this | Starter |
| --- | --- | --- | --- |
| <a href="ps5/reference/uikit.editorial.png"><img src="ps5/reference/uikit.editorial.png" width="224" alt="Editorial"></a> | [Editorial](https://github.com/mihawk-99/PS5_VKHomebrewUI/blob/2188642afbcc8d84d36149124f3d9e39dc1b1a05/src/concepts/editorial.cpp)<br>`editorial` | D-pad scrolls, L2/R2 turn pages.<br>Pages and type | `--ui editorial` |
| <a href="ps5/reference/uikit.player.png"><img src="ps5/reference/uikit.player.png" width="224" alt="Now Playing"></a> | [Now Playing](https://github.com/mihawk-99/PS5_VKHomebrewUI/blob/2188642afbcc8d84d36149124f3d9e39dc1b1a05/src/concepts/player.cpp)<br>`player` | D-pad seeks five seconds, L2/R2 seek fifteen.<br>Track list and transport | `--ui player` |
| <a href="ps5/reference/uikit.atelier.png"><img src="ps5/reference/uikit.atelier.png" width="224" alt="Atelier"></a> | [Atelier](ps5/ui/designs/atelier.cpp)<br>`atelier` | D-pad browses, Cross enlarges, Square changes inks.<br>Ink sets | `--ui atelier` |
| <a href="ps5/reference/uikit.orrery.png"><img src="ps5/reference/uikit.orrery.png" width="224" alt="Orrery"></a> | [Orrery](ps5/ui/designs/orrery.cpp)<br>`orrery` | D-pad selects a world, Cross toggles notes, Triangle bookmarks.<br>Worlds and notes | `--ui orrery` |

### HUD

| Host frame | Design and source | Try this | Starter |
| --- | --- | --- | --- |
| <a href="ps5/reference/uikit.hud.png"><img src="ps5/reference/uikit.hud.png" width="224" alt="Field HUD"></a> | [Field HUD](https://github.com/mihawk-99/PS5_VKHomebrewUI/blob/2188642afbcc8d84d36149124f3d9e39dc1b1a05/src/concepts/hud.cpp)<br>`hud` | D-pad selects abilities, Square heals, OPTIONS pauses.<br>Abilities and objectives | `--ui hud` |

### Utilities

| Host frame | Design and source | Try this | Starter |
| --- | --- | --- | --- |
| <a href="ps5/reference/uikit.dashboard.png"><img src="ps5/reference/uikit.dashboard.png" width="224" alt="Pulse Dashboard"></a> | [Pulse Dashboard](https://github.com/mihawk-99/PS5_VKHomebrewUI/blob/2188642afbcc8d84d36149124f3d9e39dc1b1a05/src/concepts/dashboard.cpp)<br>`dashboard` | D-pad moves, Cross expands a panel.<br>Panels and readouts | `--ui dashboard` |
| <a href="ps5/reference/uikit.terminal.png"><img src="ps5/reference/uikit.terminal.png" width="224" alt="Phosphor"></a> | [Phosphor](https://github.com/mihawk-99/PS5_VKHomebrewUI/blob/2188642afbcc8d84d36149124f3d9e39dc1b1a05/src/concepts/terminal.cpp)<br>`terminal` | D-pad navigates, Cross executes the highlighted command.<br>Commands and responses | `--ui terminal` |
| <a href="ps5/reference/uikit.files.png"><img src="ps5/reference/uikit.files.png" width="224" alt="File Browser"></a> | [File Browser](https://github.com/mihawk-99/PS5_VKHomebrewUI/blob/2188642afbcc8d84d36149124f3d9e39dc1b1a05/src/concepts/files.cpp)<br>`files` | D-pad moves, Cross opens, Circle goes up.<br>Folders and file actions | `--ui files` |
| <a href="ps5/reference/uikit.components.png"><img src="ps5/reference/uikit.components.png" width="224" alt="Component Library"></a> | [Component Library](https://github.com/mihawk-99/PS5_VKHomebrewUI/blob/2188642afbcc8d84d36149124f3d9e39dc1b1a05/src/concepts/components.cpp)<br>`components` | L2/R2 change page, OPTIONS changes theme.<br>30 kit themes | Gallery only |
| <a href="ps5/reference/uikit.toolbox.png"><img src="ps5/reference/uikit.toolbox.png" width="224" alt="Toolbox"></a> | [Toolbox](https://github.com/mihawk-99/PS5_VKHomebrewUI/blob/2188642afbcc8d84d36149124f3d9e39dc1b1a05/src/concepts/toolbox.cpp)<br>`toolbox` | On Sound, D-pad selects a cue, Cross plays, Square switches sets.<br>Tools and sound sets | `--ui toolbox` |

### Setup

| Host frame | Design and source | Try this | Starter |
| --- | --- | --- | --- |
| <a href="ps5/reference/uikit.keyboard.png"><img src="ps5/reference/uikit.keyboard.png" width="224" alt="First Run"></a> | [First Run](https://github.com/mihawk-99/PS5_VKHomebrewUI/blob/2188642afbcc8d84d36149124f3d9e39dc1b1a05/src/concepts/keyboard.cpp)<br>`keyboard` | Cross types, Square deletes, L2 shifts, R2 finishes.<br>Prompts and text | `--ui keyboard` |
| <a href="ps5/reference/uikit.boot.png"><img src="ps5/reference/uikit.boot.png" width="224" alt="Launch Sequence"></a> | [Launch Sequence](https://github.com/mihawk-99/PS5_VKHomebrewUI/blob/2188642afbcc8d84d36149124f3d9e39dc1b1a05/src/concepts/boot.cpp)<br>`boot` | D-pad browses tips, Cross confirms.<br>Tips and transitions | `--ui boot` |

### Settings

| Host frame | Design and source | Try this | Starter |
| --- | --- | --- | --- |
| <a href="ps5/reference/uikit.settings.png"><img src="ps5/reference/uikit.settings.png" width="224" alt="Control Room"></a> | [Control Room](https://github.com/mihawk-99/PS5_VKHomebrewUI/blob/2188642afbcc8d84d36149124f3d9e39dc1b1a05/src/concepts/settings.cpp)<br>`settings` | L2/R2 change category, D-pad adjusts.<br>Categories and values | `--ui settings` |
| <a href="ps5/reference/uikit.themes.png"><img src="ps5/reference/uikit.themes.png" width="224" alt="Theme Lab"></a> | [Theme Lab](https://github.com/mihawk-99/PS5_VKHomebrewUI/blob/2188642afbcc8d84d36149124f3d9e39dc1b1a05/src/concepts/themes.cpp)<br>`themes` | L2/R2 preview themes, Cross applies.<br>30 kit themes | `--ui themes` |

## Programs

Render one with `./ps5v test --host starter`, replacing `starter` with its ID. I list the main GPU features here. The linked source requests individual device features. All builds include Roboto Medium. The UI programs also use the shared `@ui` assets. [Asset sources and licences](ps5/ASSETS.md) · [Earlier console results for the UI](ps5/README.md#the-ui-module)

| Host frame | Program and source | Technique and GPU features | Additional assets |
| --- | --- | --- | --- |
| <a href="ps5/reference/starter.png"><img src="ps5/reference/starter.png" width="224" alt="Starter"></a> | [Starter](examples/starter/starter.cpp)<br>`starter`<br>[GLSL](shaders/glsl/starter) | The program a new homebrew grows from: a textured, lit glTF model and a settings window<br>**dynamicRendering** | lantern |
| <a href="ps5/reference/gltfloading.png"><img src="ps5/reference/gltfloading.png" width="224" alt="glTF model loading"></a> | [glTF model loading](examples/gltfloading/gltfloading.cpp)<br>`gltfloading`<br>[GLSL](shaders/glsl/gltfloading) | A glTF scene: meshes, materials, textures, node hierarchy<br>**graphics** | FlightHelmet |
| <a href="ps5/reference/texturemipmapgen.png"><img src="ps5/reference/texturemipmapgen.png" width="224" alt="Mipmaps made at run time"></a> | [Mipmaps made at run time](examples/texturemipmapgen/texturemipmapgen.cpp)<br>`texturemipmapgen`<br>[GLSL](shaders/glsl/texturemipmapgen) | A texture's mip chain made with image blits, and how filtering uses it<br>**graphics** | tunnel.gltf<br>metalplate_nomips_rgba.ktx |
| <a href="ps5/reference/pbrtexture.png"><img src="ps5/reference/pbrtexture.png" width="224" alt="Physically based rendering"></a> | [Physically based rendering](examples/pbrtexture/pbrtexture.cpp)<br>`pbrtexture`<br>[GLSL](shaders/glsl/pbrtexture) | Metal and roughness maps lit by an HDR environment (image based lighting)<br>**graphics** | cube.gltf<br>videocamera<br>kloofendal_cube.ktx |
| <a href="ps5/reference/shadowmapping.png"><img src="ps5/reference/shadowmapping.png" width="224" alt="Shadow mapping"></a> | [Shadow mapping](examples/shadowmapping/shadowmapping.cpp)<br>`shadowmapping`<br>[GLSL](shaders/glsl/shadowmapping) | A directional light's depth map, filtered with PCF<br>**graphics** | shadowscene_columns.gltf<br>shadowscene_shapes.gltf |
| <a href="ps5/reference/deferred.png"><img src="ps5/reference/deferred.png" width="224" alt="Deferred shading"></a> | [Deferred shading](examples/deferred/deferred.cpp)<br>`deferred`<br>[GLSL](shaders/glsl/deferred) | A G-buffer in several render targets, then many lights in one pass<br>**graphics** | armor<br>floor.gltf<br>cobblestone_color_rgba.ktx<br>cobblestone_normal_rgba.ktx |
| <a href="ps5/reference/bloom.png"><img src="ps5/reference/bloom.png" width="224" alt="Bloom"></a> | [Bloom](examples/bloom/bloom.cpp)<br>`bloom`<br>[GLSL](shaders/glsl/bloom) | Bright parts blurred in two separable passes and added back<br>**graphics** | retroufo.gltf<br>retroufo_glow.gltf<br>cube.gltf<br>cubemap_space.ktx |
| <a href="ps5/reference/multisampling.png"><img src="ps5/reference/multisampling.png" width="224" alt="Multisampling (MSAA)"></a> | [Multisampling (MSAA)](examples/multisampling/multisampling.cpp)<br>`multisampling`<br>[GLSL](shaders/glsl/multisampling) | Anti-aliasing with multisampled attachments resolved at the end of the pass<br>**MSAA** | lantern |
| <a href="ps5/reference/instancing.png"><img src="ps5/reference/instancing.png" width="224" alt="Instancing"></a> | [Instancing](examples/instancing/instancing.cpp)<br>`instancing`<br>[GLSL](shaders/glsl/instancing) | Thousands of rocks in one draw, each with data of its own<br>**graphics** | rock.gltf<br>planet.gltf<br>lavaplanet_rgba.ktx<br>texturearray_rocks_rgba.ktx |
| <a href="ps5/reference/indirectdraw.png"><img src="ps5/reference/indirectdraw.png" width="224" alt="Indirect drawing"></a> | [Indirect drawing](examples/indirectdraw/indirectdraw.cpp)<br>`indirectdraw`<br>[GLSL](shaders/glsl/indirectdraw) | Draw calls read from a GPU buffer, many meshes and instances each<br>**indirect draw** | plants.gltf<br>ground_disc.gltf<br>skysphere.gltf<br>texturearray_plants_rgba.ktx<br>ground_dry_rgba.ktx |
| <a href="ps5/reference/computeparticles.png"><img src="ps5/reference/computeparticles.png" width="224" alt="Compute particles"></a> | [Compute particles](examples/computeparticles/computeparticles.cpp)<br>`computeparticles`<br>[GLSL](shaders/glsl/computeparticles) | A particle system moved by a compute shader and drawn as points<br>**compute queue** | particle01_rgba.ktx<br>particle_gradient_rgba.ktx |
| <a href="ps5/reference/descriptorindexing.png"><img src="ps5/reference/descriptorindexing.png" width="224" alt="Bindless textures"></a> | [Bindless textures](examples/descriptorindexing/descriptorindexing.cpp)<br>`descriptorindexing`<br>[GLSL](shaders/glsl/descriptorindexing) | One descriptor array of textures, indexed per object in the shader<br>**descriptor indexing** | None |
| <a href="ps5/reference/dynamicrendering.png"><img src="ps5/reference/dynamicrendering.png" width="224" alt="Dynamic rendering"></a> | [Dynamic rendering](examples/dynamicrendering/dynamicrendering.cpp)<br>`dynamicrendering`<br>[GLSL](shaders/glsl/dynamicrendering) | Rendering without render pass and framebuffer objects<br>**dynamicRendering** | lantern |
| <a href="ps5/reference/imgui.png"><img src="ps5/reference/imgui.png" width="224" alt="On-screen UI"></a> | [On-screen UI](examples/imgui/main.cpp)<br>`imgui`<br>[GLSL](shaders/glsl/imgui) | Dear ImGui drawn over a 3D scene, with windows of its own<br>**graphics** | imgui_models.gltf<br>imgui_background.gltf<br>imgui_ring.gltf |
| <a href="ps5/reference/meshshader.png"><img src="ps5/reference/meshshader.png" width="224" alt="Mesh shaders"></a> | [Mesh shaders](examples/meshshader/meshshader.cpp)<br>`meshshader`<br>[GLSL](shaders/glsl/meshshader) | Geometry made by task and mesh shaders, with no vertex input<br>**meshShader, taskShader** | None |
| <a href="ps5/reference/rayquery.png"><img src="ps5/reference/rayquery.png" width="224" alt="Ray queries"></a> | [Ray queries](examples/rayquery/rayquery.cpp)<br>`rayquery`<br>[GLSL](shaders/glsl/rayquery) | Shadows traced against an acceleration structure from a fragment shader<br>**rayQuery, accelerationStructure** | shadowscene_columns.gltf |
| <a href="ps5/reference/uikit.png"><img src="ps5/reference/uikit.png" width="224" alt="Homebrew UI"></a> | [Homebrew UI](examples/uikit/uikit.cpp)<br>`uikit` | Browse interactive interface designs. L1/R1 switch designs, hold OPTIONS to come back<br>**graphics** | @ui |
| <a href="ps5/reference/uioverlay.png"><img src="ps5/reference/uioverlay.png" width="224" alt="UI over a game"></a> | [UI over a game](examples/uioverlay/uioverlay.cpp)<br>`uioverlay`<br>[GLSL](shaders/glsl/uioverlay) | The kit's HUD and a frosted pause menu (OPTIONS) over a 3D scene; hold OPTIONS to come back<br>**dynamicRendering** | lantern<br>@ui |
| <a href="ps5/reference/uiscreen.png"><img src="ps5/reference/uiscreen.png" width="224" alt="UI starter"></a> | [UI starter](examples/uiscreen/uiscreen.cpp)<br>`uiscreen` | The program a UI homebrew grows from: one of the kit's designs, full screen; hold OPTIONS to come back<br>**graphics** | @ui |

I regenerate this page with `python3 tests/visual_catalogue.py`.
