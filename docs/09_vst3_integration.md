# MORFEY v3 - Интеграция VST3 SDK (без JUCE)

**Версия:** 1.0  
**Дата:** 16 октября 2025

---

## 1. СТРУКТУРА VST3 PLUGIN

### 1.1 Основные компоненты

VST3 плагин состоит из двух основных частей:
- **Processor (IAudioProcessor)** - обработка аудио в realtime потоке
- **Controller (IEditController)** - управление GUI и параметрами

```
┌─────────────────────────────────────────┐
│           DAW HOST                      │
└────┬──────────────────────┬─────────────┘
     │                      │
     │ Audio Thread         │ GUI Thread
     ▼                      ▼
┌────────────────┐    ┌──────────────────┐
│   PROCESSOR    │◄───┤   CONTROLLER     │
│  (DSP Logic)   │    │  (GUI & Params)  │
└────────────────┘    └──────────────────┘
     │                      │
     │                      ▼
     │              ┌──────────────────┐
     │              │  GLFW Window     │
     │              │  + ImGui + OpenGL│
     │              └──────────────────┘
     ▼
┌────────────────┐
│  Audio Engine  │
└────────────────┘
```

---

## 2. PROCESSOR IMPLEMENTATION

### 2.1 Базовая структура

**Файл:** `src/vst3/processor.h`

```cpp
#pragma once
#include "public.sdk/source/vst/vstaudioeffect.h"
#include "../engine/audio_engine.h"

namespace Morfey {

class MorfeyProcessor : public Steinberg::Vst::AudioEffect {
public:
    MorfeyProcessor();
    ~MorfeyProcessor() override;

    // Lifecycle
    tresult PLUGIN_API initialize(FUnknown* context) override;
    tresult PLUGIN_API terminate() override;
    
    // Audio processing
    tresult PLUGIN_API setActive(TBool state) override;
    tresult PLUGIN_API process(Vst::ProcessData& data) override;
    
    // State management
    tresult PLUGIN_API setState(IBStream* state) override;
    tresult PLUGIN_API getState(IBStream* state) override;
    
    // Component info
    tresult PLUGIN_API setupProcessing(Vst::ProcessSetup& setup) override;
    tresult PLUGIN_API canProcessSampleSize(int32 symbolicSampleSize) override;
    
    // Factory
    static FUnknown* createInstance(void*) {
        return (Vst::IAudioProcessor*)new MorfeyProcessor();
    }

private:
    AudioEngine audioEngine;
    double sampleRate = 44100.0;
    int32 maxBlockSize = 512;
};

} // namespace Morfey
```

### 2.2 Process метод

**Файл:** `src/vst3/processor.cpp`

