# Mesa Framboesa

*[Português](README.pt-BR.md)*

A Vulkan driver for the **Raspberry Pi 4**: [Mesa](https://www.mesa3d.org/)'s own (V3DV), plus fixes and
optimisations for its GPU, the VideoCore VI (V3D 4.2). It follows upstream Mesa, and no change detects or
favours a particular program.

> [!IMPORTANT]
> In development, on top of a development version of Mesa (27.0-devel). There is no package to download yet: it
> has to be compiled. It installs in a folder of its own and never replaces the system's driver.

## What is different

Thirty-nine patches on top of upstream Mesa [`c2d46a57663`](https://gitlab.freedesktop.org/mesa/mesa/-/commit/c2d46a57663).

**Faster**

| Patch | What it does |
|---|---|
| [Early-Z with `discard`](https://github.com/JeffQCD/mesa-framboesa/commit/65fc969cfd8) | The GPU skips what is hidden behind something else, even in objects with cut-out textures (leaves, fences, hair) |
| [Early-Z with stencil](https://github.com/JeffQCD/mesa-framboesa/commit/7e1e1445c05) | The same for objects drawn with the stencil test, a mask used for shadows, water and other effects |
| [Dynamic rendering](https://github.com/JeffQCD/mesa-framboesa/commit/7cb5eb594cf) | In programs that use this Vulkan feature, the GPU no longer reloads the old picture for nothing at resolutions such as 1080p |
| [Unused depth buffer](https://github.com/JeffQCD/mesa-framboesa/commit/cff541a82f7) | Many programs keep the depth buffer (what is in front of what) attached even when drawing things that don't need it. The GPU no longer reads it from memory and writes it back for nothing |
| [Heavy shaders](https://github.com/JeffQCD/mesa-framboesa/commit/b578d2fe459) | Shaders are the programs that work out each point of the picture. Some, such as blurs with many samples, did not fit in the GPU's internal memory and ran at half capacity. More of them now run at full capacity |
| [Buffer reads](https://github.com/JeffQCD/mesa-framboesa/commit/3412a8fb38c) | Some programs check, before every read, that it is within the data they own. That check cost more than the read itself. The GPU now does both in one go, which speeds up shaders that read a lot of vertex data this way |
| [Less CPU work per draw](https://github.com/JeffQCD/mesa-framboesa/commit/f6571dc9cba) | For every object drawn, the driver lists the memory the GPU is going to use. It used to go through every possible slot, almost all of them empty. Now it only goes through the ones in use, which leaves more CPU time for the program |
| [Reusing descriptor memory](https://github.com/JeffQCD/mesa-framboesa/commit/5f0551d696f) | Programs list the textures and buffers of each object in blocks of memory that they reuse. The driver cleared the whole block every time; now it clears only the part that was used |
| [Colour limits](https://github.com/JeffQCD/mesa-framboesa/commit/00f5f066fe8) | Many shaders end by making sure that the colour is within the valid range. For the most common picture formats the GPU already does that by itself, so the extra step is now left out |
| [Option checks](https://github.com/JeffQCD/mesa-framboesa/commit/071f9653192) | A single shader often serves many kinds of material and checks, for each point, which options are on. Each of those checks took the GPU two steps. Now it takes one |
| [Colours nobody sees](https://github.com/JeffQCD/mesa-framboesa/commit/c3e86855a8d) | To mark shadows or work out what is in front, programs often draw objects with colour turned off. The GPU still worked out the colour of each point and then threw it away. Now it skips that work |
| [Memory protection](https://github.com/JeffQCD/mesa-framboesa/commit/666076ffe55) | Programs can ask the driver to stop reads outside their own data. The GPU repeated that check for every point of the picture. When the place being read is always the same, the CPU now checks it once per draw, which makes the shaders of those programs a good deal shorter |

**Fixed**

| Patch | What went wrong before |
|---|---|
| [Partial render areas](https://github.com/JeffQCD/mesa-framboesa/commit/e59f40401a2) | Clearing part of the screen could erase what was next to it |
| [Direct output to the screen](https://github.com/JeffQCD/mesa-framboesa/commit/72d98e4b5ab) | Programs that draw straight to the display, without a desktop, could have their 1080p screen buffers refused. New in recent versions of Mesa |
| [Reading the screen image](https://github.com/JeffQCD/mesa-framboesa/commit/23a66a5a929) | Some programs that draw straight to the display, without a desktop, could not open at all: the driver said that shaders could read the image shown on screen, and then refused to create it |
| [Frame timing on the display](https://github.com/JeffQCD/mesa-framboesa/commit/9cf03a3c35a) | Programs that draw straight to the display and ask when each frame was really shown crashed: the driver never told the rest of Mesa how to read the GPU clock |
| [Depth clipping](https://github.com/JeffQCD/mesa-framboesa/commit/aaeada8b4a0) | Holes in what is drawn exactly at the far plane, such as a game's sky |
| [Depth clipping, inverted range](https://github.com/JeffQCD/mesa-framboesa/commit/781a178e02a) | The same holes in programs that store depth the other way around, with the nearest objects at the highest value |
| [Narrow depth ranges](https://github.com/JeffQCD/mesa-framboesa/commit/37ce35838bc) | Programs can reserve a very thin slice of the depth buffer for some objects. If that slice was at one of the ends, the objects could disappear |
| [Background colour](https://github.com/JeffQCD/mesa-framboesa/commit/bbdd4bca129) | Programs can fill the screen with a colour outside the valid range. In some picture formats the GPU kept it that way, and whatever was blended on top came out with the wrong colour |
| [Blend constant](https://github.com/JeffQCD/mesa-framboesa/commit/5b6b512b674) | Programs can blend what they draw using a fixed colour of their choice. If that colour was outside the valid range, some picture formats came out with the wrong colour |
| [Soft edges on cut-outs](https://github.com/JeffQCD/mesa-framboesa/commit/0538a9028fe) | Programs can use the transparency of leaves and fences to smooth their edges (`alphaToCoverage`). In picture formats with 16 bits per channel, or together with bitwise colour operations, objects drawn this way could come out wrong or disappear completely |
| [Bitwise colours with smoothed edges](https://github.com/JeffQCD/mesa-framboesa/commit/474ba264a86) | Programs can draw to several pictures at once and invert or combine the bits of the colours. With edge smoothing (MSAA) on, this spoiled the other pictures of the same drawing, in some formats |
| [Bitwise colours in more formats](https://github.com/JeffQCD/mesa-framboesa/commit/3c8e40eeaa1) | Inverting or combining the bits of the colours gave wrong colours in pictures with 16 bits per channel or with negative numbers |
| [Bitwise colours, crash](https://github.com/JeffQCD/mesa-framboesa/commit/fe8f4253786) | The same operations could close the program when it wrote only some of the colour channels |
| [Bitwise colours with 4 bits per channel](https://github.com/JeffQCD/mesa-framboesa/commit/528c3e87bf6) | The same operations mixed up the colour channels in two compact picture formats, for example red with green |
| [Bitwise colours with 10 bits per channel](https://github.com/JeffQCD/mesa-framboesa/commit/8f50d394825) | The same operations gave slightly wrong colours in one of the two formats with 10 bits per channel |
| [Unused vertex data](https://github.com/JeffQCD/mesa-framboesa/commit/d1c1169acd4) | When a program sent data for each vertex that the drawing did not use, parts of 3D models could go missing, and in some cases the GPU hung |
| [Clipping in geometry shaders](https://github.com/JeffQCD/mesa-framboesa/commit/9d3d06fa55c) | Programs that cut objects along a plane (`gl_ClipDistance`) from a geometry shader, a step that creates or changes shapes on the GPU, had the cut ignored |
| [Linear images, contents](https://github.com/JeffQCD/mesa-framboesa/commit/05930204d71) | A program could see an old version of a picture it had just changed (images in linear layout) |
| [Linear images, planes](https://github.com/JeffQCD/mesa-framboesa/commit/3b3ce6fd0b8) | Some video formats could crash the program (images in linear layout with several planes) |
| [Linear images, memory](https://github.com/JeffQCD/mesa-framboesa/commit/12d19313d37) | Running out of memory at the wrong moment crashed the program |
| [Memory reports](https://github.com/JeffQCD/mesa-framboesa/commit/dd2f1f29761) | Tools that track memory use got mismatched reports (`VK_EXT_device_memory_report`) |

**What to expect:** it depends on how each program draws.

- Most likely to gain: 3D games and emulators that use Vulkan, above all those with many objects hidden behind others, or
  those that use dynamic rendering (a newer way for a program to tell the GPU where to draw).
- Little or no change: programs held back by the processor rather than the GPU, and those that already work around these
  problems on their own.

In our tests, some 3D games became clearly faster and others stayed the same.

It still announces Vulkan **1.3**. This GPU cannot meet all of 1.4; what fits comes in as extensions. Added so far: [`VK_KHR_push_descriptor`](https://github.com/JeffQCD/mesa-framboesa/commit/7e281c9b189), for programs that ask for it, [`VK_EXT_device_fault`](https://github.com/JeffQCD/mesa-framboesa/commit/95f3f0d1810), which lets a program ask whether it caused a GPU hang, and [`VK_KHR_dynamic_rendering_local_read`](https://github.com/JeffQCD/mesa-framboesa/commit/e2f34b5e685), which lets a program read back what it has just drawn from the memory inside the GPU, without a trip to RAM.

**OpenGL is not the goal here.** Keep using the system's driver for it.

## Build

On Raspberry Pi OS 64-bit, based on Debian 13:

```bash
sudo apt install git meson ninja-build g++ pkg-config glslang-tools bison flex \
  python3-mako python3-yaml python3-packaging libdrm-dev libudev-dev libexpat1-dev zlib1g-dev libzstd-dev \
  libdisplay-info-dev libwayland-dev libwayland-bin libwayland-egl-backend-dev wayland-protocols \
  libx11-xcb-dev libxcb-dri3-dev libxcb-present-dev libxcb-randr0-dev libxcb-shm0-dev libxcb-sync-dev \
  libxcb-xfixes0-dev libxcb-keysyms1-dev libxshmfence-dev libxrandr-dev
git clone --depth 1 -b framboesa/27.0 https://github.com/JeffQCD/mesa-framboesa
cd mesa-framboesa
meson setup build --buildtype=release --prefix="$HOME/framboesa" --libdir=lib \
  -Dvulkan-drivers=broadcom -Dgallium-drivers= -Dplatforms=x11,wayland \
  -Dopengl=false -Dgles1=disabled -Dgles2=disabled -Degl=disabled -Dglx=disabled -Dgbm=disabled \
  -Dllvm=disabled -Dvideo-codecs=
ninja -C build -j3
meson install -C build
```

No `sudo` in the last step: everything goes to `~/framboesa`. The Pi gets hot while compiling; use a heatsink or a fan.

These options were tested by compiling on a PC and running on the Pi. Compiling on the Pi itself has not been tried yet.

## Use

Only the program started this way uses it:

```bash
VK_DRIVER_FILES=$(echo ~/framboesa/share/vulkan/icd.d/broadcom_icd.*.json) ./program
```

To check, `vulkaninfo --summary` (package `vulkan-tools`) started the same way must show `Mesa 27.0.0-devel`. Without the variable the
system's driver is back. To uninstall, delete `~/framboesa`.

## How it is tested

- Against unmodified Mesa of the same base, built with the same options.
- With Khronos' conformance tests (Vulkan CTS), one test in ten: 36,989 passed, none failed. This is not an official
  certification.
- On a single Raspberry Pi 4.

If a picture is wrong or a program closes, try it with the system's driver too. If only this one fails, open an
[issue](https://github.com/JeffQCD/mesa-framboesa/issues) with the program, the scene and the output of `dmesg`.

## Branches

- `framboesa/27.0`: the current one. Upstream Mesa with the patches on top, one commit each.
- `framboesa/26.3`: Mesa 26.3.3, unmodified, kept as a fallback.

## Credits and licence

Mesa is the work of its many contributors, and the V3DV driver of Igalia and Raspberry Pi. The code keeps its original licences, mostly
MIT; see [Mesa's licences](../docs/license.rst) and its [original README](../README.rst).

The patches were written with AI tools, which each commit states.

Independent project, not affiliated with Mesa, Raspberry Pi, Broadcom or Khronos. Please do not report problems of this
version to Mesa.
