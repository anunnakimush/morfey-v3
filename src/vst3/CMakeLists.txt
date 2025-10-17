set(target morfey_v3)

# ImGui sources
set(IMGUI_DIR ${CMAKE_SOURCE_DIR}/third_party/imgui)
set(IMGUI_SOURCES
    ${IMGUI_DIR}/imgui.cpp
    ${IMGUI_DIR}/imgui_demo.cpp
    ${IMGUI_DIR}/imgui_draw.cpp
    ${IMGUI_DIR}/imgui_tables.cpp
    ${IMGUI_DIR}/imgui_widgets.cpp
    ${IMGUI_DIR}/backends/imgui_impl_win32.cpp
    ${IMGUI_DIR}/backends/imgui_impl_opengl3.cpp
)

set(sources
    processor.cpp
    controller.cpp
    factory.cpp
    plug_view.cpp
    # DSP modules
    ${CMAKE_SOURCE_DIR}/src/dsp/distortion.cpp
    ${CMAKE_SOURCE_DIR}/src/dsp/tone_shaper.cpp
    ${CMAKE_SOURCE_DIR}/src/dsp/delay.cpp
    ${CMAKE_SOURCE_DIR}/src/dsp/reverb.cpp
    # Engine
    ${CMAKE_SOURCE_DIR}/src/engine/module_graph.cpp
    ${CMAKE_SOURCE_DIR}/src/engine/audio_engine.cpp
    # Analysis
    ${CMAKE_SOURCE_DIR}/src/analysis/fft_analyzer.cpp
    # Utils
    ${CMAKE_SOURCE_DIR}/src/utils/logger.cpp
    # GUI
    ${CMAKE_SOURCE_DIR}/src/gui/gui_manager.cpp
    ${CMAKE_SOURCE_DIR}/src/gui/sphere_renderer.cpp
    ${CMAKE_SOURCE_DIR}/src/gui/layer_manager.cpp
    ${CMAKE_SOURCE_DIR}/src/gui/windows_opengl_window.cpp
    ${IMGUI_SOURCES}
)

# VST3 плагин
smtg_add_vst3plugin(${target} ${sources})

# Include директории
target_include_directories(${target} PRIVATE
    ${CMAKE_SOURCE_DIR}/include
    ${CMAKE_BINARY_DIR}/gladsources/glad_gl_core_33/include
    ${IMGUI_DIR}
    ${IMGUI_DIR}/backends
)

# Линковка с VST3 SDK и GUI libraries
target_link_libraries(${target} PRIVATE
    sdk
    glad_gl_core_33
    glm
    spdlog
    FFTW3::fftw3f  # FFTW3 float precision library from vcpkg
    opengl32
    winmm  # For timeBeginPeriod/timeEndPeriod
)

# Установка свойств
smtg_target_configure_version_file(${target})

# Copy shaders to VST3 bundle Resources directory
add_custom_command(TARGET ${target} POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E make_directory 
        "$<TARGET_FILE_DIR:${target}>/../Resources/shaders"
    COMMAND ${CMAKE_COMMAND} -E copy
        "${CMAKE_SOURCE_DIR}/resources/shaders/sphere.vert"
        "${CMAKE_SOURCE_DIR}/resources/shaders/sphere.frag"
        "$<TARGET_FILE_DIR:${target}>/../Resources/shaders/"
    COMMENT "Copying shaders to VST3 bundle Resources"
)

# Copy FFTW3 DLL to VST3 bundle
add_custom_command(TARGET ${target} POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_if_different
        "${CMAKE_SOURCE_DIR}/third_party/vcpkg_tool/installed/x64-windows/bin/fftw3f.dll"
        "$<TARGET_FILE_DIR:${target}>/"
    COMMENT "Copying FFTW3 DLL to VST3 bundle"
)
