# Mesa Framboesa

*[Português](README.pt-BR.md)*

A Vulkan driver for the **Raspberry Pi 4**: [Mesa](https://www.mesa3d.org/)'s own (V3DV), plus fixes and
optimisations for its GPU, the VideoCore VI (V3D 4.2). It follows upstream Mesa, and no change detects or
favours a particular program.

> [!IMPORTANT]
> In development, on top of a development version of Mesa (27.0-devel). Version 0.2 is
> still partial. It lives in a folder of its own and never replaces the system's driver.

## What is different

Forty-nine patches on top of upstream Mesa [`156afc3340c`](https://gitlab.freedesktop.org/mesa/mesa/-/commit/156afc3340c).

**Faster**

| No. | Patch | What it does |
|--:|---|---|
| 2 | [Early-Z with `discard`](patches/faster/0002-keep-the-early-z-test-for-shaders-that-may-kill-fragments.patch) | The GPU skips what is hidden behind something else, even in objects with cut-out textures (leaves, fences, hair) |
| 4 | [Dynamic rendering](patches/faster/0004-detect-edge-padding-with-dynamic-rendering.patch) | In programs that use this Vulkan feature, the GPU no longer reloads the old picture for nothing at resolutions such as 1080p |
| 9 | [Early-Z with stencil](patches/faster/0009-keep-the-early-z-test-when-the-stencil-test-can-fail.patch) | The GPU also skips hidden objects when they are drawn with the stencil test, a mask used for shadows, water and other effects |
| 11 | [Unused depth buffer](patches/faster/0011-skip-loads-and-stores-of-unused-depth-stencil.patch) | Many programs keep the depth buffer (what is in front of what) attached even when drawing things that don't need it. The GPU no longer reads it from memory and writes it back for nothing |
| 14 | [Heavy shaders](patches/faster/0014-limit-the-nir-scheduler-before-losing-threads.patch) | Shaders are the programs that work out each point of the picture. Some, such as blurs with many samples, did not fit in the GPU's internal memory and ran at half capacity. More of them now run at full capacity |
| 15 | [Buffer reads](patches/faster/0015-flatten-divergent-ifs-around-a-buffer-load.patch) | Some programs check, before every read, that it is within the data they own. That check cost more than the read itself. The GPU now does both in one go, which speeds up shaders that read a lot of vertex data this way |
| 16 | [Less CPU work per draw](patches/faster/0016-track-the-bos-used-by-the-uniforms-in-a-single-list.patch) | For every object drawn, the driver lists the memory the GPU is going to use. It used to go through every possible slot, almost all of them empty. Now it only goes through the ones in use, which leaves more CPU time for the program |
| 19 | [Colour limits](patches/faster/0019-don-t-clamp-colors-that-the-tlb-clamps.patch) | Many shaders end by making sure that the colour is within the valid range. For the most common picture formats the GPU already does that by itself, so the extra step is now left out |
| 22 | [Option checks](patches/faster/0022-set-the-flags-with-the-and-when-testing-bits.patch) | A single shader often serves many kinds of material and checks, for each point, which options are on. Each of those checks took the GPU two steps. Now it takes one |
| 23 | [Colours nobody sees](patches/faster/0023-don-t-compute-colors-that-are-masked-out.patch) | To mark shadows or work out what is in front, programs often draw objects with colour turned off. The GPU still worked out the colour of each point and then threw it away. Now it skips that work |
| 26 | [Memory protection](patches/faster/0026-check-the-bounds-of-constant-ubo-loads-on-the-cpu.patch) | Programs can ask the driver to stop reads outside their own data. The GPU repeated that check for every point of the picture. When the place being read is always the same, the CPU now checks it once per draw, which makes the shaders of those programs a good deal shorter |
| 34 | [Reusing descriptor memory](patches/faster/0034-only-clear-the-used-memory-when-resetting-a-descriptor-pool.patch) | Programs list the textures and buffers of each object in blocks of memory that they reuse. The driver cleared the whole block every time; now it clears only the part that was used |
| 38 | [Reading the picture per channel](patches/faster/0038-only-read-the-tlb-components-that-are-used.patch) | A shader that reads what is already drawn always got all four colour channels. It now gets only the ones it uses |
| 40 | [Commands for the GPU](patches/faster/0040-write-merged-packets-as-words.patch) | The CPU wrote part of the commands of each draw one byte at a time, to memory that is slow for that. It now writes four at once, which leaves more CPU time for the program |
| 41 | [Memory list of each draw](patches/faster/0041-remember-the-bos-added-recently-to-a-job.patch) | The driver searched its list for the same memory several times per draw. It now remembers what was used recently |
| 47 | [Empty texture slots](patches/faster/0047-don-t-check-for-null-textures-in-the-shader.patch) | Programs can ask to leave texture slots empty and read zero from them (`nullDescriptor`). The GPU then checked for an empty slot on every texture read, in every shader. An empty slot already gives zero by itself, so that check is gone |
| 48 | [Empty buffer slots, fixed position](patches/faster/0048-check-for-null-ubos-with-a-constant-offset-on-the-cpu.patch) | The same for the blocks of settings that a program hands to its shaders. When the place being read is always the same, the CPU now checks it once per draw |
| 49 | [Empty buffer slots, other reads](patches/faster/0049-load-from-null-buffers-without-a-branch.patch) | The same for reads whose position changes from point to point. They now read from a block of zeros if the slot is empty, instead of making the GPU take a detour. Patch 15 now also works in these programs |

**Fixed**

| No. | Patch | What went wrong before |
|--:|---|---|
| 1 | [Memory reports](patches/fixes/0001-report-the-same-object-when-allocating-and-freeing-shader-bo.patch) | Tools that track memory use got mismatched reports (`VK_EXT_device_memory_report`) |
| 3 | [Partial render areas](patches/fixes/0003-require-supertile-alignment-to-skip-tile-loads.patch) | Clearing part of the screen could erase what was next to it |
| 5 | [Linear images, memory](patches/fixes/0005-fix-failure-to-allocate-the-shadow-of-a-linear-image.patch) | Running out of memory at the wrong moment crashed the program |
| 6 | [Linear images, planes](patches/fixes/0006-only-copy-the-planes-in-the-view-to-the-shadow-of-a-linear-i.patch) | Some video formats could crash the program (images in linear layout with several planes) |
| 7 | [Depth clipping](patches/fixes/0007-avoid-clipping-primitives-that-are-on-the-z-clip-planes.patch) | Holes in what is drawn exactly at the far plane, such as a game's sky |
| 8 | [Linear images, contents](patches/fixes/0008-keep-the-shadow-of-linear-images-up-to-date.patch) | A program could see an old version of a picture it had just changed (images in linear layout) |
| 10 | [Direct output to the screen](patches/fixes/0010-import-images-that-lack-the-tfu-readahead-padding.patch) | Programs that draw straight to the display, without a desktop, could have their 1080p screen buffers refused. New in recent versions of Mesa |
| 12 | [Clipping in geometry shaders](patches/fixes/0012-honor-gl-clipdistance-writes-from-geometry-shaders.patch) | Programs that cut objects along a plane (`gl_ClipDistance`) from a geometry shader, a step that creates or changes shapes on the GPU, had the cut ignored |
| 13 | [Unused vertex data](patches/fixes/0013-renumber-vertex-attributes-after-dropping-unused-inputs.patch) | When a program sent data for each vertex that the drawing did not use, parts of 3D models could go missing, and in some cases the GPU hung |
| 17 | [Depth clipping, inverted range](patches/fixes/0017-use-a-margin-for-the-z-clip-planes-that-covers-inverted-rang.patch) | The same holes in programs that store depth the other way around, with the nearest objects at the highest value |
| 18 | [Narrow depth ranges](patches/fixes/0018-make-the-smallest-viewport-z-scale-relative-to-the-depth.patch) | Programs can reserve a very thin slice of the depth buffer for some objects. If that slice was at one of the ends, the objects could disappear |
| 20 | [Background colour](patches/fixes/0020-clamp-the-clear-color-of-unorm-formats.patch) | Programs can fill the screen with a colour outside the valid range. In some picture formats the GPU kept it that way, and whatever was blended on top came out with the wrong colour |
| 21 | [Blend constant](patches/fixes/0021-clamp-the-blend-constants-of-unorm-formats.patch) | Programs can blend what they draw using a fixed colour of their choice. If that colour was outside the valid range, some picture formats came out with the wrong colour |
| 24 | [Reading the screen image](patches/fixes/0024-accept-sampled-swapchain-images-for-displays.patch) | Some programs that draw straight to the display, without a desktop, could not open at all: the driver said that shaders could read the image shown on screen, and then refused to create it |
| 25 | [Frame timing on the display](patches/fixes/0025-implement-the-device-timestamp-hook.patch) | Programs that draw straight to the display and ask when each frame was really shown crashed: the driver never told the rest of Mesa how to read the GPU clock |
| 27 | [Soft edges on cut-outs](patches/fixes/0027-lower-alpha-to-coverage-before-changing-the-color.patch) | Programs can use the transparency of leaves and fences to smooth their edges (`alphaToCoverage`). In picture formats with 16 bits per channel, or together with bitwise colour operations, objects drawn this way could come out wrong or disappear completely |
| 28 | [Bitwise colours with smoothed edges](patches/fixes/0028-track-per-sample-color-output-for-each-render-target.patch) | Programs can draw to several pictures at once and invert or combine the bits of the colours. With edge smoothing (MSAA) on, this spoiled the other pictures of the same drawing, in some formats |
| 29 | [Bitwise colours, crash](patches/fixes/0029-fix-logic-ops-on-colors-with-less-than-4-components.patch) | The same operations could close the program when it wrote only some of the colour channels |
| 30 | [Bitwise colours with negative numbers](patches/fixes/0030-fix-logic-ops-on-signed-render-targets.patch) | Inverting or combining the bits of colours gave the wrong colour in images that store negative numbers |
| 31 | [Bitwise colours with 16 bits per channel](patches/fixes/0031-fix-logic-ops-on-16-bit-norm-render-targets.patch) | The same in images with 16 bits per channel |
| 32 | [Bitwise colours with 4 bits per channel](patches/fixes/0032-fix-logic-ops-on-abgr4-and-argb4-render-targets.patch) | The same operations mixed up the colour channels in two compact picture formats, for example red with green |
| 33 | [Bitwise colours with 10 bits per channel](patches/fixes/0033-fix-logic-ops-on-bgr10a2-render-targets.patch) | The same operations gave slightly wrong colours in one of the two formats with 10 bits per channel |
| 37 | [Reading the picture inside conditions](patches/fixes/0037-don-t-read-the-tlb-inside-control-flow.patch) | A shader that read what was already drawn for only some points could get garbage for the others |
| 42 | [Swapped vertex data](patches/fixes/0042-do-not-write-the-vpm-right-after-reading-it.patch) | Very rarely, with another program using the GPU at the same time, a value read from a vertex could be replaced by another one the shader was writing |
| 45 | [Sample mask without MSAA](patches/fixes/0045-honor-the-sample-mask-without-multisampling.patch) | Programs can choose which samples of each point get drawn. Without edge smoothing (MSAA) the driver ignored that choice and drew objects that should not appear |

**Added**

| No. | Patch | What it is for |
|--:|---|---|
| 35 | [`VK_KHR_push_descriptor`](patches/extensions/0035-implement-vk-khr-push-descriptor.patch) | For programs that ask for this extension. It does not change speed |
| 36 | [`VK_EXT_device_fault`](patches/extensions/0036-implement-vk-ext-device-fault.patch) | A program can ask whether it was the one that hung the GPU |
| 39 | [`VK_KHR_dynamic_rendering_local_read`](patches/extensions/0039-implement-vk-khr-dynamic-rendering-local-read.patch) | A program reads back what it has just drawn straight from the GPU's internal memory, without going through RAM |
| 43 | [Version name](patches/version/0043-report-the-framboesa-version-in-driverinfo.patch) | The driver reports the Framboesa version in the `driverInfo` field |
| 44 | [`VK_EXT_vertex_input_dynamic_state`](patches/extensions/0044-implement-vk-ext-vertex-input-dynamic-state.patch) | A program changes the vertex format without preparing another pipeline. Switching formats on every draw takes less CPU |
| 46 | [Part of `VK_EXT_extended_dynamic_state3`](patches/extensions/0046-implement-part-of-vk-ext-extended-dynamic-state3.patch) | A program changes five more settings without preparing another pipeline: polygon mode, sample mask, colour write mask, provoking vertex and OpenGL-style depth range |

Patches are applied in number order.

**What to expect:** it depends on how each program draws.

- Most likely to gain: 3D games and emulators that use Vulkan, above all those with many objects hidden behind others, or
  those that use dynamic rendering (a newer way for a program to tell the GPU where to draw).
- Little or no change: programs held back by the processor rather than the GPU, and those that already work around these
  problems on their own.

In our tests, some 3D games became clearly faster and others stayed the same.

It still announces Vulkan **1.3**. This GPU cannot meet all of 1.4; what fits comes in as extensions.

**OpenGL is not the goal here.** Keep using the system's driver for it.

## Download

On the 64-bit Raspberry Pi OS based on Debian 13, get the package from the [releases](https://github.com/JeffQCD/mesa-framboesa/releases) page, extract it anywhere and
start the program through it:

```bash
tar -xf mesa-framboesa-0.2-arm64.tar.xz
./mesa-framboesa-0.2/framboesa ./program
```

Only that program uses the driver. To uninstall, delete the folder.

## Build

On Raspberry Pi OS 64-bit, based on Debian 13:

```bash
sudo apt install git meson ninja-build g++ pkg-config glslang-tools bison flex \
  python3-mako python3-yaml python3-packaging libdrm-dev libudev-dev libexpat1-dev zlib1g-dev libzstd-dev \
  libdisplay-info-dev libwayland-dev libwayland-bin libwayland-egl-backend-dev wayland-protocols \
  libx11-xcb-dev libxcb-dri3-dev libxcb-present-dev libxcb-randr0-dev libxcb-shm0-dev libxcb-sync-dev \
  libxcb-xfixes0-dev libxcb-keysyms1-dev libxshmfence-dev libxrandr-dev
git clone --depth 1 -b patches https://github.com/JeffQCD/mesa-framboesa
cd mesa-framboesa
scripts/apply.sh   # downloads upstream Mesa and applies the patches
cd src-patched
meson setup build --buildtype=release --prefix="$HOME/framboesa" --libdir=lib \
  -Dvulkan-drivers=broadcom -Dgallium-drivers= -Dplatforms=x11,wayland \
  -Dopengl=false -Dgles1=disabled -Dgles2=disabled -Degl=disabled -Dglx=disabled -Dgbm=disabled \
  -Dllvm=disabled -Dvideo-codecs=
ninja -C build -j3
meson install -C build
```

No `sudo` in the last step: everything goes to `~/framboesa`. The Pi gets hot while compiling; use a heatsink or a fan.

These options were tested by compiling on a PC and running on the Pi. Compiling on the Pi itself has not been tried yet.

## Use what you built

Only the program started this way uses it:

```bash
VK_DRIVER_FILES=$(echo ~/framboesa/share/vulkan/icd.d/broadcom_icd.*.json) ./program
```

To check, `vulkaninfo --summary` (package `vulkan-tools`) started the same way must show `Framboesa 0.2` in `driverInfo`. Without the variable the
system's driver is back. To uninstall, delete `~/framboesa`.

## How it is tested

- Against unmodified Mesa of the same base, built with the same options.
- With Khronos' conformance tests (Vulkan CTS), one test in ten: 38,952 passed, none failed. This is not an official
  certification. The full run is left for version 1.0.
- Some patches change the shader compiler, which OpenGL also uses. So it was checked too, with one test in five: all 22,341
  results are the same as upstream Mesa's.
- On a single Raspberry Pi 4.

If a picture is wrong or a program closes, try it with the system's driver too. If only this one fails, open an
[issue](https://github.com/JeffQCD/mesa-framboesa/issues) with the program, the scene and the output of `dmesg`.

## What is in this repository

- `mesa`: upstream Mesa, unmodified, as a submodule fixed at the commit that the patches are for.
- `patches/`: one file per patch, grouped in `faster`, `fixes`, `extensions` and `version`.
- `scripts/apply.sh`: puts both together in `src-patched`.

To move to a newer Mesa, or to see which patches it no longer needs:

```bash
git -C mesa fetch --depth 1 origin main
scripts/apply.sh --check FETCH_HEAD
```

It lists the patches that Mesa already has and the ones that no longer apply. To drop a patch, delete its file.

The branch `framboesa/27.0` has the old layout, with the patches as commits on top of Mesa, up to patch 44. It is no longer updated.

## Credits and licence

Mesa is the work of its many contributors, and the V3DV driver of Igalia and Raspberry Pi. The code keeps its original licences, mostly
MIT; see [Mesa's licences](https://docs.mesa3d.org/license.html). Each patch follows the licence of the files it changes.

The patches were written with AI tools, which each patch states.

Independent project, not affiliated with Mesa, Raspberry Pi, Broadcom or Khronos. Please do not report problems of this
version to Mesa.
