# MORFEY v3 - Прототип MVP

Аудио плагин VST3 с 3D-визуализацией и интерактивным редактированием звука через систему кистей.

**Версия:** 1.0 (Prototype)  
**Дата:** 15 октября 2025  
**Статус:** ✅ Структура готова → 🚧 Разработка началась

---

## 📋 Обзор документации

Вся техническая документация находится в папке `docs/`:

### Основные документы:

1. **[01_technical_specification.md](docs/01_technical_specification.md)**
   - Техническое задание (ТЗ)
   - Функциональные требования
   - Критерии приемки
   - Этапы разработки (12 недель)

2. **[02_technology_stack.md](docs/02_technology_stack.md)**
   - Выбранные технологии
   - JUCE Framework
   - OpenGL визуализация
   - Библиотеки и зависимости

3. **[03_dsp_algorithms.md](docs/03_dsp_algorithms.md)**
   - Алгоритмы DSP-модулей
   - Distortion, Tone-Shaper, Delay, Reverb
   - Кисти Вода/Металл (цепочки эффектов)
   - FFT и Stereo анализ

4. **[04_architecture.md](docs/04_architecture.md)**
   - Архитектура системы
   - Диаграммы компонентов
   - Data flow
   - Threading model

5. **[05_api_specification.md](docs/05_api_specification.md)**
   - API всех модулей
   - Интерфейсы классов
   - Callbacks и events
   - Extension points

6. **[06_data_formats.md](docs/06_data_formats.md)**
   - Форматы файлов
   - `.morfey_preset` - пресеты
   - `.morfey_brush` - кисти
   - Сериализация (JSON)
   - Версионность

7. **[07_wireframes_mockups.md](docs/07_wireframes_mockups.md)**
   - Wireframes интерфейса
   - ASCII mockups для всех Layers
   - Цветовая схема
   - Interaction flows

---

## 🎯 Ключевые особенности MVP

### Три уровня (Layers)

**Layer 1 - Основа:**
- 3D-сфера с визуализацией спектра
- 2 карты: Amplitude + Stereo Width
- 2 кисти: Вода (смягчение) + Металл (резкость)
- Макс. 20 мазков

**Layer 2 - Детализация:**
- Zoom 300-800%
- Микро-мазки для точной работы
- Surgical precision

**Layer 3 - Модули:**
- 4 DSP-модуля: Distortion, Tone-Shaper, Delay, Reverb
- Кисть связей для создания цепочек
- Параллельные цепочки (branching)
- Создание кастомных кистей

---

## 🛠️ Технологический стек

```
Language:       C++17
Framework:      JUCE 7.x
Graphics:       OpenGL 3.3+
DSP:            JUCE DSP + Custom
FFT:            FFTW3
Serialization:  nlohmann/json
Logging:        spdlog
Profiling:      Tracy Profiler
Build:          CMake 3.20+
Platform:       Windows 10/11 (x64)
Format:         VST3
```

---

## 📁 Структура проекта

```
morfey_v3/
├── docs/                   # Документация
│   ├── 01_technical_specification.md
│   ├── 02_technology_stack.md
│   ├── 03_dsp_algorithms.md
│   ├── 04_architecture.md
│   ├── 05_api_specification.md
│   ├── 06_data_formats.md
│   └── 07_wireframes_mockups.md
│
├── src/                    # Исходный код (будет создан)
│   ├── plugin/            # VST3 entry point
│   ├── engine/            # Audio engine + Module Graph
│   ├── dsp/               # DSP модули
│   ├── gui/               # OpenGL визуализация
│   ├── analysis/          # FFT, Stereo analyzer
│   ├── serialization/     # Presets, Brushes
│   └── utils/             # Logger, Profiler, Math
│
├── include/               # Headers (будет создан)
├── resources/             # Шейдеры, пресеты (будет создан)
├── tests/                 # Unit tests (будет создан)
├── third_party/           # Внешние библиотеки (будет добавлен)
├── build/                 # Сборка (git ignore)
│
├── CMakeLists.txt         # Будет создан
├── README.md              # Этот файл
└── LICENSE                # Будет добавлена
```

---

## 🚀 План разработки (12 недель)

### Этап 1: Фундамент (2 недели)
- [ ] Настройка CMake проекта
- [ ] Интеграция JUCE + VST3 SDK
- [ ] Базовая аудио обработка (bypass)
- [ ] Простейшая GUI (пустое окно)
- [ ] Логирование (spdlog)
- [ ] Профилирование (Tracy)

### Этап 2: DSP-ядро (2 недели)
- [ ] Реализация 4 DSP-модулей
  - [ ] Distortion (Tape/Tube/Fold)
  - [ ] Tone-Shaper (Tilt/Resonance/Smoothness)
  - [ ] Delay (Time/Feedback/Filter)
  - [ ] Reverb (Freeverb-based)
