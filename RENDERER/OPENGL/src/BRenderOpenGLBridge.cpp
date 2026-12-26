#include "BRenderOpenGLBridge.h"

#if defined(_WIN32)
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <glad/glad.h>

#include <algorithm>
#include <cstring>
#include <limits>

namespace reborn {
namespace {

typedef HGLRC (WINAPI *PFNWGLCREATECONTEXTATTRIBSARBPROC)(
    HDC, HGLRC, const int*);

LRESULT CALLBACK DummyWindowProc(HWND window, UINT message,
                                 WPARAM wParam, LPARAM lParam) {
    return DefWindowProcA(window, message, wParam, lParam);
}

bool SetOpenGLPixelFormat(HDC dc) {
    if (GetPixelFormat(dc) != 0) return true;

    PIXELFORMATDESCRIPTOR descriptor{};
    descriptor.nSize = sizeof(descriptor);
    descriptor.nVersion = 1;
    descriptor.dwFlags = PFD_DRAW_TO_WINDOW | PFD_SUPPORT_OPENGL | PFD_DOUBLEBUFFER;
    descriptor.iPixelType = PFD_TYPE_RGBA;
    descriptor.cColorBits = 32;
    descriptor.cAlphaBits = 8;
    descriptor.cDepthBits = 24;
    descriptor.iLayerType = PFD_MAIN_PLANE;

    const int format = ChoosePixelFormat(dc, &descriptor);
    return format != 0 && SetPixelFormat(dc, format, &descriptor) == TRUE;
}

HWND CreateContextHostWindow() {
    static const char* className = "RebornWGLBootstrapWindow";
    static bool classRegistered = false;
    if (!classRegistered) {
        WNDCLASSA wc{};
        wc.style = CS_OWNDC;
        wc.lpfnWndProc = DummyWindowProc;
        wc.hInstance = GetModuleHandleA(nullptr);
        wc.lpszClassName = className;
        if (!RegisterClassA(&wc) && GetLastError() != ERROR_CLASS_ALREADY_EXISTS)
            return nullptr;
        classRegistered = true;
    }
    return CreateWindowA(className, "", WS_POPUP,
                         0, 0, 1, 1, nullptr, nullptr,
                         GetModuleHandleA(nullptr), nullptr);
}

bool CreateCoreContext(HWND window, HDC dc, HGLRC& context) {
    static const char* className = "RebornWGLBootstrapWindow";
    static bool classRegistered = false;

    if (!classRegistered) {
        WNDCLASSA wc{};
        wc.style = CS_OWNDC;
        wc.lpfnWndProc = DummyWindowProc;
        wc.hInstance = GetModuleHandleA(nullptr);
        wc.lpszClassName = className;
        if (!RegisterClassA(&wc) && GetLastError() != ERROR_CLASS_ALREADY_EXISTS)
            return false;
        classRegistered = true;
    }

    HWND dummyWindow = CreateWindowA(className, "", WS_POPUP,
        0, 0, 1, 1, nullptr, nullptr, GetModuleHandleA(nullptr), nullptr);
    if (!dummyWindow) return false;

    HDC dummyDC = GetDC(dummyWindow);
    bool success = false;
    HGLRC dummyRC = nullptr;

    if (dummyDC && SetOpenGLPixelFormat(dummyDC)) {
        dummyRC = wglCreateContext(dummyDC);
        if (dummyRC && wglMakeCurrent(dummyDC, dummyRC)) {
            PFNWGLCREATECONTEXTATTRIBSARBPROC createContext =
                reinterpret_cast<PFNWGLCREATECONTEXTATTRIBSARBPROC>(
                    wglGetProcAddress("wglCreateContextAttribsARB"));
            if (createContext) {
                const int attributes[] = {
                    0x2091, 3,       // WGL_CONTEXT_MAJOR_VERSION_ARB
                    0x2092, 3,       // WGL_CONTEXT_MINOR_VERSION_ARB
                    0x9126, 0x00000001, // WGL_CONTEXT_PROFILE_MASK_ARB, CORE
                    0
                };
                if (SetOpenGLPixelFormat(dc)) {
                    context = createContext(dc, nullptr, attributes);
                    success = context != nullptr;
                }
            }
        }
    }

    wglMakeCurrent(nullptr, nullptr);
    if (dummyRC) wglDeleteContext(dummyRC);
    if (dummyDC) ReleaseDC(dummyWindow, dummyDC);
    DestroyWindow(dummyWindow);

    if (success && !wglMakeCurrent(dc, context)) {
        wglDeleteContext(context);
        context = nullptr;
        success = false;
    }
    return success;
}

} // namespace

BRenderOpenGLBridge::BRenderOpenGLBridge() = default;
BRenderOpenGLBridge::~BRenderOpenGLBridge() { Shutdown(); }

bool BRenderOpenGLBridge::Initialise(void* nativeWindow) {
    if (_initialised) return true;
    if (!nativeWindow) return false;

    // Render to an FBO on a private hidden WGL window. The legacy movie
    // window may already own a non-OpenGL pixel format, which Windows cannot
    // replace after SetPixelFormat has been called.
    (void)nativeWindow;
    HWND window = CreateContextHostWindow();
    if (!window) return false;
    HDC dc = GetDC(window);
    if (!dc) { DestroyWindow(window); return false; }

    HGLRC context = nullptr;
    if (!CreateCoreContext(window, dc, context)) {
        ReleaseDC(window, dc);
        DestroyWindow(window);
        return false;
    }

    if (!gladLoadGLLoader([](const char* name) -> void* {
        void* address = reinterpret_cast<void*>(wglGetProcAddress(name));
        if (!address) {
            HMODULE module = GetModuleHandleA("opengl32.dll");
            address = reinterpret_cast<void*>(GetProcAddress(module, name));
        }
        return address;
    })) {
        wglMakeCurrent(nullptr, nullptr);
        wglDeleteContext(context);
        ReleaseDC(window, dc);
        DestroyWindow(window);
        return false;
    }

    _window = window;
    _deviceContext = dc;
    _renderingContext = context;

    glGenFramebuffers(1, &_framebuffer);
    _initialised = _framebuffer != 0 && _renderer.Initialise();
    if (!_initialised) Shutdown();
    return _initialised;
}

void BRenderOpenGLBridge::Shutdown() {
    if (_renderingContext) {
        HDC dc = static_cast<HDC>(_deviceContext);
        HGLRC context = static_cast<HGLRC>(_renderingContext);
        if (wglGetCurrentContext() != context)
            wglMakeCurrent(dc, context);

        _renderer.Shutdown();
        if (_depthBuffer) glDeleteRenderbuffers(1, &_depthBuffer);
        if (_colourTexture) glDeleteTextures(1, &_colourTexture);
        if (_framebuffer) glDeleteFramebuffers(1, &_framebuffer);
        if (_resolvedColourTexture) glDeleteTextures(1, &_resolvedColourTexture);
        if (_resolveFramebuffer) glDeleteFramebuffers(1, &_resolveFramebuffer);

        wglMakeCurrent(nullptr, nullptr);
        wglDeleteContext(context);
    }

    if (_window && _deviceContext)
    {
        ReleaseDC(static_cast<HWND>(_window), static_cast<HDC>(_deviceContext));
        DestroyWindow(static_cast<HWND>(_window));
    }

    _window = nullptr;
    _deviceContext = nullptr;
    _renderingContext = nullptr;
    _framebuffer = _colourTexture = _depthBuffer = 0;
    _resolveFramebuffer = _resolvedColourTexture = 0;
    _samples = 0;
    _width = _height = 0;
    _initialised = false;
}

bool BRenderOpenGLBridge::ResizeFramebuffer(int width, int height) {
    if (!_initialised || width <= 0 || height <= 0) return false;
    GLint maxTextureSize = 0, maxRenderbufferSize = 0, maxSamples = 0;
    glGetIntegerv(GL_MAX_TEXTURE_SIZE, &maxTextureSize);
    glGetIntegerv(GL_MAX_RENDERBUFFER_SIZE, &maxRenderbufferSize);
    glGetIntegerv(GL_MAX_SAMPLES, &maxSamples);
    if (width > maxTextureSize || height > maxTextureSize ||
        width > maxRenderbufferSize || height > maxRenderbufferSize)
        return false;

    const std::size_t w = static_cast<std::size_t>(width);
    const std::size_t h = static_cast<std::size_t>(height);
    if (w > std::numeric_limits<std::size_t>::max() / h / 4)
        return false;
    if (width == _width && height == _height) return true;

    // Prefer 4x MSAA, fall back to 2x or 1x on older/low-end GPUs.
    const int samples = maxSamples >= 4 ? 4 : (maxSamples >= 2 ? 2 : 1);
    if (!_framebuffer) glGenFramebuffers(1, &_framebuffer);
    if (!_colourTexture) glGenTextures(1, &_colourTexture);
    if (!_depthBuffer) glGenRenderbuffers(1, &_depthBuffer);
    if (!_resolveFramebuffer) glGenFramebuffers(1, &_resolveFramebuffer);
    if (!_resolvedColourTexture) glGenTextures(1, &_resolvedColourTexture);

    glBindTexture(GL_TEXTURE_2D_MULTISAMPLE, _colourTexture);
    glTexImage2DMultisample(GL_TEXTURE_2D_MULTISAMPLE, samples, GL_RGBA8,
                            width, height, GL_TRUE);
    glBindRenderbuffer(GL_RENDERBUFFER, _depthBuffer);
    glRenderbufferStorageMultisample(GL_RENDERBUFFER, samples,
                                     GL_DEPTH_COMPONENT24, width, height);

    glBindFramebuffer(GL_FRAMEBUFFER, _framebuffer);
    glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0,
                            GL_TEXTURE_2D_MULTISAMPLE, _colourTexture, 0);
    glFramebufferRenderbuffer(GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT,
                              GL_RENDERBUFFER, _depthBuffer);
    const bool renderComplete =
        glCheckFramebufferStatus(GL_FRAMEBUFFER) == GL_FRAMEBUFFER_COMPLETE;

