#pragma once

#include "BRenderMeshAdapter.h"
#include "PaletteConversion.h"
#include <array>
#include <cstdint>
#include <vector>

namespace reborn {

// Win32 WGL host for the off-screen OpenGL renderer. The supplied HWND owns
// the device context; the scene is rendered into an RGBA framebuffer so the
// caller can composite it into the legacy application's display surface.
class BRenderOpenGLBridge {
public:
    BRenderOpenGLBridge();
    ~BRenderOpenGLBridge();
    BRenderOpenGLBridge(const BRenderOpenGLBridge&) = delete;
    BRenderOpenGLBridge& operator=(const BRenderOpenGLBridge&) = delete;

    bool Initialise(void* nativeWindow);
    void Shutdown();
    bool RenderBRenderWorld(const br_actor* sceneRoot,
                            const br_actor* cameraActor,
                            const br_camera* camera,
                            int width,
                            int height,
                            const Lighting& lighting,
                            std::vector<std::uint8_t>& rgbaTopDown);
    // Renders the same scene and maps it into the exact palette supplied by
    // the host application. Output is one palette index per pixel, top-down.
    bool RenderBRenderWorldIndexed(const br_actor* sceneRoot,
                                   const br_actor* cameraActor,
                                   const br_camera* camera,
                                   int width,
                                   int height,
                                   const Lighting& lighting,
                                   const Rgb8* palette,
                                   int paletteSize,
                                   const std::uint8_t* backgroundIndices,
                                   int backgroundStride,
                                   std::vector<std::uint8_t>& indexedTopDown);
    bool RenderScene(const br_actor* sceneRoot,
                     const std::array<float, 16>& viewProjection,
                     int width,
                     int height,
                     const Lighting& lighting,
                     std::vector<std::uint8_t>& rgbaTopDown);
    bool IsInitialised() const;

private:
    bool ResizeFramebuffer(int width, int height);

    void* _window = nullptr;
    void* _deviceContext = nullptr;
    void* _renderingContext = nullptr;
    unsigned int _framebuffer = 0;          // Multisampled render target.
    unsigned int _colourTexture = 0;        // Multisampled colour attachment.
    unsigned int _depthBuffer = 0;          // Multisampled depth attachment.
    unsigned int _resolveFramebuffer = 0;   // Single-sample readback target.
    unsigned int _resolvedColourTexture = 0;
    int _samples = 0;
    int _width = 0;
    int _height = 0;
    OpenGLRenderer _renderer;
    bool _initialised = false;
};

} // namespace reborn
