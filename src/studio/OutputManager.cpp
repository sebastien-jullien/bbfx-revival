#include "OutputManager.h"
#include "../core/Gl.h"
#include "../core/Meter.h"
#include "../core/KeptGlState.h"
#include "SurfaceMap.h"
#include "TextureShareSender.h"
#include "ToastSystem.h"
#include "../core/Language.h"
#include <iterator>
#include <OgreTextureManager.h>
#include <OgreHardwarePixelBuffer.h>
#include <OgreSceneManager.h>
#include <OgreCamera.h>
#include <OgreViewport.h>
#include <OgreColourValue.h>
#include <OgreResourceGroupManager.h>
#include <OgreMaterialManager.h>
#include <OgreCompositorManager.h>
#include <OgreCompositorChain.h>
#include <OgreTechnique.h>
#include <OgrePass.h>
#include <algorithm>
#include <iostream>
#include <tuple>

#ifdef _WIN32
#  ifndef NOMINMAX
#    define NOMINMAX
#  endif
#  include <windows.h>
#  include <GL/gl.h>
#else
#  include <GL/gl.h>
#endif

namespace bbfx {

// ── Native Win32 output windows (AMD driver workaround) ──────────────────────
// On AMD Radeon drivers, SDL_CreateWindow(SDL_WINDOW_OPENGL) corrupts the GL
// FBO state for the entire process — any subsequent OGRE FBO creation fails with
// "Framebuffer incomplete".  We bypass SDL entirely for output windows, using
// native Win32 CreateWindowEx + manual pixel format setup + wglMakeCurrent.
// Textures (including the OGRE RenderTexture) are shared via the GL context;
// only the drawable DC changes.
#ifdef _WIN32

bool OutputManager::sWndClassRegistered = false;

static LRESULT CALLBACK bbfxOutputWndProc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp) {
    switch (msg) {
    case WM_CLOSE:
        ShowWindow(hwnd, SW_HIDE);
        return 0; // Don't destroy — managed by OutputManager
    case WM_MOUSEACTIVATE:
        return MA_NOACTIVATE;   // le clic arrive, le clavier reste au Studio : raccourcis, pads, et Échap pendant l'étalonnage
    case WM_LBUTTONDOWN:
    case WM_KEYDOWN:
        if (auto* outputs = reinterpret_cast<OutputManager*>(GetWindowLongPtrW(hwnd, GWLP_USERDATA)); outputs && (msg == WM_LBUTTONDOWN || wp == VK_ESCAPE))
            outputs->noteInput(hwnd, msg == WM_KEYDOWN, static_cast<short>(LOWORD(lp)), static_cast<short>(HIWORD(lp)));
        return 0;
    case WM_ERASEBKGND:
        return 1; // Suppress background erase — GL handles rendering
    case WM_PAINT: {
        PAINTSTRUCT ps;
        BeginPaint(hwnd, &ps);
        EndPaint(hwnd, &ps);
        return 0; // Validate region without GDI painting — GL handles rendering
    }
    }
    return DefWindowProcW(hwnd, msg, wp, lp);
}

bool OutputManager::createNativeOutputWindow(OutputSlot& slot) {
    // Register window class (once).
    if (!sWndClassRegistered) {
        WNDCLASSEXW wc = {};
        wc.cbSize        = sizeof(wc);
        wc.style         = CS_OWNDC; // Critical: own DC so SetPixelFormat persists
        wc.lpfnWndProc   = bbfxOutputWndProc;
        wc.hInstance      = GetModuleHandleW(nullptr);
        wc.hCursor        = LoadCursor(nullptr, IDC_ARROW);
        wc.hbrBackground  = static_cast<HBRUSH>(GetStockObject(BLACK_BRUSH));
        wc.lpszClassName  = L"BBFxOutput";
        if (!RegisterClassExW(&wc)) {
            std::cerr << "[OutputManager] RegisterClassExW failed: " << GetLastError() << std::endl;
            return false;
        }
        sWndClassRegistered = true;
    }

    // Create the window.
    HWND hwnd = CreateWindowExW(
        WS_EX_APPWINDOW,
        L"BBFxOutput",
        L"BBFx Output",
        WS_POPUP | WS_VISIBLE,   // Borderless
        CW_USEDEFAULT, CW_USEDEFAULT,
        static_cast<int>(slot.width), static_cast<int>(slot.height),
        nullptr, nullptr,
        GetModuleHandleW(nullptr), nullptr);
    if (!hwnd) {
        std::cerr << "[OutputManager] CreateWindowExW failed: " << GetLastError() << std::endl;
        return false;
    }

    HDC hdc = GetDC(hwnd);
    if (!hdc) {
        DestroyWindow(hwnd);
        return false;
    }

    // Set a pixel format compatible with OpenGL 3.3 core rendering.
    // Use the same pixel format as the main SDL window's DC.
    HWND mainHwnd = nullptr;
    {
        auto props = SDL_GetWindowProperties(mMainWindow);
        mainHwnd = static_cast<HWND>(SDL_GetPointerProperty(props,
            SDL_PROP_WINDOW_WIN32_HWND_POINTER, nullptr));
    }
    if (mainHwnd) {
        HDC mainDC = GetDC(mainHwnd);
        int pf = GetPixelFormat(mainDC);
        PIXELFORMATDESCRIPTOR pfd = {};
        DescribePixelFormat(mainDC, pf, sizeof(pfd), &pfd);
        ReleaseDC(mainHwnd, mainDC);
        if (!SetPixelFormat(hdc, pf, &pfd)) {
            std::cerr << "[OutputManager] SetPixelFormat failed: " << GetLastError() << std::endl;
            ReleaseDC(hwnd, hdc);
            DestroyWindow(hwnd);
            return false;
        }
    } else {
        // Fallback: basic pixel format.
        PIXELFORMATDESCRIPTOR pfd = {};
        pfd.nSize        = sizeof(pfd);
        pfd.nVersion     = 1;
        pfd.dwFlags      = PFD_DRAW_TO_WINDOW | PFD_SUPPORT_OPENGL | PFD_DOUBLEBUFFER;
        pfd.iPixelType   = PFD_TYPE_RGBA;
        pfd.cColorBits   = 32;
        pfd.cDepthBits   = 24;
        pfd.cStencilBits = 8;
        int pf = ChoosePixelFormat(hdc, &pfd);
        SetPixelFormat(hdc, pf, &pfd);
    }

    slot.nativeHWND = hwnd;
    slot.nativeDC   = hdc;
    SetWindowLongPtrW(hwnd, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(this));      // ses clics nous reviennent
    // La fenêtre principale donne la cadence. Si chaque sortie attendait aussi son écran, les attentes
    // s'ajouteraient : une sortie de plus diviserait la cadence du Studio.
    if (makeNativeWindowCurrent(slot)) {
        using SwapInterval = BOOL(WINAPI*)(int);
        if (const auto wait = reinterpret_cast<SwapInterval>(wglGetProcAddress("wglSwapIntervalEXT"))) wait(0);
        restoreMainContext();
    }

    std::cout << "[OutputManager] Native output window created for slot " << slot.id
              << " (" << slot.width << "x" << slot.height << ")" << std::endl;
    return true;
}

void OutputManager::destroyNativeOutputWindow(OutputSlot& slot) {
    if (slot.nativeDC && slot.nativeHWND) {
        ReleaseDC(static_cast<HWND>(slot.nativeHWND), static_cast<HDC>(slot.nativeDC));
    }
    if (slot.nativeHWND) {
        DestroyWindow(static_cast<HWND>(slot.nativeHWND));
    }
    slot.nativeHWND = nullptr;
    slot.nativeDC   = nullptr;
}

bool OutputManager::makeNativeWindowCurrent(OutputSlot& slot) {
    if (!slot.nativeDC) return false;
    // SDL3 SDL_GLContext is internally HGLRC on the WGL backend.
    HGLRC hglrc = reinterpret_cast<HGLRC>(mSharedGLContext);
    BOOL ok = wglMakeCurrent(static_cast<HDC>(slot.nativeDC), hglrc);
    return ok != 0;
}

void OutputManager::swapNativeWindow(OutputSlot& slot) {
    if (!slot.nativeDC) return;
    SwapBuffers(static_cast<HDC>(slot.nativeDC));
}

void OutputManager::restoreMainContext() {
    // Use raw wglMakeCurrent with the cached main window DC.
    // SDL_GL_MakeCurrent may not actually call wglMakeCurrent when it detects the
    // same HGLRC is already current (but on a different DC from our native windows).
    if (mMainDC) {
        HGLRC hglrc = reinterpret_cast<HGLRC>(mSharedGLContext);
        wglMakeCurrent(static_cast<HDC>(mMainDC), hglrc);
    }
    // Also notify SDL so its internal tracking stays in sync.
    SDL_GL_MakeCurrent(mMainWindow, mSharedGLContext);
}

#endif // _WIN32