    glBindTexture(GL_TEXTURE_2D, _resolvedColourTexture);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, width, height, 0,
                 GL_RGBA, GL_UNSIGNED_BYTE, nullptr);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glBindFramebuffer(GL_FRAMEBUFFER, _resolveFramebuffer);
    glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0,
                            GL_TEXTURE_2D, _resolvedColourTexture, 0);
    const bool resolveComplete =
        glCheckFramebufferStatus(GL_FRAMEBUFFER) == GL_FRAMEBUFFER_COMPLETE;

    glBindFramebuffer(GL_FRAMEBUFFER, 0);
    glBindTexture(GL_TEXTURE_2D_MULTISAMPLE, 0);
    glBindTexture(GL_TEXTURE_2D, 0);

    if (renderComplete && resolveComplete) {
        _width = width;
        _height = height;
        _samples = samples;
        return true;
    }
    return false;
}

bool BRenderOpenGLBridge::RenderBRenderWorld(
    const br_actor* sceneRoot,
    const br_actor* cameraActor,
    const br_camera* camera,
    int width,
    int height,
    const Lighting& lighting,
    std::vector<std::uint8_t>& rgbaTopDown) {
    if (width <= 0 || height <= 0) return false;
    std::array<float, 16> viewProjection{};
    const float aspect = static_cast<float>(width) / static_cast<float>(height);
    if (!BRenderCameraViewProjection(sceneRoot, cameraActor, camera,
                                     aspect, viewProjection))
        return false;
    return RenderScene(sceneRoot, viewProjection, width, height,
                       lighting, rgbaTopDown);
}

