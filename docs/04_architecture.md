# MORFEY v3 - Архитектура системы

**Версия:** 1.0  
**Дата:** 14 октября 2025

---

## 1. ОБЩАЯ АРХИТЕКТУРА

```
┌─────────────────────────────────────────────────────────────┐
│                      VST3 PLUGIN HOST (DAW)                 │
└────────────────────────┬────────────────────────────────────┘
                         │
         ┌───────────────┴───────────────┐
         │    MORFEY v3 Plugin           │
         │                               │
         │  ┌─────────────────────────┐  │
         │  │   Plugin Processor      │  │ ← VST3 Entry Point
         │  └──────────┬──────────────┘  │
         │             │                 │
         │  ┌──────────┴──────────────┐  │
         │  │    Audio Engine         │  │
         │  │  ┌──────────────────┐   │  │
         │  │  │ Module Graph     │   │  │ ← DSP Chain
         │  │  │ Stroke Manager   │   │  │ ← Brush System
         │  │  │ FFT Analyzer     │   │  │ ← Analysis
         │  │  └──────────────────┘   │  │
         │  └─────────────────────────┘  │
         │             │                 │
         │  ┌──────────┴──────────────┐  │
         │  │    GUI Manager          │  │
         │  │  ┌──────────────────┐   │  │
         │  │  │ Layer Manager    │   │  │ ← Navigation
         │  │  │ Sphere Renderer  │   │  │ ← 3D Viz
         │  │  │ Brush Trail      │   │  │ ← Drawing
         │  │  └──────────────────┘   │  │
         │  └─────────────────────────┘  │
         │             │                 │
         │  ┌──────────┴──────────────┐  │
         │  │  Serialization          │  │
         │  │  (Presets/Brushes)      │  │ ← Save/Load
         │  └─────────────────────────┘  │
         │                               │
         └───────────────────────────────┘
```

---

## 2. МОДУЛИ И ИХ ОТВЕТСТВЕННОСТЬ

### 2.1 Plugin Processor (VST3 Entry)

**Файл:** `src/vst3/processor.cpp`

**Ответственность:**
- Реализация интерфейса VST3 (IAudioProcessor)
- Прием/отправка аудио буферов
- Управление параметрами
- Связь с Audio Engine

**Ключевые методы:**
```cpp
class MorfeyProcessor : public Steinberg::Vst::AudioEffect {
public:
    tresult PLUGIN_API initialize(FUnknown* context) override;
    tresult PLUGIN_API process(Vst::ProcessData& data) override;
    tresult PLUGIN_API setState(IBStream* state) override;
    tresult PLUGIN_API getState(IBStream* state) override;
    
private:
    AudioEngine audioEngine;
};
```

**Контроллер:**
```cpp
class MorfeyController : public Vst::EditController {
public:
    tresult PLUGIN_API initialize(FUnknown* context) override;
    IPlugView* PLUGIN_API createView(FIDString name) override;
    tresult PLUGIN_API setParamNormalized(ParamID id, ParamValue value) override;
    
private:
    GUIManager* guiManager = nullptr;
};
```

---

### 2.2 Audio Engine

**Файл:** `src/engine/audio_engine.cpp`

**Ответственность:**
- Координация всех DSP-компонентов
- Управление Module Graph
- Управление Stroke Manager
- Передача данных в анализаторы

**Компоненты:**
```cpp
class AudioEngine {
    ModuleGraph moduleGraph;
    StrokeManager strokeManager;
    FFTAnalyzer fftAnalyzer;
    StereoAnalyzer stereoAnalyzer;
    
    void process(AudioBuffer<float>& buffer);
    void addStroke(const Stroke& stroke);
    void removeStroke(int strokeId);
    void updateAnalysis(const AudioBuffer<float>& buffer);
};
```

---

### 2.3 Module Graph

**Файл:** `src/engine/module_graph.cpp`

**Ответственность:**
- Управление цепочками DSP-модулей
- Топологическая сортировка графа
- Routing аудио через модули
- Latency compensation