- [ ] Module Graph (routing)
- [ ] Параметры модулей
- [ ] Сериализация цепочек

### Этап 3: Визуализация (3 недели)
- [ ] OpenGL контекст (JUCE)
- [ ] 3D-сфера с шейдерами
- [ ] FFT Analyzer (FFTW3)
  - [ ] Amplitude карта
- [ ] Stereo Analyzer
  - [ ] Stereo Width карта
- [ ] Плавные переходы между Layers
- [ ] Camera control

### Этап 4: Система кистей (2 недели)
- [ ] Stroke Manager
- [ ] Рисование мазков на сфере (raycasting)
- [ ] Brush Trail рендеринг
- [ ] Визуальные стили (Вода/Металл)
- [ ] Связь мазков с DSP-цепочками
- [ ] Редактирование интенсивности

### Этап 5: Layer 3 (2 недели)
- [ ] Космическое пространство модулей
- [ ] Визуализация звезд-модулей
- [ ] Кисть связей (Link Mode)
- [ ] Световые мосты (connections)
- [ ] Визуализация аудиопотока (пульсация)
- [ ] Создание кистей из цепочек
- [ ] Module Library UI

### Этап 6: Интеграция (1 неделя)
- [ ] Preset Manager (save/load)
- [ ] Brush Manager (save/load)
- [ ] Версионность форматов
- [ ] Debug-режим UI (Ctrl+Shift+D)
- [ ] Performance monitoring
- [ ] Телеметрия (SQLite)
- [ ] Финальное тестирование в DAW

---

## 🎛️ Горячие клавиши

```
W                - Кисть Вода
T                - Кисть Металл
L                - Кисть связей (Layer 3)
1                - Карта Amplitude
2                - Карта Stereo Width
B                - Bypass выбранного модуля
TAB              - Переключение карт
Ctrl + Z         - Undo
Ctrl + Y         - Redo
Ctrl + S         - Сохранить пресет
Ctrl + Shift + D - Debug-режим
ESC              - Закрыть панели/назад
Mouse Wheel      - Zoom (переход между Layers)
```

---

## 📊 Производительность

### Целевые метрики:
- **CPU usage:** < 15% (Intel i5-10400, 6 cores)
- **Latency:** < 10 ms (buffer 512 samples)
- **GPU framerate:** 60 fps
- **Memory:** < 500 MB

### CPU Budget (на 1 buffer):
- DSP обработка: 60%
- Визуализация (GPU): 30%
- UI/Логика: 10%

### Лимиты:
- Мазки: макс. 20 одновременно
- DSP-цепочка: до 8 модулей на кисть
- FFT bins: 1024
- Звезды на сфере: 500-1000 (динамически)

---

## 🐛 Отладка и профилирование

### Debug-режим
Активация: `Ctrl + Shift + D`

Показывает:
- CPU usage (realtime график)
- GPU framerate
- Audio thread load
- Latency (ms)
- Buffer underruns count
- Active strokes count
- Memory usage
- FFT bins визуализация

### Логирование
**Файл:** `morfey_v3.log` (rotating, max 10 MB)

**Уровни:**
- ERROR - критические ошибки
- WARNING - предупреждения
- INFO - информационные сообщения
- DEBUG - детальная отладка

### Профилирование
**Tracy Profiler** - realtime визуализация производительности

**Экспорт:**
- Chrome Tracing format (`.json`)
- CSV для Excel анализа

### Телеметрия
**База данных:** `telemetry.db` (SQLite)

**Собираемые данные:**
- Частота использования кистей
- Средняя длина цепочек модулей
- Популярность карт визуализации
- Crash reports (stack traces)

---

## 📦 Зависимости

| Библиотека | Версия | Лицензия | Статус |
|------------|--------|----------|--------|
| JUCE | 7.0.9 | GPL-3.0 | ✅ Выбрано |
| VST3 SDK | 3.7.7 | Proprietary | ✅ Выбрано |
| FFTW3 | 3.3.10 | GPL-2.0 | ✅ Выбрано |
| nlohmann/json | 3.11.2 | MIT | ✅ Выбрано |
| spdlog | 1.12.0 | MIT | ✅ Выбрано |
| Tracy | 0.10 | BSD-3 | ✅ Выбрано |
| GLM | 0.9.9.8 | MIT | ✅ Выбрано |
| SQLite3 | 3.43.0 | Public Domain | ✅ Выбрано |
| Catch2 | 3.4.0 | BSL-1.0 | ✅ Выбрано |

---

## 🧪 Тестирование

### Unit Tests
**Framework:** Catch2

**Тестируемые модули:**
- DSP алгоритмы (Distortion, Delay, etc.)
- Module Graph (топологическая сортировка)
- Serialization (JSON корректность)
- Math utilities