// ── GL3.3 function pointers (cross-platform via SDL_GL_GetProcAddress) ────────
// On Windows, GL3.3 functions are not exported by opengl32.dll, so we load them
// dynamically.  On Linux/macOS the same approach works via SDL_GL_GetProcAddress
// (which wraps glXGetProcAddress / NSGLGetProcAddress).  Using a calling-convention
// macro keeps the typedefs correct on both platforms.
namespace {

#ifdef _WIN32
#  define BBFX_GLCALL APIENTRY
#else
#  define BBFX_GLCALL
#endif

using PFN_glBindFramebuffer     = void (BBFX_GLCALL*)(unsigned int, unsigned int);
using PFN_glCreateShader        = unsigned int (BBFX_GLCALL*)(unsigned int);
using PFN_glShaderSource        = void (BBFX_GLCALL*)(unsigned int, int, const char* const*, const int*);
using PFN_glCompileShader       = void (BBFX_GLCALL*)(unsigned int);
using PFN_glCreateProgram       = unsigned int (BBFX_GLCALL*)();
using PFN_glAttachShader        = void (BBFX_GLCALL*)(unsigned int, unsigned int);
using PFN_glLinkProgram         = void (BBFX_GLCALL*)(unsigned int);
using PFN_glUseProgram          = void (BBFX_GLCALL*)(unsigned int);
using PFN_glGenVertexArrays     = void (BBFX_GLCALL*)(int, unsigned int*);
using PFN_glBindVertexArray     = void (BBFX_GLCALL*)(unsigned int);
using PFN_glGenBuffers          = void (BBFX_GLCALL*)(int, unsigned int*);
using PFN_glBindBuffer          = void (BBFX_GLCALL*)(unsigned int, unsigned int);
using PFN_glBufferData          = void (BBFX_GLCALL*)(unsigned int, ptrdiff_t, const void*, unsigned int);
using PFN_glEnableVertexAttribArray = void (BBFX_GLCALL*)(unsigned int);
using PFN_glVertexAttribPointer = void (BBFX_GLCALL*)(unsigned int, int, unsigned int, unsigned char, int, const void*);
using PFN_glGetUniformLocation  = int  (BBFX_GLCALL*)(unsigned int, const char*);
using PFN_glUniform1i           = void (BBFX_GLCALL*)(int, int);
using PFN_glUniform1f           = void (BBFX_GLCALL*)(int, float);
using PFN_glUniform2f           = void (BBFX_GLCALL*)(int, float, float);
using PFN_glUniform2fv          = void (BBFX_GLCALL*)(int, int, const float*);
using PFN_glUniform4f           = void (BBFX_GLCALL*)(int, float, float, float, float);
using PFN_glUniform4fv          = void (BBFX_GLCALL*)(int, int, const float*);
using PFN_glGetShaderiv         = void (BBFX_GLCALL*)(unsigned int, unsigned int, int*);
using PFN_glGetShaderInfoLog    = void (BBFX_GLCALL*)(unsigned int, int, int*, char*);
using PFN_glGetProgramiv        = void (BBFX_GLCALL*)(unsigned int, unsigned int, int*);
using PFN_glGetProgramInfoLog   = void (BBFX_GLCALL*)(unsigned int, int, int*, char*);
using PFN_glDeleteShader        = void (BBFX_GLCALL*)(unsigned int);
using PFN_glDeleteProgram       = void (BBFX_GLCALL*)(unsigned int);
using PFN_glDeleteVertexArrays  = void (BBFX_GLCALL*)(int, const unsigned int*);
using PFN_glDeleteBuffers       = void (BBFX_GLCALL*)(int, const unsigned int*);
using PFN_glActiveTexture       = void (BBFX_GLCALL*)(unsigned int);
using PFN_glBindSampler         = void (BBFX_GLCALL*)(unsigned int, unsigned int);

static PFN_glBindFramebuffer        sBindFBO           = nullptr;
static PFN_glCreateShader           sCreateShader      = nullptr;
static PFN_glShaderSource           sShaderSource      = nullptr;
static PFN_glCompileShader          sCompileShader     = nullptr;
static PFN_glCreateProgram          sCreateProgram     = nullptr;
static PFN_glAttachShader           sAttachShader      = nullptr;
static PFN_glLinkProgram            sLinkProgram       = nullptr;
static PFN_glUseProgram             sUseProgram        = nullptr;
static PFN_glGenVertexArrays        sGenVertexArrays   = nullptr;
static PFN_glBindVertexArray        sBindVertexArray   = nullptr;
static PFN_glGenBuffers             sGenBuffers        = nullptr;
static PFN_glBindBuffer             sBindBuffer        = nullptr;
static PFN_glBufferData             sBufferData        = nullptr;
static PFN_glEnableVertexAttribArray sEnableVAA        = nullptr;
static PFN_glVertexAttribPointer    sVertexAttribPtr   = nullptr;
static PFN_glGetUniformLocation     sGetUniformLoc     = nullptr;
static PFN_glUniform1i              sUniform1i         = nullptr;
static PFN_glUniform1f              sUniform1f         = nullptr;
static PFN_glUniform2f              sUniform2f         = nullptr;
static PFN_glUniform2fv             sUniform2fv        = nullptr;
static PFN_glUniform4f              sUniform4f         = nullptr;
static PFN_glUniform4fv             sUniform4fv        = nullptr;
static PFN_glGetShaderiv            sGetShaderiv       = nullptr;
static PFN_glGetShaderInfoLog       sGetShaderInfoLog  = nullptr;
static PFN_glGetProgramiv           sGetProgramiv      = nullptr;
static PFN_glGetProgramInfoLog      sGetProgramInfoLog = nullptr;
static PFN_glDeleteShader           sDeleteShader      = nullptr;
static PFN_glDeleteProgram          sDeleteProgram     = nullptr;
static PFN_glDeleteVertexArrays     sDeleteVertexArrays = nullptr;
static PFN_glDeleteBuffers          sDeleteBuffers     = nullptr;
static PFN_glActiveTexture          sActiveTexture     = nullptr;
static PFN_glBindSampler            sBindSampler       = nullptr;

static void ensureBindFBO() {
    if (!sBindFBO)
        sBindFBO = reinterpret_cast<PFN_glBindFramebuffer>(SDL_GL_GetProcAddress("glBindFramebuffer"));
}

static void ensureGL3Funcs() {
    auto get = [](const char* name) { return SDL_GL_GetProcAddress(name); };
    if (!sCreateShader) {
        sCreateShader     = reinterpret_cast<PFN_glCreateShader>(get("glCreateShader"));
        sShaderSource     = reinterpret_cast<PFN_glShaderSource>(get("glShaderSource"));
        sCompileShader    = reinterpret_cast<PFN_glCompileShader>(get("glCompileShader"));
        sCreateProgram    = reinterpret_cast<PFN_glCreateProgram>(get("glCreateProgram"));
        sAttachShader     = reinterpret_cast<PFN_glAttachShader>(get("glAttachShader"));
        sLinkProgram      = reinterpret_cast<PFN_glLinkProgram>(get("glLinkProgram"));
        sUseProgram       = reinterpret_cast<PFN_glUseProgram>(get("glUseProgram"));
        sGenVertexArrays  = reinterpret_cast<PFN_glGenVertexArrays>(get("glGenVertexArrays"));
        sBindVertexArray  = reinterpret_cast<PFN_glBindVertexArray>(get("glBindVertexArray"));
        sGenBuffers       = reinterpret_cast<PFN_glGenBuffers>(get("glGenBuffers"));
        sBindBuffer       = reinterpret_cast<PFN_glBindBuffer>(get("glBindBuffer"));
        sBufferData       = reinterpret_cast<PFN_glBufferData>(get("glBufferData"));
        sEnableVAA        = reinterpret_cast<PFN_glEnableVertexAttribArray>(get("glEnableVertexAttribArray"));
        sVertexAttribPtr  = reinterpret_cast<PFN_glVertexAttribPointer>(get("glVertexAttribPointer"));
        sGetUniformLoc    = reinterpret_cast<PFN_glGetUniformLocation>(get("glGetUniformLocation"));
        sUniform1i        = reinterpret_cast<PFN_glUniform1i>(get("glUniform1i"));
        sUniform1f        = reinterpret_cast<PFN_glUniform1f>(get("glUniform1f"));
        sUniform2f        = reinterpret_cast<PFN_glUniform2f>(get("glUniform2f"));
        sUniform2fv       = reinterpret_cast<PFN_glUniform2fv>(get("glUniform2fv"));
        sUniform4f        = reinterpret_cast<PFN_glUniform4f>(get("glUniform4f"));
        sUniform4fv       = reinterpret_cast<PFN_glUniform4fv>(get("glUniform4fv"));
        sGetShaderiv      = reinterpret_cast<PFN_glGetShaderiv>(get("glGetShaderiv"));
        sGetShaderInfoLog = reinterpret_cast<PFN_glGetShaderInfoLog>(get("glGetShaderInfoLog"));
        sGetProgramiv     = reinterpret_cast<PFN_glGetProgramiv>(get("glGetProgramiv"));
        sGetProgramInfoLog = reinterpret_cast<PFN_glGetProgramInfoLog>(get("glGetProgramInfoLog"));
        sDeleteShader     = reinterpret_cast<PFN_glDeleteShader>(get("glDeleteShader"));
        sDeleteProgram    = reinterpret_cast<PFN_glDeleteProgram>(get("glDeleteProgram"));
        sDeleteVertexArrays = reinterpret_cast<PFN_glDeleteVertexArrays>(get("glDeleteVertexArrays"));
        sDeleteBuffers    = reinterpret_cast<PFN_glDeleteBuffers>(get("glDeleteBuffers"));
        sActiveTexture    = reinterpret_cast<PFN_glActiveTexture>(get("glActiveTexture"));
        sBindSampler      = reinterpret_cast<PFN_glBindSampler>(get("glBindSampler"));
    }
}

} // namespace

