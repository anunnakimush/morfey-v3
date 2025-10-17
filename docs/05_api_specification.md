# MORFEY v3 - API Спецификация

**Версия:** 1.0  
**Дата:** 14 октября 2025

---

## 1. AUDIO ENGINE API

### 1.1 AudioEngine

**Заголовок:** `include/morfey/engine/audio_engine.h`

```cpp
class AudioEngine {
public:
    // Initialization
    void prepare(double sampleRate, int maxBlockSize);
    void release();
    
    // Audio processing
    void process(AudioBuffer<float>& buffer);
    
    // Stroke management
    int addStroke(const Stroke& stroke);
    void removeStroke(int strokeId);
    void updateStrokeIntensity(int strokeId, float intensity);
    std::vector<Stroke> getActiveStrokes() const;
    
    // Analysis data (thread-safe)
    const float* getFFTMagnitudes() const;
    const float* getStereoWidths() const;
    
    // Performance metrics
    float getCPUUsage() const;
    int getLatencySamples() const;
};
```

---

### 1.2 ModuleGraph

**Заголовок:** `include/morfey/engine/module_graph.h`

```cpp
class ModuleGraph {
public:
    // Node management
    int addNode(std::unique_ptr<DSPModule> module);
    void removeNode(int nodeId);
    
    // Connection management
    bool connect(int fromNode, int toNode);
    void disconnect(int fromNode, int toNode);
    bool isConnected(int fromNode, int toNode) const;
    
    // Graph operations
    void process(AudioBuffer<float>& buffer);
    void reset();
    bool validate() const; // Check for cycles
    
    // Serialization
    json serialize() const;
    static std::unique_ptr<ModuleGraph> deserialize(const json& data);
    
    // Query
    std::vector<int> getNodeIDs() const;
    DSPModule* getModule(int nodeId);
    std::vector<Connection> getAllConnections() const;
    
private:
    struct Node {
        int id;
        std::unique_ptr<DSPModule> module;
        std::vector<int> inputs;
        std::vector<int> outputs;
        AudioBuffer<float> outputBuffer;
    };
    
    std::unordered_map<int, Node> nodes;
    std::vector<int> executionOrder;
    int nextNodeId = 0;
    
    void topologicalSort();
    bool detectCycle() const;
};
```

---

### 1.3 DSPModule (Base Interface)

**Заголовок:** `include/morfey/dsp/dsp_module.h`

```cpp
class DSPModule {
public:
    virtual ~DSPModule() = default;
    
    // Core processing
    virtual void prepare(double sampleRate, int maxBlockSize) = 0;
    virtual void process(AudioBuffer<float>& buffer) = 0;
    virtual void reset() = 0;
    
    // Parameters
    struct ParameterInfo {
        std::string name;
        float minValue;
        float maxValue;
        float defaultValue;
        std::string units;
    };
    
    virtual std::vector<ParameterInfo> getParameters() const = 0;
    virtual void setParameter(int paramId, float value) = 0;
    virtual float getParameter(int paramId) const = 0;
    
    // Properties
    virtual std::string getName() const = 0;
    virtual int getLatencySamples() const { return 0; }
    virtual bool isBypassed() const { return bypassed; }
    virtual void setBypassed(bool shouldBypass) { bypassed = shouldBypass; }
    
    // Serialization
    virtual json serialize() const;
    virtual void deserialize(const json& data);
    
protected:
    bool bypassed = false;
    double sampleRate = 44100.0;
    int maxBlockSize = 512;
};
```

---

## 2. GUI API

### 2.1 GUIManager

**Заголовок:** `include/morfey/gui/gui_manager.h`

```cpp
class GUIManager {
public:
    // Initialization
    void initialize();
    void shutdown();
    
    // Rendering
    void render();
    void setSize(int width, int height);
    
    // Input handling
    void handleMouseDown(const MouseEvent& e);
    void handleMouseUp(const MouseEvent& e);
    void handleMouseDrag(const MouseEvent& e);
    void handleMouseWheel(float delta);
    void handleKeyPress(const KeyPress& key);
    
    // Layer management
    void setLayer(Layer layer);
    Layer getCurrentLayer() const;
    bool isTransitioning() const;
    
    // Data binding
    void setFFTData(const float* magnitudes, int numBins);
    void setStereoData(const float* widths, int numBands);
    void setActiveStrokes(const std::vector<Stroke>& strokes);
    
    // Callbacks
    std::function<void(const Stroke&)> onStrokeCreated;
    std::function<void(int, int)> onModulesConnected;
    std::function<void(int)> onModuleSelected;
};
```

