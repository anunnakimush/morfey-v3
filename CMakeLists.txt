cmake_minimum_required(VERSION 3.20)
project(morfey_v3 VERSION 1.0.0)

# C++17
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Output directories
set(CMAKE_RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/bin)
set(CMAKE_LIBRARY_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/lib)
set(CMAKE_ARCHIVE_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/lib)

# VST3 SDK
set(SMTG_ENABLE_VST3_PLUGIN_EXAMPLES OFF CACHE BOOL "")
set(SMTG_ENABLE_VST3_HOSTING_EXAMPLES OFF CACHE BOOL "")
set(SMTG_CREATE_VST2_VERSION OFF CACHE BOOL "")
# ВАЖНО: Плагин устанавливается в C:\Program Files\Common Files\vst_new
set(SMTG_PLUGIN_TARGET_PATH "C:/Program Files/Common Files/vst_new" CACHE PATH "VST3 install path")
set(VST3_SDK_ROOT ${CMAKE_CURRENT_SOURCE_DIR}/third_party/vst3sdk)
add_subdirectory(${VST3_SDK_ROOT})

# GLFW - only for standalone test app, not for VST3 plugin
# set(GLFW_BUILD_DOCS OFF CACHE BOOL "" FORCE)
# set(GLFW_BUILD_TESTS OFF CACHE BOOL "" FORCE)
# set(GLFW_BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)
# add_subdirectory(third_party/glfw)

# spdlog
add_subdirectory(third_party/spdlog)

# libsamplerate
add_subdirectory(third_party/libsamplerate)

# GLM
add_subdirectory(third_party/glm)

# GLAD - OpenGL loader generator
set(GLAD_SOURCES_DIR "${CMAKE_CURRENT_SOURCE_DIR}/third_party/glad")
add_subdirectory("${GLAD_SOURCES_DIR}/cmake" glad_cmake)
glad_add_library(glad_gl_core_33 REPRODUCIBLE API gl:core=3.3)

# vcpkg FFTW3
set(CMAKE_PREFIX_PATH "${CMAKE_CURRENT_SOURCE_DIR}/third_party/vcpkg_tool/installed/x64-windows")
find_package(FFTW3f CONFIG REQUIRED)

# Include directories
include_directories(
    ${CMAKE_CURRENT_SOURCE_DIR}/include
    ${CMAKE_CURRENT_SOURCE_DIR}/third_party/imgui
    ${CMAKE_CURRENT_SOURCE_DIR}/third_party/nlohmann_json/include
    ${CMAKE_CURRENT_SOURCE_DIR}/third_party/fftw3/api
)

# Subdirectories
add_subdirectory(src/vst3)
add_subdirectory(src/gui)