```cpp
#include "processor.h"

namespace Morfey {

tresult PLUGIN_API MorfeyProcessor::process(Vst::ProcessData& data) {
    // Check if processing is enabled
    if (data.numInputs == 0 || data.numOutputs == 0)
        return kResultOk;
    
    // Get input/output buffers
    Vst::AudioBusBuffers& inputs = data.inputs[0];
    Vst::AudioBusBuffers& outputs = data.outputs[0];
    
    int32 numChannels = inputs.numChannels;
    int32 numSamples = data.numSamples;
    
    // Check for stereo
    if (numChannels != 2) {
        return kResultFalse;
    }
    
    // Process parameters (from controller)
    if (data.inputParameterChanges) {
        int32 numParamsChanged = data.inputParameterChanges->getParameterCount();
        for (int32 i = 0; i < numParamsChanged; i++) {
            Vst::IParamValueQueue* paramQueue = 
                data.inputParameterChanges->getParameterData(i);
            
            if (paramQueue) {
                Vst::ParamValue value;
                int32 sampleOffset;
                int32 numPoints = paramQueue->getPointCount();
                
                if (paramQueue->getPoint(numPoints - 1, sampleOffset, value) == kResultTrue) {
                    Vst::ParamID id = paramQueue->getParameterId();
                    // Handle parameter change
                    audioEngine.setParameter(id, value);
                }
            }
        }
    }
    
    // Convert VST3 buffers to our AudioBuffer format
    AudioBuffer<float> buffer(numChannels, numSamples);
    
    for (int32 ch = 0; ch < numChannels; ch++) {
        float* channelData = buffer.getWritePointer(ch);
        float* inputData = inputs.channelBuffers32[ch];
        
        // Copy input to buffer
        memcpy(channelData, inputData, numSamples * sizeof(float));
    }
    
    // Process through our engine
    audioEngine.process(buffer);
    
    // Copy processed audio to output
    for (int32 ch = 0; ch < numChannels; ch++) {
        float* channelData = buffer.getReadPointer(ch);
        float* outputData = outputs.channelBuffers32[ch];
        
        memcpy(outputData, channelData, numSamples * sizeof(float));
    }
    
    return kResultOk;
}

tresult PLUGIN_API MorfeyProcessor::setupProcessing(Vst::ProcessSetup& setup) {
    sampleRate = setup.sampleRate;
    maxBlockSize = setup.maxSamplesPerBlock;
    
    // Initialize audio engine
    audioEngine.prepare(sampleRate, maxBlockSize);
    
    return AudioEffect::setupProcessing(setup);
}

tresult PLUGIN_API MorfeyProcessor::setState(IBStream* state) {
    if (!state)
        return kResultFalse;
    
    // Read preset size
    uint32 presetSize = 0;
    if (state->read(&presetSize, sizeof(uint32)) != kResultOk)
        return kResultFalse;
    
    // Read JSON preset
    std::vector<char> jsonData(presetSize);
    if (state->read(jsonData.data(), presetSize) != kResultOk)
        return kResultFalse;
    
    std::string jsonStr(jsonData.begin(), jsonData.end());
    audioEngine.loadPresetFromJson(jsonStr);
    
    return kResultOk;
}

tresult PLUGIN_API MorfeyProcessor::getState(IBStream* state) {
    if (!state)
        return kResultFalse;
    
    // Get JSON preset
    std::string jsonStr = audioEngine.savePresetToJson();
    uint32 presetSize = static_cast<uint32>(jsonStr.size());
    
    // Write size
    if (state->write(&presetSize, sizeof(uint32)) != kResultOk)
        return kResultFalse;
    
    // Write JSON data
    if (state->write(jsonStr.data(), presetSize) != kResultOk)
        return kResultFalse;
    
    return kResultOk;
}

} // namespace Morfey
```

---

## 3. CONTROLLER IMPLEMENTATION

### 3.1 Базовая структура

**Файл:** `src/vst3/controller.h`

```cpp
#pragma once
#include "public.sdk/source/vst/vsteditcontroller.h"
#include "../gui/gui_manager.h"

namespace Morfey {

class MorfeyController : public Steinberg::Vst::EditController {
public:
    MorfeyController();
    ~MorfeyController() override;
    
    // Lifecycle
    tresult PLUGIN_API initialize(FUnknown* context) override;
    tresult PLUGIN_API terminate() override;
    
    // Parameters
    tresult PLUGIN_API setComponentState(IBStream* state) override;
    tresult PLUGIN_API setParamNormalized(Vst::ParamID id, Vst::ParamValue value) override;
    
    // View
    IPlugView* PLUGIN_API createView(FIDString name) override;
    
    // Factory
    static FUnknown* createInstance(void*) {
        return (Vst::IEditController*)new MorfeyController();
    }

private:
    GUIManager* guiManager = nullptr;
};

// VST3 View wrapper for GLFW
class MorfeyPlugView : public Steinberg::Vst::EditorView {
public:
    MorfeyPlugView(MorfeyController* controller);
    ~MorfeyPlugView() override;
    
    tresult PLUGIN_API isPlatformTypeSupported(FIDString type) override;
    tresult PLUGIN_API attached(void* parent, FIDString type) override;
    tresult PLUGIN_API removed() override;
    tresult PLUGIN_API onSize(Vst::ViewRect* newSize) override;
    
private:
    GUIManager* guiManager = nullptr;
    void* parentWindow = nullptr;
};

} // namespace Morfey
```

### 3.2 Регистрация параметров

**Файл:** `src/vst3/controller.cpp`

