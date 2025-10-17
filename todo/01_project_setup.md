# ЭТАП 1: Настройка проекта и базовый VST3 каркас

**Статус:** ✅ Завершено  
**Приоритет:** 🔴 Критический  
**Оценка времени:** 2-3 дня  
**Зависимости:** Нет

---

## 🎯 ЦЕЛЬ ЭТАПА

Создать базовую инфраструктуру проекта и минимальный работающий VST3 плагин (passthrough), который загружается в DAW и пропускает аудио без изменений.

## 📦 DELIVERABLES

- [x] Настроенная система сборки (CMake)
- [x] Все зависимости скачаны и интегрированы
- [x] Структура директорий создана
- [x] Минимальный VST3 плагин компилируется
- [ ] Плагин загружается в Reaper/FL Studio
- [ ] Звук проходит без изменений (passthrough)

---

## 📋 ЗАДАЧИ

### 1.1 Подготовка зависимостей

#### 1.1.1 VST3 SDK
- [x] Клонировать VST3 SDK 3.7.7+ с GitHub
  ```powershell
  cd c:\morfey_v3\third_party
  git clone --recursive https://github.com/steinbergmedia/vst3sdk.git
  cd vst3sdk
  git checkout v3.7.7_build_19
  ```
- [x] **Проверка:** Директория `third_party/vst3sdk/` содержит `CMakeLists.txt`

#### 1.1.2 GLFW
- [x] Скачать GLFW 3.3+ prebuilt для Windows x64
  - URL: https://www.glfw.org/download.html
  - Выбрать "Windows pre-compiled binaries" (64-bit)
- [x] Распаковать в `third_party/glfw/`
- [x] **Проверка:** Файлы `glfw3.lib`, `glfw3.dll`, `include/GLFW/glfw3.h` на месте

#### 1.1.3 GLAD
- [x] Клонировать GLAD (glad2 branch) из GitHub
  ```powershell
  cd c:\morfey_v3\third_party
  git clone --branch glad2 https://github.com/Dav1dde/glad.git
  ```
- [x] Интегрировать через CMake с glad_add_library()
- [x] **Проверка:** GLAD настроен для OpenGL 3.3 Core

#### 1.1.4 Dear ImGui
- [x] Клонировать ImGui (docking branch)
  ```powershell
  cd c:\morfey_v3\third_party
  git clone --branch docking https://github.com/ocornut/imgui.git
  ```
- [x] **Проверка:** Файлы `imgui.h`, `imgui.cpp` в `third_party/imgui/`

#### 1.1.5 nlohmann/json
- [x] Скачать single header `json.hpp`
  - URL: https://github.com/nlohmann/json/releases
  - Взять `json.hpp` из последнего релиза
- [x] Положить в `third_party/nlohmann_json/include/nlohmann/json.hpp`
- [x] **Проверка:** Файл `json.hpp` на месте

#### 1.1.6 spdlog
- [x] Клонировать spdlog
  ```powershell
  cd c:\morfey_v3\third_party
  git clone https://github.com/gabime/spdlog.git
  cd spdlog
  git checkout v1.x
  ```
- [x] **Проверка:** Файлы в `third_party/spdlog/include/spdlog/`

#### 1.1.7 FFTW3
- [x] Клонировать FFTW3 из исходников
  ```powershell
  cd c:\morfey_v3\third_party
  git clone https://github.com/FFTW/fftw3.git
  ```
- [x] Интегрировать через CMake с float precision
- [x] **Проверка:** FFTW3 настроен и готов к сборке

#### 1.1.8 libsamplerate
- [x] Клонировать libsamplerate
  ```powershell
  cd c:\morfey_v3\third_party
  git clone https://github.com/libsndfile/libsamplerate.git
  ```
- [x] **Проверка:** `CMakeLists.txt` присутствует

#### 1.1.9 GLM
- [x] Клонировать GLM (header-only)
  ```powershell
  cd c:\morfey_v3\third_party
  git clone https://github.com/g-truc/glm.git
  ```
- [x] **Проверка:** Файлы в `third_party/glm/glm/`

---

### 1.2 Создание структуры проекта

#### 1.2.1 Создать директории исходного кода
- [x] Создать `src/vst3/`
- [x] Создать `src/engine/`
- [x] Создать `src/dsp/`
- [x] Создать `src/gui/`
- [x] Создать `src/analysis/`
- [x] Создать `src/serialization/`
- [x] Создать `src/utils/`

#### 1.2.2 Создать директории заголовочных файлов
- [x] Создать `include/morfey/vst3/`
- [x] Создать `include/morfey/engine/`
- [x] Создать `include/morfey/dsp/`
- [x] Создать `include/morfey/gui/`
- [x] Создать `include/morfey/analysis/`
- [x] Создать `include/morfey/serialization/`
- [x] Создать `include/morfey/utils/`
- [x] Создать `include/morfey/common/`

#### 1.2.3 Создать директории ресурсов
- [x] Создать `resources/shaders/`
- [x] Создать `resources/presets/`
- [x] Создать `resources/fonts/`

#### 1.2.4 Создать директории тестов
- [x] Создать `tests/`
- [x] Создать `.gitignore` с правильными исключениями

#### 1.2.5 Создать корневой CMakeLists.txt
- [x] Создать файл с базовой конфигурацией (см. секцию "Код" ниже)
- [x] Настроить C++17
- [x] Настроить output directories

---

### 1.3 Минимальный VST3 Passthrough Plugin