bool BRenderOpenGLBridge::RenderBRenderWorldIndexed(
    const br_actor* sceneRoot,
    const br_actor* cameraActor,
    const br_camera* camera,
    int width,
    int height,
    const Lighting& lighting,
    const Rgb8* palette,
    int paletteSize,
    const std::uint8_t* backgroundIndices,
    int backgroundStride,
    std::vector<std::uint8_t>& indexedTopDown) {
    if (!palette || paletteSize <= 0 || paletteSize > 256) return false;
    std::vector<std::uint8_t> rgba;
    if (!RenderBRenderWorld(sceneRoot, cameraActor, camera, width, height,
                            lighting, rgba))
        return false;
    return ConvertRgbaToIndexed(rgba.data(), width, height, width * 4,
                                palette, paletteSize, indexedTopDown, width,
                                backgroundIndices, backgroundStride);
}

bool BRenderOpenGLBridge::RenderScene(
    const br_actor* sceneRoot,
    const std::array<float, 16>& viewProjection,
    int width,
    int height,
    const Lighting& lighting,
    std::vector<std::uint8_t>& rgbaTopDown) {
    if (!_initialised || !sceneRoot || width <= 0 || height <= 0)
        return false;
    const std::size_t w = static_cast<std::size_t>(width);
    const std::size_t h = static_cast<std::size_t>(height);
    if (w > std::numeric_limits<std::size_t>::max() / h / 4)
        return false;

    HDC dc = static_cast<HDC>(_deviceContext);
    HGLRC context = static_cast<HGLRC>(_renderingContext);
    if (wglGetCurrentContext() != context && !wglMakeCurrent(dc, context))
        return false;
    if (!ResizeFramebuffer(width, height)) return false;

    std::vector<BRenderSceneMesh> scene;
    if (!CollectBRenderScene(sceneRoot, scene)) return false;

    glBindFramebuffer(GL_FRAMEBUFFER, _framebuffer);
    glViewport(0, 0, width, height);
    glEnable(GL_DEPTH_TEST);
    glDepthFunc(GL_LEQUAL);
    glDisable(GL_CULL_FACE);
    glClearColor(0.0f, 0.0f, 0.0f, 0.0f);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

    for (const BRenderSceneMesh& instance : scene) {
        if (!_renderer.Upload(instance.mesh)) {
            glBindFramebuffer(GL_FRAMEBUFFER, 0);
            return false;
        }
        _renderer.Draw(viewProjection, instance.modelMatrix, lighting);
    }

    // Resolve the multisampled 4K-capable render target before CPU readback.
    glBindFramebuffer(GL_READ_FRAMEBUFFER, _framebuffer);
    glBindFramebuffer(GL_DRAW_FRAMEBUFFER, _resolveFramebuffer);
    glBlitFramebuffer(0, 0, width, height, 0, 0, width, height,
                      GL_COLOR_BUFFER_BIT, GL_NEAREST);
    glBindFramebuffer(GL_READ_FRAMEBUFFER, _resolveFramebuffer);

    rgbaTopDown.resize(w * h * 4);
    std::vector<std::uint8_t> bottomUp(rgbaTopDown.size());
    glPixelStorei(GL_PACK_ALIGNMENT, 1);
    glReadPixels(0, 0, width, height, GL_RGBA, GL_UNSIGNED_BYTE, bottomUp.data());
    glBindFramebuffer(GL_FRAMEBUFFER, 0);

    const std::size_t rowBytes = static_cast<std::size_t>(width) * 4;
    for (int y = 0; y < height; ++y) {
        std::memcpy(rgbaTopDown.data() + static_cast<std::size_t>(y) * rowBytes,
                    bottomUp.data() + static_cast<std::size_t>(height - 1 - y) * rowBytes,
                    rowBytes);
    }
    return glGetError() == GL_NO_ERROR;
}

bool BRenderOpenGLBridge::IsInitialised() const {
    return _initialised;
}

} // namespace reborn

#else

namespace reborn {
BRenderOpenGLBridge::BRenderOpenGLBridge() = default;
BRenderOpenGLBridge::~BRenderOpenGLBridge() = default;
bool BRenderOpenGLBridge::Initialise(void*) { return false; }
void BRenderOpenGLBridge::Shutdown() {}
bool BRenderOpenGLBridge::RenderBRenderWorld(const br_actor*, const br_actor*,
    const br_camera*, int, int, const Lighting&, std::vector<std::uint8_t>&) { return false; }
bool BRenderOpenGLBridge::RenderBRenderWorldIndexed(const br_actor*, const br_actor*, const br_camera*, int, int, const Lighting&, const Rgb8*, int, const std::uint8_t*, int, std::vector<std::uint8_t>&) { return false; }
bool BRenderOpenGLBridge::RenderScene(const br_actor*,
    const std::array<float, 16>&, int, int, const Lighting&,
    std::vector<std::uint8_t>&) { return false; }
bool BRenderOpenGLBridge::IsInitialised() const { return false; }
bool BRenderOpenGLBridge::ResizeFramebuffer(int, int) { return false; }
} // namespace reborn

#endif