```cpp
#include "controller.h"

namespace Morfey {

// Parameter IDs
enum ParamIDs {
    kBypassId = 0,
    kBrushTypeId = 1,
    kCurrentLayerId = 2,
    kVisualizationMapId = 3,
    // Add more...
};

tresult PLUGIN_API MorfeyController::initialize(FUnknown* context) {
    tresult result = EditController::initialize(context);
    if (result != kResultOk)
        return result;
    
    // Register parameters
    parameters.addParameter(STR16("Bypass"), nullptr, 1, 0,
        Vst::ParameterInfo::kCanAutomate | Vst::ParameterInfo::kIsBypass,
        kBypassId);
    
    parameters.addParameter(STR16("Brush Type"), STR16("Water/Metal"), 1, 0,
        Vst::ParameterInfo::kCanAutomate, kBrushTypeId);
    
    parameters.addParameter(STR16("Layer"), STR16("1/2/3"), 2, 0,
        Vst::ParameterInfo::kIsReadOnly, kCurrentLayerId);
    
    // Add more parameters...
    
    return kResultOk;
}

IPlugView* PLUGIN_API MorfeyController::createView(FIDString name) {
    if (FIDStringsEqual(name, Vst::ViewType::kEditor)) {
        return new MorfeyPlugView(this);
    }
    return nullptr;
}

tresult PLUGIN_API MorfeyController::setParamNormalized(Vst::ParamID id, 
                                                         Vst::ParamValue value) {
    tresult result = EditController::setParamNormalized(id, value);
    
    // Notify GUI if needed
    if (guiManager) {
        guiManager->onParameterChanged(id, value);
    }
    
    return result;
}

} // namespace Morfey
```

---

## 4. GLFW INTEGRATION

### 4.1 Создание окна в VST3

**Файл:** `src/vst3/plug_view.cpp`

```cpp
#include "controller.h"
#include <GLFW/glfw3.h>

#ifdef _WIN32
#define GLFW_EXPOSE_NATIVE_WIN32
#include <GLFW/glfw3native.h>
#endif

namespace Morfey {

MorfeyPlugView::MorfeyPlugView(MorfeyController* controller)
    : EditorView(controller, nullptr) {
    
    // Set default size
    ViewRect rect(0, 0, 800, 600);
    setRect(rect);
}

tresult PLUGIN_API MorfeyPlugView::isPlatformTypeSupported(FIDString type) {
#ifdef _WIN32
    if (strcmp(type, kPlatformTypeHWND) == 0)
        return kResultOk;
#endif
    return kResultFalse;
}

tresult PLUGIN_API MorfeyPlugView::attached(void* parent, FIDString type) {
    parentWindow = parent;
    
    // Initialize GLFW
    if (!glfwInit()) {
        return kResultFalse;
    }
    
    // Set OpenGL version
    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);
    
    // Create window as child of VST host window
#ifdef _WIN32
    glfwWindowHint(GLFW_VISIBLE, GLFW_FALSE);
    GLFWwindow* window = glfwCreateWindow(800, 600, "Morfey", nullptr, nullptr);
    
    if (!window) {
        glfwTerminate();
        return kResultFalse;
    }
    
    // Make it child of VST window
    HWND hwnd = glfwGetWin32Window(window);
    SetParent(hwnd, (HWND)parent);
    SetWindowLong(hwnd, GWL_STYLE, WS_CHILD | WS_VISIBLE);
    ShowWindow(hwnd, SW_SHOW);
#endif
    
    glfwMakeContextCurrent(window);
    
    // Initialize GLAD
    if (!gladLoadGLLoader((GLADloadproc)glfwGetProcAddress)) {
        glfwDestroyWindow(window);
        glfwTerminate();
        return kResultFalse;
    }
    
    // Create GUI manager
    guiManager = new GUIManager(window);
    guiManager->initialize();
    
    return kResultOk;
}

tresult PLUGIN_API MorfeyPlugView::removed() {
    if (guiManager) {
        delete guiManager;
        guiManager = nullptr;
    }
    
    glfwTerminate();
    return kResultOk;
}

} // namespace Morfey
```

---

## 5. PLUGIN FACTORY

### 5.1 Factory регистрация

**Файл:** `src/vst3/factory.cpp`