---

### 2.2 LayerManager

**Заголовок:** `include/morfey/gui/layer_manager.h`

```cpp
enum class Layer { LAYER_1, LAYER_2, LAYER_3 };

class LayerManager {
public:
    // Navigation
    void setTargetLayer(Layer layer);
    void updateZoom(float delta); // From mouse wheel
    void update(float deltaTime);
    
    // Query state
    Layer getCurrentLayer() const;
    Layer getTargetLayer() const;
    float getZoomLevel() const;        // 1.0 - 10.0
    float getTransitionProgress() const; // 0.0 - 1.0
    bool isTransitioning() const;
    
    // Configuration
    void setTransitionDuration(float seconds);
    void setZoomThresholds(float layer2Threshold, float layer3Threshold);
    
private:
    Layer currentLayer = Layer::LAYER_1;
    Layer targetLayer = Layer::LAYER_1;
    float zoomLevel = 1.0f;
    float transitionProgress = 0.0f;
    float transitionDuration = 0.4f;
};
```

---

### 2.3 SphereRenderer

**Заголовок:** `include/morfey/gui/sphere_renderer.h`

```cpp
enum class VisualizationMap {
    AMPLITUDE,
    STEREO_WIDTH
};

class SphereRenderer {
public:
    // Initialization
    void initialize();
    void shutdown();
    
    // Rendering
    void render(const Camera& camera);
    
    // Data updates
    void updateFFTData(const float* magnitudes, int numBins);
    void updateStereoData(const float* widths, int numBands);
    void setVisualizationMap(VisualizationMap map);
    
    // Camera control
    void setRotation(const glm::quat& rotation);
    void setZoom(float zoom);
    
    // Raycasting (для определения клика на сфере)
    std::optional<glm::vec3> raycast(const glm::vec2& screenPos) const;
    
private:
    struct StarInstance {
        glm::vec3 position;
        glm::vec4 color;
        float size;
    };
    
    std::vector<StarInstance> stars;
    GLuint sphereVAO, sphereVBO;
    GLuint starsVAO, starsVBO;
    ShaderProgram sphereShader;
    ShaderProgram starsShader;
};
```

---

## 3. DATA STRUCTURES

### 3.1 Stroke

**Заголовок:** `include/morfey/common/stroke.h`

```cpp
enum class BrushType {
    WATER,
    METAL
};

struct Stroke {
    int id;
    BrushType brushType;
    std::vector<glm::vec3> points;  // 3D coordinates on sphere
    float intensity;                // 0.0 - 1.0
    int moduleGraphId;              // Reference to DSP chain
    
    // Serialization
    json serialize() const;
    static Stroke deserialize(const json& data);
    
    // Utilities
    glm::vec3 getCenter() const;
    float getLength() const;
    bool containsPoint(const glm::vec3& point, float threshold) const;
};
```

---

### 3.2 Connection

**Заголовок:** `include/morfey/common/connection.h`

```cpp
struct Connection {
    int fromNode;
    int toNode;
    float strength;  // 0.0 - 1.0 (для визуализации)
    
    // Modulation (future)
    bool hasModulator = false;
    ModulatorType modulatorType;
    
    json serialize() const;
    static Connection deserialize(const json& data);
};
```

---

### 3.3 AudioBuffer

**Заголовок:** `include/morfey/common/audio_buffer.h`

```cpp
template <typename SampleType>
class AudioBuffer {
public:
    AudioBuffer(int numChannels, int numSamples);
    ~AudioBuffer();
    
    // Access
    SampleType* getWritePointer(int channel);
    const SampleType* getReadPointer(int channel) const;
    
    // Properties
    int getNumChannels() const;
    int getNumSamples() const;
    
    // Operations
    void clear();
    void clear(int channel);
    void addFrom(int destChannel, const AudioBuffer& source, 
                 int sourceChannel, float gain = 1.0f);
    void copyFrom(int destChannel, const AudioBuffer& source, 
                  int sourceChannel);
    
    // Utilities
    float getRMSLevel(int channel) const;
    float getMagnitude(int channel) const;
    
private:
    std::vector<std::vector<SampleType>> data;
    int numChannels;
    int numSamples;
};
```

