#include "morfey/gui/gui_manager.h"
#include "morfey/gui/sphere_renderer.h"
#include "morfey/gui/layer_manager.h"
#include "morfey/utils/logger.h"

#include <glad/gl.h>
#include <glm/gtc/matrix_transform.hpp>

#define GLM_ENABLE_EXPERIMENTAL
#include <glm/gtx/euler_angles.hpp>

#include <imgui.h>
#include <backends/imgui_impl_opengl3.h>

#ifdef _WIN32
#include "morfey/gui/windows_opengl_window.h"
#include <backends/imgui_impl_win32.h>
#include <windows.h>
#endif

#include <iostream>
#include <filesystem>
#include <mutex>  // ← FIX #1: Thread-safe OpenGL context switching

namespace morfey {
namespace gui {

// Forward declare ImGui Win32 message handler
extern IMGUI_IMPL_API LRESULT ImGui_ImplWin32_WndProcHandler(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam);

// Helper function to get shader path for VST3 plugin
static std::string getShaderPath() {
#ifdef _WIN32
    // Try to get module (DLL) path
    char modulePath[MAX_PATH];
    HMODULE hModule = NULL;
    
    // Get handle to current DLL
    GetModuleHandleExA(
        GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,
        (LPCSTR)&getShaderPath,
        &hModule
    );
    
    if (hModule && GetModuleFileNameA(hModule, modulePath, MAX_PATH)) {
        // modulePath = C:\...\morfey_v3.vst3\Contents\x86_64-win\morfey_v3.vst3
        // Need: C:\...\morfey_v3.vst3\Contents\Resources\shaders
        std::filesystem::path dllPath(modulePath);
        std::filesystem::path resourcePath = dllPath.parent_path().parent_path() / "Resources" / "shaders";
        
        if (std::filesystem::exists(resourcePath)) {
            std::cout << "Found shaders at: " << resourcePath.string() << std::endl;
            return resourcePath.string();
        }
    }
#endif
    
    // Fallback to relative path (for standalone or development)
    std::cout << "Using fallback shader path: resources/shaders" << std::endl;
    return "resources/shaders";
}

namespace {
// GLAD loader wrapper for WGL
void* glad_wgl_get_proc_address(const char* name) {
    void* proc = (void*)wglGetProcAddress(name);
    if (!proc) {
        // Fallback to GetProcAddress for core OpenGL 1.1 functions
        static HMODULE opengl32 = LoadLibraryA("opengl32.dll");
        if (opengl32) {
            proc = (void*)GetProcAddress(opengl32, name);
        }
    }
    return proc;
}

// FIX #1: Global mutex to serialize OpenGL context switching across ALL instances
// Prevents race condition when multiple plugin instances try to render simultaneously
// Each instance calls render() at ~200 FPS, so without synchronization we get:
//   Instance A: wglMakeCurrent(hdc_A, hglrc_A) → context = A
//   Instance B: wglMakeCurrent(hdc_B, hglrc_B) → context = B (A loses context!)
//   Instance A: glClear() → renders to B's framebuffer! (CORRUPTION)
// This mutex ensures only ONE instance owns the OpenGL context at any moment.
std::mutex g_opengl_context_mutex;

} // anonymous namespace

GUIManager::GUIManager() 
    : rotation_(1.0f) // Identity matrix
{
}

GUIManager::~GUIManager() {
    MORFEY_LOG_INFO("~GUIManager() - Destructor START");
    shutdown();
    MORFEY_LOG_INFO("~GUIManager() - Destructor COMPLETE");
}

bool GUIManager::initialize(void* parentWindow, int width, int height) {
    MORFEY_LOG_INFO("====================================");
    MORFEY_LOG_INFO("GUIManager::initialize() - START (Thread ID: {})", GetCurrentThreadId());
    MORFEY_LOG_INFO("Parent window: {}, Size: {}x{}", parentWindow, width, height);
    
    if (initialized_) {
        MORFEY_LOG_WARN("GUIManager::initialize() - Already initialized!");
        return false;
    }

    width_ = width;
    height_ = height;

#ifdef _WIN32
    // Create Windows OpenGL window
    MORFEY_LOG_INFO("GUIManager::initialize() - Creating WindowsOpenGLWindow");
    window_ = new WindowsOpenGLWindow();
    if (!window_->create((HWND)parentWindow, width, height)) {
        MORFEY_LOG_ERROR("GUIManager::initialize() - Failed to create Windows OpenGL window!");
        delete window_;
        window_ = nullptr;
        return false;
    }

    // Make OpenGL context current
    MORFEY_LOG_INFO("GUIManager::initialize() - Making OpenGL context current");
    if (!window_->makeContextCurrent()) {
        MORFEY_LOG_ERROR("GUIManager::initialize() - Failed to make OpenGL context current!");
        delete window_;
        window_ = nullptr;
        return false;
    }

    MORFEY_LOG_INFO("GUIManager::initialize() - OpenGL context is current (Thread ID: {})", GetCurrentThreadId());

    // Initialize GLAD with WGL loader wrapper
    MORFEY_LOG_INFO("GUIManager::initialize() - Loading GLAD with custom WGL loader");
    int version = gladLoadGL((GLADloadfunc)glad_wgl_get_proc_address);
    if (version == 0) {
        MORFEY_LOG_ERROR("GUIManager::initialize() - GLAD failed to load (version = 0)!");
        delete window_;
        window_ = nullptr;
        return false;
    }

    MORFEY_LOG_INFO("GUIManager::initialize() - GLAD loaded successfully, version = {}.{}", 
                    GLAD_VERSION_MAJOR(version), GLAD_VERSION_MINOR(version));

    // Check OpenGL version
    MORFEY_LOG_INFO("GUIManager::initialize() - Getting OpenGL version info");
    const GLubyte* versionStr = glGetString(GL_VERSION);
    const GLubyte* renderer = glGetString(GL_RENDERER);
    if (!versionStr || !renderer) {
        MORFEY_LOG_ERROR("GUIManager::initialize() - glGetString returned null pointers!");
        delete window_;
        window_ = nullptr;
        return false;
    }

    MORFEY_LOG_INFO("GUIManager::initialize() - OpenGL {}", (const char*)versionStr);
    MORFEY_LOG_INFO("GUIManager::initialize() - Renderer: {}", (const char*)renderer);

    // Setup callbacks
    window_->setMouseWheelCallback([this](float delta) {
        handleWheel(delta);
    });

    window_->setMouseButtonCallback([this](int button, bool pressed, int x, int y) {
        if (button == 0) { // Left button
            if (pressed) {
                startDrag(x, y);
            } else {
                stopDrag();
            }
        }
    });

    window_->setMouseMoveCallback([this](int x, int y) {
        updateDrag(x, y);
    });

    window_->setKeyCallback([this](int key, bool pressed) {
        if (pressed && key == 'W') { // W key for wireframe
            handleKeyDown(87);
        }
    });

#else
    #error "Only Windows is supported"
#endif

    // Setup OpenGL
    glEnable(GL_MULTISAMPLE);
    glEnable(GL_DEPTH_TEST);
    glViewport(0, 0, width, height);
    glClearColor(0.1f, 0.1f, 0.12f, 1.0f); // Dark background

    // Initialize sphere renderer with dynamic shader path
    sphereRenderer_ = new SphereRenderer();
    std::string shaderPath = getShaderPath();
    sphereRenderer_->initialize(shaderPath.c_str());
    
    std::cout << "GUIManager: SphereRenderer initialized with shaders from: " 
              << shaderPath << std::endl;

    // Initialize layer manager
    layerManager_ = new LayerManager();

    // Setup projection matrix
    projection_ = glm::perspective(
        glm::radians(45.0f),
        static_cast<float>(width) / static_cast<float>(height),
        0.1f,
        100.0f
    );

    // Setup view matrix (camera at 0,0,3 looking at origin)
    view_ = glm::lookAt(
        glm::vec3(0, 0, 3),
        glm::vec3(0, 0, 0),
        glm::vec3(0, 1, 0)
    );

    // Initialize ImGui
    IMGUI_CHECKVERSION();
    imguiContext_ = ImGui::CreateContext();
    ImGui::SetCurrentContext((ImGuiContext*)imguiContext_);
    
    ImGuiIO& io = ImGui::GetIO();
    io.ConfigFlags |= ImGuiConfigFlags_NavEnableKeyboard; // Keyboard navigation
    
    // Setup ImGui style (dark theme for professional look)
    ImGui::StyleColorsDark();
    
    // Initialize ImGui backends (Windows native)
#ifdef _WIN32
    MORFEY_LOG_INFO("GUIManager::initialize() - Initializing ImGui Win32 backend");
    ImGui_ImplWin32_Init(window_->getHWND());
#endif
    MORFEY_LOG_INFO("GUIManager::initialize() - Initializing ImGui OpenGL3 backend");
    ImGui_ImplOpenGL3_Init("#version 330");
    
    MORFEY_LOG_INFO("GUIManager::initialize() - ImGui initialized with dedicated context");

    initialized_ = true;
    MORFEY_LOG_INFO("GUIManager::initialize() - SUCCESS!");
    MORFEY_LOG_INFO("====================================");
    return true;
}

void GUIManager::render() {
    if (!initialized_ || !window_ || !sphereRenderer_) {
        return;
    }
    
    // FIX #1: Acquire global OpenGL context lock FIRST
    // This serializes render() calls across ALL plugin instances, preventing:
    //   - OpenGL context switching race conditions
    //   - Rendering to wrong framebuffer
    //   - "Sphere disappeared" bug (instance renders to another's context)
    //   - GPU state corruption
    // CRITICAL: Lock BEFORE isRendering_ check, because isRendering_ only protects
    // against re-entrancy within ONE instance, not between multiple instances!
    std::lock_guard<std::mutex> contextLock(g_opengl_context_mutex);
    
    // Prevent re-entrant calls (Windows message loop can cause nested render)
    if (isRendering_) {
        return;
    }
    isRendering_ = true;

    try {
        // Set ImGui context for this instance (CRITICAL for multi-instance!)
        if (imguiContext_) {
            ImGui::SetCurrentContext((ImGuiContext*)imguiContext_);
        }

        // Make OpenGL context current
        if (!window_->makeContextCurrent()) {
            MORFEY_LOG_ERROR("GUIManager::render() - Failed to make OpenGL context current! (Thread ID: {})", 
                           GetCurrentThreadId());
            isRendering_ = false;
            return;
        }

        // Start ImGui frame
        ImGui_ImplOpenGL3_NewFrame();
#ifdef _WIN32
        ImGui_ImplWin32_NewFrame();
#endif
        ImGui::NewFrame();

        // Clear buffers
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

        // Apply wireframe mode if enabled
        if (wireframeMode_) {
            glPolygonMode(GL_FRONT_AND_BACK, GL_LINE);
        }

        // Calculate view-projection matrix
        glm::mat4 viewProjection = projection_ * view_;

        // Apply zoom by scaling the model matrix
        float zoom = layerManager_ ? layerManager_->getZoom() : 1.0f;
        glm::mat4 model = glm::scale(rotation_, glm::vec3(zoom));

        // Render sphere with rotation and zoom
        sphereRenderer_->render(viewProjection, model);

        // Restore fill mode
        if (wireframeMode_) {
            glPolygonMode(GL_FRONT_AND_BACK, GL_FILL);
        }

        // Render ImGui debug overlay
        renderDebugUI();

        // Render ImGui
        ImGui::Render();
        ImGui_ImplOpenGL3_RenderDrawData(ImGui::GetDrawData());

        // Swap buffers
        window_->swapBuffers();
    }
    catch (...) {
        // Prevent crashes from propagating, but ensure we release the lock
        std::cerr << "Exception in render()!" << std::endl;
    }
    
    // Release re-entrancy lock (always executed)
    isRendering_ = false;
}

void GUIManager::shutdown() {
    MORFEY_LOG_INFO("GUIManager::shutdown() - START (Thread ID: {})", GetCurrentThreadId());
    
    // CRITICAL: Make context current BEFORE any OpenGL cleanup!
    // ImGui, SphereRenderer all need active context for cleanup
    if (window_) {
        MORFEY_LOG_INFO("GUIManager::shutdown() - Making context current for cleanup");
        if (!window_->makeContextCurrent()) {
            MORFEY_LOG_ERROR("GUIManager::shutdown() - Failed to make context current! OpenGL cleanup may fail!");
        } else {
            MORFEY_LOG_INFO("GUIManager::shutdown() - Context current for cleanup");
        }
    }
    
    // Cleanup ImGui
    if (initialized_ && imguiContext_) {
        MORFEY_LOG_INFO("GUIManager::shutdown() - Shutting down ImGui");
        ImGui::SetCurrentContext((ImGuiContext*)imguiContext_);
        ImGui_ImplOpenGL3_Shutdown();
#ifdef _WIN32
        ImGui_ImplWin32_Shutdown();
#endif
        ImGui::DestroyContext((ImGuiContext*)imguiContext_);
        imguiContext_ = nullptr;
        MORFEY_LOG_INFO("GUIManager::shutdown() - ImGui shut down");
    }

    if (sphereRenderer_) {
        MORFEY_LOG_INFO("GUIManager::shutdown() - Deleting SphereRenderer");
        sphereRenderer_->shutdown();
        MORFEY_LOG_INFO("GUIManager::shutdown() - SphereRenderer::shutdown() complete");
        delete sphereRenderer_;
        MORFEY_LOG_INFO("GUIManager::shutdown() - SphereRenderer deleted");
        sphereRenderer_ = nullptr;
    }

    if (layerManager_) {
        MORFEY_LOG_INFO("GUIManager::shutdown() - Deleting LayerManager");
        delete layerManager_;
        MORFEY_LOG_INFO("GUIManager::shutdown() - LayerManager deleted");
        layerManager_ = nullptr;
    }

    // Destroy Windows OpenGL window
    if (window_) {
        MORFEY_LOG_INFO("GUIManager::shutdown() - Destroying OpenGL window");
        window_->destroy();
        MORFEY_LOG_INFO("GUIManager::shutdown() - window_->destroy() complete");
        delete window_;
        MORFEY_LOG_INFO("GUIManager::shutdown() - Window deleted");
        window_ = nullptr;
        MORFEY_LOG_INFO("GUIManager::shutdown() - OpenGL window destroyed");
    }
    
    initialized_ = false;
    MORFEY_LOG_INFO("GUIManager::shutdown() - COMPLETE");
}

#ifdef _WIN32
void* GUIManager::getWindowHandle() const {
    return window_ ? window_->getHWND() : nullptr;
}
#endif

void GUIManager::handleWheel(float distance) {
    if (!layerManager_) return;

    float zoom = layerManager_->getZoom();
    zoom *= (1.0f + distance * 0.1f);
    layerManager_->setZoom(zoom);

    std::cout << "Zoom: " << zoom << std::endl;
}

void GUIManager::handleKeyDown(int key) {
    const float rotStep = 0.05f; // Rotation step in radians

    // Arrow keys for rotation (VK_* codes from VST3 onKeyDown)
    if (key == 37) { // VK_LEFT - rotate left (Y axis)
        glm::mat4 rotationDelta = glm::rotate(glm::mat4(1.0f), -rotStep, glm::vec3(0, 1, 0));
        rotation_ = rotationDelta * rotation_;
        std::cout << "Rotate LEFT" << std::endl;
    }
    else if (key == 39) { // VK_RIGHT - rotate right (Y axis)
        glm::mat4 rotationDelta = glm::rotate(glm::mat4(1.0f), rotStep, glm::vec3(0, 1, 0));
        rotation_ = rotationDelta * rotation_;
        std::cout << "Rotate RIGHT" << std::endl;
    }
    else if (key == 38) { // VK_UP - rotate up (X axis)
        glm::mat4 rotationDelta = glm::rotate(glm::mat4(1.0f), -rotStep, glm::vec3(1, 0, 0));
        rotation_ = rotationDelta * rotation_;
        std::cout << "Rotate UP" << std::endl;
    }
    else if (key == 40) { // VK_DOWN - rotate down (X axis)
        glm::mat4 rotationDelta = glm::rotate(glm::mat4(1.0f), rotStep, glm::vec3(1, 0, 0));
        rotation_ = rotationDelta * rotation_;
        std::cout << "Rotate DOWN" << std::endl;
    }
    // W key = 87 - wireframe toggle
    else if (key == 87 || key == 119) { // W or w
        wireframeMode_ = !wireframeMode_;
        std::cout << "Wireframe: " << (wireframeMode_ ? "ON" : "OFF") << std::endl;
    }
}

void GUIManager::startDrag(double x, double y) {
    isDragging_ = true;
    lastMousePos_ = glm::vec2(x, y);
    std::cout << "Mouse drag started" << std::endl;
}

void GUIManager::stopDrag() {
    isDragging_ = false;
    std::cout << "Mouse drag stopped" << std::endl;
}

void GUIManager::updateDrag(double x, double y) {
    if (!isDragging_) return;

    glm::vec2 currentPos(x, y);
    glm::vec2 delta = currentPos - lastMousePos_;
    lastMousePos_ = currentPos;

    // Rotation sensitivity (same as standalone)
    float rotX = delta.y * 0.01f;
    float rotY = delta.x * 0.01f;

    // Apply rotation delta
    glm::mat4 rotationDelta = glm::rotate(glm::mat4(1.0f), rotX, glm::vec3(1, 0, 0));
    rotationDelta = glm::rotate(rotationDelta, rotY, glm::vec3(0, 1, 0));

    rotation_ = rotationDelta * rotation_;
}

void GUIManager::renderDebugUI() {
    ImGuiIO& io = ImGui::GetIO();

    // Debug info window (top-right corner)
    ImGui::SetNextWindowPos(ImVec2(width_ - 280, 10), ImGuiCond_Always);
    ImGui::SetNextWindowSize(ImVec2(270, 0), ImGuiCond_Always);
    ImGui::Begin("MORFEY v3 - Debug", nullptr, 
                 ImGuiWindowFlags_NoResize | 
                 ImGuiWindowFlags_NoMove | 
                 ImGuiWindowFlags_NoCollapse);

    ImGui::Text("FPS: %.1f", io.Framerate);
    ImGui::Text("Frame Time: %.3f ms", 1000.0f / io.Framerate);
    ImGui::Separator();

    if (layerManager_) {
        ImGui::Text("Zoom: %.2f", layerManager_->getZoom());
        ImGui::Text("Layer: %s", layerManager_->getLayerName());
    }
    ImGui::Separator();

    ImGui::Text("Mouse: %s", isDragging_ ? "Dragging" : "Idle");
    ImGui::Text("Wireframe: %s", wireframeMode_ ? "ON" : "OFF");
    ImGui::Separator();

    ImGui::TextWrapped("Controls:");
    ImGui::BulletText("Drag: Rotate sphere");
    ImGui::BulletText("Wheel: Zoom");
    ImGui::BulletText("W: Wireframe toggle");

    ImGui::End();
}

void GUIManager::saveState(float& outZoom, float& outPosX, float& outPosY, 
                           float& outRotX, float& outRotY, float& outRotZ,
                           bool& outWireframe) {
    if (layerManager_) {
        outZoom = layerManager_->getZoom();
        auto pos = layerManager_->getPosition();
        outPosX = pos.x;
        outPosY = pos.y;
        
        // Extract Euler angles from rotation matrix
        // Using YXZ order (yaw-pitch-roll) which is common for 3D rotation
        glm::extractEulerAngleYXZ(rotation_, outRotY, outRotX, outRotZ);
        
        // Save wireframe mode
        outWireframe = wireframeMode_;
        
        MORFEY_LOG_INFO("GUIManager::saveState() - Saving state: zoom={:.2f}, pos=({:.2f}, {:.2f}), rot=({:.2f}, {:.2f}, {:.2f}), wireframe={}", 
                        outZoom, outPosX, outPosY, outRotX, outRotY, outRotZ, outWireframe);
    } else {
        MORFEY_LOG_WARN("GUIManager::saveState() - LayerManager is null, cannot save state");
    }
}

void GUIManager::restoreState(float zoom, float posX, float posY, 
                              float rotX, float rotY, float rotZ,
                              bool wireframe) {
    if (layerManager_) {
        layerManager_->setZoom(zoom);
        layerManager_->setPosition(glm::vec2(posX, posY));
        
        // Reconstruct rotation matrix from Euler angles
        // Using YXZ order (yaw-pitch-roll)
        rotation_ = glm::eulerAngleYXZ(rotY, rotX, rotZ);
        
        // Restore wireframe mode
        wireframeMode_ = wireframe;
        
        MORFEY_LOG_INFO("GUIManager::restoreState() - Restored state: zoom={:.2f}, pos=({:.2f}, {:.2f}), rot=({:.2f}, {:.2f}, {:.2f}), wireframe={}", 
                        zoom, posX, posY, rotX, rotY, rotZ, wireframe);
    } else {
        MORFEY_LOG_WARN("GUIManager::restoreState() - LayerManager is null, cannot restore state");
    }
}

} // namespace gui
} // namespace morfey
