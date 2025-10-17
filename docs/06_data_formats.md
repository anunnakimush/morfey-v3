# MORFEY v3 - Форматы данных и сериализация

**Версия:** 1.0  
**Дата:** 14 октября 2025

---

## 1. PRESET FORMAT (.morfey_preset)

### 1.1 Структура файла

**Формат:** JSON  
**Расширение:** `.morfey_preset`  
**Encoding:** UTF-8

```json
{
  "version": "1.0.0",
  "metadata": {
    "name": "My Awesome Preset",
    "author": "Artist Name",
    "created": "2025-10-14T12:00:00Z",
    "modified": "2025-10-14T15:30:00Z",
    "tags": ["ambient", "experimental"],
    "description": "A dreamy soundscape preset"
  },
  "strokes": [
    {
      "id": 0,
      "brushType": "WATER",
      "points": [
        {"x": 0.5, "y": 0.3, "z": 0.8},
        {"x": 0.6, "y": 0.35, "z": 0.75}
      ],
      "intensity": 0.75,
      "moduleGraphId": 1
    }
  ],
  "moduleGraphs": {
    "1": {
      "nodes": [
        {
          "id": 0,
          "type": "Distortion",
          "parameters": {
            "drive": 0.5,
            "type": "Tape",
            "mix": 0.3
          },
          "bypassed": false
        },
        {
          "id": 1,
          "type": "Reverb",
          "parameters": {
            "size": 0.7,
            "decay": 2.5,
            "damping": 0.4,
            "mix": 0.5
          },
          "bypassed": false
        }
      ],
      "connections": [
        {"from": 0, "to": 1}
      ]
    }
  }
}
```

---

### 1.2 Поля описания

#### version (string)
- Формат: "Major.Minor.Patch"
- Пример: "1.0.0"
- Используется для миграции старых пресетов

#### metadata (object)
- **name** (string) - Название пресета
- **author** (string, optional) - Автор
- **created** (ISO 8601 datetime) - Дата создания
- **modified** (ISO 8601 datetime) - Дата изменения
- **tags** (array of strings) - Теги для поиска
- **description** (string, optional) - Описание

#### strokes (array)
Массив активных мазков.

**Stroke object:**
```json
{
  "id": 0,
  "brushType": "WATER" | "METAL",
  "points": [
    {"x": float, "y": float, "z": float}
  ],
  "intensity": float,  // 0.0 - 1.0
  "moduleGraphId": int
}
```

**points** - массив 3D координат на сфере (normalized -1.0 to 1.0)

#### moduleGraphs (object)
Словарь графов модулей, где ключ = moduleGraphId.

**ModuleGraph object:**
```json
{
  "nodes": [...],
  "connections": [...]
}
```

**Node object:**
```json
{
  "id": int,
  "type": string,  // "Distortion", "ToneShaper", "Delay", "Reverb"
  "parameters": {
    "paramName": float
  },
  "bypassed": bool
}
```

**Connection object:**
```json
{
  "from": int,  // source node id
  "to": int     // dest node id
}
```

---

## 2. BRUSH FORMAT (.morfey_brush)

### 2.1 Структура файла

**Формат:** JSON  
**Расширение:** `.morfey_brush`

```json
{
  "version": "1.0.0",
  "name": "Water",
  "type": "WATER",
  "moduleGraph": {
    "nodes": [
      {
        "id": 0,
        "type": "ToneShaper",
        "parameters": {
          "tilt": -6.0,
          "resonance": 0.3,
          "smoothness": 0.8
        }
      },
      {
        "id": 1,
        "type": "Reverb",
        "parameters": {
          "size": 0.3,
          "decay": 0.5,
          "damping": 0.6,
          "mix": 0.2
        }
      }
    ],
    "connections": [
      {"from": 0, "to": 1}
    ]
  },
  "visual": {
    "color": {
      "r": 0.0,
      "g": 1.0,
      "b": 1.0,
      "a": 0.8
    },
    "trailStyle": "soft",
    "trailWidth": 0.05,
    "glowIntensity": 0.7
  }
}
```

