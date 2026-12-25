# BRender / OpenGL bridge

This directory contains the standalone OpenGL renderer and the optional bridge
that reads the application's BRender actor tree.

## Build

The bridge is an optional modern CMake target. It remains separate from the
original Visual Studio-era makefiles. On Windows, provide a GLAD CMake package
and a BRender library built for the same architecture and compatible runtime.

```powershell
cmake -S . -B build -DREBORN_BUILD_OPENGL_BACKEND=ON -DREBORN_BUILD_BRENDER_ADAPTER=ON -DREBORN_BUILD_WIN32_BRIDGE=ON -DREBORN_BRENDER_LIBRARY="C:/path/to/bren.lib"
cmake --build build --config Release
```

The BRender include files are read from `../../BREN/INC`.

## Current conversion coverage

- BRender model vertices, triangle faces, vertex normals and face normals.
- Nearest-ancestor model and material inheritance.
- Per-face material RGB colour and opacity.
- RGB888, RGBX888, RGBA8888, RGB565, RGB555 and indexed-8 colour maps.
  Indexed-8 maps require an RGB888, RGBX888 or RGBA8888 palette.
- Per-vertex UVs, material 2x3 UV transforms, and a per-mesh vertical atlas
  for multiple face materials.
- OpenGL texture sampling with linear filtering and mipmaps.
- Actor-to-scene-root transforms and perspective/parallel camera projection.
- RGBA8 readback and conversion to the host's supplied 8-bit palette.
  Transparent pixels preserve the supplied indexed background; partial alpha
  is composited against it before palette lookup.

Some BRender pixelmap formats (1/2/4-bit indexed, YUV, alpha-only, normal and
bump maps) are not converted. BRender light actor types and material lighting
semantics (including ka/kd/ks, screen-door, index-shade and blend tables) are
also not fully represented. The current renderer uses a basic ambient and
directional Lambert lighting model.

## 4K output

The bridge accepts a non-null host window during initialisation, but creates its own hidden WGL context window for off-screen rendering. This avoids trying to change the legacy movie window's potentially pre-existing Win32 pixel format. Request 3840 x 2160 for UHD 4K:

```cpp
renderer.RenderBRenderWorld(&world, &cameraActor, &camera, 3840, 2160,
                            lighting, rgba);
```

Framebuffer allocation checks the GPU's maximum texture and renderbuffer
sizes and rejects unsupported dimensions. A 3840 x 2160 RGBA8 frame requires
about 31.6 MiB; depth storage and temporary readback buffers require more.
The indexed output is about 7.9 MiB. Actual 4K support depends on the GPU and
driver and has not yet been runtime-tested.

## Application integration status

This is not yet a drop-in replacement for `BWLD::Render()`. The original
application still calls `BrZbSceneRender()`; the bridge is not yet loaded or
called by `BWLD` or `MVU`. The active movie-view HWND/context lifetime,
palette extraction from the real `PGPT/GPT` surface, dirty-region handling,
and a compatible legacy-to-modern module boundary still need to be connected.
Keep BRender active until those parts are implemented and tested.

A Windows CI workflow now compiles the renderer core and BRender adapter and
runs the renderer maths/palette tests. It does not yet build the WGL bridge or
the original movie application.
