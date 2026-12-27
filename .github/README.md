# Mesa Framboesa

*[Português](README.pt-BR.md)*

A Vulkan driver for the **Raspberry Pi 4**: [Mesa](https://www.mesa3d.org/)'s own (V3DV), plus fixes and
optimisations for its GPU, the VideoCore VI (V3D 4.2). It follows upstream Mesa, and no change detects or
favours a particular program.

> [!IMPORTANT]
> In development, on top of a development version of Mesa (27.0-devel). There is no package to download yet: it
> has to be compiled. It installs in a folder of its own and never replaces the system's driver.

## What is different

Nine patches on top of upstream Mesa [`c2d46a57663`](https://gitlab.freedesktop.org/mesa/mesa/-/commit/c2d46a57663).

**Faster**

| Patch | What it does |
|---|---|
| [Early-Z with `discard`](https://github.com/JeffQCD/mesa-framboesa/commit/65fc969cfd8) | What lies hidden behind something else is rejected before it is shaded, even when the shader can discard pixels (leaves, fences, hair) |
| [Early-Z with stencil](https://github.com/JeffQCD/mesa-framboesa/commit/7e1e1445c05) | The same for draws that use the stencil test |
| [Dynamic rendering](https://github.com/JeffQCD/mesa-framboesa/commit/7cb5eb594cf) | Full-screen passes at resolutions such as 1080p no longer load the old picture for nothing. As fast as a `VkRenderPass` |

**Fixed**

| Patch | What went wrong before |
|---|---|
| [Partial render areas](https://github.com/JeffQCD/mesa-framboesa/commit/e59f40401a2) | Clearing part of the screen could erase what was next to it |
| [Depth clipping](https://github.com/JeffQCD/mesa-framboesa/commit/aaeada8b4a0) | Holes in what is drawn exactly at the far plane, such as a game's sky |
| [Linear images, contents](https://github.com/JeffQCD/mesa-framboesa/commit/05930204d71) | A shader could read an old version of a linear image |
| [Linear images, planes](https://github.com/JeffQCD/mesa-framboesa/commit/3b3ce6fd0b8) | Reading a multi-plane linear image (video formats) one plane at a time crashed the program |
| [Linear images, memory](https://github.com/JeffQCD/mesa-framboesa/commit/12d19313d37) | Running out of memory at the wrong moment crashed the program |
| [Memory reports](https://github.com/JeffQCD/mesa-framboesa/commit/dd2f1f29761) | `VK_EXT_device_memory_report` named one object on allocation and another on release |

**What to expect:** it depends on the program. Two native ports that use dynamic rendering, Sonic Riders and Animal
Crossing, got clearly faster; Burnout Legends in PPSSPP did not change. Frame times will be published once measured in
play, on the TV.

It still announces Vulkan **1.3**. This GPU cannot meet all of 1.4; what fits comes in as extensions.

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