namespace {

/// Check shader compilation status and log errors.
static bool checkShaderCompile(unsigned int shader, const char* label) {
    if (!sGetShaderiv || !sGetShaderInfoLog) return true; // can't check
    int status = 0;
    sGetShaderiv(shader, 0x8B81 /*GL_COMPILE_STATUS*/, &status);
    if (status) return true;
    char buf[2048] = {};
    int len = 0;
    sGetShaderInfoLog(shader, sizeof(buf) - 1, &len, buf);
    std::cerr << "[OutputManager] " << label << " compile FAILED:\n" << buf << std::endl;
    return false;
}

/// Check program link status and log errors.
static bool checkProgramLink(unsigned int prog) {
    if (!sGetProgramiv || !sGetProgramInfoLog) return true; // can't check
    int status = 0;
    sGetProgramiv(prog, 0x8B82 /*GL_LINK_STATUS*/, &status);
    if (status) return true;
    char buf[2048] = {};
    int len = 0;
    sGetProgramInfoLog(prog, sizeof(buf) - 1, &len, buf);
    std::cerr << "[OutputManager] Program link FAILED:\n" << buf << std::endl;
    return false;
}

} // anon

// ── OutputSlot JSON ─────────────────────────────────���───────────────────────

nlohmann::json OutputSlot::toJson() const {
    nlohmann::json j = {
        {"id", id},
        {"width", width},
        {"height", height},
        {"monitorIndex", monitorIndex},
        {"fullscreen", fullscreen},
        {"warpEnabled", warpEnabled},
        {"warp", warpProfile.toJson()},
        {"blendEnabled", blendEnabled},
        {"blend", blendProfile.toJson()},
        {"textureShareEnabled", textureShareEnabled},
        {"textureShareSourceName", textureShareSourceName},
        {"spoutEnabled", textureShareEnabled},
        {"spoutSourceName", textureShareSourceName},
        {"gridWarpEnabled", gridWarpEnabled},
        {"gridWarp", gridWarpProfile.toJson()},
        {"zoneId", zoneId},
        {"visible", visible}
    };
    return j;
}

void OutputSlot::fromJson(const nlohmann::json& j) {
    if (j.contains("id"))             id = j["id"].get<int>();
    if (j.contains("width"))          width = j["width"].get<uint32_t>();
    if (j.contains("height"))         height = j["height"].get<uint32_t>();
    if (j.contains("monitorIndex"))   monitorIndex = j["monitorIndex"].get<int>();
    if (j.contains("fullscreen"))     fullscreen = j["fullscreen"].get<bool>();
    if (j.contains("warpEnabled"))    warpEnabled = j["warpEnabled"].get<bool>();
    if (j.contains("warp"))           warpProfile.fromJson(j["warp"]);
    if (j.contains("blendEnabled"))   blendEnabled = j["blendEnabled"].get<bool>();
    if (j.contains("blend"))          blendProfile.fromJson(j["blend"]);
    // Texture sharing: read new keys first, fallback to legacy Spout keys for v3.4.0 compat.
    if (j.contains("textureShareEnabled"))    textureShareEnabled = j["textureShareEnabled"].get<bool>();
    else if (j.contains("spoutEnabled"))      textureShareEnabled = j["spoutEnabled"].get<bool>();
    if (j.contains("textureShareSourceName")) textureShareSourceName = j["textureShareSourceName"].get<std::string>();
    else if (j.contains("spoutSourceName"))   textureShareSourceName = j["spoutSourceName"].get<std::string>();
    if (j.contains("gridWarpEnabled")) gridWarpEnabled = j["gridWarpEnabled"].get<bool>();
    if (j.contains("gridWarp"))       gridWarpProfile.fromJson(j["gridWarp"]);
    if (j.contains("zoneId"))         zoneId = j["zoneId"].get<int>();
    if (j.contains("visible"))        visible = j["visible"].get<bool>();
}

// ── OutputManager ───────────────────────────────────────────────────────────

OutputManager::OutputManager(SDL_GLContext sharedContext, SDL_Window* mainWindow)
    : mSharedGLContext(sharedContext)
    , mMainWindow(mainWindow)
{
#ifdef _WIN32
    // Cache the main window's HDC for wglMakeCurrent context restore.
    // SDL_GL_MakeCurrent may not reliably switch back when using the same HGLRC
    // across multiple DCs (AMD driver issue).
    HWND hwnd = static_cast<HWND>(SDL_GetPointerProperty(
        SDL_GetWindowProperties(mainWindow), SDL_PROP_WINDOW_WIN32_HWND_POINTER, nullptr));
    if (hwnd)
        mMainDC = static_cast<void*>(GetDC(hwnd));
#endif
}

OutputManager::~OutputManager() {
    mSurfaceMap = nullptr;                  // les zones ont pu disparaître avant les sorties
    // Close all output windows.
    while (!mSlots.empty()) {
        removeOutput(mSlots.back().id);
    }
    // Cleanup blit GL resources.
    if (mBlitProg && sDeleteProgram)       sDeleteProgram(mBlitProg);
    if (mBlitVAO  && sDeleteVertexArrays)  sDeleteVertexArrays(1, &mBlitVAO);
    // Cleanup test pattern GL resources (Lot D).
    if (mTestPatternProg && sDeleteProgram)       sDeleteProgram(mTestPatternProg);
    if (mTestPatternVBO  && sDeleteBuffers)       sDeleteBuffers(1, &mTestPatternVBO);
    if (mTestPatternVAO  && sDeleteVertexArrays)  sDeleteVertexArrays(1, &mTestPatternVAO);
#ifdef _WIN32
    // Libère le HDC du main window mis en cache au ctor (GetDC sans ReleaseDC = fuite GDI).
    if (mMainDC) {
        HWND hwnd = mMainWindow ? static_cast<HWND>(SDL_GetPointerProperty(
            SDL_GetWindowProperties(mMainWindow), SDL_PROP_WINDOW_WIN32_HWND_POINTER, nullptr)) : nullptr;
        if (!hwnd) hwnd = WindowFromDC(static_cast<HDC>(mMainDC));
        if (hwnd) ReleaseDC(hwnd, static_cast<HDC>(mMainDC));
        mMainDC = nullptr;
    }
#endif
}

int OutputManager::addOutput(int width, int height) {
    OutputSlot slot;
    slot.id = mNextId++;
    slot.width = static_cast<uint32_t>(width);
    slot.height = static_cast<uint32_t>(height);

    // DEFERRED WINDOW CREATION: Don't create the SDL window during addOutput.
    // On AMD drivers, SDL_CreateWindow(SDL_WINDOW_OPENGL) corrupts the GL FBO
    // state even for the main window, breaking OGRE's render textures.
    // The window will be created lazily on first updateAll() call.
    slot.window = nullptr; // Created later in updateAll()

    std::cout << "[OutputManager] Output " << slot.id << " created ("
              << width << "x" << height << ")" << std::endl;

    mSlots.push_back(std::move(slot));
    return mSlots.back().id;
}

void OutputManager::removeOutput(int id) {
    if (const auto* slot = getSlot(id)) assignZone(slot->zoneId, -1);
    for (auto it = mSlots.begin(); it != mSlots.end(); ++it) {
        if (it->id == id) {
            // Release texture share sender if active.
            if (it->textureSender) {
                it->textureSender->release();
                it->textureSender.reset();
            }
#ifdef _WIN32
            destroyNativeOutputWindow(*it);
#else
            if (it->window) {
                SDL_DestroyWindow(it->window);
                it->window = nullptr;
            }
#endif
            std::cout << "[OutputManager] Output " << id << " removed" << std::endl;
            mSlots.erase(it);
            return;
        }
    }
}

OutputSlot* OutputManager::getSlot(int id) {
    for (auto& s : mSlots) {
        if (s.id == id) return &s;
    }
    return nullptr;
}

const OutputSlot* OutputManager::getSlot(int id) const {
    for (const auto& s : mSlots) {
        if (s.id == id) return &s;
    }
    return nullptr;
}

void OutputManager::noteInput(void* window, bool escape, int x, int y) {
    for (const auto& slot : mSlots) {
#ifdef _WIN32
        if (slot.nativeHWND != window) continue;
#else
        if (slot.window != window) continue;
#endif
        const auto size = windowRect(slot);
        if (size.w > 0 && size.h > 0) mInput.push_back({slot.id, escape, static_cast<float>(x) / static_cast<float>(size.w), static_cast<float>(y) / static_cast<float>(size.h)});
    }
}

void OutputManager::noteClosed(const SDL_Window* window) {
    for (const auto& slot : mSlots)
        if (window && slot.window == window) setOutputVisible(slot.id, false);
}