**Структура:**
```cpp
class ModuleGraph {
    struct Node {
        std::unique_ptr<DSPModule> module;
        std::vector<int> inputs;   // Индексы входных узлов
        std::vector<int> outputs;  // Индексы выходных узлов
    };
    
    std::vector<Node> nodes;
    std::vector<int> executionOrder; // После топологической сортировки
    
    void addModule(std::unique_ptr<DSPModule> module);
    void connect(int fromNode, int toNode);
    void disconnect(int fromNode, int toNode);
    void process(AudioBuffer<float>& buffer);
    
private:
    void topologicalSort();
    bool detectCycle();
};
```

---

### 2.4 Stroke Manager

**Файл:** `src/engine/stroke_manager.cpp`

**Ответственность:**
- Хранение активных мазков
- Связь мазков с Module Graph
- Интерполяция параметров по координатам
- Лимит 20 мазков

**Структура:**
```cpp
struct Stroke {
    int id;
    BrushType brushType; // WATER, METAL
    std::vector<glm::vec3> points; // 3D координаты на сфере
    float intensity;     // 0.0 - 1.0
    int moduleGraphId;   // Ссылка на цепочку модулей
};

class StrokeManager {
    std::vector<Stroke> activeStrokes;
    int nextStrokeId = 0;
    
    int addStroke(const Stroke& stroke);
    void removeStroke(int strokeId);
    void updateStroke(int strokeId, float newIntensity);
    
    // Применение мазков к аудио
    void applyStrokes(AudioBuffer<float>& buffer, 
                      const FrequencyBands& bands);
    
    // Определение какие мазки влияют на частоту
    std::vector<int> getAffectingStrokes(float frequency);
};
```

---

### 2.5 DSP Modules

**Файлы:** `src/dsp/*.cpp`

**Базовый интерфейс:**
```cpp
class DSPModule {
public:
    virtual ~DSPModule() = default;
    
    virtual void prepare(double sampleRate, int maxBlockSize) = 0;
    virtual void process(AudioBuffer<float>& buffer) = 0;
    virtual void reset() = 0;
    virtual void setParameter(int paramId, float value) = 0;
    virtual float getParameter(int paramId) const = 0;
    
    virtual int getLatencySamples() const { return 0; }
    virtual bool isBypassed() const { return bypassed; }
    virtual void setBypassed(bool shouldBypass) { bypassed = shouldBypass; }
    
protected:
    bool bypassed = false;
    double sampleRate = 44100.0;
};
```

**Реализации:**
```cpp
class DistortionModule : public DSPModule { /* ... */ };
class ToneShaperModule : public DSPModule { /* ... */ };
class DelayModule : public DSPModule { /* ... */ };
class ReverbModule : public DSPModule { /* ... */ };
```

---

### 2.6 FFT Analyzer

**Файл:** `src/analysis/fft_analyzer.cpp`

**Ответственность:**
- FFT анализ входящего аудио
- Предоставление magnitude spectrum
- Сглаживание данных для визуализации

**Структура:**
```cpp
class FFTAnalyzer {
    static constexpr int FFT_SIZE = 2048;
    static constexpr int NUM_BINS = 1024;
    
    fftwf_plan fftPlan;
    fftwf_complex* fftOutput;
    float* window;          // Hann window
    float* magnitudes;      // Current spectrum
    float* smoothedMags;    // Smoothed for viz
    
    CircularBuffer inputBuffer;
    
    void pushSamples(const float* samples, int numSamples);
    void analyze();
    const float* getMagnitudes() const { return smoothedMags; }
    
    // Helper
    float binToFrequency(int bin) const;
    int frequencyToBin(float freq) const;
};
```

---

### 2.7 GUI Manager

**Файл:** `src/gui/gui_manager.cpp`

**Ответственность:**
- Управление переходами между Layers
- Координация рендереров
- Обработка input events
- Связь GUI ↔ Engine

**Структура:**
```cpp
class GUIManager {
    LayerManager layerManager;
    SphereRenderer sphereRenderer;
    BrushTrail brushTrail;
    ModuleRenderer moduleRenderer; // Layer 3
    
    void render();
    void handleMouseDown(const MouseEvent& e);
    void handleMouseDrag(const MouseEvent& e);
    void handleMouseWheel(float delta);
    
    void setLayer(int layer);
    int getCurrentLayer() const;
};
```

