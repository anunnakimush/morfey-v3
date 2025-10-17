# MORFEY v3 - Технологический стек

**Версия:** 1.0  
**Дата:** 14 октября 2025

---

## 1. ОСНОВНОЙ СТЕК

### 1.1 VST3 Plugin Framework
**Steinberg VST3 SDK 3.7.7+**
- **Плюсы:**
  - Официальный SDK от Steinberg
  - Нативная реализация без оберток
  - Полный контроль над кодом
  - Бесплатная лицензия (Proprietary Steinberg)
  - Меньший размер бинарника
- **Минусы:**
  - Требует больше boilerplate кода
  - Нужно самостоятельно реализовывать IAudioProcessor и IEditController
- **Компоненты:**
  - pluginterfaces/ - интерфейсы VST3
  - public.sdk/ - базовые классы
  - base/ - утилиты

**Решение:** VST3 SDK 3.7.7+ (прямая реализация)

### 1.2 Window Management & Input
**GLFW 3.3+**
- Создание OpenGL окна
- Обработка input (мышь, клавиатура)
- Кроссплатформенность
- Легковесная библиотека
- MIT лицензия

**GLAD (OpenGL Loader)**
- Загрузка OpenGL функций
- Поддержка OpenGL 3.3+
- Header-only после генерации
- Public Domain

### 1.3 3D Графика
**OpenGL 3.3+ Core Profile**
- Прямое использование OpenGL API
- Поддержка всех GPU
- Достаточно для 3D-сферы
- Instanced rendering для звезд
- Shader pipeline (GLSL)

**Альтернатива:** Vulkan (избыточная сложность для прототипа)

### 1.4 GUI Controls
**Dear ImGui 1.89+**
- Immediate mode GUI
- Легковесная (header + implementation)
- Отлично для debug и utility UI
- MIT лицензия
- Поддержка кастомных виджетов

### 1.5 DSP Обработка
**Чистый C++17/20 + Специализированные библиотеки**
- Собственные DSP модули (distortion, filters, delay, reverb)
- SIMD оптимизации (SSE/AVX)
- Lock-free структуры для realtime

**Дополнительные библиотеки:**
- **FFTW3 3.3.10** - быстрое FFT (GPL-2.0)
- **libsamplerate 0.2.2** - качественный resampling (BSD-2-Clause)

### 1.6 Сериализация
**nlohmann/json**
- Header-only библиотека
- Простой API
- Поддержка вложенных структур

### 1.7 Логирование
**spdlog**
- Быстрое
- Rotating файлы
- Уровни логов
- Форматирование

### 1.8 Профилирование
**Tracy Profiler**
- Realtime визуализация
- CPU + GPU + Memory
- Экспорт в Chrome Tracing
- Минимальный overhead

---

## 2. ВСПОМОГАТЕЛЬНЫЕ БИБЛИОТЕКИ

### 2.1 Математика
**GLM (OpenGL Mathematics)**
- Векторы, матрицы для 3D
- SIMD оптимизации
- Header-only

### 2.2 Телеметрия
**SQLite3**
- Легковесная БД
- Без сервера
- SQL интерфейс

### 2.3 Тестирование
**Catch2**
- Простой синтаксис
- BDD стиль
- Header-only

### 2.4 Audio I/O (для тестирования)
**RtAudio 5.2+**
- Standalone тестирование DSP модулей
- Кроссплатформенность
- Простой API
- MIT лицензия

**Примечание:** В VST3 плагине audio I/O обеспечивается самим VST3 SDK и DAW хостом.

---

## 3. АРХИТЕКТУРА КОДА

### 3.1 Язык
**C++17**
- Modern C++ (smart pointers, auto, lambdas)
- Совместимость с VST3 SDK
- RAII для управления ресурсами

### 3.2 Компилятор
**MSVC 2022** (Windows)
- Лучшая интеграция с Visual Studio
- Поддержка C++17/20
- Оптимизатор

### 3.3 Build System
**CMake 3.20+**
- Генерация Visual Studio проектов
- Управление зависимостями
- Кроссплатформенность

### 3.4 Version Control
**Git + GitHub**
- Стандарт индустрии
- CI/CD интеграция

---

## 4. СТРУКТУРА ПРОЕКТА

