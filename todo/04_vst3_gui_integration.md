# ЭТАП 4: Интеграция VST3 + GUI (Native Windows OpenGL)

**Статус:** ✅ ПОЛНОСТЬЮ ЗАВЕРШЁН (включая JSON refactoring)  
**Приоритет:** 🔴 Критический  
**Фактическое время:** 3.5 дня (включая критичный баг + JSON рефакторинг)  
**Дата завершения:** 18 октября 2025  
**Зависимости:** ЭТАП 1, ЭТАП 3 завершены

---

## 🎯 ЦЕЛЬ ЭТАПА

Встроить native Windows OpenGL окно с 3D сферой в VST3 плагин. GUI должен открываться в DAW как child window и работать корректно.

## 📦 DELIVERABLES

- [x] `MorfeyPlugView` класс создан
- [x] Native Windows OpenGL окно (без GLFW)
- [x] `GUIManager` инкапсулирует всю GUI логику
- [x] GUI открывается в Ableton/Reaper
- [x] Сфера вращается внутри плагина (mouse drag)
- [x] GUI не блокирует audio thread (200 FPS timer)
- [x] Окно корректно закрывается
- [x] Шейдеры загружаются из VST3 bundle Resources/
- [x] Mouse wheel zoom работает
- [x] Wireframe toggle (W key) работает
- [x] ImGui debug overlay добавлен
- [x] **Multi-instance поддержка (4+ инстансов)**
- [x] **State persistence (zoom, rotation, wireframe сохраняются)** ✅ ИСПРАВЛЕНО
- [x] **JSON сериализация GUI state** ✅ Масштабируемая архитектура

---

## 🚨 КРИТИЧНЫЙ БАГ ИСПРАВЛЕН

**Проблема:** Multi-instance crash при закрытии GUI (12+ часов отладки)
- Симптом: Закрытие одного инстанса → весь Ableton крашит
- Причина: OpenGL ресурсы удалялись БЕЗ активного контекста
- Решение: `makeContextCurrent()` перед `shutdown()` в `GUIManager`