void OutputManager::updateAll() {
    if (mSlots.empty()) return;

    ensureBindFBO();

    // Texture sharing (v3.4 Lot H): send main texture for each slot that needs it.
    {
        for (auto& slot : mSlots) {
            const auto srcTexId = static_cast<unsigned int>(getTextureID(slot));
            if (!srcTexId) continue;
            if (!slot.visible) continue; // Skip hidden outputs
            if (!slot.textureShareEnabled || !slot.textureSender) continue;
            if (!slot.textureSender->isInitialised()) {
                std::string name = slot.textureShareSourceName.empty()
                    ? ("BBFx Output " + std::to_string(slot.id)) : slot.textureShareSourceName;
                slot.textureSender->setName(name);
                slot.textureSender->init(static_cast<int>(slot.width), static_cast<int>(slot.height));
            }
            slot.textureSender->sendTexture(srcTexId,
                static_cast<int>(slot.width), static_cast<int>(slot.height));
        }
    }

    // Blit the main scene texture to each output window.
    {
    const KeptGlState kept;
    for (auto& slot : mSlots) {
#ifdef _WIN32
        // Lazy native window creation (AMD driver workaround).
        if (!slot.nativeHWND) {
            if (!createNativeOutputWindow(slot))
                continue;
            // If slot was marked hidden before window creation, hide immediately.
            if (!slot.visible)
                ShowWindow(static_cast<HWND>(slot.nativeHWND), SW_HIDE);
            placeWindow(slot);
        }

        // Fermée par Alt+F4 : la sortie est masquée, l'interface doit le savoir.
        if (!IsWindowVisible(static_cast<HWND>(slot.nativeHWND))) slot.visible = false;
        // Skip rendering for hidden outputs (no GL context switch, no blit, no swap).
        if (!slot.visible) continue;

        const auto srcTexId = static_cast<unsigned int>(getTextureID(slot));
        if (!makeNativeWindowCurrent(slot))
            continue;

        Meter::instance().mark(Meter::Outputs, "Output " + std::to_string(slot.id));
        if (slot.testPattern.active) {
            renderTestPattern(slot);
        } else if (srcTexId) {
            blitToWindow(slot, srcTexId);
        }

        Meter::instance().stop(Meter::Outputs);
        swapNativeWindow(slot);
#else
        // Non-Windows: use SDL windows (no AMD FBO bug).
        if (!slot.window) {
            SDL_SetHint(SDL_HINT_WINDOW_ACTIVATE_WHEN_SHOWN, "0");      // elle ne prend pas le clavier au Studio
            slot.window = SDL_CreateWindow(
                ("BBFx Output " + std::to_string(slot.id)).c_str(),
                static_cast<int>(slot.width), static_cast<int>(slot.height),
                SDL_WINDOW_OPENGL | SDL_WINDOW_BORDERLESS | (slot.visible ? 0 : SDL_WINDOW_HIDDEN));
            SDL_ResetHint(SDL_HINT_WINDOW_ACTIVATE_WHEN_SHOWN);
            if (!slot.window) {
                std::cerr << "[OutputManager] Output " << slot.id << " has no window: " << SDL_GetError() << std::endl;
                continue;
            }
            // Comme sous Windows : seule la fenêtre principale attend le rafraîchissement de l'écran.
            int wait = 1;
            SDL_GL_GetSwapInterval(&wait);
            SDL_GL_MakeCurrent(slot.window, mSharedGLContext);
            SDL_GL_SetSwapInterval(0);
            SDL_GL_MakeCurrent(mMainWindow, mSharedGLContext);
            SDL_GL_SetSwapInterval(wait);
            placeWindow(slot);
        }
        // Skip rendering for hidden outputs.
        if (!slot.visible) continue;
        const auto srcTexId = static_cast<unsigned int>(getTextureID(slot));
        SDL_GL_MakeCurrent(slot.window, mSharedGLContext);
        Meter::instance().mark(Meter::Outputs, "Output " + std::to_string(slot.id));
        if (slot.testPattern.active) {
            renderTestPattern(slot);
        } else if (srcTexId) {
            blitToWindow(slot, srcTexId);
        }
        Meter::instance().stop(Meter::Outputs);
        SDL_GL_SwapWindow(slot.window);
#endif
    }
    }

    // Restore main window context for ImGui / OGRE main rendering.
#ifdef _WIN32
    restoreMainContext();
#else
    SDL_GL_MakeCurrent(mMainWindow, mSharedGLContext);
#endif
}

void OutputManager::setOutputVisible(int id, bool vis) {
    auto* slot = getSlot(id);
    if (!slot || slot->visible == vis) return;
    slot->visible = vis;
#ifdef _WIN32
    if (slot->nativeHWND) {
        ShowWindow(static_cast<HWND>(slot->nativeHWND), vis ? SW_SHOW : SW_HIDE);
    }
#else
    if (slot->window) {
        if (vis) SDL_ShowWindow(slot->window);
        else     SDL_HideWindow(slot->window);
    }
#endif
    std::cout << "[OutputManager] Output " << id
              << (vis ? " shown" : " hidden") << std::endl;
}

void OutputManager::enableTextureShare(int id, const std::string& sourceName) {
    auto* slot = getSlot(id);
    if (!slot) return;
    if (!slot->textureSender) slot->textureSender = createTextureSender();
    slot->textureShareEnabled = true;
    if (!sourceName.empty()) slot->textureShareSourceName = sourceName;
    if (slot->textureShareSourceName.empty())
        slot->textureShareSourceName = "BBFx Output " + std::to_string(id);
    std::cout << "[OutputManager] Texture sharing enabled on slot " << id
              << " (\"" << slot->textureShareSourceName << "\", backend: "
              << slot->textureSender->backendName() << ")" << std::endl;
}

void OutputManager::disableTextureShare(int id) {
    auto* slot = getSlot(id);
    if (!slot) return;
    slot->textureShareEnabled = false;
    if (slot->textureSender) slot->textureSender->release();
    std::cout << "[OutputManager] Texture sharing disabled on slot " << id << std::endl;
}

namespace {
/// Rectangle de l'écran `index` (l'écran principal si -1), ou rien s'il n'est pas branché.
bool monitorBounds(int index, SDL_Rect& bounds) {
    int count = 0;
    auto* displays = SDL_GetDisplays(&count);
    const int chosen = std::max(index, 0);
    const bool found = displays && chosen < count && SDL_GetDisplayBounds(displays[chosen], &bounds);
    SDL_free(displays);
    return found;
}
} // namespace

SDL_Rect OutputManager::windowRect(const OutputSlot& slot) {
    SDL_Rect rect{0, 0, 0, 0};
#ifdef _WIN32
    RECT r;
    if (slot.nativeHWND && GetWindowRect(static_cast<HWND>(slot.nativeHWND), &r))
        rect = {static_cast<int>(r.left), static_cast<int>(r.top),
                static_cast<int>(r.right - r.left), static_cast<int>(r.bottom - r.top)};
#else
    if (slot.window) {
        SDL_GetWindowPosition(slot.window, &rect.x, &rect.y);
        SDL_GetWindowSizeInPixels(slot.window, &rect.w, &rect.h);
    }
#endif
    return rect;
}

void OutputManager::placeWindow(const OutputSlot& slot) {
    SDL_Rect screen{0, 0, 0, 0};
    const bool plugged = monitorBounds(slot.monitorIndex, screen);
    const bool cover = slot.fullscreen && plugged;
    int w = cover ? screen.w : static_cast<int>(slot.width);
    int h = cover ? screen.h : static_cast<int>(slot.height);
    if (!plugged && monitorBounds(-1, screen)) {
        // En petit, dans le coin de l'écran principal : de quoi la voir et la replacer, sans rien cacher du Studio.
        const float part = std::min({1.0f, screen.w / 3.0f / w, screen.h / 3.0f / h});
        w = std::max(1, static_cast<int>(w * part));
        h = std::max(1, static_cast<int>(h * part));
        screen.x += screen.w - w;
        screen.y += screen.h - h;
        ToastSystem::instance().toast(trWith("Output {}: screen {} is not there. It is shown small on the main screen.", slot.id, slot.monitorIndex + 1), ToastSeverity::Warning, 10.0f);
    }
#ifdef _WIN32
    if (slot.nativeHWND)
        SetWindowPos(static_cast<HWND>(slot.nativeHWND), HWND_TOP, screen.x, screen.y, w, h, SWP_NOACTIVATE);
#else
    if (slot.window) {
        SDL_SetWindowFullscreen(slot.window, false);
        SDL_SetWindowPosition(slot.window, screen.x, screen.y);
        SDL_SetWindowSize(slot.window, w, h);
        if (cover) SDL_SetWindowFullscreen(slot.window, true);
        SDL_SyncWindow(slot.window);        // le gestionnaire de fenêtres répond plus tard : sa place se lit ensuite
    }
#endif
}

void OutputManager::setMonitor(int id, int monitorIndex) {
    auto* slot = getSlot(id);
    SDL_Rect bounds;
    if (!slot || monitorIndex < 0 || !monitorBounds(monitorIndex, bounds)) return;
    slot->monitorIndex = monitorIndex;
    placeWindow(*slot);
}

