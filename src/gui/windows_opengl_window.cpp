#ifdef _WIN32
#include "morfey/gui/windows_opengl_window.h"
#include "morfey/utils/logger.h"
#include <glad/gl.h>  // GLAD must be included before any OpenGL headers
#include <imgui.h>
#include <backends/imgui_impl_win32.h>

// Forward declare ImGui Win32 message handler
extern IMGUI_IMPL_API LRESULT ImGui_ImplWin32_WndProcHandler(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam);

// WGL_ARB_create_context extension for OpenGL 3.3 Core
#define WGL_CONTEXT_MAJOR_VERSION_ARB 0x2091
#define WGL_CONTEXT_MINOR_VERSION_ARB 0x2092
#define WGL_CONTEXT_PROFILE_MASK_ARB  0x9126
#define WGL_CONTEXT_CORE_PROFILE_BIT_ARB 0x00000001

// Function pointer for wglCreateContextAttribsARB
typedef HGLRC (WINAPI * PFNWGLCREATECONTEXTATTRIBSARBPROC)(HDC, HGLRC, const int*);

namespace morfey {
namespace gui {

const char* WindowsOpenGLWindow::CLASS_NAME = "MorfeyOpenGLWindow";

WindowsOpenGLWindow::WindowsOpenGLWindow()
    : hwnd_(nullptr)
    , hdc_(nullptr)
    , hglrc_(nullptr)
    , width_(0)
    , height_(0)
{
}

WindowsOpenGLWindow::~WindowsOpenGLWindow() {
    destroy();
}

bool WindowsOpenGLWindow::create(HWND parent, int width, int height) {
    if (!parent) {
        MORFEY_LOG_ERROR("WindowsOpenGLWindow::create() - Parent HWND is null!");
        return false;
    }

    width_ = width;
    height_ = height;

    MORFEY_LOG_INFO("WindowsOpenGLWindow::create() - Creating {}x{} window with parent HWND: {}", 
                    width, height, (void*)parent);

    // Register window class (OK if already registered)
    WNDCLASSEXA wc = {};
    wc.cbSize = sizeof(WNDCLASSEXA);
    wc.style = CS_OWNDC | CS_HREDRAW | CS_VREDRAW;
    wc.lpfnWndProc = WindowProc;
    wc.hInstance = GetModuleHandle(nullptr);
    wc.lpszClassName = CLASS_NAME;
    wc.hCursor = LoadCursor(nullptr, IDC_ARROW);

    RegisterClassExA(&wc); // OK if already registered

    // Create child window directly (no SetParent hack!)
    // Create WITH WS_VISIBLE to avoid flicker - window will paint only when ready
    hwnd_ = CreateWindowExA(
        0,                          // No extended styles (WS_EX_COMPOSITED conflicts with OpenGL!)
        CLASS_NAME,                 // Our registered class
        "Morfey",                   // Window title (not visible for child)
        WS_CHILD | WS_VISIBLE,      // Child window, visible immediately
        0, 0, width, height,        // Position and size
        parent,                     // Parent window (DAW's HWND)
        nullptr,                    // No menu
        GetModuleHandle(nullptr),   // Instance
        this                        // Pass 'this' for WM_CREATE
    );

    if (!hwnd_) {
        DWORD error = GetLastError();
        MORFEY_LOG_ERROR("WindowsOpenGLWindow::create() - CreateWindowExA failed! Error: {}", error);
        return false;
    }

    MORFEY_LOG_INFO("WindowsOpenGLWindow::create() - Child window created: HWND {}", (void*)hwnd_);

    // Get device context
    hdc_ = GetDC(hwnd_);
    if (!hdc_) {
        DWORD error = GetLastError();
        MORFEY_LOG_ERROR("WindowsOpenGLWindow::create() - GetDC failed! Error: {}", error);
        destroy();
        return false;
    }

    MORFEY_LOG_INFO("WindowsOpenGLWindow::create() - HDC obtained: {}", (void*)hdc_);

    // Initialize OpenGL
    if (!initOpenGL()) {
        MORFEY_LOG_ERROR("WindowsOpenGLWindow::create() - initOpenGL() failed!");
        destroy();
        return false;
    }

    // Don't show yet - wait until after ImGui is initialized
    MORFEY_LOG_INFO("WindowsOpenGLWindow::create() - Window created successfully (not shown yet)");
    return true;
}

void WindowsOpenGLWindow::destroy() {
    MORFEY_LOG_INFO("WindowsOpenGLWindow::destroy() - START (HWND: {}, HDC: {}, HGLRC: {})", 
                    (void*)hwnd_, (void*)hdc_, (void*)hglrc_);
    
    // Clean up OpenGL context
    if (hglrc_) {
        // DON'T call wglMakeCurrent(NULL, NULL) - it clears context for ENTIRE THREAD!
        // Other plugin instances in same thread will crash when they try to render.
        // wglDeleteContext() is safe to call on non-current context.
        
        MORFEY_LOG_INFO("destroy() - Calling wglDeleteContext({}))", (void*)hglrc_);
        if (!wglDeleteContext(hglrc_)) {
            DWORD error = GetLastError();
            MORFEY_LOG_ERROR("destroy() - wglDeleteContext FAILED! Error: {}", error);
        } else {
            MORFEY_LOG_INFO("destroy() - wglDeleteContext success");
        }
        hglrc_ = nullptr;
    }

    // Release device context
    if (hdc_) {
        MORFEY_LOG_INFO("destroy() - Calling ReleaseDC({}, {})", (void*)hwnd_, (void*)hdc_);
        int result = ReleaseDC(hwnd_, hdc_);
        if (result == 0) {
            DWORD error = GetLastError();
            MORFEY_LOG_ERROR("destroy() - ReleaseDC FAILED! Error: {}", error);
        } else {
            MORFEY_LOG_INFO("destroy() - ReleaseDC success");
        }
        hdc_ = nullptr;
    }

    // Destroy window
    if (hwnd_) {
        MORFEY_LOG_INFO("destroy() - Calling DestroyWindow({})", (void*)hwnd_);
        if (!DestroyWindow(hwnd_)) {
            DWORD error = GetLastError();
            MORFEY_LOG_ERROR("destroy() - DestroyWindow FAILED! Error: {}", error);
        } else {
            MORFEY_LOG_INFO("destroy() - DestroyWindow success");
        }
        hwnd_ = nullptr;
    }
    
    MORFEY_LOG_INFO("WindowsOpenGLWindow::destroy() - COMPLETE");
}

bool WindowsOpenGLWindow::initOpenGL() {
    MORFEY_LOG_INFO("WindowsOpenGLWindow::initOpenGL() - Starting OpenGL 3.3 Core context creation");

    // Set up pixel format descriptor
    PIXELFORMATDESCRIPTOR pfd = {};
    pfd.nSize = sizeof(PIXELFORMATDESCRIPTOR);
    pfd.nVersion = 1;
    pfd.dwFlags = PFD_DRAW_TO_WINDOW | PFD_SUPPORT_OPENGL | PFD_DOUBLEBUFFER;
    pfd.iPixelType = PFD_TYPE_RGBA;
    pfd.cColorBits = 32;        // 32-bit color
    pfd.cDepthBits = 24;        // 24-bit depth buffer
    pfd.cStencilBits = 8;       // 8-bit stencil buffer
    pfd.iLayerType = PFD_MAIN_PLANE;

    // Choose pixel format
    int pixelFormat = ChoosePixelFormat(hdc_, &pfd);
    if (!pixelFormat) {
        DWORD error = GetLastError();
        MORFEY_LOG_ERROR("WindowsOpenGLWindow::initOpenGL() - ChoosePixelFormat failed! Error: {}", error);
        return false;
    }

    MORFEY_LOG_INFO("WindowsOpenGLWindow::initOpenGL() - Pixel format chosen: {}", pixelFormat);

    // Set pixel format
    if (!SetPixelFormat(hdc_, pixelFormat, &pfd)) {
        DWORD error = GetLastError();
        MORFEY_LOG_ERROR("WindowsOpenGLWindow::initOpenGL() - SetPixelFormat failed! Error: {}", error);
        return false;
    }

    MORFEY_LOG_INFO("WindowsOpenGLWindow::initOpenGL() - Pixel format set successfully");

    // Step 1: Create temporary legacy context to load WGL extensions
    MORFEY_LOG_INFO("WindowsOpenGLWindow::initOpenGL() - Creating temporary legacy context");
    HGLRC tempContext = wglCreateContext(hdc_);
    if (!tempContext) {
        DWORD error = GetLastError();
        MORFEY_LOG_ERROR("WindowsOpenGLWindow::initOpenGL() - wglCreateContext (temp) failed! Error: {}", error);
        return false;
    }

    if (!wglMakeCurrent(hdc_, tempContext)) {
        DWORD error = GetLastError();
        MORFEY_LOG_ERROR("WindowsOpenGLWindow::initOpenGL() - wglMakeCurrent (temp) failed! Error: {}", error);
        wglDeleteContext(tempContext);
        return false;
    }

    MORFEY_LOG_INFO("WindowsOpenGLWindow::initOpenGL() - Temporary context active");

    // Step 2: Load wglCreateContextAttribsARB extension
    MORFEY_LOG_INFO("WindowsOpenGLWindow::initOpenGL() - Loading wglCreateContextAttribsARB extension");
    PFNWGLCREATECONTEXTATTRIBSARBPROC wglCreateContextAttribsARB = 
        (PFNWGLCREATECONTEXTATTRIBSARBPROC)wglGetProcAddress("wglCreateContextAttribsARB");
    
    if (!wglCreateContextAttribsARB) {
        MORFEY_LOG_ERROR("WindowsOpenGLWindow::initOpenGL() - wglCreateContextAttribsARB not available!");
        wglMakeCurrent(nullptr, nullptr);
        wglDeleteContext(tempContext);
        return false;
    }

    MORFEY_LOG_INFO("WindowsOpenGLWindow::initOpenGL() - wglCreateContextAttribsARB loaded");

    // Step 3: Define attributes for OpenGL 3.3 Core profile
    int attribs[] = {
        WGL_CONTEXT_MAJOR_VERSION_ARB, 3,
        WGL_CONTEXT_MINOR_VERSION_ARB, 3,
        WGL_CONTEXT_PROFILE_MASK_ARB, WGL_CONTEXT_CORE_PROFILE_BIT_ARB,
        0  // Terminator
    };

    // Step 4: Create OpenGL 3.3 Core context
    MORFEY_LOG_INFO("WindowsOpenGLWindow::initOpenGL() - Creating OpenGL 3.3 Core context");
    hglrc_ = wglCreateContextAttribsARB(hdc_, 0, attribs);
    if (!hglrc_) {
        DWORD error = GetLastError();
        MORFEY_LOG_ERROR("WindowsOpenGLWindow::initOpenGL() - wglCreateContextAttribsARB failed! Error: {}", error);
        wglMakeCurrent(nullptr, nullptr);
        wglDeleteContext(tempContext);
        return false;
    }

    MORFEY_LOG_INFO("WindowsOpenGLWindow::initOpenGL() - Core context created: {}", (void*)hglrc_);

    // Step 5: Delete temporary context and activate the Core context
    MORFEY_LOG_INFO("WindowsOpenGLWindow::initOpenGL() - Deleting temp context and activating Core context");
    wglMakeCurrent(nullptr, nullptr);
    wglDeleteContext(tempContext);
    
    if (!wglMakeCurrent(hdc_, hglrc_)) {
        DWORD error = GetLastError();
        MORFEY_LOG_ERROR("WindowsOpenGLWindow::initOpenGL() - wglMakeCurrent (Core) failed! Error: {}", error);
        return false;
    }

    MORFEY_LOG_INFO("WindowsOpenGLWindow::initOpenGL() - OpenGL 3.3 Core context ready!");
    return true;
}

bool WindowsOpenGLWindow::makeContextCurrent() {
    if (!hdc_ || !hglrc_) {
        MORFEY_LOG_ERROR("WindowsOpenGLWindow::makeContextCurrent() - HDC or HGLRC is null! (HDC: {}, HGLRC: {})", 
                         (void*)hdc_, (void*)hglrc_);
        return false;
    }
    
    // Don't log every call - only failures (this is called 200 times/sec per instance!)
    BOOL result = wglMakeCurrent(hdc_, hglrc_);
    if (result != TRUE) {
        DWORD error = GetLastError();
        MORFEY_LOG_ERROR("WindowsOpenGLWindow::makeContextCurrent() - wglMakeCurrent FAILED! Error: {} (Thread ID: {})", 
                         error, GetCurrentThreadId());
        return false;
    }
    
    return true;
}

void WindowsOpenGLWindow::swapBuffers() {
    if (hdc_) {
        SwapBuffers(hdc_);
    }
}

LRESULT CALLBACK WindowsOpenGLWindow::WindowProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    // Let ImGui handle the message first (only if ImGui context exists)
    if (ImGui::GetCurrentContext() != nullptr) {
        if (ImGui_ImplWin32_WndProcHandler(hwnd, msg, wParam, lParam)) {
            return true;
        }
    }