```cpp
#include "public.sdk/source/main/pluginfactory.h"
#include "processor.h"
#include "controller.h"

#define PLUGIN_NAME "Morfey v3"
#define VENDOR_NAME "Morfey Audio"
#define PLUGIN_VERSION "1.0.0"

// Plugin UIDs (generate unique with guidgen.exe)
static const FUID ProcessorUID(0x12345678, 0x12345678, 0x12345678, 0x12345678);
static const FUID ControllerUID(0x87654321, 0x87654321, 0x87654321, 0x87654321);

BEGIN_FACTORY_DEF(VENDOR_NAME, "https://morfey.audio", "mailto:info@morfey.audio")

    DEF_CLASS2(INLINE_UID_FROM_FUID(ProcessorUID),
               PClassInfo::kManyInstances,
               kVstAudioEffectClass,
               PLUGIN_NAME,
               Vst::kDistributable,
               Vst::PlugType::kFx,
               PLUGIN_VERSION,
               kVstVersionString,
               Morfey::MorfeyProcessor::createInstance)

    DEF_CLASS2(INLINE_UID_FROM_FUID(ControllerUID),
               PClassInfo::kManyInstances,
               kVstComponentControllerClass,
               PLUGIN_NAME " Controller",
               0,
               "",
               PLUGIN_VERSION,
               kVstVersionString,
               Morfey::MorfeyController::createInstance)

END_FACTORY

bool InitModule() { return true; }
bool DeinitModule() { return true; }
```

---

## 6. CMAKE CONFIGURATION

### 6.1 CMakeLists.txt

```cmake
cmake_minimum_required(VERSION 3.20)
project(morfey_v3 VERSION 1.0.0)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# VST3 SDK
set(VST3SDK_DIR "${CMAKE_SOURCE_DIR}/third_party/vst3sdk")
add_subdirectory(${VST3SDK_DIR} vst3sdk)

# GLFW
set(GLFW_BUILD_DOCS OFF CACHE BOOL "" FORCE)
set(GLFW_BUILD_TESTS OFF CACHE BOOL "" FORCE)
set(GLFW_BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)
add_subdirectory(third_party/glfw)

# ImGui
add_library(imgui STATIC
    third_party/imgui/imgui.cpp
    third_party/imgui/imgui_draw.cpp
    third_party/imgui/imgui_widgets.cpp
    third_party/imgui/imgui_tables.cpp
    third_party/imgui/backends/imgui_impl_glfw.cpp
    third_party/imgui/backends/imgui_impl_opengl3.cpp
)
target_include_directories(imgui PUBLIC third_party/imgui)
target_link_libraries(imgui PUBLIC glfw)

# FFTW3
find_package(FFTW3 REQUIRED)

# Main plugin sources
set(PLUGIN_SOURCES
    src/vst3/processor.cpp
    src/vst3/controller.cpp
    src/vst3/plug_view.cpp
    src/vst3/factory.cpp
    src/engine/audio_engine.cpp
    src/engine/module_graph.cpp
    src/dsp/distortion.cpp
    src/gui/gui_manager.cpp
    # Add more sources...
)

# Create VST3 plugin
smtg_add_vst3plugin(morfey_v3 ${PLUGIN_SOURCES})

# Link libraries
target_link_libraries(morfey_v3 PRIVATE
    sdk
    glfw
    imgui
    ${OPENGL_LIBRARIES}
    FFTW3::fftw3f
    nlohmann_json::nlohmann_json
    spdlog::spdlog
)

target_include_directories(morfey_v3 PRIVATE
    ${CMAKE_SOURCE_DIR}/include
    ${CMAKE_SOURCE_DIR}/third_party/glad/include
)

# Set plugin properties
smtg_target_set_bundle(morfey_v3
    BUNDLE_IDENTIFIER "audio.morfey.vst3"
    COMPANY_NAME "Morfey Audio"
)
```

---

## 7. СРАВНЕНИЕ С JUCE

| Аспект | JUCE | Чистый C++ + VST3 SDK |
|--------|------|------------------------|
| **Размер бинарника** | ~5-10 MB | ~1-2 MB |
| **Время компиляции** | Медленное | Быстрое |
| **Контроль** | Абстрагирован | Полный контроль |
| **Boilerplate** | Минимальный | Больше кода |
| **Отладка** | Сложнее | Проще |
| **Лицензия** | GPL/Commercial | Steinberg Proprietary (бесплатно) |
| **GUI** | JUCE Component | GLFW + ImGui |
| **DSP** | JUCE DSP модули | Свои реализации |
| **Кривая обучения** | Средняя | Высокая |

---

**КОНЕЦ ДОКУМЕНТА**