---

### 2.8 Sphere Renderer

**Файл:** `src/gui/sphere_renderer.cpp`

**Ответственность:**
- Рендеринг 3D-сферы с OpenGL
- Отображение "звезд" (частот)
- Применение карт визуализации
- Instanced rendering

**Структура:**
```cpp
class SphereRenderer {
    GLuint vao, vbo, ebo;
    GLuint starVAO, starVBO;
    ShaderProgram sphereShader;
    ShaderProgram starShader;
    
    Camera camera;
    std::vector<StarInstance> stars; // Positions + colors
    
    void initialize();
    void render(const FFTAnalyzer& fft, VisualizationMap map);
    void updateStars(const float* magnitudes, int numBins);
    void setRotation(const glm::mat4& rotation);
};
```

---

### 2.9 Brush Trail

**Файл:** `src/gui/brush_trail.cpp`

**Ответственность:**
- Визуализация следа кисти при рисовании
- Fade-out анимация
- Разные стили для Воды/Металла

**Структура:**
```cpp
struct TrailPoint {
    glm::vec3 position;
    float age;          // 0.0 (new) → 1.0 (old)
    glm::vec4 color;
};

class BrushTrail {
    std::vector<TrailPoint> points;
    GLuint vao, vbo;
    ShaderProgram trailShader;
    BrushType currentBrush;
    
    void addPoint(const glm::vec3& pos);
    void update(float deltaTime);
    void render();
    void clear();
    void setBrushType(BrushType type);
};
```

---

### 2.10 Layer Manager

**Файл:** `src/gui/layer_manager.cpp`

**Ответственность:**
- Управление текущим Layer (1/2/3)
- Плавные переходы (zoom анимации)
- Определение zoom level

**Структура:**
```cpp
enum class Layer { LAYER_1, LAYER_2, LAYER_3 };

class LayerManager {
    Layer currentLayer = Layer::LAYER_1;
    Layer targetLayer = Layer::LAYER_1;
    
    float zoomLevel = 1.0f;       // 1.0 → 10.0
    float transitionProgress = 0.0f; // 0.0 → 1.0
    
    void setTargetLayer(Layer layer);
    void update(float deltaTime);
    
    bool isTransitioning() const;
    Layer getCurrentLayer() const;
    float getZoomLevel() const;
    
private:
    void updateZoom(float delta);
    Layer determineLayerFromZoom(float zoom);
};
```

---

## 3. DATA FLOW

### 3.1 Audio Processing Flow

```
DAW Host
  ↓
Plugin Processor::processBlock()
  ↓
Audio Engine::process()
  ↓
┌──────────────────┐
│ FFT Analyzer     │ ← Analysis (отдельный поток)
│ Stereo Analyzer  │
└──────────────────┘
  ↓
Stroke Manager::applyStrokes()
  ↓
Module Graph::process()
  ↓
┌─────────────────────────────┐
│ DSP Modules (chain)         │
│  Distortion → Delay → etc.  │
└─────────────────────────────┘
  ↓
Output Buffer
  ↓
DAW Host
```

### 3.2 GUI Rendering Flow

```
GUI Thread (60 fps)
  ↓
GUI Manager::render()
  ↓
Layer Manager::update()
  ↓
┌─────────────────────────────┐
│ Current Layer?              │
├─────────────────────────────┤
│ LAYER_1/2:                  │
│   Sphere Renderer::render() │
│   Brush Trail::render()     │
├─────────────────────────────┤
│ LAYER_3:                    │
│   Module Renderer::render() │
│   Connection Lines          │
└─────────────────────────────┘
  ↓
OpenGL Swap Buffers
```

### 3.3 User Interaction Flow

