#include "morfey/gui/sphere_renderer.h"
#include <glad/gl.h>
#include <glm/gtc/constants.hpp>
#include <iostream>
#include <fstream>
#include <sstream>
#include <vector>

namespace morfey {
namespace gui {

SphereRenderer::SphereRenderer() = default;

SphereRenderer::~SphereRenderer() {
    shutdown();
}

void SphereRenderer::generateSphereMesh(int segments, int rings) {
    vertices_.clear();
    indices_.clear();

    const float pi = glm::pi<float>();
    
    // Generate vertices
    for (int ring = 0; ring <= rings; ++ring) {
        float theta = ring * pi / rings; // 0 to PI (latitude)
        float sinTheta = std::sin(theta);
        float cosTheta = std::cos(theta);

        for (int segment = 0; segment <= segments; ++segment) {
            float phi = segment * 2.0f * pi / segments; // 0 to 2PI (longitude)
            float sinPhi = std::sin(phi);
            float cosPhi = std::cos(phi);

            Vertex vertex;
            
            // Position (unit sphere)
            vertex.position.x = cosPhi * sinTheta;
            vertex.position.y = cosTheta;
            vertex.position.z = sinPhi * sinTheta;

            // Normal (same as position for unit sphere)
            vertex.normal = vertex.position;

            // Texture coordinates
            vertex.texCoord.x = static_cast<float>(segment) / segments;
            vertex.texCoord.y = static_cast<float>(ring) / rings;

            vertices_.push_back(vertex);
        }
    }

    // Generate indices
    for (int ring = 0; ring < rings; ++ring) {
        for (int segment = 0; segment < segments; ++segment) {
            int current = ring * (segments + 1) + segment;
            int next = current + segments + 1;

            // First triangle
            indices_.push_back(current);
            indices_.push_back(next);
            indices_.push_back(current + 1);

            // Second triangle
            indices_.push_back(current + 1);
            indices_.push_back(next);
            indices_.push_back(next + 1);
        }
    }

    indexCount_ = static_cast<uint32_t>(indices_.size());
}

void SphereRenderer::setupBuffers() {
    // Generate VAO, VBO, EBO
    glGenVertexArrays(1, &vao_);
    glGenBuffers(1, &vbo_);
    glGenBuffers(1, &ebo_);

    glBindVertexArray(vao_);

    // Upload vertex data
    glBindBuffer(GL_ARRAY_BUFFER, vbo_);
    glBufferData(GL_ARRAY_BUFFER, 
                 vertices_.size() * sizeof(Vertex), 
                 vertices_.data(), 
                 GL_STATIC_DRAW);

    // Upload index data
    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, ebo_);
    glBufferData(GL_ELEMENT_ARRAY_BUFFER, 
                 indices_.size() * sizeof(uint32_t),
                 indices_.data(), 
                 GL_STATIC_DRAW);

    // Vertex attributes
    // Position (location = 0)
    glEnableVertexAttribArray(0);
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, sizeof(Vertex), 
                          (void*)offsetof(Vertex, position));

    // Normal (location = 1)
    glEnableVertexAttribArray(1);
    glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, sizeof(Vertex), 
                          (void*)offsetof(Vertex, normal));

    // Texture coordinates (location = 2)
    glEnableVertexAttribArray(2);
    glVertexAttribPointer(2, 2, GL_FLOAT, GL_FALSE, sizeof(Vertex), 
                          (void*)offsetof(Vertex, texCoord));

    glBindVertexArray(0);
}

static uint32_t compileShader(uint32_t type, const char* source) {
    uint32_t shader = glCreateShader(type);
    glShaderSource(shader, 1, &source, nullptr);
    glCompileShader(shader);

    int success;
    glGetShaderiv(shader, GL_COMPILE_STATUS, &success);
    if (!success) {
        char infoLog[512];
        glGetShaderInfoLog(shader, 512, nullptr, infoLog);
        std::cerr << "Shader compilation error:\n" << infoLog << std::endl;
        return 0;
    }

    return shader;
}

