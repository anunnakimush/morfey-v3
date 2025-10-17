# Morfey V3 - GUI Module CMake Configuration

cmake_minimum_required(VERSION 3.20)

# ImGui sources
set(IMGUI_DIR ${CMAKE_CURRENT_SOURCE_DIR}/../../third_party/imgui)
set(IMGUI_SOURCES
    ${IMGUI_DIR}/imgui.cpp
    ${IMGUI_DIR}/imgui_demo.cpp
    ${IMGUI_DIR}/imgui_draw.cpp
    ${IMGUI_DIR}/imgui_tables.cpp
    ${IMGUI_DIR}/imgui_widgets.cpp
    ${IMGUI_DIR}/backends/imgui_impl_glfw.cpp
    ${IMGUI_DIR}/backends/imgui_impl_opengl3.cpp
)

# Standalone Application
add_executable(morfey_standalone
    standalone_main.cpp
    sphere_renderer.cpp
    layer_manager.cpp
    ${IMGUI_SOURCES}
)

target_include_directories(morfey_standalone PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/../../include
    ${IMGUI_DIR}
    ${IMGUI_DIR}/backends
    ${CMAKE_CURRENT_SOURCE_DIR}/../../third_party/glfw/include
    ${CMAKE_BINARY_DIR}/gladsources/glad_gl_core_33/include
)

target_link_libraries(morfey_standalone PRIVATE
    glfw
    glad_gl_core_33
    glm::glm
    opengl32
)

# Copy executable to bin directory
set_target_properties(morfey_standalone PROPERTIES
    RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/bin
)

# Windows: Set as console application for debugging
if(WIN32)
    set_target_properties(morfey_standalone PROPERTIES
        WIN32_EXECUTABLE FALSE
    )
endif()