---

### 2.2 Поля описания

#### name (string)
Название кисти (уникальное)

#### type (string)
Enum: "WATER" | "METAL" | "CUSTOM"

#### moduleGraph (object)
Такая же структура как в preset

#### visual (object)
Визуальные свойства следа кисти:

**color** (RGBA object):
```json
{
  "r": float,  // 0.0 - 1.0
  "g": float,
  "b": float,
  "a": float   // alpha/opacity
}
```

**trailStyle** (string):
- "soft" - мягкие размытые края
- "sharp" - четкие резкие края
- "sparkle" - с искрами/спеклами

**trailWidth** (float): 0.01 - 0.2 (толщина следа)  
**glowIntensity** (float): 0.0 - 1.0 (интенсивность свечения)

---

## 3. TELEMETRY DATABASE (telemetry.db)

### 3.1 Схема SQLite

```sql
-- Events table
CREATE TABLE events (
    id INTEGER PRIMARY KEY AUTOINCREMENT,
    timestamp INTEGER NOT NULL,  -- Unix timestamp
    event_type TEXT NOT NULL,
    event_data TEXT  -- JSON
);

-- Usage statistics
CREATE TABLE usage_stats (
    id INTEGER PRIMARY KEY AUTOINCREMENT,
    session_id TEXT NOT NULL,
    duration_seconds INTEGER,
    strokes_created INTEGER,
    brushes_used TEXT,  -- JSON array
    layers_visited TEXT, -- JSON array
    cpu_avg REAL,
    cpu_max REAL,
    gpu_fps_avg REAL
);

-- Crashes
CREATE TABLE crashes (
    id INTEGER PRIMARY KEY AUTOINCREMENT,
    timestamp INTEGER NOT NULL,
    version TEXT,
    stack_trace TEXT,
    system_info TEXT  -- JSON
);

-- Indexes
CREATE INDEX idx_events_timestamp ON events(timestamp);
CREATE INDEX idx_events_type ON events(event_type);
```

---

### 3.2 Event Types

**Brush Usage:**
```json
{
  "event_type": "brush_used",
  "event_data": {
    "brushType": "WATER",
    "layer": 1,
    "duration_ms": 150,
    "strokeLength": 2.5
  }
}
```

**Layer Navigation:**
```json
{
  "event_type": "layer_changed",
  "event_data": {
    "from": 1,
    "to": 2,
    "method": "zoom"
  }
}
```

**Module Connection:**
```json
{
  "event_type": "modules_connected",
  "event_data": {
    "fromType": "Distortion",
    "toType": "Reverb",
    "layer": 3
  }
}
```

---

## 4. LOG FORMAT (morfey_v3.log)

### 4.1 Формат строк

```
[TIMESTAMP] [LEVEL] [SOURCE] Message
```

**Пример:**
```
[2025-10-14 12:34:56.789] [INFO] [AudioEngine] Initialized with sampleRate=44100, blockSize=512
[2025-10-14 12:34:57.123] [DEBUG] [FFTAnalyzer] FFT plan created successfully
[2025-10-14 12:35:00.456] [WARNING] [StrokeManager] Approaching stroke limit (18/20)
[2025-10-14 12:35:10.789] [ERROR] [ModuleGraph] Cycle detected in graph, connection rejected
```

---

### 4.2 Log Levels

**DEBUG:**
- Детальная информация для разработки
- FFT bins, parameter changes, buffer sizes

**INFO:**
- Нормальные операции
- Initialization, stroke creation, preset loading

**WARNING:**
- Потенциальные проблемы
- High CPU usage, approaching limits

**ERROR:**
- Ошибки требующие внимания
- Failed operations, invalid data

---

## 5. PROFILING EXPORT (Chrome Tracing)

### 5.1 Формат .json

**Формат:** Chrome Trace Event Format  
**Расширение:** `.json`