static uint32_t loadShaderProgram(const char* vertexPath, const char* fragmentPath) {
    // Read vertex shader
    std::ifstream vertFile(vertexPath);
    if (!vertFile.is_open()) {
        std::cerr << "Failed to open vertex shader: " << vertexPath << std::endl;
        return 0;
    }
    std::stringstream vertStream;
    vertStream << vertFile.rdbuf();
    std::string vertCode = vertStream.str();

    // Read fragment shader
    std::ifstream fragFile(fragmentPath);
    if (!fragFile.is_open()) {
        std::cerr << "Failed to open fragment shader: " << fragmentPath << std::endl;
        return 0;
    }
    std::stringstream fragStream;
    fragStream << fragFile.rdbuf();
    std::string fragCode = fragStream.str();

    // Compile shaders
    uint32_t vertexShader = compileShader(GL_VERTEX_SHADER, vertCode.c_str());
    uint32_t fragmentShader = compileShader(GL_FRAGMENT_SHADER, fragCode.c_str());

    if (vertexShader == 0 || fragmentShader == 0) {
        return 0;
    }

    // Link program
    uint32_t program = glCreateProgram();
    glAttachShader(program, vertexShader);
    glAttachShader(program, fragmentShader);
    glLinkProgram(program);

    int success;
    glGetProgramiv(program, GL_LINK_STATUS, &success);
    if (!success) {
        char infoLog[512];
        glGetProgramInfoLog(program, 512, nullptr, infoLog);
        std::cerr << "Shader program linking error:\n" << infoLog << std::endl;
        glDeleteShader(vertexShader);
        glDeleteShader(fragmentShader);
        return 0;
    }

    glDeleteShader(vertexShader);
    glDeleteShader(fragmentShader);

    return program;
}

void SphereRenderer::initialize(const char* shaderDir) {
    // Generate sphere mesh (64 segments, 32 rings)
    generateSphereMesh(64, 32);
    
    // Setup OpenGL buffers
    setupBuffers();

    // Load shaders
    std::string vertPath = std::string(shaderDir) + "/sphere.vert";
    std::string fragPath = std::string(shaderDir) + "/sphere.frag";
    
    // Save paths for hot-reload
    vertexShaderPath_ = vertPath;
    fragmentShaderPath_ = fragPath;
    
    shaderProgram_ = loadShaderProgram(vertPath.c_str(), fragPath.c_str());
    
    if (shaderProgram_ == 0) {
        std::cerr << "Failed to load sphere shaders" << std::endl;
    }
    
    // Save initial modification times
    namespace fs = std::filesystem;
    try {
        vertLastModified_ = fs::last_write_time(vertPath);
        fragLastModified_ = fs::last_write_time(fragPath);
    } catch (const std::exception& e) {
        std::cerr << "Warning: Could not get shader file times: " << e.what() << std::endl;
    }

    std::cout << "SphereRenderer initialized: " 
              << vertices_.size() << " vertices, " 
              << indices_.size() << " indices" << std::endl;
}

void SphereRenderer::render(const glm::mat4& viewProjection, const glm::mat4& model) {
    if (shaderProgram_ == 0 || vao_ == 0) {
        return;
    }

    glUseProgram(shaderProgram_);

    // Set uniforms
    int vpLoc = glGetUniformLocation(shaderProgram_, "uViewProjection");
    int modelLoc = glGetUniformLocation(shaderProgram_, "uModel");

    glUniformMatrix4fv(vpLoc, 1, GL_FALSE, &viewProjection[0][0]);
    glUniformMatrix4fv(modelLoc, 1, GL_FALSE, &model[0][0]);

    // Draw sphere
    glBindVertexArray(vao_);
    glDrawElements(GL_TRIANGLES, indexCount_, GL_UNSIGNED_INT, 0);
    glBindVertexArray(0);
}

bool SphereRenderer::reloadShaders() {
    uint32_t newProgram = loadShaderProgram(vertexShaderPath_.c_str(), fragmentShaderPath_.c_str());
    if (newProgram != 0) {
        if (shaderProgram_ != 0) {
            glDeleteProgram(shaderProgram_);
        }
        shaderProgram_ = newProgram;
        return true;
    }
    return false;
}

bool SphereRenderer::checkAndReloadShaders() {
    namespace fs = std::filesystem;
    try {
        auto vertMod = fs::last_write_time(vertexShaderPath_);
        auto fragMod = fs::last_write_time(fragmentShaderPath_);
        
        if (vertMod != vertLastModified_ || fragMod != fragLastModified_) {
            if (reloadShaders()) {
                vertLastModified_ = vertMod;
                fragLastModified_ = fragMod;
                std::cout << "✓ Shaders hot-reloaded!" << std::endl;
                return true;
            } else {
                std::cerr << "✗ Shader reload failed, keeping old shaders" << std::endl;
            }
        }
    } catch (const std::exception& e) {
        // File might be temporarily unavailable during editing
        // Silently ignore
    }
    return false;
}

void SphereRenderer::shutdown() {
    if (vao_) {
        glDeleteVertexArrays(1, &vao_);
        vao_ = 0;
    }
    if (vbo_) {
        glDeleteBuffers(1, &vbo_);
        vbo_ = 0;
    }
    if (ebo_) {
        glDeleteBuffers(1, &ebo_);
        ebo_ = 0;
    }
    if (shaderProgram_) {
        glDeleteProgram(shaderProgram_);
        shaderProgram_ = 0;
    }
    
    vertices_.clear();
    indices_.clear();
}

} // namespace gui
} // namespace morfey