    WindowsOpenGLWindow* window = nullptr;

    if (msg == WM_CREATE) {
        // Store 'this' pointer for future messages
        CREATESTRUCT* cs = reinterpret_cast<CREATESTRUCT*>(lParam);
        window = reinterpret_cast<WindowsOpenGLWindow*>(cs->lpCreateParams);
        SetWindowLongPtr(hwnd, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(window));
    } else {
        // Retrieve 'this' pointer
        window = reinterpret_cast<WindowsOpenGLWindow*>(GetWindowLongPtr(hwnd, GWLP_USERDATA));
    }

    if (!window) {
        return DefWindowProc(hwnd, msg, wParam, lParam);
    }

    switch (msg) {
        case WM_LBUTTONDOWN:
        case WM_LBUTTONUP:
        case WM_RBUTTONDOWN:
        case WM_RBUTTONUP: {
            if (window->mouseButtonCallback_) {
                int button = (msg == WM_LBUTTONDOWN || msg == WM_LBUTTONUP) ? 0 : 1;
                bool pressed = (msg == WM_LBUTTONDOWN || msg == WM_RBUTTONDOWN);
                int x = LOWORD(lParam);
                int y = HIWORD(lParam);
                window->mouseButtonCallback_(button, pressed, x, y);
            }
            return 0;
        }

        case WM_MOUSEMOVE: {
            if (window->mouseMoveCallback_) {
                int x = LOWORD(lParam);
                int y = HIWORD(lParam);
                window->mouseMoveCallback_(x, y);
            }
            return 0;
        }

        case WM_MOUSEWHEEL: {
            if (window->mouseWheelCallback_) {
                float delta = GET_WHEEL_DELTA_WPARAM(wParam) / (float)WHEEL_DELTA;
                window->mouseWheelCallback_(delta);
            }
            return 0;
        }

        case WM_KEYDOWN:
        case WM_KEYUP: {
            if (window->keyCallback_) {
                int key = (int)wParam;
                bool pressed = (msg == WM_KEYDOWN);
                window->keyCallback_(key, pressed);
            }
            return 0;
        }

        case WM_PAINT: {
            ValidateRect(hwnd, nullptr);
            return 0;
        }

        case WM_ERASEBKGND:
            return 1; // Prevent flicker

        default:
            return DefWindowProc(hwnd, msg, wParam, lParam);
    }
}

} // namespace gui
} // namespace morfey

#endif // _WIN32
