// Morfey V3 - Standalone GUI Application
// GLFW + OpenGL 3.3 + ImGui

#include <glad/gl.h>
#include <GLFW/glfw3.h>
#include <imgui.h>
#include <backends/imgui_impl_glfw.h>
#include <backends/imgui_impl_opengl3.h>
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>

#include "morfey/gui/sphere_renderer.h"
#include "morfey/gui/layer_manager.h"

#include <iostream>
#include <cstdlib>
#include <chrono>

// Window dimensions
const int WINDOW_WIDTH = 1024;
const int WINDOW_HEIGHT = 768;
const char* WINDOW_TITLE = "Morfey V3 - GUI Foundation";

// Error callback for GLFW
void glfwErrorCallback(int error, const char* description) {
    std::cerr << "GLFW Error " << error << ": " << description << std::endl;
}

// Global state for mouse interaction
struct MouseState {
    glm::vec2 lastPos{0.0f, 0.0f};
    bool isDragging = false;
    glm::mat4 rotation{1.0f};
} gMouseState;

morfey::gui::LayerManager* gLayerManager = nullptr;
bool gWireframeMode = false;
auto gLastShaderCheck = std::chrono::steady_clock::now();

// Mouse button callback
void mouseButtonCallback(GLFWwindow* window, int button, int action, int mods) {
    if (button == GLFW_MOUSE_BUTTON_LEFT) {
        if (action == GLFW_PRESS) {
            gMouseState.isDragging = true;
            double x, y;
            glfwGetCursorPos(window, &x, &y);
            gMouseState.lastPos = glm::vec2(x, y);
        } else if (action == GLFW_RELEASE) {
            gMouseState.isDragging = false;
        }
    }
}

// Cursor position callback
void cursorPosCallback(GLFWwindow* window, double xpos, double ypos) {
    if (gMouseState.isDragging) {
        glm::vec2 currentPos(xpos, ypos);
        glm::vec2 delta = currentPos - gMouseState.lastPos;
        gMouseState.lastPos = currentPos;

        // Rotation sensitivity
        float rotX = delta.y * 0.01f;
        float rotY = delta.x * 0.01f;

        // Apply rotation
        glm::mat4 rotationDelta = glm::rotate(glm::mat4(1.0f), rotX, glm::vec3(1, 0, 0));
        rotationDelta = glm::rotate(rotationDelta, rotY, glm::vec3(0, 1, 0));

        gMouseState.rotation = rotationDelta * gMouseState.rotation;
    }
}

// Scroll callback for zoom
void scrollCallback(GLFWwindow* window, double xoffset, double yoffset) {
    if (gLayerManager) {
        float zoom = gLayerManager->getZoom();
        zoom *= (1.0f + static_cast<float>(yoffset) * 0.1f);
        gLayerManager->setZoom(zoom);
    }
}

// Keyboard callback for wireframe toggle
void keyCallback(GLFWwindow* window, int key, int scancode, int action, int mods) {
    if (action == GLFW_PRESS) {
        if (key == GLFW_KEY_W) {
            gWireframeMode = !gWireframeMode;
            std::cout << "Wireframe mode: " << (gWireframeMode ? "ON" : "OFF") << std::endl;
        }
    }
}

