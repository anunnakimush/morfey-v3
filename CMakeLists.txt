cmake_minimum_required(VERSION 3.20)
project(morfey_v3 VERSION 1.0.0)

# ============================================================================
# FEATURE FLAGS - Control which features to enable/disable
# ============================================================================
# Core Features
option(MORFEY_ENABLE_FFT "Enable FFT visualization system" OFF)
option(MORFEY_ENABLE_STROKE_SYSTEM "Enable stroke/brush drawing system" OFF)
option(MORFEY_ENABLE_PRESET_SYSTEM "Enable preset save/load system" OFF)

# Debug Features (enabled by default)
option(MORFEY_DEBUG_IMGUI "Enable ImGui debug overlay" ON)
option(MORFEY_DEBUG_LOGGING "Enable detailed logging" ON)

message(STATUS "=== MORFEY Feature Flags ===")
message(STATUS "  FFT Visualization:  ${MORFEY_ENABLE_FFT}")
message(STATUS "  Stroke System:      ${MORFEY_ENABLE_STROKE_SYSTEM}")
message(STATUS "  Preset System:      ${MORFEY_ENABLE_PRESET_SYSTEM}")
message(STATUS "  ImGui Debug:        ${MORFEY_DEBUG_IMGUI}")
message(STATUS "  Detailed Logging:   ${MORFEY_DEBUG_LOGGING}")
message(STATUS "============================")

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

# spdlog
add_subdirectory(third_party/spdlog)

# libsamplerate
add_subdirectory(third_party/libsamplerate)

# GLM
add_subdirectory(third_party/glm)

# FFTW3 - Fast Fourier Transform library (using vcpkg)
# Always try to find FFTW3 from vcpkg for tests
find_package(FFTW3f CONFIG QUIET)
if(FFTW3f_FOUND)
    message(STATUS "FFTW3: Found via vcpkg")
    message(STATUS "  FFTW3f target available: FFTW3::fftw3f")
else()
    message(STATUS "FFTW3: Not found (install via vcpkg: vcpkg install fftw3:x64-windows)")
endif()

# GLAD - OpenGL loader generator
set(GLAD_SOURCES_DIR "${CMAKE_CURRENT_SOURCE_DIR}/third_party/glad")
add_subdirectory("${GLAD_SOURCES_DIR}/cmake" glad_cmake)
glad_add_library(glad_gl_core_33 REPRODUCIBLE API gl:core=3.3)

# Include directories
include_directories(
    ${CMAKE_CURRENT_SOURCE_DIR}/include
    ${CMAKE_CURRENT_SOURCE_DIR}/third_party/imgui
    ${CMAKE_CURRENT_SOURCE_DIR}/third_party/nlohmann_json/include
)

# Subdirectories
add_subdirectory(src/vst3)

# ============================================================================
# TESTS - Standalone test executables (Step 05a)
# ============================================================================
# Test: FFTW3 Integration
if(FFTW3f_FOUND)
    add_executable(test_fft_simple tests/test_fft_simple.cpp)
    target_link_libraries(test_fft_simple PRIVATE FFTW3::fftw3f)
    message(STATUS "Test executable added: test_fft_simple")
else()
    message(WARNING "FFTW3f not found - skipping test_fft_simple")
endif()
