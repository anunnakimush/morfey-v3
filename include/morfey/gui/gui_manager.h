#pragma once

#include <glm/glm.hpp>
#include <chrono>

#ifdef _WIN32
#include "morfey/gui/windows_opengl_window.h"
#endif

namespace morfey {
namespace gui {

class SphereRenderer;
class LayerManager;

/**
 * @brief Manages the GLFW/OpenGL GUI for VST3 plugin
 * 
 * Encapsulates all GUI logic including GLFW window creation,
 * OpenGL context, and rendering.
 */
class GUIManager {
public:
    GUIManager();
    ~GUIManager();

    /**
     * @brief Initialize GUI with parent window
     * @param parentWindow Native window handle (HWND on Windows)
     * @param width Window width in pixels
     * @param height Window height in pixels
     * @return true if initialization succeeded
     */
    bool initialize(void* parentWindow, int width, int height);

    /**
     * @brief Render one frame
     * Should be called from a timer/thread
     */
    void render();

    /**
     * @brief Shutdown and cleanup all resources
     */
    void shutdown();

    /**
     * @brief Check if GUI is initialized
     */
    bool isInitialized() const { return initialized_; }

#ifdef _WIN32
    /**
     * @brief Get native window handle (HWND)
     * @return Window handle or nullptr if not initialized
     */
    void* getWindowHandle() const;
#endif

    /**
     * @brief Handle mouse wheel (zoom)
     */
    void handleWheel(float distance);

    /**
     * @brief Handle key press (e.g., wireframe toggle)
     */
    void handleKeyDown(int key);

    /**
     * @brief Start mouse drag for rotation
     */
    void startDrag(double x, double y);

    /**
     * @brief Stop mouse drag
     */
    void stopDrag();

    /**
     * @brief Update rotation during drag
     */
    void updateDrag(double x, double y);

    /**
     * @brief Save GUI state (zoom, position, rotation, wireframe)
     * Call before shutdown() to preserve state when window closes
     */
    void saveState(float& outZoom, float& outPosX, float& outPosY, 
                   float& outRotX, float& outRotY, float& outRotZ,
                   bool& outWireframe);

    /**
     * @brief Restore GUI state after initialization
     * Call after initialize() to restore previous state
     */
    void restoreState(float zoom, float posX, float posY, 
                      float rotX, float rotY, float rotZ,
                      bool wireframe);

private:
    /**
     * @brief Render ImGui debug overlay
     */
    void renderDebugUI();
    
#ifdef _WIN32
    WindowsOpenGLWindow* window_ = nullptr;
#endif
    bool initialized_ = false;
    int width_ = 0;
    int height_ = 0;

    // Rendering components
    SphereRenderer* sphereRenderer_ = nullptr;
    LayerManager* layerManager_ = nullptr;

    // ImGui context (for multi-instance support)
    void* imguiContext_ = nullptr;

    // Camera matrices
    glm::mat4 projection_;
    glm::mat4 view_;
    glm::mat4 rotation_;

    // Mouse state for drag rotation
    glm::vec2 lastMousePos_;
    bool isDragging_ = false;

    // State
    bool wireframeMode_ = false;
    
    // Re-entrancy protection for render() calls
    bool isRendering_ = false;
    
    // FPS monitoring
    std::chrono::steady_clock::time_point lastFrameTime_{};
    int frameCount_ = 0;
    double fpsTimer_ = 0.0;
};

} // namespace gui
} // namespace morfey