int main() {
    // Setup GLFW error callback
    glfwSetErrorCallback(glfwErrorCallback);

    // Initialize GLFW
    if (!glfwInit()) {
        std::cerr << "Failed to initialize GLFW" << std::endl;
        return EXIT_FAILURE;
    }

    // Configure GLFW for OpenGL 3.3 Core Profile
    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);
    glfwWindowHint(GLFW_SAMPLES, 4); // Enable MSAA 4x

    // Create window
    GLFWwindow* window = glfwCreateWindow(
        WINDOW_WIDTH, 
        WINDOW_HEIGHT, 
        WINDOW_TITLE, 
        nullptr, 
        nullptr
    );

    if (!window) {
        std::cerr << "Failed to create GLFW window" << std::endl;
        glfwTerminate();
        return EXIT_FAILURE;
    }

    // Make OpenGL context current
    glfwMakeContextCurrent(window);
    glfwSwapInterval(1); // Enable vsync

    // Initialize GLAD (must be after context creation!)
    int version = gladLoadGL(glfwGetProcAddress);
    if (version == 0) {
        std::cerr << "Failed to initialize GLAD" << std::endl;
        glfwDestroyWindow(window);
        glfwTerminate();
        return EXIT_FAILURE;
    }

    // Print OpenGL version
    std::cout << "OpenGL Version: " << glGetString(GL_VERSION) << std::endl;
    std::cout << "GLSL Version: " << glGetString(GL_SHADING_LANGUAGE_VERSION) << std::endl;

    // Enable MSAA
    glEnable(GL_MULTISAMPLE);

    // Setup ImGui context
    IMGUI_CHECKVERSION();
    ImGui::CreateContext();
    ImGuiIO& io = ImGui::GetIO(); (void)io;
    io.ConfigFlags |= ImGuiConfigFlags_NavEnableKeyboard;

    // Setup ImGui style
    ImGui::StyleColorsDark();

    // Setup Platform/Renderer backends
    ImGui_ImplGlfw_InitForOpenGL(window, true);
    ImGui_ImplOpenGL3_Init("#version 330");

    // Enable depth test for 3D rendering
    glEnable(GL_DEPTH_TEST);

    // Background color
    glClearColor(0.1f, 0.1f, 0.12f, 1.0f);

    // Initialize sphere renderer
    morfey::gui::SphereRenderer sphereRenderer;
    sphereRenderer.initialize("resources/shaders");

    // Initialize layer manager
    morfey::gui::LayerManager layerManager;
    gLayerManager = &layerManager;

    // Setup mouse callbacks
    glfwSetMouseButtonCallback(window, mouseButtonCallback);
    glfwSetCursorPosCallback(window, cursorPosCallback);
    glfwSetScrollCallback(window, scrollCallback);
    glfwSetKeyCallback(window, keyCallback);

    // Setup camera matrices
    glm::mat4 projection = glm::perspective(
        glm::radians(45.0f),
        static_cast<float>(WINDOW_WIDTH) / static_cast<float>(WINDOW_HEIGHT),
        0.1f,
        100.0f
    );

    glm::mat4 view = glm::lookAt(
        glm::vec3(0, 0, 3),  // Camera position
        glm::vec3(0, 0, 0),  // Look at origin
        glm::vec3(0, 1, 0)   // Up vector
    );

    glm::mat4 viewProjection = projection * view;

    std::cout << "Standalone application started successfully!" << std::endl;
    std::cout << "Press ESC to exit" << std::endl;

    // Main render loop
    while (!glfwWindowShouldClose(window)) {
        // Poll events
        glfwPollEvents();

        // Check for ESC key
        if (glfwGetKey(window, GLFW_KEY_ESCAPE) == GLFW_PRESS) {
            glfwSetWindowShouldClose(window, GLFW_TRUE);
        }

        // Start ImGui frame
        ImGui_ImplOpenGL3_NewFrame();
        ImGui_ImplGlfw_NewFrame();
        ImGui::NewFrame();

        // Debug Info Window
        ImGui::Begin("Morfey V3 - Debug Info");
        ImGui::Text("FPS: %.1f", io.Framerate);
        ImGui::Text("Frame Time: %.3f ms", 1000.0f / io.Framerate);
        ImGui::Separator();
        ImGui::Text("Zoom: %.2f", layerManager.getZoom());
        ImGui::Text("Layer: %s", layerManager.getLayerName());
        ImGui::Separator();
        ImGui::Text("Mouse: %s", gMouseState.isDragging ? "Dragging" : "Idle");
        ImGui::Checkbox("Wireframe Mode (W)", &gWireframeMode);
        ImGui::Separator();
        ImGui::Text("MSAA: 4x samples");
        ImGui::Text("Shader Hot-Reload: Active");
        ImGui::End();

        // Clear screen
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

        // Apply wireframe mode if enabled
        if (gWireframeMode) {
            glPolygonMode(GL_FRONT_AND_BACK, GL_LINE);
        }

        // Render 3D sphere
        sphereRenderer.render(viewProjection, gMouseState.rotation);

        // Restore fill mode
        if (gWireframeMode) {
            glPolygonMode(GL_FRONT_AND_BACK, GL_FILL);
        }

        // Check for shader hot-reload (every 500ms)
        auto now = std::chrono::steady_clock::now();
        if (std::chrono::duration_cast<std::chrono::milliseconds>(now - gLastShaderCheck).count() > 500) {
            sphereRenderer.checkAndReloadShaders();
            gLastShaderCheck = now;
        }

        // Render ImGui on top
        ImGui::Render();
        ImGui_ImplOpenGL3_RenderDrawData(ImGui::GetDrawData());

        // Swap buffers
        glfwSwapBuffers(window);
    }

    // Cleanup
    std::cout << "Shutting down..." << std::endl;
    
    sphereRenderer.shutdown();
    
    ImGui_ImplOpenGL3_Shutdown();
    ImGui_ImplGlfw_Shutdown();
    ImGui::DestroyContext();

    glfwDestroyWindow(window);
    glfwTerminate();

    return EXIT_SUCCESS;
}