void OutputManager::setResolution(int id, int w, int h) {
    auto* slot = getSlot(id);
    if (!slot || w <= 0 || h <= 0) return;
    slot->width  = static_cast<uint32_t>(w);
    slot->height = static_cast<uint32_t>(h);
    placeWindow(*slot);
    // Le partage reprend à la nouvelle taille à la prochaine image.
    if (slot->textureSender) slot->textureSender->release();
    std::cout << "[OutputManager] Output " << id << " resized (" << w << "x" << h << ")" << std::endl;
}

void OutputManager::toggleFullscreen(int id) {
    auto* slot = getSlot(id);
    if (!slot) return;
    slot->fullscreen = !slot->fullscreen;
    placeWindow(*slot);
}

void OutputManager::enableWarp(int id) {
    auto* slot = getSlot(id);
    if (!slot) return;
    slot->warpEnabled = true;
    std::cout << "[OutputManager] Warp enabled on output " << id << std::endl;
}

void OutputManager::disableWarp(int id) {
    auto* slot = getSlot(id);
    if (!slot) return;
    slot->warpEnabled = false;
    std::cout << "[OutputManager] Warp disabled on output " << id << std::endl;
}

OutputManager::Projection OutputManager::getProjection() const {
    Projection now;
    for (const auto& s : mSlots) now.outputs.push_back({s.id, s.warpProfile, s.gridWarpProfile, s.blendProfile, s.warpEnabled, s.gridWarpEnabled, s.blendEnabled});
    if (mSurfaceMap)
        for (const auto& z : mSurfaceMap->getAllZones())
            now.zones.push_back({z.id, z.outputSlotId, z.warpProfile, z.outputWarp, z.blendProfile, z.outputBlend, z.warpEnabled, z.outputWarpEnabled, z.blendEnabled, z.outputBlendEnabled});
    return now;
}

void OutputManager::setProjection(const Projection& wanted) {
    // Les liens d'abord. Écrits tels quels : assignZone rendrait à chaque sortie ses réglages propres, que la suite remet.
    if (mSurfaceMap)
        for (const auto& a : wanted.zones) {
            auto* zone = mSurfaceMap->getZone(a.id);
            if (!zone || zone->outputSlotId == a.output) continue;
            if (auto* former = getSlot(zone->outputSlotId); former && former->zoneId == a.id) former->zoneId = -1;
            auto* slot = getSlot(a.output);
            if (slot && slot->zoneId >= 0) mSurfaceMap->assignZoneToSlot(slot->zoneId, -1);      // celle qui occupait la sortie
            mSurfaceMap->assignZoneToSlot(a.id, slot ? a.output : -1);
            if (slot) slot->zoneId = a.id;
        }
    for (const auto& o : wanted.outputs)
        if (auto* s = getSlot(o.id))
            std::tie(s->warpProfile, s->gridWarpProfile, s->blendProfile, s->warpEnabled, s->gridWarpEnabled, s->blendEnabled) = std::tie(o.warp, o.grid, o.blend, o.warpOn, o.gridOn, o.blendOn);
    for (const auto& a : wanted.zones)
        if (auto* z = mSurfaceMap ? mSurfaceMap->getZone(a.id) : nullptr)
            std::tie(z->warpProfile, z->outputWarp, z->blendProfile, z->outputBlend, z->warpEnabled, z->outputWarpEnabled, z->blendEnabled, z->outputBlendEnabled)
                = std::tie(a.warp, a.outputWarp, a.blend, a.outputBlend, a.warpOn, a.outputWarpOn, a.blendOn, a.outputBlendOn);
}

bool OutputManager::Projection::sameThings(const Projection& other) const {
    const auto same = [](const auto& a, const auto& b) { return std::equal(a.begin(), a.end(), b.begin(), b.end(), [](const auto& x, const auto& y) { return x.id == y.id; }); };
    return same(outputs, other.outputs) && same(zones, other.zones);
}

Zone* OutputManager::zoneOf(const OutputSlot& slot) const {
    return mSurfaceMap && slot.zoneId >= 0 ? mSurfaceMap->getZone(slot.zoneId) : nullptr;
}

void OutputManager::resetAllWarps() {
    for (auto& slot : mSlots) {
        slot.warpProfile.reset();
        if (auto* zone = zoneOf(slot); zone && zone->warpEnabled) zone->warpProfile.reset();      // c'est la sienne qui se voyait
    }
    std::cout << "[OutputManager] All warps reset to identity" << std::endl;
}

// ── Grid Warp (v3.4 Lot K) ───────────────────────────────────────────────────

void OutputManager::enableGridWarp(int id) {
    auto* slot = getSlot(id);
    if (!slot) return;
    slot->gridWarpEnabled = true;
    std::cout << "[OutputManager] GridWarp enabled on output " << id << std::endl;
}

void OutputManager::disableGridWarp(int id) {
    auto* slot = getSlot(id);
    if (!slot) return;
    slot->gridWarpEnabled = false;
    std::cout << "[OutputManager] GridWarp disabled on output " << id << std::endl;
}

void OutputManager::resetAllGridWarps() {
    for (auto& slot : mSlots) {
        slot.gridWarpProfile.reset();
    }
    std::cout << "[OutputManager] All grid warps reset to identity" << std::endl;
}

void OutputManager::enableBlend(int id) {
    auto* slot = getSlot(id);
    if (!slot) return;
    slot->blendEnabled = true;
    std::cout << "[OutputManager] Blend enabled on output " << id << std::endl;
}

void OutputManager::disableBlend(int id) {
    auto* slot = getSlot(id);
    if (!slot) return;
    slot->blendEnabled = false;
    std::cout << "[OutputManager] Blend disabled on output " << id << std::endl;
}

void OutputManager::resetAllBlends() {
    for (auto& slot : mSlots) {
        slot.blendProfile.reset();
        if (auto* zone = zoneOf(slot); zone && zone->blendEnabled) zone->blendProfile.reset();
    }
    std::cout << "[OutputManager] All blends reset to default" << std::endl;
}

void OutputManager::assignZone(int zoneId, int slotId) {
    auto* zone = mSurfaceMap ? mSurfaceMap->getZone(zoneId) : nullptr;
    if (!zone || zone->outputSlotId == slotId) return;
    const bool warp = zone->warpEnabled, blend = zone->blendEnabled;
    setZoneWarp(*zone, false, zone->warpProfile);
    setZoneBlend(*zone, false, zone->blendProfile);
    if (auto* former = getSlot(zone->outputSlotId); former && former->zoneId == zoneId) former->zoneId = -1;
    auto* slot = getSlot(slotId);
    if (slot && slot->zoneId != zoneId) assignZone(slot->zoneId, -1);
    mSurfaceMap->assignZoneToSlot(zoneId, slotId);
    if (slot) slot->zoneId = zoneId;
    setZoneWarp(*zone, warp, zone->warpProfile);
    setZoneBlend(*zone, blend, zone->blendProfile);
}

void OutputManager::removeZone(int zoneId) {
    assignZone(zoneId, -1);
    if (mSurfaceMap) mSurfaceMap->removeZone(zoneId);
}

void OutputManager::setZoneWarp(Zone& zone, bool on, const WarpProfile& profile) {
    auto* slot = getSlot(zone.outputSlotId);
    if (slot && on && !zone.warpEnabled) {
        zone.outputWarp = slot->warpProfile;
        zone.outputWarpEnabled = slot->warpEnabled;
    }
    const bool concerned = on || zone.warpEnabled;
    zone.warpEnabled = on;
    zone.warpProfile = profile;
    if (!slot || !concerned) return;
    slot->warpProfile = on ? profile : zone.outputWarp;
    slot->warpEnabled = on || zone.outputWarpEnabled;
}

void OutputManager::setZoneBlend(Zone& zone, bool on, const BlendProfile& profile) {
    auto* slot = getSlot(zone.outputSlotId);
    if (slot && on && !zone.blendEnabled) {
        zone.outputBlend = slot->blendProfile;
        zone.outputBlendEnabled = slot->blendEnabled;
    }
    const bool concerned = on || zone.blendEnabled;
    zone.blendEnabled = on;
    zone.blendProfile = profile;
    if (!slot || !concerned) return;
    slot->blendProfile = on ? profile : zone.outputBlend;
    slot->blendEnabled = on || zone.outputBlendEnabled;
}

void OutputManager::tellZones(const Projection& before) {
    const auto follow = [](bool changed, bool slotOn, auto& slotShape, bool& zoneOn, auto& zoneShape, const auto& ownShape) {
        if (!zoneOn || !changed) return;
        if (slotOn) { zoneShape = slotShape; return; }
        zoneOn = false;             // éteinte sur la sortie : la zone n'a plus la sienne
        slotShape = ownShape;
    };
    for (const auto& was : before.outputs) {
        auto* slot = getSlot(was.id);
        auto* zone = slot ? zoneOf(*slot) : nullptr;
        if (!zone) continue;
        follow(slot->warpEnabled != was.warpOn || !(slot->warpProfile == was.warp), slot->warpEnabled, slot->warpProfile, zone->warpEnabled, zone->warpProfile, zone->outputWarp);
        follow(slot->blendEnabled != was.blendOn || !(slot->blendProfile == was.blend), slot->blendEnabled, slot->blendProfile, zone->blendEnabled, zone->blendProfile, zone->outputBlend);
    }
}