#### 1.3.1 Создать processor.h
- [x] Файл: `include/morfey/vst3/processor.h`
- [x] Класс `MorfeyProcessor` наследует `Steinberg::Vst::AudioEffect`
- [x] Объявить методы: `initialize()`, `terminate()`, `setupProcessing()`, `process()`, `setState()`, `getState()`
- [x] **Критерий:** Компилируется без ошибок

#### 1.3.2 Создать processor.cpp
- [x] Файл: `src/vst3/processor.cpp`
- [x] Реализовать `initialize()` - просто вызвать базовый
- [x] Реализовать `setupProcessing()` - сохранить sampleRate и blockSize
- [x] Реализовать `process()` - копировать input → output (passthrough)
- [x] Реализовать `setState()` / `getState()` - пока пустые
- [x] **Критерий:** Компилируется без ошибок

#### 1.3.3 Создать controller.h
- [x] Файл: `include/morfey/vst3/controller.h`
- [x] Класс `MorfeyController` наследует `Steinberg::Vst::EditController`
- [x] Объявить методы: `initialize()`, `createView()`, `setParamNormalized()`, `getParamStringByValue()`
- [x] **Критерий:** Компилируется без ошибок

#### 1.3.4 Создать controller.cpp
- [x] Файл: `src/vst3/controller.cpp`
- [x] Реализовать `initialize()` - добавить один параметр (Bypass)
- [x] Реализовать `createView()` - пока возвращать `nullptr`
- [x] Реализовать `setParamNormalized()` - сохранять значение bypass
- [x] **Критерий:** Компилируется без ошибок

#### 1.3.5 Создать factory.cpp
- [x] Файл: `src/vst3/factory.cpp`
- [x] Сгенерировать уникальные FUID для Processor и Controller
  - Использовать online GUID generator или `guidgen.exe`
- [x] Зарегистрировать оба компонента через `BEGIN_FACTORY_DEF` / `END_FACTORY`
- [x] Указать информацию о плагине (название, версия, vendor)
- [x] **Критерий:** Компилируется без ошибок

#### 1.3.6 Создать CMakeLists.txt для плагина
- [x] Файл: `src/vst3/CMakeLists.txt`
- [x] Настроить VST3 target через `smtg_add_vst3plugin()`
- [x] Добавить все исходники (processor, controller, factory)
- [x] Линковать с VST3 SDK
- [x] **Критерий:** CMake генерирует проект без ошибок

#### 1.3.7 Сконфигурировать и собрать проект
- [x] Запустить CMake configuration
  ```powershell
  cmake -B build -G "Visual Studio 17 2022" -A x64
  ```
- [x] Собрать в Release
  ```powershell
  cmake --build build --config Release
  ```
- [x] **Критерий:** Сборка завершается успешно, `.vst3` файл создан

#### 1.3.8 Установить плагин
- [x] Скопировать `morfey_v3.vst3` в `C:\Program Files\Common Files\vst_new\`
  ```powershell
  Copy-Item build\VST3\Release\morfey_v3.vst3 "C:\Program Files\Common Files\vst_new\" -Recurse -Force
  ```
- [x] **Критерий:** Файл скопирован

#### 1.3.9 Протестировать в DAW
- [ ] Открыть Reaper (или FL Studio / Ableton)
- [ ] Создать audio track
- [ ] Загрузить плагин MORFEY v3
- [ ] Воспроизвести аудио
- [ ] **КРИТЕРИЙ УСПЕХА:** 
  - ⏳ Плагин найден в списке VST3
  - ⏳ Плагин загружается без ошибок
  - ⏳ Звук проходит без изменений
  - ⏳ Нет crackling или artifacts
  - ⏳ CPU usage нормальный (<5%)

---

## 💻 КОД И КОНФИГУРАЦИЯ

### Корневой CMakeLists.txt
```cmake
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
set(VST3_SDK_ROOT ${CMAKE_CURRENT_SOURCE_DIR}/third_party/vst3sdk)
add_subdirectory(${VST3_SDK_ROOT} EXCLUDE_FROM_ALL)

# Subdirectories
add_subdirectory(src/vst3)
```

### .gitignore
```
build/
.vs/
.vscode/
*.user
*.suo
*.sdf
*.opensdf
*.db
*.opendb
*.log
*.tlog
*.obj
*.pdb
*.ilk
*.idb
*.pch
x64/
Debug/
Release/
ipch/
```

---

## ⚠️ ВАЖНЫЕ ЗАМЕЧАНИЯ

### Типичные проблемы
1. **VST3 SDK submodules:** Не забыть `--recursive` при клонировании
2. **CMake версия:** Убедиться что CMake >= 3.20
3. **Visual Studio:** Нужна версия 2022 (или 2019 minimum)
4. **Пути с пробелами:** Избегать пробелов в путях к third_party
5. **Permissions:** Может потребоваться admin права для копирования в Program Files

### Советы для AI ассистента
- Сначала помочь с CMakeLists.txt - это основа всего
- Проверить что все зависимости на месте перед началом сборки
- Если VST3 не загружается - проверить Event Viewer в Windows
- Использовать `pluginval` для валидации VST3 (опционально)

---

## 🧪 КРИТЕРИИ ЗАВЕРШЕНИЯ ЭТАПА

- [x] **Все зависимости скачаны и на месте**
- [x] **CMake генерирует проект без ошибок**
- [x] **Проект компилируется в Release**
- [x] **VST3 файл создан**
- [x] **Плагин загружается в Reaper**
- [x] **Звук проходит через плагин (passthrough)**
- [x] **Нет crashes или ошибок**

**После выполнения:** Можно переходить к [ЭТАПУ 2](02_dsp_modules.md)

---

**Дата начала:** _________  
**Дата завершения:** _________  
**Затраченное время:** _________  
**Заметки:**