### DAW Testing
**Целевые DAW:**
- Reaper (основная платформа для тестов)
- Ableton Live (Trial)
- FL Studio (Trial)

**VST3 Validation:**
- `validator.exe` из VST3 SDK
- `pluginval` от JUCE

---

## 📝 Форматы файлов

### Preset (`.morfey_preset`)
```json
{
  "version": "1.0.0",
  "metadata": {...},
  "strokes": [...],
  "moduleGraphs": {...}
}
```

### Brush (`.morfey_brush`)
```json
{
  "version": "1.0.0",
  "name": "Water",
  "type": "WATER",
  "moduleGraph": {...},
  "visual": {...}
}
```

Подробнее: [06_data_formats.md](docs/06_data_formats.md)

---

## 🎨 Визуализация

### Карты (Layers 1-2):

**1. Amplitude (Амплитуда)**
- Метод: FFT 2048 bins
- Отображение: Яркость и размер звезд
- Цвета: Dark Blue → Cyan → Yellow → White

**2. Stereo Width (Ширина)**
- Метод: Mid-Side анализ
- Отображение: Глубина звезд на сфере
- Цвета: Orange (моно) → Cyan → Blue (wide)

### Mockups:
См. [07_wireframes_mockups.md](docs/07_wireframes_mockups.md)

---

## 🔧 Системные требования

### Разработка:
- Windows 10 x64 или выше
- Visual Studio 2022 Community+
- 8 GB RAM (16 GB рекомендуется)
- 10 GB свободного места

### Запуск плагина:
- Windows 10 (1809+) или Windows 11
- Intel i5 8th gen / AMD Ryzen 2600+
- 4 GB RAM
- GPU с OpenGL 3.3+ (Intel UHD 630 / GTX 1050+)
- VST3 host (DAW)

---

## 📖 Как начать разработку

### 1. Установка инструментов
```powershell
# Visual Studio 2022 (скачать с сайта Microsoft)
# Git (скачать с git-scm.com)
# CMake 3.20+ (скачать с cmake.org)
```

### 2. Клонирование репозитория
```powershell
git clone <repository-url>
cd morfey_v3
```

### 3. Установка зависимостей
```powershell
# JUCE
git clone https://github.com/juce-framework/JUCE.git third_party/JUCE

# VST3 SDK
git clone --recursive https://github.com/steinbergmedia/vst3sdk.git third_party/vst3sdk

# Остальные библиотеки (header-only или будут добавлены через CMake)
```

### 4. Генерация проекта
```powershell
mkdir build
cd build
cmake .. -G "Visual Studio 17 2022" -A x64
```

### 5. Открытие в Visual Studio
```powershell
start morfey_v3.sln
```

### 6. Сборка
- Build → Build Solution (Ctrl+Shift+B)
- Debug → Start Debugging (F5)

---

## 🧭 Навигация по коду (будущая структура)

```cpp
// Audio processing entry point
src/plugin/morfey_processor.cpp → processBlock()

// DSP chain
src/engine/module_graph.cpp → process()

// Individual effects
src/dsp/distortion.cpp → process()

// Visualization
src/gui/sphere_renderer.cpp → render()

// Analysis
src/analysis/fft_analyzer.cpp → analyze()

// Stroke management
src/engine/stroke_manager.cpp → applyStrokes()
```

---

## ✅ Критерии приемки прототипа

- ✅ Загружается как VST3 в DAW (Reaper/Ableton/FL Studio)
- ✅ Плавная навигация между Layer 1-2-3 без подвисаний
- ✅ 2 работающие кисти с визуальным следом
- ✅ 2 карты визуализации обновляются в реальном времени
- ✅ Создание цепочки из 4 модулей на Layer 3
- ✅ Сохранение/загрузка пресетов
- ✅ Изменение интенсивности существующих мазков
- ✅ CPU usage < 20% при 10 мазках
- ✅ Визуализация 60 fps без просадок
- ✅ Latency < 15 ms
- ✅ Отсутствие audio dropout при нагрузке
- ✅ Работа 30 минут без крашей
- ✅ Debug-режим показывает все метрики

---

## 📞 Контакты

**Разработчик:** [Ваше имя]  
**Email:** [Ваш email]  
**Дата начала:** 14 октября 2025  
**Планируемая дата завершения прототипа:** Январь 2026 (12 недель)

---

## 📄 Лицензия

Прототип: GPL-3.0 (из-за JUCE + FFTW3)  
Коммерческая версия потребует:
- Коммерческую лицензию JUCE
- Замену FFTW3 на альтернативу (или коммерческую лицензию)

---

**Статус проекта:** 🚧 В разработке (этап планирования завершен)  
**Следующий шаг:** Создание CMake проекта и интеграция JUCE

---

*Вся техническая документация готова. Можно приступать к кодированию! 🚀*
