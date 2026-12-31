# PS5 capture gallery

[Home](README.md) · [Current designs and source](CATALOGUE.md) · [Samples](#samples) · [Designs](#designs) · [Themes](#themes)

These are my earlier console captures. The [current home screen](README.md)
and [theme picker](README.md#the-themes) have changed since I took them.

## Samples

On 2 October 2026, I saved frame 300 of each sample on PS5. All 16 held
119.9 fps at 3840 × 2160. The largest mean difference from the corresponding
PC frame was 4.5 levels out of 255. Select a picture to open its source.

<table>
<tr>
<td width="50%" valign="top"><a href="examples/starter"><img src="ps5/screenshots/starter.jpg" alt="Starter"></a><br><b>01 &middot; Starter</b><br><sub>The program a new homebrew grows from: a textured, lit glTF model and a settings window</sub></td>
<td width="50%" valign="top"><a href="examples/gltfloading"><img src="ps5/screenshots/gltfloading.jpg" alt="glTF model loading"></a><br><b>02 &middot; glTF model loading</b><br><sub>A glTF scene: meshes, materials, textures, node hierarchy</sub></td>
</tr>
<tr>
<td width="50%" valign="top"><a href="examples/texturemipmapgen"><img src="ps5/screenshots/texturemipmapgen.jpg" alt="Mipmaps made at run time"></a><br><b>03 &middot; Mipmaps made at run time</b><br><sub>A texture's mip chain made with image blits, and how filtering uses it</sub></td>
<td width="50%" valign="top"><a href="examples/pbrtexture"><img src="ps5/screenshots/pbrtexture.jpg" alt="Physically based rendering"></a><br><b>04 &middot; Physically based rendering</b><br><sub>Metal and roughness maps lit by an HDR environment (image based lighting)</sub></td>
</tr>
<tr>
<td width="50%" valign="top"><a href="examples/shadowmapping"><img src="ps5/screenshots/shadowmapping.jpg" alt="Shadow mapping"></a><br><b>05 &middot; Shadow mapping</b><br><sub>A directional light's depth map, filtered with PCF</sub></td>
<td width="50%" valign="top"><a href="examples/deferred"><img src="ps5/screenshots/deferred.jpg" alt="Deferred shading"></a><br><b>06 &middot; Deferred shading</b><br><sub>A G-buffer in several render targets, then many lights in one pass</sub></td>
</tr>
<tr>
<td width="50%" valign="top"><a href="examples/bloom"><img src="ps5/screenshots/bloom.jpg" alt="Bloom"></a><br><b>07 &middot; Bloom</b><br><sub>Bright parts blurred in two separable passes and added back</sub></td>
<td width="50%" valign="top"><a href="examples/multisampling"><img src="ps5/screenshots/multisampling.jpg" alt="Multisampling (MSAA)"></a><br><b>08 &middot; Multisampling (MSAA)</b><br><sub>Anti-aliasing with multisampled attachments resolved at the end of the pass</sub></td>
</tr>
<tr>
<td width="50%" valign="top"><a href="examples/instancing"><img src="ps5/screenshots/instancing.jpg" alt="Instancing"></a><br><b>09 &middot; Instancing</b><br><sub>Thousands of rocks in one draw, each with data of its own</sub></td>
<td width="50%" valign="top"><a href="examples/indirectdraw"><img src="ps5/screenshots/indirectdraw.jpg" alt="Indirect drawing"></a><br><b>10 &middot; Indirect drawing</b><br><sub>Draw calls read from a GPU buffer, many meshes and instances each</sub></td>
</tr>
<tr>
<td width="50%" valign="top"><a href="examples/computeparticles"><img src="ps5/screenshots/computeparticles.jpg" alt="Compute particles"></a><br><b>11 &middot; Compute particles</b><br><sub>A particle system moved by a compute shader and drawn as points</sub></td>
<td width="50%" valign="top"><a href="examples/descriptorindexing"><img src="ps5/screenshots/descriptorindexing.jpg" alt="Bindless textures"></a><br><b>12 &middot; Bindless textures</b><br><sub>One descriptor array of textures, indexed per object in the shader</sub></td>
</tr>
<tr>
<td width="50%" valign="top"><a href="examples/dynamicrendering"><img src="ps5/screenshots/dynamicrendering.jpg" alt="Dynamic rendering"></a><br><b>13 &middot; Dynamic rendering</b><br><sub>Rendering without render pass and framebuffer objects</sub></td>
<td width="50%" valign="top"><a href="examples/imgui"><img src="ps5/screenshots/imgui.jpg" alt="On-screen UI"></a><br><b>14 &middot; On-screen UI</b><br><sub>Dear ImGui drawn over a 3D scene, with windows of its own</sub></td>
</tr>
<tr>
<td width="50%" valign="top"><a href="examples/meshshader"><img src="ps5/screenshots/meshshader.jpg" alt="Mesh shaders"></a><br><b>15 &middot; Mesh shaders</b><br><sub>Geometry made by task and mesh shaders, with no vertex input</sub></td>
<td width="50%" valign="top"><a href="examples/rayquery"><img src="ps5/screenshots/rayquery.jpg" alt="Ray queries"></a><br><b>16 &middot; Ray queries</b><br><sub>Shadows traced against an acceleration structure from a fragment shader</sub></td>
</tr>
</table>

## Designs

I recorded the kit’s original 21 designs with a capture card. Each picture
links to a clip, the techniques behind the design and its source.

<table>
<tr>
<td width="50%" valign="top"><a href="https://github.com/mihawk-99/PS5_VKHomebrewUI/blob/main/docs/DESIGNS.md#aurora"><img src="ps5/screenshots/designs/aurora.jpg" alt="Aurora Shelf"></a><br><b>01 &middot; Aurora Shelf</b><br><sub>A console home screen: hero panel, cover shelves, frosted details</sub></td>
<td width="50%" valign="top"><a href="https://github.com/mihawk-99/PS5_VKHomebrewUI/blob/main/docs/DESIGNS.md#paper"><img src="ps5/screenshots/designs/paper.jpg" alt="Paper Library"></a><br><b>02 &middot; Paper Library</b><br><sub>A game shelf of paper cards that travel when sorted, filtered or picked up</sub></td>
</tr>
<tr>
<td width="50%" valign="top"><a href="https://github.com/mihawk-99/PS5_VKHomebrewUI/blob/main/docs/DESIGNS.md#neon"><img src="ps5/screenshots/designs/neon.jpg" alt="Neon Arcade"></a><br><b>03 &middot; Neon Arcade</b><br><sub>A synthwave racer's main menu: neon sign, gliding tube, live previews</sub></td>
<td width="50%" valign="top"><a href="https://github.com/mihawk-99/PS5_VKHomebrewUI/blob/main/docs/DESIGNS.md#editorial"><img src="ps5/screenshots/designs/editorial.jpg" alt="Editorial"></a><br><b>04 &middot; Editorial</b><br><sub>A magazine's weekly selection: big type on paper, and an article behind every row</sub></td>
</tr>
<tr>
<td width="50%" valign="top"><a href="https://github.com/mihawk-99/PS5_VKHomebrewUI/blob/main/docs/DESIGNS.md#carousel"><img src="ps5/screenshots/designs/carousel.jpg" alt="Cover Wheel"></a><br><b>05 &middot; Cover Wheel</b><br><sub>A carousel with weight: scrub it, let it coast, open a cover</sub></td>
<td width="50%" valign="top"><a href="https://github.com/mihawk-99/PS5_VKHomebrewUI/blob/main/docs/DESIGNS.md#radial"><img src="ps5/screenshots/designs/radial.jpg" alt="Radial Dial"></a><br><b>06 &middot; Radial Dial</b><br><sub>An in-game item wheel: aim with the stick, equip with one press</sub></td>
</tr>
<tr>
<td width="50%" valign="top"><a href="https://github.com/mihawk-99/PS5_VKHomebrewUI/blob/main/docs/DESIGNS.md#hud"><img src="ps5/screenshots/designs/hud.jpg" alt="Field HUD"></a><br><b>07 &middot; Field HUD</b><br><sub>An in-game HUD over a moving world, and the pause menu behind Options</sub></td>
<td width="50%" valign="top"><a href="https://github.com/mihawk-99/PS5_VKHomebrewUI/blob/main/docs/DESIGNS.md#dashboard"><img src="ps5/screenshots/designs/dashboard.jpg" alt="Pulse Dashboard"></a><br><b>08 &middot; Pulse Dashboard</b><br><sub>A bento grid of live data tiles that expand into detail views</sub></td>
</tr>
<tr>
<td width="50%" valign="top"><a href="https://github.com/mihawk-99/PS5_VKHomebrewUI/blob/main/docs/DESIGNS.md#player"><img src="ps5/screenshots/designs/player.jpg" alt="Now Playing"></a><br><b>09 &middot; Now Playing</b><br><sub>A music player: breathing artwork, a visualizer, a scrubber and a glass queue</sub></td>
<td width="50%" valign="top"><a href="https://github.com/mihawk-99/PS5_VKHomebrewUI/blob/main/docs/DESIGNS.md#keyboard"><img src="ps5/screenshots/designs/keyboard.jpg" alt="First Run"></a><br><b>10 &middot; First Run</b><br><sub>A setup wizard: avatar, a name typed on a controller keyboard, a warm welcome</sub></td>
</tr>
<tr>
<td width="50%" valign="top"><a href="https://github.com/mihawk-99/PS5_VKHomebrewUI/blob/main/docs/DESIGNS.md#constellation"><img src="ps5/screenshots/designs/constellation.jpg" alt="Constellation"></a><br><b>11 &middot; Constellation</b><br><sub>A skill tree as a star map: free 2D focus, a gliding camera, progression</sub></td>
<td width="50%" valign="top"><a href="https://github.com/mihawk-99/PS5_VKHomebrewUI/blob/main/docs/DESIGNS.md#terminal"><img src="ps5/screenshots/designs/terminal.jpg" alt="Phosphor"></a><br><b>12 &middot; Phosphor</b><br><sub>A monochrome CRT terminal: character grid, glow, typed text</sub></td>
</tr>
<tr>
<td width="50%" valign="top"><a href="https://github.com/mihawk-99/PS5_VKHomebrewUI/blob/main/docs/DESIGNS.md#store"><img src="ps5/screenshots/designs/store.jpg" alt="Storefront"></a><br><b>13 &middot; Storefront</b><br><sub>A shop window: featured banner, product pages, a cart and a checkout</sub></td>
<td width="50%" valign="top"><a href="https://github.com/mihawk-99/PS5_VKHomebrewUI/blob/main/docs/DESIGNS.md#trophies"><img src="ps5/screenshots/designs/trophies.jpg" alt="Trophy Room"></a><br><b>14 &middot; Trophy Room</b><br><sub>An achievements cabinet: metal medals, counting numbers, an unlock with ceremony</sub></td>
</tr>
<tr>
<td width="50%" valign="top"><a href="https://github.com/mihawk-99/PS5_VKHomebrewUI/blob/main/docs/DESIGNS.md#files"><img src="ps5/screenshots/designs/files.jpg" alt="File Browser"></a><br><b>15 &middot; File Browser</b><br><sub>A file manager: aligned columns, folders that keep your place, visible results</sub></td>
<td width="50%" valign="top"><a href="https://github.com/mihawk-99/PS5_VKHomebrewUI/blob/main/docs/DESIGNS.md#inventory"><img src="ps5/screenshots/designs/inventory.jpg" alt="Satchel"></a><br><b>16 &middot; Satchel</b><br><sub>An inventory you handle: lift, carry, swap, stack and equip, with a comparing tooltip</sub></td>
</tr>
<tr>
<td width="50%" valign="top"><a href="https://github.com/mihawk-99/PS5_VKHomebrewUI/blob/main/docs/DESIGNS.md#boot"><img src="ps5/screenshots/designs/boot.jpg" alt="Launch Sequence"></a><br><b>17 &middot; Launch Sequence</b><br><sub>Before the menu: studio splash, title, profiles and an honest loading screen</sub></td>
<td width="50%" valign="top"><a href="https://github.com/mihawk-99/PS5_VKHomebrewUI/blob/main/docs/DESIGNS.md#settings"><img src="ps5/screenshots/designs/settings.jpg" alt="Control Room"></a><br><b>18 &middot; Control Room</b><br><sub>A settings screen with real controls: sliders, switches, steppers, a dialog</sub></td>
</tr>
<tr>
<td width="50%" valign="top"><a href="https://github.com/mihawk-99/PS5_VKHomebrewUI/blob/main/docs/DESIGNS.md#themes"><img src="ps5/screenshots/designs/themes.jpg" alt="Theme Lab"></a><br><b>19 &middot; Theme Lab</b><br><sub>One screen in thirty design languages: L2 and R2 restyle every widget</sub></td>
<td width="50%" valign="top"><a href="https://github.com/mihawk-99/PS5_VKHomebrewUI/blob/main/docs/DESIGNS.md#components"><img src="ps5/screenshots/designs/components.jpg" alt="Component Library"></a><br><b>20 &middot; Component Library</b><br><sub>Reusable lists, grids, dialogs, forms and indicators, restyled by thirty themes</sub></td>
</tr>
<tr>
<td width="50%" valign="top"><a href="https://github.com/mihawk-99/PS5_VKHomebrewUI/blob/main/docs/DESIGNS.md#toolbox"><img src="ps5/screenshots/designs/toolbox.jpg" alt="Toolbox"></a><br><b>21 &middot; Toolbox</b><br><sub>The kit on one screen: shapes, type, motion, glyphs and every sound</sub></td>
</tr>
</table>

## Themes

I captured the original 30 palettes with the earlier picker. Each picture
opens the kit’s notes on that theme.

<table>
<tr>
<td width="50%" valign="top"><a href="https://github.com/mihawk-99/PS5_VKHomebrewUI/blob/main/docs/THEMES.md#acrylic"><img src="ps5/screenshots/themes/acrylic.jpg" alt="Acrylic"></a><br><b>01 &middot; Acrylic</b><br><sub>Frosted glass</sub></td>
<td width="50%" valign="top"><a href="https://github.com/mihawk-99/PS5_VKHomebrewUI/blob/main/docs/THEMES.md#brutal"><img src="ps5/screenshots/themes/brutal.jpg" alt="Brutal"></a><br><b>02 &middot; Brutal</b><br><sub>Neo-brutalism</sub></td>
</tr>
<tr>
<td width="50%" valign="top"><a href="https://github.com/mihawk-99/PS5_VKHomebrewUI/blob/main/docs/THEMES.md#clay"><img src="ps5/screenshots/themes/clay.jpg" alt="Clay"></a><br><b>03 &middot; Clay</b><br><sub>Neumorphism</sub></td>
<td width="50%" valign="top"><a href="https://github.com/mihawk-99/PS5_VKHomebrewUI/blob/main/docs/THEMES.md#tiles"><img src="ps5/screenshots/themes/tiles.jpg" alt="Tiles"></a><br><b>04 &middot; Tiles</b><br><sub>Flat</sub></td>
</tr>
<tr>
<td width="50%" valign="top"><a href="https://github.com/mihawk-99/PS5_VKHomebrewUI/blob/main/docs/THEMES.md#gloss"><img src="ps5/screenshots/themes/gloss.jpg" alt="Gloss"></a><br><b>05 &middot; Gloss</b><br><sub>Skeuomorphic</sub></td>
<td width="50%" valign="top"><a href="https://github.com/mihawk-99/PS5_VKHomebrewUI/blob/main/docs/THEMES.md#classic"><img src="ps5/screenshots/themes/classic.jpg" alt="Classic"></a><br><b>06 &middot; Classic</b><br><sub>Bevelled desktop</sub></td>
</tr>
<tr>
<td width="50%" valign="top"><a href="https://github.com/mihawk-99/PS5_VKHomebrewUI/blob/main/docs/THEMES.md#blueprint"><img src="ps5/screenshots/themes/blueprint.jpg" alt="Blueprint"></a><br><b>07 &middot; Blueprint</b><br><sub>Wireframe</sub></td>
<td width="50%" valign="top"><a href="https://github.com/mihawk-99/PS5_VKHomebrewUI/blob/main/docs/THEMES.md#hazard"><img src="ps5/screenshots/themes/hazard.jpg" alt="Hazard"></a><br><b>08 &middot; Hazard</b><br><sub>Sci-fi console</sub></td>
</tr>
<tr>
<td width="50%" valign="top"><a href="https://github.com/mihawk-99/PS5_VKHomebrewUI/blob/main/docs/THEMES.md#candy"><img src="ps5/screenshots/themes/candy.jpg" alt="Candy"></a><br><b>09 &middot; Candy</b><br><sub>Playful pastel</sub></td>
<td width="50%" valign="top"><a href="https://github.com/mihawk-99/PS5_VKHomebrewUI/blob/main/docs/THEMES.md#contrast"><img src="ps5/screenshots/themes/contrast.jpg" alt="Contrast"></a><br><b>10 &middot; Contrast</b><br><sub>High contrast</sub></td>
</tr>
<tr>
<td width="50%" valign="top"><a href="https://github.com/mihawk-99/PS5_VKHomebrewUI/blob/main/docs/THEMES.md#pixel"><img src="ps5/screenshots/themes/pixel.jpg" alt="Pixel"></a><br><b>11 &middot; Pixel</b><br><sub>8-bit pixel art &middot; after NES.css</sub></td>
<td width="50%" valign="top"><a href="https://github.com/mihawk-99/PS5_VKHomebrewUI/blob/main/docs/THEMES.md#soft"><img src="ps5/screenshots/themes/soft.jpg" alt="Soft"></a><br><b>12 &middot; Soft</b><br><sub>Modern soft &middot; after Mantine</sub></td>
</tr>
<tr>
<td width="50%" valign="top"><a href="https://github.com/mihawk-99/PS5_VKHomebrewUI/blob/main/docs/THEMES.md#daisy"><img src="ps5/screenshots/themes/daisy.jpg" alt="Daisy"></a><br><b>13 &middot; Daisy</b><br><sub>Clean and customisable &middot; after daisyUI</sub></td>
<td width="50%" valign="top"><a href="https://github.com/mihawk-99/PS5_VKHomebrewUI/blob/main/docs/THEMES.md#pico"><img src="ps5/screenshots/themes/pico.jpg" alt="Pico"></a><br><b>14 &middot; Pico</b><br><sub>Minimal and classless &middot; after Pico.css</sub></td>
</tr>
<tr>
<td width="50%" valign="top"><a href="https://github.com/mihawk-99/PS5_VKHomebrewUI/blob/main/docs/THEMES.md#ant"><img src="ps5/screenshots/themes/ant.jpg" alt="Enterprise"></a><br><b>15 &middot; Enterprise</b><br><sub>Structured enterprise &middot; after Ant Design</sub></td>
<td width="50%" valign="top"><a href="https://github.com/mihawk-99/PS5_VKHomebrewUI/blob/main/docs/THEMES.md#chakra"><img src="ps5/screenshots/themes/chakra.jpg" alt="Chakra"></a><br><b>16 &middot; Chakra</b><br><sub>Modern and accessible &middot; after Chakra UI</sub></td>
</tr>
<tr>
<td width="50%" valign="top"><a href="https://github.com/mihawk-99/PS5_VKHomebrewUI/blob/main/docs/THEMES.md#fresh"><img src="ps5/screenshots/themes/fresh.jpg" alt="Fresh"></a><br><b>17 &middot; Fresh</b><br><sub>Modern flat &middot; after Nuxt UI</sub></td>
<td width="50%" valign="top"><a href="https://github.com/mihawk-99/PS5_VKHomebrewUI/blob/main/docs/THEMES.md#neutral"><img src="ps5/screenshots/themes/neutral.jpg" alt="Neutral"></a><br><b>18 &middot; Neutral</b><br><sub>Neutral modern &middot; after Shoelace</sub></td>
</tr>
<tr>
<td width="50%" valign="top"><a href="https://github.com/mihawk-99/PS5_VKHomebrewUI/blob/main/docs/THEMES.md#paper"><img src="ps5/screenshots/themes/paper.jpg" alt="Material"></a><br><b>19 &middot; Material</b><br><sub>Material Design &middot; after Propeller</sub></td>
<td width="50%" valign="top"><a href="https://github.com/mihawk-99/PS5_VKHomebrewUI/blob/main/docs/THEMES.md#humane"><img src="ps5/screenshots/themes/humane.jpg" alt="Humane"></a><br><b>20 &middot; Humane</b><br><sub>Clean and readable &middot; after Semantic UI</sub></td>
</tr>
<tr>
<td width="50%" valign="top"><a href="https://github.com/mihawk-99/PS5_VKHomebrewUI/blob/main/docs/THEMES.md#standard"><img src="ps5/screenshots/themes/standard.jpg" alt="Standard"></a><br><b>21 &middot; Standard</b><br><sub>General purpose &middot; after Bootstrap 5</sub></td>
<td width="50%" valign="top"><a href="https://github.com/mihawk-99/PS5_VKHomebrewUI/blob/main/docs/THEMES.md#pill"><img src="ps5/screenshots/themes/pill.jpg" alt="Pill"></a><br><b>22 &middot; Pill</b><br><sub>High-contrast dashboard &middot; after Preline UI</sub></td>
</tr>
<tr>
<td width="50%" valign="top"><a href="https://github.com/mihawk-99/PS5_VKHomebrewUI/blob/main/docs/THEMES.md#admin"><img src="ps5/screenshots/themes/admin.jpg" alt="Admin"></a><br><b>23 &middot; Admin</b><br><sub>Dark admin &middot; after Flowbite</sub></td>
<td width="50%" valign="top"><a href="https://github.com/mihawk-99/PS5_VKHomebrewUI/blob/main/docs/THEMES.md#friendly"><img src="ps5/screenshots/themes/friendly.jpg" alt="Friendly"></a><br><b>24 &middot; Friendly</b><br><sub>Friendly and soft &middot; after Bulma</sub></td>
</tr>
<tr>
<td width="50%" valign="top"><a href="https://github.com/mihawk-99/PS5_VKHomebrewUI/blob/main/docs/THEMES.md#crisp"><img src="ps5/screenshots/themes/crisp.jpg" alt="Crisp"></a><br><b>25 &middot; Crisp</b><br><sub>Minimal and square &middot; after UIkit</sub></td>
<td width="50%" valign="top"><a href="https://github.com/mihawk-99/PS5_VKHomebrewUI/blob/main/docs/THEMES.md#layers"><img src="ps5/screenshots/themes/layers.jpg" alt="Layers"></a><br><b>26 &middot; Layers</b><br><sub>Material Design &middot; after Materialize</sub></td>
</tr>
<tr>
<td width="50%" valign="top"><a href="https://github.com/mihawk-99/PS5_VKHomebrewUI/blob/main/docs/THEMES.md#utility"><img src="ps5/screenshots/themes/utility.jpg" alt="Utility"></a><br><b>27 &middot; Utility</b><br><sub>Utilitarian &middot; after Foundation</sub></td>
<td width="50%" valign="top"><a href="https://github.com/mihawk-99/PS5_VKHomebrewUI/blob/main/docs/THEMES.md#sketch"><img src="ps5/screenshots/themes/sketch.jpg" alt="Sketch"></a><br><b>28 &middot; Sketch</b><br><sub>Hand-drawn paper &middot; after PaperCSS</sub></td>
</tr>
<tr>
<td width="50%" valign="top"><a href="https://github.com/mihawk-99/PS5_VKHomebrewUI/blob/main/docs/THEMES.md#light"><img src="ps5/screenshots/themes/light.jpg" alt="Featherweight"></a><br><b>29 &middot; Featherweight</b><br><sub>Ultra-light &middot; after Milligram</sub></td>
<td width="50%" valign="top"><a href="https://github.com/mihawk-99/PS5_VKHomebrewUI/blob/main/docs/THEMES.md#code"><img src="ps5/screenshots/themes/code.jpg" alt="Code"></a><br><b>30 &middot; Code</b><br><sub>Developer tools &middot; after Primer</sub></td>
</tr>
</table>