std::vector<OutputManager::BlendSuggestion> OutputManager::detectAdjacentOutputs() const {
    int displayCount = 0;
    auto* displays = SDL_GetDisplays(&displayCount);
    if (!displays) return {};

    std::vector<Screen> screens;
    for (const auto& slot : mSlots)
        if (SDL_Rect r; slot.monitorIndex >= 0 && slot.monitorIndex < displayCount && SDL_GetDisplayBounds(displays[slot.monitorIndex], &r))
            screens.push_back({slot.id, r});
    SDL_free(displays);
    return sideBySide(screens);
}

std::vector<OutputManager::BlendSuggestion> OutputManager::sideBySide(const std::vector<Screen>& screens) {
    std::vector<BlendSuggestion> pairs;
    // Chaque paire dans les deux sens : la première est toujours celle de gauche, ou celle du haut. Deux écrans qui ne
    // se touchent que par un coin ne partagent aucun bord.
    for (const auto& [a, p] : screens)
        for (const auto& [b, q] : screens) {
            if (a == b) continue;
            if (p.x + p.w == q.x && std::max(p.y, q.y) < std::min(p.y + p.h, q.y + q.h)) pairs.push_back({a, b, true, 0.15f});
            if (p.y + p.h == q.y && std::max(p.x, q.x) < std::min(p.x + p.w, q.x + q.w)) pairs.push_back({a, b, false, 0.15f});
        }
    return pairs;
}

ImTextureID OutputManager::getTextureID(const OutputSlot& slot) const {
    const auto& picture = pictureOf(slot);
    if (!picture) return 0;
    unsigned int glId = 0;
    picture->getCustomAttribute("GLID", &glId);
    return static_cast<ImTextureID>(glId);
}

nlohmann::json OutputManager::toJson() const {
    nlohmann::json arr = nlohmann::json::array();
    for (const auto& slot : mSlots) {
        arr.push_back(slot.toJson());
    }
    return arr;
}

void OutputManager::fromJson(const nlohmann::json& j, std::vector<std::string>* problems) {
    // Close existing outputs.
    while (!mSlots.empty()) {
        removeOutput(mSlots.back().id);
    }

    if (!j.is_array()) return;

    for (std::size_t i = 0; i < j.size(); ++i) {
        const auto& slotJson = j[i];
        const auto size = [&](const char* name, int otherwise) {
            const auto it = slotJson.find(name);
            return it != slotJson.end() && it->is_number() ? it->get<int>() : otherwise;
        };
        // L'identifiant enregistré est gardé : les zones désignent leur sortie par lui.
        auto* slot = getSlot(addOutput(size("width", 1920), size("height", 1080)));
        const int fresh = slot->id;
        // Une sortie abîmée garde ce qui a pu être lu ; les suivantes reviennent entières.
        try { slot->fromJson(slotJson); }
        catch (const std::exception& e) { if (problems) problems->push_back(trWith("Output {}: {}", i + 1, e.what())); }
        const auto twins = std::count_if(mSlots.begin(), mSlots.end(), [&](const OutputSlot& s) { return s.id == slot->id; });
        if (slot->id < 0 || twins > 1) slot->id = fresh;
        mNextId = std::max(mNextId, slot->id + 1);
        // La sortie retirée plus haut avait libéré sa zone : le lien se reprend des deux côtés. Les réglages lus sont
        // déjà ceux de la zone, assignZone les poserait une seconde fois.
        if (const auto* zone = mSurfaceMap ? mSurfaceMap->getZone(slot->zoneId) : nullptr) {
            if (!getSlot(zone->outputSlotId)) mSurfaceMap->assignZoneToSlot(zone->id, slot->id);
            else if (zone->outputSlotId != slot->id) slot->zoneId = -1;
        }
        if (slot->textureShareEnabled) enableTextureShare(slot->id, slot->textureShareSourceName);
        // La fenêtre naît à la première image, avec sa place, son plein écran et sa visibilité.
    }
}

// ── WarpWizard test pattern GL rendering (v3.4 Lot D) ────────────────────────

/// Blit shader: fullscreen quad that samples from an OGRE RenderTexture.
static const char* kBlitVert = R"GLSL(
#version 330 core
out vec2 vUV;
void main() {
    // Generate fullscreen triangle from gl_VertexID — no VBO needed.
    // Vertices 0,1,2 → oversized triangle covering [-1,1]x[-1,1].
    vec2 pos = vec2(
        float((gl_VertexID & 1) * 4 - 1),
        float((gl_VertexID & 2) * 2 - 1)
    );
    gl_Position = vec4(pos, 0.0, 1.0);
    // Compté depuis le haut à gauche, comme les coins, la grille, les bords, les zones et l'image elle-même.
    vUV = vec2(pos.x, -pos.y) * 0.5 + 0.5;
}
)GLSL";

static const char* kBlitFrag = R"GLSL(
#version 330 core
in vec2 vUV;
out vec4 fragColor;

uniform sampler2D uTex;

// Zone crop: normalised sub-region (x, y, width, height) of the source texture.
// Default (0,0,1,1) = full texture (no crop).
uniform vec4 uZoneCrop;

// Quad warp (inverse bilinear — 4 corner offsets)
uniform int  uWarpEnabled;
uniform vec2 uWarpTL;
uniform vec2 uWarpTR;
uniform vec2 uWarpBL;
uniform vec2 uWarpBR;

// Grid warp (4x4 bilinear — 16 vec2 packed as 8 vec4)
uniform int  uGridWarpEnabled;
uniform vec4 uGrid[8];

// Edge blend
uniform int   uBlendEnabled;
uniform float uBlendLeft;
uniform float uBlendRight;
uniform float uBlendTop;
uniform float uBlendBottom;
uniform float uBlendGamma;

// ── Inverse bilinear (Inigo Quilez) ─────────────────────────────────────────
float cross2(vec2 a, vec2 b) { return a.x * b.y - a.y * b.x; }

vec2 invBilinear(vec2 p, vec2 tl, vec2 tr, vec2 bl, vec2 br) {
    vec2 e = tr - tl;
    vec2 f = bl - tl;
    vec2 g = tl - tr - bl + br;
    vec2 h = p - tl;

    float k2 = cross2(g, f);
    float k1 = cross2(e, f) + cross2(h, g);
    float k0 = cross2(h, e);

    float s, t;

    if (abs(k2) < 1e-6) {
        t = (abs(k1) > 1e-9) ? -k0 / k1 : 0.0;       // bords opposés parallèles : l'équation n'est plus que du premier degré
        float ex = e.x + g.x * t;
        float ey = e.y + g.y * t;
        s = (abs(ex) > abs(ey)) ? (h.x - f.x * t) / (ex + 1e-12)
                                 : (h.y - f.y * t) / (ey + 1e-12);
    } else {
        float disc = k1 * k1 - 4.0 * k0 * k2;
        if (disc < 0.0) return vec2(-1.0);
        float w   = sqrt(disc);
        float ik2 = 0.5 / k2;

        t = (-k1 - w) * ik2;
        float ex = e.x + g.x * t, ey = e.y + g.y * t;
        s = (abs(ex) > abs(ey)) ? (h.x - f.x * t) / (ex + 1e-12)
                                 : (h.y - f.y * t) / (ey + 1e-12);

        if (s < -1e-4 || s > 1.0 + 1e-4 || t < -1e-4 || t > 1.0 + 1e-4) {
            t  = (-k1 + w) * ik2;
            ex = e.x + g.x * t; ey = e.y + g.y * t;
            s  = (abs(ex) > abs(ey)) ? (h.x - f.x * t) / (ex + 1e-12)
                                      : (h.y - f.y * t) / (ey + 1e-12);
        }
    }
    return vec2(s, t);
}

// ── Grid warp (4x4 bilinear mesh) ───────────────────────────────────────────
vec2 getGridPoint(int idx) {
    int i   = idx / 2;
    bool lo = (idx % 2 == 0);
    return lo ? uGrid[i].xy : uGrid[i].zw;
}

vec2 gridWarp(vec2 p) {
    const int N = 4;
    float invN1 = 1.0 / float(N - 1);
    int ci = clamp(int(p.x / invN1), 0, N - 2);
    int cj = clamp(int(p.y / invN1), 0, N - 2);
    float s = clamp((p.x - float(ci) * invN1) / invN1, 0.0, 1.0);
    float t = clamp((p.y - float(cj) * invN1) / invN1, 0.0, 1.0);
    vec2 tl = getGridPoint( cj      * N + ci);
    vec2 tr = getGridPoint( cj      * N + ci + 1);
    vec2 bl = getGridPoint((cj + 1) * N + ci);
    vec2 br = getGridPoint((cj + 1) * N + ci + 1);
    return mix(mix(tl, tr, s), mix(bl, br, s), t);
}

