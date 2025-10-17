set(target morfey_v3)

set(sources
    processor.cpp
    controller.cpp
    factory.cpp
    # DSP modules
    ${CMAKE_SOURCE_DIR}/src/dsp/distortion.cpp
    ${CMAKE_SOURCE_DIR}/src/dsp/tone_shaper.cpp
    ${CMAKE_SOURCE_DIR}/src/dsp/delay.cpp
    ${CMAKE_SOURCE_DIR}/src/dsp/reverb.cpp
    # Engine
    ${CMAKE_SOURCE_DIR}/src/engine/module_graph.cpp
    ${CMAKE_SOURCE_DIR}/src/engine/audio_engine.cpp
)

# VST3 плагин
smtg_add_vst3plugin(${target} ${sources})

# Include директории
target_include_directories(${target} PRIVATE
    ${CMAKE_SOURCE_DIR}/include
)

# Линковка с VST3 SDK
target_link_libraries(${target} PRIVATE
    sdk
)

# Установка свойств
smtg_target_configure_version_file(${target})