---

## 4. SERIALIZATION API

### 4.1 PresetManager

**Заголовок:** `include/morfey/serialization/preset_manager.h`

```cpp
struct Preset {
    std::string version;  // "1.0.0"
    std::vector<Stroke> strokes;
    std::unordered_map<int, json> moduleGraphs; // brushId -> graph
    json metadata;
    
    json serialize() const;
    static Preset deserialize(const json& data);
};

class PresetManager {
public:
    // Save/Load
    bool savePreset(const Preset& preset, const std::string& filepath);
    std::optional<Preset> loadPreset(const std::string& filepath);
    
    // Validation
    bool validatePreset(const json& data) const;
    std::string getVersion(const json& data) const;
    
    // Migration (для backwards compatibility)
    json migrateFromVersion(const json& oldData, 
                           const std::string& fromVersion);
};
```

---

### 4.2 BrushManager

**Заголовок:** `include/morfey/serialization/brush_manager.h`

```cpp
struct BrushDefinition {
    std::string name;
    BrushType type;
    json moduleGraph;
    struct {
        glm::vec4 color;
        std::string trailStyle; // "soft", "sharp"
    } visual;
    
    json serialize() const;
    static BrushDefinition deserialize(const json& data);
};

class BrushManager {
public:
    // Load/Save brushes
    void loadBrush(const std::string& filepath);
    void saveBrush(const BrushDefinition& brush, 
                   const std::string& filepath);
    
    // Built-in brushes
    BrushDefinition getWaterBrush() const;
    BrushDefinition getMetalBrush() const;
    
    // Registry
    void registerBrush(const BrushDefinition& brush);
    std::vector<BrushDefinition> getAllBrushes() const;
    std::optional<BrushDefinition> getBrush(const std::string& name) const;
};
```

---

## 5. ANALYSIS API

### 5.1 FFTAnalyzer

**Заголовок:** `include/morfey/analysis/fft_analyzer.h`

```cpp
class FFTAnalyzer {
public:
    static constexpr int FFT_SIZE = 2048;
    static constexpr int NUM_BINS = 1024;
    
    // Initialization
    void prepare(double sampleRate);
    void shutdown();
    
    // Processing
    void pushSamples(const float* samples, int numSamples);
    bool isReadyToAnalyze() const;
    void analyze();
    
    // Results (thread-safe)
    const float* getMagnitudes() const;
    const float* getPhases() const;
    
    // Utilities
    float binToFrequency(int bin) const;
    int frequencyToBin(float freq) const;
    float getMagnitudeAtFrequency(float freq) const;
    
private:
    fftwf_plan fftPlan;
    fftwf_complex* fftOutput;
    float* window;
    float* magnitudes;
    float* smoothedMagnitudes;
    CircularBuffer inputBuffer;
    std::atomic<const float*> magnitudesPtr; // For thread-safety
};
```

---

### 5.2 StereoAnalyzer

**Заголовок:** `include/morfey/analysis/stereo_analyzer.h`

```cpp
class StereoAnalyzer {
public:
    static constexpr int NUM_BANDS = 48; // 4 per octave
    
    void prepare(double sampleRate);
    void analyze(const float* left, const float* right, int numSamples);
    
    // Results
    const float* getStereoWidths() const;  // Per band
    const float* getCorrelations() const;  // Per band
    
    // Utilities
    float getOverallWidth() const;
    float getOverallCorrelation() const;
    bool hasPhaseIssues() const;
    
private:
    FFTAnalyzer fftLeft, fftRight;
    float stereoWidths[NUM_BANDS];
    float correlations[NUM_BANDS];
    
    void calculateWidthPerBand();
};
```

---

## 6. PROFILING & DEBUG API

### 6.1 Profiler

**Заголовок:** `include/morfey/utils/profiler.h`