```
User Input (Mouse/Keyboard)
  ↓
GUI Manager::handleInput()
  ↓
┌────────────────────────────────┐
│ Action Type?                   │
├────────────────────────────────┤
│ Mouse Drag on Sphere:          │
│   → Create Stroke              │
│   → Stroke Manager::addStroke()│
│   → Audio Engine notified      │
├────────────────────────────────┤
│ Mouse Wheel:                   │
│   → Layer Manager::updateZoom()│
│   → Transition to next Layer   │
├────────────────────────────────┤
│ Layer 3 - Draw Connection:     │
│   → Module Graph::connect()    │
│   → Rebuild execution order    │
└────────────────────────────────┘
```

---

## 4. THREADING MODEL

### 4.1 Threads

```
┌──────────────────┐
│ Audio Thread     │ ← Realtime priority, no allocations
│  - processBlock()│
│  - Module Graph  │
└──────────────────┘

┌──────────────────┐
│ GUI Thread       │ ← 60 fps rendering
│  - OpenGL        │
│  - Input events  │
└──────────────────┘

┌──────────────────┐
│ Analysis Thread  │ ← Lower priority
│  - FFT           │
│  - Stereo        │
└──────────────────┘
```

### 4.2 Synchronization

**Lock-free где возможно:**
- FFT результаты → triple buffering
- Stroke list → atomic поинтер swap
- Parameter changes → atomic variables

**Mutex для сложных операций:**
- Module Graph rebuild (редко)
- Preset load/save (не realtime)

---

## 5. MEMORY MANAGEMENT

### 5.1 Allocation Strategy

**Audio Thread:**
- **NO allocations** во время processBlock()
- Pre-allocated buffers
- Object pools для temporary buffers

**GUI Thread:**
- Allocations allowed
- Smart pointers (unique_ptr, shared_ptr)

**Analysis Thread:**
- FFTW wisdom файл (pre-computed plans)
- Reuse buffers

### 5.2 Buffer Management

```cpp
class BufferPool {
    std::vector<AudioBuffer<float>*> freeBuffers;
    std::mutex mutex;
    
    AudioBuffer<float>* acquire(int channels, int samples);
    void release(AudioBuffer<float>* buffer);
};
```

---

## 6. ERROR HANDLING

### 6.1 Strategy

**Audio Thread:**
- NO exceptions (can't throw in realtime)
- Return error codes
- Graceful degradation (bypass processing)

**GUI Thread:**
- Exceptions allowed
- Try-catch blocks
- User notifications

**Logging:**
```cpp
LOG_ERROR("Failed to load preset: {}", filename);
LOG_WARNING("CPU usage high: {}%", cpuUsage);
LOG_INFO("Stroke created: id={}", strokeId);
LOG_DEBUG("FFT bin {}: {} dB", bin, magnitude);
```

### 6.2 Assertions

```cpp
// Debug only
ASSERT(strokeCount <= MAX_STROKES);
ASSERT(buffer.getNumChannels() == 2);

// Runtime checks
if (strokeCount >= MAX_STROKES) {
    LOG_WARNING("Stroke limit reached");
    return false;
}
```

---

## 7. EXTENSION POINTS

### 7.1 Adding New DSP Module

```cpp
// 1. Inherit from DSPModule
class MyNewModule : public DSPModule {
    void process(AudioBuffer<float>& buffer) override {
        // Your DSP code
    }
};

// 2. Register in ModuleFactory
ModuleFactory::registerModule("MyNewModule", 
    []() { return std::make_unique<MyNewModule>(); });

// 3. Add to GUI (Layer 3)
moduleLibrary.addModule({
    .name = "My New Module",
    .color = Color::fromRGB(255, 128, 0),
    .icon = "my_module_icon.png"
});
```

### 7.2 Adding New Visualization Map

```cpp
// 1. Implement analyzer
class MyAnalyzer {
    void analyze(const AudioBuffer<float>& buffer, 
                 float* output);
};

// 2. Register in VisualizationManager
vizManager.registerMap(VisualizationMap::MY_MAP, 
    std::make_unique<MyAnalyzer>());

// 3. Add hotkey mapping
keyMappings[KeyPress::numberKey3] = VisualizationMap::MY_MAP;
```

---

**КОНЕЦ ДОКУМЕНТА**
