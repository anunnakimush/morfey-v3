#pragma once

#include <glm/glm.hpp>
#include <cstdint>
#include <string>
#include <filesystem>

namespace morfey {
namespace gui {

/**
 * @brief Renders a 3D sphere using OpenGL
 * 
 * Creates and renders a UV sphere mesh with configurable segments.
 * Used for the main visualization surface in Morfey.
 */
class SphereRenderer {
public:
    SphereRenderer();
    ~SphereRenderer();

    /**
     * @brief Initialize OpenGL resources (VAO, VBO, EBO, shaders)
     * @param shaderDir Directory containing vertex and fragment shaders
     */
    void initialize(const char* shaderDir = "resources/shaders");

    /**
     * @brief Render the sphere
     * @param viewProjection Combined view and projection matrix
     * @param model Model transformation matrix (rotation, scale, etc.)
     */
    void render(const glm::mat4& viewProjection, const glm::mat4& model);

    /**
     * @brief Check if shaders have been modified and reload them
     * @return true if shaders were reloaded successfully
     */
    bool checkAndReloadShaders();

    /**
     * @brief Cleanup OpenGL resources
     */
    void shutdown();

private:
    struct Vertex {
        glm::vec3 position;
        glm::vec3 normal;
        glm::vec2 texCoord;
    };

    void generateSphereMesh(int segments, int rings);
    void setupBuffers();
    bool reloadShaders();

    uint32_t vao_ = 0;
    uint32_t vbo_ = 0;
    uint32_t ebo_ = 0;
    uint32_t shaderProgram_ = 0;
    
    std::string vertexShaderPath_;
    std::string fragmentShaderPath_;
    std::filesystem::file_time_type vertLastModified_;
    std::filesystem::file_time_type fragLastModified_;
    
    uint32_t indexCount_ = 0;
    
    std::vector<Vertex> vertices_;
    std::vector<uint32_t> indices_;
};

} // namespace gui
} // namespace morfey