```cpp
class Profiler {
public:
    // Singleton
    static Profiler& getInstance();
    
    // Timing
    void beginSection(const std::string& name);
    void endSection(const std::string& name);
    
    // Scoped timing
    struct ScopedTimer {
        ScopedTimer(const std::string& name);
        ~ScopedTimer();
    private:
        std::string sectionName;
        std::chrono::high_resolution_clock::time_point startTime;
    };
    
    // Results
    float getSectionTime(const std::string& name) const; // in ms
    std::vector<std::pair<std::string, float>> getAllSections() const;
    
    // Export
    void exportToTracyFormat(const std::string& filepath);
    void exportToCSV(const std::string& filepath);
    
    // Control
    void reset();
    void setEnabled(bool enabled);
};

// Convenience macro
#define PROFILE_SCOPE(name) \
    Profiler::ScopedTimer _profiler_##__LINE__(name)
```

---

### 6.2 Logger

**Заголовок:** `include/morfey/utils/logger.h`

```cpp
enum class LogLevel {
    DEBUG,
    INFO,
    WARNING,
    ERROR
};

class Logger {
public:
    static Logger& getInstance();
    
    // Logging
    void log(LogLevel level, const std::string& message);
    
    template<typename... Args>
    void log(LogLevel level, const std::string& format, Args&&... args) {
        log(level, fmt::format(format, std::forward<Args>(args)...));
    }
    
    // Configuration
    void setLevel(LogLevel minLevel);
    void setOutputFile(const std::string& filepath);
    void enableConsoleOutput(bool enabled);
    
    // Rotation
    void setMaxFileSize(size_t bytes);
    void setMaxFiles(int count);
};

// Convenience macros
#define LOG_DEBUG(...) Logger::getInstance().log(LogLevel::DEBUG, __VA_ARGS__)
#define LOG_INFO(...)  Logger::getInstance().log(LogLevel::INFO, __VA_ARGS__)
#define LOG_WARNING(...) Logger::getInstance().log(LogLevel::WARNING, __VA_ARGS__)
#define LOG_ERROR(...) Logger::getInstance().log(LogLevel::ERROR, __VA_ARGS__)
```

---

### 6.3 PerformanceMonitor

**Заголовок:** `include/morfey/utils/performance_monitor.h`

```cpp
class PerformanceMonitor {
public:
    // Metrics
    float getCPUUsage() const;        // 0.0 - 1.0
    float getGPUFramerate() const;    // fps
    int getBufferUnderruns() const;   // count
    size_t getMemoryUsage() const;    // bytes
    
    // Audio specific
    float getAudioThreadLoad() const; // 0.0 - 1.0
    int getCurrentLatency() const;    // samples
    
    // Update (вызывать каждый кадр)
    void update();
    void recordBufferProcess(double timeInMs);
    void recordBufferUnderrun();
    
    // Export
    json getSnapshot() const;
};
```

---

## 7. UTILITY API

### 7.1 MathUtils

**Заголовок:** `include/morfey/utils/math_utils.h`

```cpp
namespace MathUtils {
    // Conversions
    float dBToLinear(float dB);
    float linearToDb(float linear);
    float frequencyToMel(float freq);
    float melToFrequency(float mel);
    
    // Interpolation
    float lerp(float a, float b, float t);
    float smoothstep(float edge0, float edge1, float x);
    
    // Clamping
    template<typename T>
    T clamp(T value, T min, T max);
    
    // Fast approximations
    float fastTanh(float x);
    float fastExp(float x);
    float fastLog(float x);
    
    // SIMD helpers (SSE)
    __m128 fastTanhSSE(__m128 x);
}
```

---

## 8. CALLBACKS & EVENTS

### 8.1 AudioEngineListener

```cpp
class AudioEngineListener {
public:
    virtual ~AudioEngineListener() = default;
    
    virtual void onStrokeAdded(int strokeId) {}
    virtual void onStrokeRemoved(int strokeId) {}
    virtual void onStrokeUpdated(int strokeId) {}
    virtual void onCPUOverload() {}
};
```

### 8.2 GUIListener

```cpp
class GUIListener {
public:
    virtual ~GUIListener() = default;
    
    virtual void onLayerChanged(Layer newLayer) {}
    virtual void onStrokeDrawn(const Stroke& stroke) {}
    virtual void onModuleSelected(int moduleId) {}
    virtual void onConnectionCreated(int fromNode, int toNode) {}
};
```

---

**КОНЕЦ ДОКУМЕНТА**