```
morfey_v3/
├── CMakeLists.txt
├── README.md
├── LICENSE
├── .gitignore
│
├── src/
│   ├── vst3/                # VST3 SDK integration
│   │   ├── processor.cpp    # VST3 IAudioProcessor implementation
│   │   ├── controller.cpp   # VST3 IEditController implementation
│   │   ├── factory.cpp      # Plugin factory
│   │   └── vst3_wrapper.cpp # Glue code
│   ├── engine/              # DSP engine
│   │   ├── audio_processor.cpp
│   │   ├── module_graph.cpp
│   │   └── stroke_manager.cpp
│   ├── dsp/                 # DSP modules (чистый C++)
│   │   ├── distortion.cpp
│   │   ├── tone_shaper.cpp
│   │   ├── delay.cpp
│   │   ├── reverb.cpp
│   │   ├── filters.cpp      # Custom IIR/FIR filters
│   │   └── simd_utils.cpp   # SSE/AVX optimizations
│   ├── gui/                 # GLFW + ImGui + OpenGL
│   │   ├── window.cpp       # GLFW window management
│   │   ├── sphere_renderer.cpp
│   │   ├── layer_manager.cpp
│   │   ├── brush_trail.cpp
│   │   └── ui_controls.cpp  # ImGui widgets
│   ├── analysis/            # FFT, Mid-Side
│   │   ├── fft_analyzer.cpp
│   │   └── stereo_analyzer.cpp
│   ├── serialization/       # Пресеты
│   │   ├── preset_manager.cpp
│   │   └── brush_loader.cpp
│   └── utils/               # Утилиты
│       ├── logger.cpp
│       ├── profiler.cpp
│       ├── math_utils.cpp
│       └── lockfree_queue.cpp # Для audio thread
│
├── include/                 # Headers
│   └── morfey/
│       ├── vst3/
│       ├── engine/
│       ├── dsp/
│       ├── gui/
│       └── utils/
│
├── resources/               # Ассеты
│   ├── shaders/
│   │   ├── sphere.vert
│   │   ├── sphere.frag
│   │   └── trails.geom
│   ├── presets/
│   │   ├── water.morfey_brush
│   │   └── metal.morfey_brush
│   └── fonts/               # Для ImGui
│
├── tests/                   # Unit tests
│   ├── dsp_tests.cpp
│   ├── graph_tests.cpp
│   └── serialization_tests.cpp
│
├── docs/                    # Документация
│   ├── 01_technical_specification.md
│   ├── 02_technology_stack.md
│   ├── 03_dsp_algorithms.md
│   ├── 04_architecture.md
│   └── 05_api_specification.md
│
├── third_party/             # Внешние библиотеки
│   ├── vst3sdk/             # Steinberg VST3 SDK
│   ├── glfw/                # Window management
│   ├── glad/                # OpenGL loader
│   ├── imgui/               # GUI library
│   ├── libsamplerate/       # Resampling
│   ├── fftw3/               # FFT
│   ├── nlohmann_json/       # JSON
│   ├── spdlog/              # Logging
│   └── tracy/               # Profiling
│
└── build/                   # Сборка (git ignore)
```

---

## 5. ЗАВИСИМОСТИ И ЛИЦЕНЗИИ

| Библиотека | Версия | Лицензия | Назначение |
|------------|--------|----------|------------|
| VST3 SDK | 3.7.7 | Proprietary (Steinberg) | Plugin format |
| GLFW | 3.3.8 | Zlib | Window & input |
| GLAD | 2.0 | Public Domain | OpenGL loader |
| Dear ImGui | 1.89 | MIT | GUI controls |
| FFTW3 | 3.3.10 | GPL-2.0 | FFT анализ |
| libsamplerate | 0.2.2 | BSD-2-Clause | Resampling |
| RtAudio | 5.2.0 | MIT | Audio I/O (testing) |
| nlohmann/json | 3.11.2 | MIT | Сериализация |
| spdlog | 1.12.0 | MIT | Логирование |
| Tracy | 0.10 | BSD-3-Clause | Профилирование |
| GLM | 0.9.9.8 | MIT | Математика 3D |
| SQLite3 | 3.43.0 | Public Domain | Телеметрия |
| Catch2 | 3.4.0 | BSL-1.0 | Тестирование |

**Совместимость лицензий:**
- Прототип: GPL-2.0 (из-за FFTW3)
- Коммерческая версия: Требует замены FFTW3 на коммерческую альтернативу (например, Intel MKL, KissFFT или собственная реализация)

---

## 6. СИСТЕМНЫЕ ТРЕБОВАНИЯ

### 6.1 Разработка
**Минимум:**
- Windows 10 x64
- Visual Studio 2022 Community
- 8 GB RAM
- 10 GB свободного места

**Рекомендуется:**
- Windows 11 x64
- Visual Studio 2022 Professional
- 16 GB RAM
- SSD

### 6.2 Запуск плагина
**Минимум:**
- Windows 10 (1809+)
- Intel i5 8th gen / AMD Ryzen 2600
- 4 GB RAM
- GPU с OpenGL 3.3+ (Intel UHD 630 / GTX 1050)
- VST3 host (DAW)

**Рекомендуется:**
- Windows 11
- Intel i5 10th gen / AMD Ryzen 3600
- 8 GB RAM
- GTX 1060 / RX 580

---

## 7. ИНСТРУМЕНТЫ РАЗРАБОТКИ

### 7.1 IDE
**Visual Studio 2022**
- Лучший C++ debugger
- Profiler встроенный
- IntelliSense

### 7.2 Debugging
- Visual Studio Debugger
- RenderDoc (для OpenGL)
- Tracy Profiler (realtime)

### 7.3 Version Control
- Git (командная строка)
- GitHub Desktop (GUI)

### 7.4 Тестирование плагина
**DAW для тестов:**
- Reaper (бесплатная пробная версия)
- Ableton Live (Trial)
- FL Studio (Trial)

**VST3 Validator:**
- validator.exe из VST3 SDK
- moduleinfotool.exe (VST3 SDK)

**Standalone тестирование:**
- Собственный standalone хост на RtAudio для быстрого тестирования DSP без DAW

---

## 8. CI/CD (Будущее)

### 8.1 GitHub Actions
- Автоматическая сборка на commit
- Запуск unit tests
- Генерация релизов

### 8.2 Артефакты
- VST3 binary (.vst3)
- Debug symbols (.pdb)
- Инсталлятор (NSIS / InnoSetup)

---

**КОНЕЦ ДОКУМЕНТА**