```json
{
  "traceEvents": [
    {
      "name": "processBlock",
      "cat": "audio",
      "ph": "B",
      "ts": 1000000,
      "pid": 1,
      "tid": 1
    },
    {
      "name": "processBlock",
      "cat": "audio",
      "ph": "E",
      "ts": 1000500,
      "pid": 1,
      "tid": 1
    },
    {
      "name": "FFT Analyze",
      "cat": "analysis",
      "ph": "X",
      "ts": 1001000,
      "dur": 200,
      "pid": 1,
      "tid": 2
    }
  ],
  "displayTimeUnit": "ms"
}
```

---

### 5.2 Event Types

**ph (Phase):**
- "B" - Begin event
- "E" - End event
- "X" - Complete event (duration included)

**cat (Category):**
- "audio" - Audio thread events
- "gui" - GUI rendering
- "analysis" - FFT/Stereo analysis

---

## 6. VERSION MIGRATION

### 6.1 Миграция с 1.0.0 → 1.1.0

**Изменения:**
- Добавлено поле `strokes[].color` (optional)
- Добавлен новый тип модуля "Chorus"

**Алгоритм:**
```cpp
json migrate_1_0_to_1_1(const json& old) {
    json result = old;
    result["version"] = "1.1.0";
    
    // Strokes теперь могут иметь цвет
    for (auto& stroke : result["strokes"]) {
        if (!stroke.contains("color")) {
            stroke["color"] = nullptr; // Default
        }
    }
    
    return result;
}
```

---

### 6.2 Version Detection

```cpp
std::string detectVersion(const json& data) {
    if (data.contains("version")) {
        return data["version"].get<std::string>();
    }
    
    // Legacy format detection
    if (data.contains("strokes") && 
        data["strokes"][0].contains("points")) {
        return "1.0.0";
    }
    
    throw std::runtime_error("Unknown preset format");
}
```

---

## 7. BINARY CACHE (Optional)

### 7.1 FFT Wisdom File

**Файл:** `fftw_wisdom.dat`  
**Формат:** Binary (FFTW format)

```cpp
// Save wisdom
fftwf_export_wisdom_to_filename("fftw_wisdom.dat");

// Load wisdom
fftwf_import_wisdom_from_filename("fftw_wisdom.dat");
```

**Цель:** Ускорение создания FFT plans при запуске плагина.

---

### 7.2 Shader Cache

**Файл:** `shader_cache.bin`  
**Формат:** Binary

Кешированные скомпилированные OpenGL шейдеры для быстрой загрузки.

---

## 8. UTILITIES

### 8.1 JSON Schema Validation

**Используется:** nlohmann/json + custom validator

```cpp
bool validatePreset(const json& data) {
    // Check required fields
    if (!data.contains("version") || 
        !data.contains("strokes") ||
        !data.contains("moduleGraphs")) {
        return false;
    }
    
    // Validate version format
    std::regex versionRegex(R"(\d+\.\d+\.\d+)");
    if (!std::regex_match(data["version"].get<std::string>(), 
                          versionRegex)) {
        return false;
    }
    
    // Validate strokes
    for (const auto& stroke : data["strokes"]) {
        if (!stroke.contains("id") || 
            !stroke.contains("brushType") ||
            !stroke.contains("intensity")) {
            return false;
        }
        
        float intensity = stroke["intensity"];
        if (intensity < 0.0f || intensity > 1.0f) {
            return false;
        }
    }
    
    return true;
}
```

---

### 8.2 Pretty Print

```cpp
// Save with indentation для читаемости
void savePreset(const json& data, const std::string& filepath) {
    std::ofstream file(filepath);
    file << data.dump(2); // 2 spaces indentation
}

// Compact save для production
void savePresetCompact(const json& data, const std::string& filepath) {
    std::ofstream file(filepath);
    file << data.dump(); // No whitespace
}
```

---

**КОНЕЦ ДОКУМЕНТА**