// ── Main ─────────────────────────────────────────────────────────────────────
void main() {
    vec2 uv = vUV;

    // [1] Warp: transform screen UV to source UV
    if (uWarpEnabled != 0) {
        vec2 st = invBilinear(vUV, uWarpTL, uWarpTR, uWarpBL, uWarpBR);
        if (st.x >= -1e-4 && st.x <= 1.0 + 1e-4 && st.y >= -1e-4 && st.y <= 1.0 + 1e-4) {
            uv = clamp(st, 0.0, 1.0);
        } else {
            fragColor = vec4(0.0, 0.0, 0.0, 1.0);
            return;
        }
    } else if (uGridWarpEnabled != 0) {
        uv = clamp(gridWarp(vUV), 0.0, 1.0);
    }

    // [2] Zone crop: map [0,1] warped UV to zone sub-region of source texture
    uv = uZoneCrop.xy + uv * uZoneCrop.zw;

    // [3] Sample
    fragColor = texture(uTex, uv);

    // [4] Edge blend (on screen-space coords, not warped UV)
    if (uBlendEnabled != 0) {
        float u = vUV.x;
        float v = vUV.y;
        float factor = 1.0;
        if (uBlendLeft > 1e-5 && u < uBlendLeft)
            factor *= pow(clamp(u / uBlendLeft, 0.0, 1.0), uBlendGamma);
        if (uBlendRight > 1e-5 && u > 1.0 - uBlendRight)
            factor *= pow(clamp((1.0 - u) / uBlendRight, 0.0, 1.0), uBlendGamma);
        if (uBlendTop > 1e-5 && v < uBlendTop)
            factor *= pow(clamp(v / uBlendTop, 0.0, 1.0), uBlendGamma);
        if (uBlendBottom > 1e-5 && v > 1.0 - uBlendBottom)
            factor *= pow(clamp((1.0 - v) / uBlendBottom, 0.0, 1.0), uBlendGamma);
        fragColor.rgb *= factor;
    }
}
)GLSL";

void OutputManager::initBlitGL() {
    ensureGL3Funcs();
    if (!sCreateShader || !sCreateProgram) return;

    unsigned int vs = sCreateShader(0x8B31 /*GL_VERTEX_SHADER*/);
    sShaderSource(vs, 1, &kBlitVert, nullptr);
    sCompileShader(vs);
    if (!checkShaderCompile(vs, "blit vertex")) {
        if (sDeleteShader) sDeleteShader(vs);
        return;
    }

    unsigned int fs = sCreateShader(0x8B30 /*GL_FRAGMENT_SHADER*/);
    sShaderSource(fs, 1, &kBlitFrag, nullptr);
    sCompileShader(fs);
    if (!checkShaderCompile(fs, "blit fragment")) {
        // Fragment shader failed — try simple fallback
        std::cerr << "[OutputManager] Uber-shader failed, trying passthrough fallback..." << std::endl;
        static const char* kFallbackFrag = R"GLSL(
#version 330 core
in vec2 vUV;
out vec4 fragColor;
uniform sampler2D uTex;
uniform vec4 uZoneCrop;
void main() {
    vec2 uv = uZoneCrop.xy + vUV * uZoneCrop.zw;
    fragColor = texture(uTex, uv);
}
)GLSL";
        sShaderSource(fs, 1, &kFallbackFrag, nullptr);
        sCompileShader(fs);
        if (!checkShaderCompile(fs, "blit fragment fallback")) {
            if (sDeleteShader) { sDeleteShader(vs); sDeleteShader(fs); }
            return;
        }
    }

    mBlitProg = sCreateProgram();
    sAttachShader(mBlitProg, vs);
    sAttachShader(mBlitProg, fs);
    sLinkProgram(mBlitProg);
    if (!checkProgramLink(mBlitProg)) {
        if (sDeleteProgram) sDeleteProgram(mBlitProg);
        mBlitProg = 0;
        if (sDeleteShader) { sDeleteShader(vs); sDeleteShader(fs); }
        return;
    }
    if (sDeleteShader) {
        sDeleteShader(vs);
        sDeleteShader(fs);
    }
    std::cout << "[OutputManager] Blit shader compiled (prog=" << mBlitProg << ")" << std::endl;

    // Empty VAO — required by GL 3.3 core profile.
    // Vertex data is generated procedurally via gl_VertexID in the vertex shader,
    // avoiding AMD driver issues with VBO data across wglMakeCurrent DC switches.
    sGenVertexArrays(1, &mBlitVAO);
    sBindVertexArray(mBlitVAO);
    sBindVertexArray(0);
}

CoveringPart OutputManager::shownPart(const OutputSlot& slot) const {
    // Une zone est placée à la main sur son support : elle le remplit exactement.
    // Vue par sa propre caméra, elle a déjà une image à sa taille.
    CoveringPart part(0, 0, 0, 0);
    if (slot.texture) return part;
    if (const auto* zone = zoneOf(slot)) {
        part.from = {zone->x, zone->y};
        part.to = {zone->x + zone->width, zone->y + zone->height};
        return part;
    }
    if (!mSourceTexture) return part;
    const SDL_Rect window = windowRect(slot);
    return CoveringPart(static_cast<float>(mSourceTexture->getWidth()), static_cast<float>(mSourceTexture->getHeight()),
                        static_cast<float>(window.w), static_cast<float>(window.h));
}

PictureSize OutputManager::largestOutput() const {
    PictureSize largest;
    for (const auto& slot : mSlots) {
        const SDL_Rect window = windowRect(slot);
        const PictureSize size{static_cast<uint32_t>(std::max(window.w, 0)), static_cast<uint32_t>(std::max(window.h, 0))};
        if (slot.visible && !slot.texture && size.pixels() > largest.pixels()) largest = size;
    }
    return largest;
}

std::vector<OutputManager::SoftOutput> OutputManager::softOutputs() const {
    std::vector<SoftOutput> soft;
    if (!mSourceTexture) return soft;
    for (const auto& slot : mSlots) {
        const SDL_Rect window = windowRect(slot);
        if (!slot.visible || slot.texture || window.w <= 0 || window.h <= 0) continue;
        const auto part = shownPart(slot);
        const PictureSize picture{static_cast<uint32_t>(std::lround((part.to.x - part.from.x) * static_cast<float>(mSourceTexture->getWidth()))),
                                  static_cast<uint32_t>(std::lround((part.to.y - part.from.y) * static_cast<float>(mSourceTexture->getHeight())))};
        const PictureSize output{static_cast<uint32_t>(window.w), static_cast<uint32_t>(window.h)};
        // Quelques pixels de moins ne se voient pas.
        if (static_cast<float>(picture.width) < 0.97f * static_cast<float>(output.width)
            || static_cast<float>(picture.height) < 0.97f * static_cast<float>(output.height)) soft.push_back({slot.id, picture, output});
    }
    return soft;
}

std::vector<unsigned char> OutputManager::readOutput(int id, int& width, int& height) {
    const auto* slot = getSlot(id);
    if (!slot || !pictureOf(*slot)) return {};
    const SDL_Rect window = windowRect(*slot);
    width = window.w;
    height = window.h;
    if (width <= 0 || height <= 0) return {};

    ensureBindFBO();
    const KeptGlState kept;
    gl::load();
    gl::Texture picture;
    picture.ensure(width, height, GL_RGBA8);
    GLuint framebuffer = 0;
    gl::GenFramebuffers(1, &framebuffer);
    gl::BindFramebuffer(GL_FRAMEBUFFER, framebuffer);
    gl::FramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, picture.id(), 0);
    blitToWindow(*slot, gl::idOf(pictureOf(*slot)), framebuffer);

    const std::size_t line = static_cast<std::size_t>(width) * 3;
    std::vector<unsigned char> fromBottom(line * height), pixels(line * height);
    glPixelStorei(GL_PACK_ALIGNMENT, 1);
    glReadPixels(0, 0, width, height, GL_RGB, GL_UNSIGNED_BYTE, fromBottom.data());
    glPixelStorei(GL_PACK_ALIGNMENT, 4);
    gl::DeleteFramebuffers(1, &framebuffer);
    for (int y = 0; y < height; ++y)
        std::copy_n(fromBottom.begin() + static_cast<std::ptrdiff_t>(line * (height - 1 - y)), line, pixels.begin() + static_cast<std::ptrdiff_t>(line * y));
    return pixels;
}

