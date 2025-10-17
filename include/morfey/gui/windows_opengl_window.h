#pragma once

#ifdef _WIN32
#include <windows.h>
// NOTE: Do NOT include <gl/GL.h> here! GLAD must be the only OpenGL header include.
// WGL types are defined in <windows.h>
#include <string>
#include <functional>

namespace morfey {
namespace gui {

/**
 * @brief Native Windows OpenGL window for VST3 plugins
 * 
 * Creates a child window with OpenGL context properly integrated
 * into DAW's window hierarchy. Replaces GLFW for correct VST3 architecture.
 */
class WindowsOpenGLWindow {
public:
    WindowsOpenGLWindow();
    ~WindowsOpenGLWindow();

    // Prevent copying
    WindowsOpenGLWindow(const WindowsOpenGLWindow&) = delete;
    WindowsOpenGLWindow& operator=(const WindowsOpenGLWindow&) = delete;

    /**
     * @brief Create window as child of parent HWND
     * @param parent Parent window handle (from DAW)
     * @param width Window width in pixels
     * @param height Window height in pixels
     * @return true if successful
     */
    bool create(HWND parent, int width, int height);
    
    /**
     * @brief Destroy window and OpenGL context
     */
    void destroy();

    /**
     * @brief Make OpenGL context current for this thread
     * @return true if successful
     */
    bool makeContextCurrent();
    
    /**
     * @brief Swap front and back buffers
     */
    void swapBuffers();

    // Callback types
    using MouseButtonCallback = std::function<void(int button, bool pressed, int x, int y)>;
    using MouseMoveCallback = std::function<void(int x, int y)>;
    using MouseWheelCallback = std::function<void(float delta)>;
    using KeyCallback = std::function<void(int key, bool pressed)>;

    // Set callbacks
    void setMouseButtonCallback(MouseButtonCallback cb) { mouseButtonCallback_ = cb; }
    void setMouseMoveCallback(MouseMoveCallback cb) { mouseMoveCallback_ = cb; }
    void setMouseWheelCallback(MouseWheelCallback cb) { mouseWheelCallback_ = cb; }
    void setKeyCallback(KeyCallback cb) { keyCallback_ = cb; }

    // Getters
    HWND getHWND() const { return hwnd_; }
    int getWidth() const { return width_; }
    int getHeight() const { return height_; }
    bool isValid() const { return hwnd_ != nullptr && hglrc_ != nullptr; }

private:
    static LRESULT CALLBACK WindowProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam);
    bool initOpenGL();

    HWND hwnd_;
    HDC hdc_;
    HGLRC hglrc_;
    int width_;
    int height_;

    MouseButtonCallback mouseButtonCallback_;
    MouseMoveCallback mouseMoveCallback_;
    MouseWheelCallback mouseWheelCallback_;
    KeyCallback keyCallback_;

    static const char* CLASS_NAME;
};

} // namespace gui
} // namespace morfey

#endif // _WIN32