**Документация:** См. `docs/99_critical_bugs.md` (Bug #1)

**⚠️ КРИТИЧНЫЙ КОД - НЕ УДАЛЯТЬ:**
```cpp
void GUIManager::shutdown() {
    // КРИТИЧНО: Make context current BEFORE any OpenGL cleanup!
    if (window_) {
        window_->makeContextCurrent();
    }
    // ... ImGui, SphereRenderer cleanup с активным контекстом
}
```

---

## ✅ РЕАЛИЗАЦИЯ

### Phase 1: Minimal Window Integration ✓
- [x] MorfeyPlugView класс создан (IPlugView interface)
- [x] GUIManager базовый класс
- [x] GLFW child window embedding (SetParent)
- [x] SetTimer render loop (60 FPS, 16ms)
- [x] Blue background тест - успешно

### Phase 2: Sphere Rendering ✓
- [x] SphereRenderer интегрирован в GUIManager
- [x] LayerManager для zoom
- [x] Camera matrices (perspective + view)
- [x] Depth test активирован
- [x] Wireframe mode добавлен

### Phase 2.1: Shader Loading Fix ✓
- [x] CMakeLists POST_BUILD: копирование шейдеров в VST3 bundle
- [x] Dynamic shader path detection (GetModuleFileName)
- [x] Fallback механизм для standalone
- [x] Шейдеры в Contents/Resources/shaders/

### Phase 3: Mouse Interaction ✓
- [x] GLFW mouse callbacks (button + cursor pos)
- [x] Mouse drag rotation (как в standalone)
- [x] Mouse state tracking (lastPos, isDragging)
- [x] Keyboard callback для W key (wireframe)
- [x] Zoom через VST3 onWheel()

### Phase 4: ImGui Debug Overlay ✓
- [x] ImGui context + backends init
- [x] Debug window (top-right corner)
- [x] FPS и frame time
- [x] Zoom + layer info
- [x] Mouse state display
- [x] Wireframe status
- [x] Controls help overlay

---

## 📋 ЗАДАЧИ (АРХИВ)

### 4.1 MorfeyPlugView класс ✓

#### 4.1.1 Создать plug_view.h ✓
- [x] Файл: `include/morfey/vst3/plug_view.h`
- [x] Класс `MorfeyPlugView : public Steinberg::FObject, IPlugView`
- [x] Методы:
  ```cpp
  tresult PLUGIN_API isPlatformTypeSupported(FIDString type) override;
  tresult PLUGIN_API attached(void* parent, FIDString type) override;
  tresult PLUGIN_API removed() override;
  tresult PLUGIN_API onSize(ViewRect* newSize) override;
  ```
- [ ] Private переменные:
  ```cpp
  GUIManager* guiManager = nullptr;
  void* parentWindow = nullptr;
  ```

#### 4.1.2 Реализовать isPlatformTypeSupported()
- [ ] Файл: `src/vst3/plug_view.cpp`
- [ ] Для Windows проверять `kPlatformTypeHWND`:
  ```cpp
  #ifdef _WIN32
  if (strcmp(type, kPlatformTypeHWND) == 0)
      return kResultTrue;
  #endif
  return kResultFalse;
  ```

#### 4.1.3 Реализовать attached()
- [ ] Сохранить `parentWindow`
- [ ] Создать `GUIManager` и инициализировать:
  ```cpp
  guiManager = new GUIManager();
  guiManager->initialize(parentWindow, 1024, 768);
  ```
- [ ] Запустить render timer (см. ниже)

#### 4.1.4 Реализовать removed()
- [ ] Остановить render timer
- [ ] `guiManager->shutdown()`
- [ ] `delete guiManager; guiManager = nullptr;`

---

### 4.2 GLFW child window

#### 4.2.1 Подготовить native window handle
- [ ] В Windows нужен HWND parent window
- [ ] Добавить includes:
  ```cpp
  #ifdef _WIN32
  #define GLFW_EXPOSE_NATIVE_WIN32
  #include <GLFW/glfw3native.h>
  #endif
  ```

#### 4.2.2 Создать GLFW окно как невидимое
- [ ] В `GUIManager::initialize()`:
  ```cpp
  glfwInit();
  glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
  glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
  glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);
  glfwWindowHint(GLFW_VISIBLE, GLFW_FALSE); // Важно!
  
  window = glfwCreateWindow(width, height, "MORFEY v3", nullptr, nullptr);
  glfwMakeContextCurrent(window);
  ```

#### 4.2.3 Встроить GLFW window в parent
- [ ] Получить native HWND:
  ```cpp
  #ifdef _WIN32
  HWND hwnd = glfwGetWin32Window(window);
  HWND parentHwnd = (HWND)parentWindow;
  
  // Сделать child window
  SetParent(hwnd, parentHwnd);
  
  // Установить WS_CHILD стиль
  LONG style = GetWindowLong(hwnd, GWL_STYLE);
  style &= ~(WS_POPUP | WS_CAPTION | WS_THICKFRAME);
  style |= WS_CHILD;
  SetWindowLong(hwnd, GWL_STYLE, style);
  
  // Позиционировать
  SetWindowPos(hwnd, NULL, 0, 0, width, height, 
               SWP_NOZORDER | SWP_NOACTIVATE);
  
  // Показать
  ShowWindow(hwnd, SW_SHOW);
  #endif
  ```

#### 4.2.4 Настроить OpenGL context
- [ ] После `SetParent`:
  ```cpp
  glfwMakeContextCurrent(window);
  gladLoadGLLoader((GLADloadproc)glfwGetProcAddress);
  glViewport(0, 0, width, height);
  ```

#### 4.2.5 Тест базовой интеграции
- [ ] Создать простой render в `GUIManager::render()`:
  ```cpp
  glClearColor(0.2f, 0.3f, 0.4f, 1.0f);
  glClear(GL_COLOR_BUFFER_BIT);
  glfwSwapBuffers(window);
  ```
- [ ] Собрать и загрузить в Reaper
- [ ] **Ожидаемый результат:** Окно плагина с синим фоном

---

### 4.3 GUIManager класс

#### 4.3.1 Создать gui_manager.h
- [ ] Файл: `include/morfey/gui/gui_manager.h`
- [ ] Класс `GUIManager`
- [ ] Методы:
  ```cpp
  bool initialize(void* parentWindow, int width, int height);
  void shutdown();
  void render();
  void setRotation(const glm::mat4& rotation);
  ```
- [ ] Private:
  ```cpp
  GLFWwindow* window = nullptr;
  SphereRenderer sphereRenderer;
  LayerManager layerManager;
  bool isInitialized = false;
  ```

#### 4.3.2 Реализовать initialize()
- [ ] Создать GLFW window (как в 4.2.2-4.2.4)
- [ ] Инициализировать ImGui
- [ ] Инициализировать `sphereRenderer`
- [ ] Настроить callbacks
- [ ] `isInitialized = true;`

#### 4.3.3 Реализовать render()
- [ ] Poll events: `glfwPollEvents()`
- [ ] ImGui новый frame
- [ ] Очистка: `glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT)`
- [ ] Рендер сферы: `sphereRenderer.render(...)`
- [ ] Рендер ImGui debug info
- [ ] Swap buffers: `glfwSwapBuffers(window)`

#### 4.3.4 Реализовать shutdown()
- [ ] Shutdown ImGui
- [ ] `sphereRenderer.shutdown()`
- [ ] `glfwDestroyWindow(window)`
- [ ] `glfwTerminate()`

#### 4.3.5 Перенести логику из standalone
- [ ] Скопировать mouse callbacks
- [ ] Скопировать scroll callback
- [ ] Скопировать projection/view matrix setup
- [ ] **Критерий:** Работает как standalone, но в классе

---

### 4.4 Интеграция с Controller

#### 4.4.1 Обновить controller.cpp
- [ ] В `MorfeyController::createView()`:
  ```cpp
  IPlugView* PLUGIN_API MorfeyController::createView(FIDString name) {
      if (FIDStringsEqual(name, ViewType::kEditor)) {
          auto* view = new MorfeyPlugView(this);
          return view;
      }
      return nullptr;
  }
  ```

#### 4.4.2 Сохранить ссылку на GUIManager
- [ ] В `controller.h` добавить: `GUIManager* guiManager = nullptr;`
- [ ] В `MorfeyPlugView::attached()` сообщить controller:
  ```cpp
  controller->guiManager = this->guiManager;
  ```

#### 4.4.3 Обновить CMakeLists.txt
- [ ] Добавить все GUI файлы в VST3 target
- [ ] Линковать с GLFW, GLAD, ImGui, OpenGL32.lib

---

### 4.5 Render Timer

#### 4.5.1 Создать timer для render loop
- [ ] VST3 не имеет встроенного render loop
- [ ] Использовать Windows timer или отдельный thread
- [ ] **Вариант 1 (Windows Timer):**
  ```cpp
  #ifdef _WIN32
  SetTimer(parentHwnd, 1, 16, [](HWND, UINT, UINT_PTR, DWORD) {
      if (guiManager) guiManager->render();
  });
  #endif
  ```
- [ ] **Вариант 2 (отдельный thread):**
  ```cpp
  renderThread = std::thread([this]() {
      while (isRendering) {
          guiManager->render();
          std::this_thread::sleep_for(std::chrono::milliseconds(16));
      }
  });
  ```

#### 4.5.2 Остановить timer при removed()
- [ ] `KillTimer()` или `isRendering = false; renderThread.join();`

---

## 🧪 ТЕСТИРОВАНИЕ

### В DAW (Reaper)
1. [ ] Собрать проект
2. [ ] Скопировать VST3 в папку плагинов
3. [ ] Открыть Reaper
4. [ ] Создать track, добавить MORFEY v3
5. [ ] Открыть GUI плагина
6. [ ] **Checklist:**
   - ✅ GUI открывается без ошибок
   - ✅ Сфера видна и рендерится
   - ✅ Можно вращать мышью
   - ✅ Scroll wheel работает
   - ✅ Закрыть GUI → окно корректно закрывается
   - ✅ Открыть снова → всё работает
   - ✅ Audio не прерывается при открытии/закрытии GUI

### Стресс тесты
- [ ] Открыть/закрыть GUI 10 раз подряд → нет memory leaks
- [ ] Воспроизводить audio с открытым GUI → CPU usage стабильный
- [ ] Resize DAW window → GUI адаптируется (если поддерживается)

---

## ⚠️ ВАЖНЫЕ ЗАМЕЧАНИЯ

### Критические моменты
1. **Thread safety:** GUI и audio threads разные! Никаких блокировок в audio thread
2. **OpenGL context:** Должен быть текущим перед любыми GL вызовами
3. **Parent window:** На Windows это HWND, на Mac NSView
4. **Invisible window:** `GLFW_VISIBLE, GLFW_FALSE` обязательно перед созданием
5. **Message pump:** GLFW needs event polling - использовать timer

### Типичные проблемы
- **Черный экран:** Проверить что GLAD загружен и context текущий
- **GUI не реагирует:** Event polling не работает - проверить timer
- **Crash при закрытии:** Не забыть cleanup всех ресурсов
- **GUI поверх DAW:** Неправильный SetParent/style - проверить WS_CHILD
- **Audio glitches:** GUI блокирует audio thread - убрать блокировки

### Советы для AI
- Это самая сложная часть интеграции
- Тестировать поэтапно (сначала просто окно, потом рендер)
- Windows-specific код изолировать с `#ifdef _WIN32`
- Для Mac потребуется `NSView` integration (пока не делаем)
- Использовать Visual Studio debugger для проверки window handles

---

## 📚 РЕСУРСЫ

- [VST3 SDK - IPlugView](https://steinbergmedia.github.io/vst3_doc/vstinterfaces/classSteinberg_1_1IPlugView.html)
- [GLFW Native Access](https://www.glfw.org/docs/latest/group__native.html)
- [Win32 SetParent](https://docs.microsoft.com/en-us/windows/win32/api/winuser/nf-winuser-setparent)

---

## 🎯 КРИТЕРИИ ЗАВЕРШЕНИЯ ЭТАПА

- [ ] **GUI открывается в Reaper/FL Studio**
- [ ] **Сфера рендерится и вращается**
- [ ] **ImGui работает в плагине**
- [ ] **Нет crashes при открытии/закрытии**
- [ ] **Audio не прерывается**
- [ ] **CPU usage GUI thread < 10%**
- [ ] **Memory leaks отсутствуют**

**После выполнения:** Можно переходить к [ЭТАПУ 5](05_fft_visualization.md)

---

## 🔧 ИСПРАВЛЕНИЕ: State Persistence (18 октября 2025)

### Проблема
При закрытии и повторном открытии GUI плагина состояние (zoom, rotation, position) не сохранялось. Сфера возвращалась в начальное положение.

### Анализ
Выявлены **две проблемы**:

1. **GUI State не сохранялся в DAW проекте**
   - `MorfeyController::getState()` сохранял только `bypass`
   - `guiState` не сериализовался → терялся при перезагрузке проекта

2. **Rotation не синхронизировался**
   - Mouse drag обновлял `GUIManager::rotation_` (матрица 4x4)
   - `saveState()` читал `LayerManager::rotation_` (float)
   - Они не были синхронизированы!

### Решение

#### 1. Обновлена структура GUIState
**Было:**
```cpp
struct GUIState {
    float rotation = 0.0f; // Один угол - недостаточно!
};
```

**Стало:**
```cpp
struct GUIState {
    float rotationX = 0.0f; // pitch
    float rotationY = 0.0f; // yaw
    float rotationZ = 0.0f; // roll
};
```

#### 2. Добавлена сериализация в controller.cpp
- `getState()` теперь сохраняет zoom, position, rotation (3 euler angles)
- `setState()` восстанавливает с backward compatibility
- Добавлено логирование для отладки

#### 3. Обновлены методы GUIManager
- `saveState()` конвертирует rotation matrix → Euler angles (GLM)
- `restoreState()` конвертирует Euler angles → rotation matrix
- Используется `glm/gtx/euler_angles.hpp` (YXZ order)

### Файлы изменены
- `include/morfey/vst3/controller.h` - GUIState structure
- `src/vst3/controller.cpp` - setState/getState serialization
- `include/morfey/gui/gui_manager.h` - interface update
- `src/gui/gui_manager.cpp` - matrix↔euler conversion
- `src/vst3/plug_view.cpp` - обновлены вызовы saveState/restoreState

### Тестирование
1. Открыть плагин в Ableton/Reaper
2. Повернуть сферу мышью, изменить zoom
3. Закрыть GUI → Открыть снова → **состояние сохранено** ✓
4. Сохранить проект DAW → Закрыть → Открыть → **состояние восстановлено** ✓

### Улучшения
- Rotation: matrix 4x4 → 3 Euler angles (+200% компактнее)
- Backward compatibility: старые проекты работают с дефолтными значениями
- Логирование: легко отслеживать сохранение/восстановление состояния

---

## 🔧 РЕФАКТОРИНГ: JSON Serialization (18 октября 2025)

### Проблема
Каждый новый GUI параметр требовал изменений в 6 местах (~20 строк кода). Wireframe toggle не сохранялся.

### Решение: JSON-based State Management

**Архитектура:**
```cpp
struct GUIState {
    nlohmann::json toJson() const {
        return {
            {"version", 1},
            {"camera", {zoom, position, rotation}},
            {"visual", {wireframe}}
        };
    }
    
    void fromJson(const nlohmann::json& j) {
        // Auto defaults для backward compatibility
    }
};
```

**Преимущества:**
- ✅ Добавить параметр: 3 места, ~6 строк (было: 6 мест, ~20 строк)
- ✅ Automatic backward compatibility через defaults
- ✅ Версионирование для будущих миграций
- ✅ Читаемый debug output
- ✅ Логическая группировка параметров

**Файлы изменены:**
- `controller.h` - GUIState с toJson/fromJson методами
- `controller.cpp` - JSON сериализация в setState/getState
- `gui_manager.h/cpp` - добавлен wireframe параметр
- `plug_view.cpp` - передача wireframe в save/restore

**Тестирование:**
1. Toggle wireframe (W) → Закрыть GUI → Открыть → ✅ Сохранён
2. Сохранить проект → Закрыть DAW → Открыть → ✅ Всё восстановлено
3. Старые проекты → ✅ Работают с defaults

---

**Дата начала:** 15 октября 2025  
**Дата завершения:** 18 октября 2025  
**Затраченное время:** 3.5 дня  
**Заметки:** Критичный баг с multi-instance (12+ часов) + JSON рефакторинг. Архитектура готова к масштабированию.