void OutputManager::blitToWindow(const OutputSlot& slot, unsigned int glTexId, unsigned int framebuffer) {
    if (mBlitProg == 0) {
        initBlitGL();
        if (mBlitProg == 0) return;
    }
    if (!glTexId) return;

    if (sBindFBO) sBindFBO(0x8D40 /*GL_FRAMEBUFFER*/, framebuffer);   // 0 : la fenêtre de la sortie
    // En plein écran, la fenêtre a la taille de l'écran, pas celle de la sortie.
    const SDL_Rect window = windowRect(slot);
    glViewport(0, 0, window.w, window.h);

    sUseProgram(mBlitProg);
    glBindTexture(GL_TEXTURE_2D, glTexId);

    int locTex = sGetUniformLoc(mBlitProg, "uTex");
    if (locTex >= 0 && sUniform1i)
        sUniform1i(locTex, 0);

    // ── Zone crop: map output to its assigned zone sub-region ────────────────
    const auto part = shownPart(slot);
    int locCrop = sGetUniformLoc(mBlitProg, "uZoneCrop");
    if (locCrop >= 0 && sUniform4f)
        sUniform4f(locCrop, part.from.x, part.from.y, part.to.x - part.from.x, part.to.y - part.from.y);

    // ── Warp / Blend / Grid uniforms ─────────────────────────────────────────
    // Quad warp
    int locWarpEn = sGetUniformLoc(mBlitProg, "uWarpEnabled");
    if (locWarpEn >= 0 && sUniform1i)
        sUniform1i(locWarpEn, slot.warpEnabled ? 1 : 0);
    if (slot.warpEnabled) {
        const float* c = slot.shownWarp().corners;
        int loc;
        loc = sGetUniformLoc(mBlitProg, "uWarpTL"); if (loc >= 0 && sUniform2f) sUniform2f(loc, c[0], c[1]);
        loc = sGetUniformLoc(mBlitProg, "uWarpTR"); if (loc >= 0 && sUniform2f) sUniform2f(loc, c[2], c[3]);
        loc = sGetUniformLoc(mBlitProg, "uWarpBL"); if (loc >= 0 && sUniform2f) sUniform2f(loc, c[4], c[5]);
        loc = sGetUniformLoc(mBlitProg, "uWarpBR"); if (loc >= 0 && sUniform2f) sUniform2f(loc, c[6], c[7]);
    }

    // Grid warp
    int locGridEn = sGetUniformLoc(mBlitProg, "uGridWarpEnabled");
    if (locGridEn >= 0 && sUniform1i)
        sUniform1i(locGridEn, slot.gridWarpEnabled ? 1 : 0);
    if (slot.gridWarpEnabled) {
        const auto& gw = slot.gridWarpProfile;
        float flatGrid[32];
        for (int i = 0; i < 8; ++i) {
            int a = i * 2, b = i * 2 + 1;
            flatGrid[i * 4 + 0] = gw.pts[a * 2 + 0];
            flatGrid[i * 4 + 1] = gw.pts[a * 2 + 1];
            flatGrid[i * 4 + 2] = gw.pts[b * 2 + 0];
            flatGrid[i * 4 + 3] = gw.pts[b * 2 + 1];
        }
        int locGrid = sGetUniformLoc(mBlitProg, "uGrid");
        if (locGrid >= 0 && sUniform4fv)
            sUniform4fv(locGrid, 8, flatGrid);
    }

    // Edge blend
    int locBlendEn = sGetUniformLoc(mBlitProg, "uBlendEnabled");
    if (locBlendEn >= 0 && sUniform1i)
        sUniform1i(locBlendEn, slot.blendEnabled ? 1 : 0);
    if (slot.blendEnabled) {
        const auto& edges = slot.shownBlend();
        int loc;
        loc = sGetUniformLoc(mBlitProg, "uBlendLeft");   if (loc >= 0 && sUniform1f) sUniform1f(loc, edges.left);
        loc = sGetUniformLoc(mBlitProg, "uBlendRight");  if (loc >= 0 && sUniform1f) sUniform1f(loc, edges.right);
        loc = sGetUniformLoc(mBlitProg, "uBlendTop");    if (loc >= 0 && sUniform1f) sUniform1f(loc, edges.top);
        loc = sGetUniformLoc(mBlitProg, "uBlendBottom"); if (loc >= 0 && sUniform1f) sUniform1f(loc, edges.bottom);
        loc = sGetUniformLoc(mBlitProg, "uBlendGamma");  if (loc >= 0 && sUniform1f) sUniform1f(loc, edges.gamma);
    }

    // ── Draw ─────────────────────────────────────────────────────────────────
    sBindVertexArray(mBlitVAO);
    glDrawArrays(GL_TRIANGLES, 0, 3);  // gl_VertexID fullscreen triangle
}

// ── WarpWizard test pattern GL rendering (v3.4 Lot D) ────────────────────────

/// Vertex shader: clip-space fullscreen triangle.
static const char* kTestPatVert = R"GLSL(
#version 330 core
layout(location = 0) in vec2 aPos;
void main() { gl_Position = vec4(aPos, 0.0, 1.0); }
)GLSL";

/// Fragment shader: procedural grid + red corner circles + green click dots.
static const char* kTestPatFrag = R"GLSL(
#version 330 core
out vec4 fragColor;
uniform vec2  u_resolution;
uniform vec2  u_clicks[4];
uniform int   u_numClicked;

void main() {
    vec2 uv = gl_FragCoord.xy / u_resolution;
    // Flip Y so (0,0)=top-left matches normalised screen coords
    uv.y = 1.0 - uv.y;

    vec3 col = vec3(0.0); // black background

    // White grid (8x8 cells, 2px lines)
    float lineW = 2.0 / min(u_resolution.x, u_resolution.y);
    vec2 grid = fract(uv * 8.0);
    if (grid.x < lineW * 8.0 || grid.y < lineW * 8.0) col = vec3(1.0);

    // Corner arrows / markers: TL, TR, BL, BR in red (20px radius in UV)
    float rC = 20.0 / min(u_resolution.x, u_resolution.y);
    const vec2 corners[4] = vec2[4](
        vec2(0.05, 0.05), vec2(0.95, 0.05),
        vec2(0.05, 0.95), vec2(0.95, 0.95)
    );
    for (int i = 0; i < 4; i++) {
        if (distance(uv, corners[i]) < rC) col = vec3(1.0, 0.0, 0.0);
    }

    // Green dots at clicked positions
    float rG = 12.0 / min(u_resolution.x, u_resolution.y);
    for (int i = 0; i < u_numClicked; i++) {
        if (distance(uv, u_clicks[i]) < rG) col = vec3(0.0, 1.0, 0.0);
    }

    fragColor = vec4(col, 1.0);
}
)GLSL";

void OutputManager::initTestPatternGL() {
    ensureGL3Funcs();
    if (!sCreateShader || !sCreateProgram) return;

    // Compile vertex shader.
    unsigned int vs = sCreateShader(0x8B31 /*GL_VERTEX_SHADER*/);
    sShaderSource(vs, 1, &kTestPatVert, nullptr);
    sCompileShader(vs);

    // Compile fragment shader.
    unsigned int fs = sCreateShader(0x8B30 /*GL_FRAGMENT_SHADER*/);
    sShaderSource(fs, 1, &kTestPatFrag, nullptr);
    sCompileShader(fs);

    // Link program.
    mTestPatternProg = sCreateProgram();
    sAttachShader(mTestPatternProg, vs);
    sAttachShader(mTestPatternProg, fs);
    sLinkProgram(mTestPatternProg);
    if (sDeleteShader) {
        sDeleteShader(vs);
        sDeleteShader(fs);
    }

    // Fullscreen quad (two triangles covering clip space).
    static const float kQuad[] = {
        -1.f, -1.f,   1.f, -1.f,   1.f,  1.f,
        -1.f, -1.f,   1.f,  1.f,  -1.f,  1.f
    };

    sGenVertexArrays(1, &mTestPatternVAO);
    sBindVertexArray(mTestPatternVAO);
    sGenBuffers(1, &mTestPatternVBO);
    sBindBuffer(0x8892 /*GL_ARRAY_BUFFER*/, mTestPatternVBO);
    sBufferData(0x8892, static_cast<ptrdiff_t>(sizeof(kQuad)), kQuad, 0x88B8 /*GL_STATIC_DRAW*/);
    sEnableVAA(0);
    sVertexAttribPtr(0, 2, 0x1406 /*GL_FLOAT*/, GL_FALSE, 2 * sizeof(float), nullptr);
    sBindVertexArray(0);
}

void OutputManager::renderTestPattern(const OutputSlot& slot) {
    if (mTestPatternProg == 0) {
        initTestPatternGL();
        if (mTestPatternProg == 0) return;
    }
    ensureGL3Funcs();

    // Bind default framebuffer of the current output window.
    if (sBindFBO) sBindFBO(0x8D40 /*GL_FRAMEBUFFER*/, 0);
    const SDL_Rect window = windowRect(slot);
    glViewport(0, 0, window.w, window.h);
    glClearColor(0.f, 0.f, 0.f, 1.f);
    glClear(GL_COLOR_BUFFER_BIT);

    sUseProgram(mTestPatternProg);

    // Uniforms.
    int locRes = sGetUniformLoc(mTestPatternProg, "u_resolution");
    if (locRes >= 0 && sUniform2f)
        sUniform2f(locRes, static_cast<float>(window.w), static_cast<float>(window.h));

    int locClicks = sGetUniformLoc(mTestPatternProg, "u_clicks");
    if (locClicks >= 0 && sUniform2fv) {
        // Pass all 4 pairs (unused ones are zero, ignored by shader).
        sUniform2fv(locClicks, 4, slot.testPattern.clickedPoints);
    }

    int locNum = sGetUniformLoc(mTestPatternProg, "u_numClicked");
    if (locNum >= 0 && sUniform1i)
        sUniform1i(locNum, slot.testPattern.numClicked);

    sBindVertexArray(mTestPatternVAO);
    glDrawArrays(GL_TRIANGLES, 0, 6);
}

} // namespace bbfx
