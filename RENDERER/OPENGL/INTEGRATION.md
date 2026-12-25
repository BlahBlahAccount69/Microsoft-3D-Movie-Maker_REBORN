# BRender / OpenGL bridge

This directory contains the standalone OpenGL renderer and the optional bridge
that reads the application's BRender actor tree.

## Build

The bridge is an optional modern CMake target. It is deliberately separate
from the original Visual Studio-era makefiles.

Configure from this directory on Windows with a CMake package for GLAD
available to \`find_package(glad CONFIG REQUIRED)\`:

\`\`\`powershell
cmake -S . -B build -DREBORN_BUILD_OPENGL_BACKEND=ON -DREBORN_BUILD_BRENDER_ADAPTER=ON -DREBORN_BUILD_WIN32_BRIDGE=ON -DREBORN_BRENDER_LIBRARY="C:/path/to/bren.lib"
cmake --build build --config Release
\`\`\`

The BRender include files are read from \`../../BREN/INC\`. The BRender library
must be built with the same architecture and compatible compiler/runtime as
the application.

## Calling the bridge

The bridge is initialised with a real Win32 window handle. It creates a WGL
OpenGL 3.3 core context associated with that window and renders into an
off-screen RGBA framebuffer:

\`\`\`cpp
reborn::BRenderOpenGLBridge renderer;
if (renderer.Initialise(hwnd)) {
    std::vector<std::uint8_t> rgba;
    reborn::Lighting lighting;
    if (renderer.RenderBRenderWorld(
            &worldActor, &cameraActor, &cameraData,
            renderWidth, renderHeight, lighting, rgba)) {
        // rgba is top-down RGBA8: renderWidth * renderHeight * 4 bytes.
        // Composite it into the host application's display surface.
    }
}
\`\`\`

The BRender actor tree and camera must remain alive while rendering. All bridge
calls must be made on the thread that owns the WGL context. Call
\`Shutdown()\` before destroying the host window.

## Current conversion coverage

- BRender model vertices, triangle faces, vertex normals and face normals.
- Nearest-ancestor model and material inheritance.
- Per-face material RGB colour and opacity.
- BRender RGB888, RGBX888, RGBA8888, RGB565, RGB555 and indexed-8 colour maps (indexed maps require an RGB888/RGBX888/RGBA8888 palette).
- Per-vertex UVs, material 2x3 UV transforms, and a per-mesh texture atlas for multiple face materials.
- OpenGL texture sampling with linear filtering and mipmaps.
- Actor-to-scene-root transforms.
- Perspective-FOV, perspective-WHD and parallel camera projection.
- Off-screen RGBA8 rendering and top-down pixel readback.

## Remaining compatibility work

This bridge is not yet a drop-in replacement for \`BWLD::Render()\`. The
application's current \`BWLD\` path renders into an 8-bit indexed pixelmap,
while this bridge returns RGBA8. Replacing the call safely requires mapping
RGBA pixels into the exact palette used by the application's \`PGPT/GPT\`
surface and preserving its dirty-region/background behaviour.

BRender texture maps, indexed texture palettes, texture transforms, and
full BRender light-actor/material lighting semantics also need conversion
before existing scenes can be expected to look identical. Until those are
implemented and validated, keep \`BrZbSceneRender()\` as the application's
active renderer and use this bridge as the integration backend under test.
