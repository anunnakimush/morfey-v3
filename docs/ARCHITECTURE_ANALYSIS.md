# 🔍 ГЛУБОКИЙ АНАЛИЗ АРХИТЕКТУРЫ MORFEY V3

**Дата анализа:** 18 октября 2025  
**Версия:** v0.1 (после фикса Bug #1)  
**Статус:** 🔴 КРИТИЧЕСКИЕ ПРОБЛЕМЫ ОБНАРУЖЕНЫ

---

## 🎯 EXECUTIVE SUMMARY

После анализа всей кодовой базы обнаружено **7 критических архитектурных проблем**, которые делают проект хрупким и подверженным крашам при любых изменениях в `GUIManager`.

### Главные проблемы:
1. ❌ **Отсутствие thread-safety** в multi-instance окружении
2. ❌ **Shared OpenGL context между инстансами** без синхронизации
3. ❌ **Неатомарные операции** с shared state (controller->guiManager)
4. ❌ **Race conditions** в lifecycle (attach/detach/render)
5. ❌ **Отсутствие RAII** для OpenGL ресурсов
6. ❌ **Опасный порядок cleanup** без гарантий
7. ❌ **Неправильная модель владения** (raw pointers везде)

---

## 🔴 ПРОБЛЕМА #1: SHARED STATE БЕЗ СИНХРОНИЗАЦИИ

### Текущее состояние

**Файл:** `src/vst3/controller.cpp`, `src/vst3/plug_view.cpp`

```cpp
// controller.h
class MorfeyController {
    morfey::gui::GUIManager* guiManager = nullptr;  // ❌ RAW POINTER, NO MUTEX!
};

// plug_view.cpp - attach()
if (controller_) {
    controller_->guiManager = guiManager_;  // ❌ WRITE без защиты
}

// plug_view.cpp - removed()
if (controller_) {
    controller_->guiManager = nullptr;  // ❌ WRITE без защиты
}

// plug_view.cpp - Timer callback (200 FPS!)
if (view && view->guiManager_) {
    if (view->guiManager_->isInitialized()) {  // ❌ READ без защиты
        view->guiManager_->render();            // ❌ CALL без защиты
    }
}
```

### Проблема

В VST3 **ВСЕ callback'и (attached/removed/etc) вызываются из ОДНОГО потока** (например, Thread 23360), НО:
- При закрытии одного инстанса другие инстансы продолжают рендерить (timer callbacks!)
- `controller->guiManager` пишется/читается из разных частей кода ОДНОВРЕМЕННО
- **NO MUTEX! NO ATOMIC!**

### Сценарий краша

```
Thread 23360 (VST3 callbacks):
1. Instance A: removed() → guiManager_ = nullptr
2. Instance A: delete toDelete

Thread Timer (200 FPS):
3. Instance A Timer: if (view->guiManager_) ← ☠️ USE-AFTER-FREE!
4. CRASH!
```

### Решение

```cpp
// controller.h
class MorfeyController {
private:
    std::mutex guiManagerMutex_;
    std::shared_ptr<morfey::gui::GUIManager> guiManager_;  // ✅ shared_ptr!
    
public:
    // Thread-safe accessor
    std::shared_ptr<morfey::gui::GUIManager> getGUIManager() {
        std::lock_guard<std::mutex> lock(guiManagerMutex_);
        return guiManager_;  // atomic copy
    }
    
    void setGUIManager(std::shared_ptr<morfey::gui::GUIManager> mgr) {
        std::lock_guard<std::mutex> lock(guiManagerMutex_);
        guiManager_ = mgr;
    }
};

// plug_view.cpp - Timer callback
auto mgr = view->controller_->getGUIManager();  // ✅ Thread-safe!
if (mgr && mgr->isInitialized()) {
    mgr->render();
}
```

---

## 🔴 ПРОБЛЕМА #2: OPENGL CONTEXT RACE CONDITION

### Текущее состояние

**Файл:** `src/gui/gui_manager.cpp`

```cpp
void GUIManager::render() {
    // ❌ NO LOCK! Multiple instances can call this SIMULTANEOUSLY!
    
    if (isRendering_) {
        return;  // ← Защита только от re-entrancy в ОДНОМ инстансе
    }
    isRendering_ = true;
    
    // ❌ makeContextCurrent() БЕЗ MUTEX!
    if (!window_->makeContextCurrent()) {
        isRendering_ = false;
        return;
    }
    
    // OpenGL calls...
    glClear(...);
    sphereRenderer_->render(...);
    
    isRendering_ = false;
}
```

### Проблема

**OpenGL контекст - PER-THREAD ресурс!**

```
Thread 23360 (VST3):
- Instance A: wglMakeCurrent(hdc_A, hglrc_A) ← Current context = A
- Instance B: wglMakeCurrent(hdc_B, hglrc_B) ← Current context = B (A теряет!)
- Instance A: glClear() ← ☠️ РЕНДЕРИТ В КОНТЕКСТ B!
```

**При 200 FPS × 4 инстанса = 800 вызовов/сек → гонка гарантирована!**

### Последствия

1. Инстансы рендерят в чужие framebuffer'ы
2. "Сфера пропала" - рендеринг идёт не в тот контекст
3. OpenGL ошибки → driver crash
4. Corrupted GPU state

### Решение #1: Per-Instance Mutex (простое, но медленное)

```cpp
class GUIManager {
private:
    mutable std::mutex renderMutex_;  // ✅ Per-instance lock
    
public:
    void render() {
        std::lock_guard<std::mutex> lock(renderMutex_);  // ✅ Только один render() за раз
        
        if (!window_->makeContextCurrent()) {
            return;
        }
        
        // Safe to render - we own the context
        glClear(...);
        sphereRenderer_->render(...);
    }
};
```

**Проблема:** Медленно, но ПРАВИЛЬНО.

### Решение #2: Global Context Lock (быстрее)

```cpp
namespace {
    std::mutex g_opengl_context_mutex;  // ✅ GLOBAL lock для всех инстансов
}

void GUIManager::render() {
    std::lock_guard<std::mutex> lock(g_opengl_context_mutex);  // ✅ Только ОДИН инстанс рендерит!
    
    if (!window_->makeContextCurrent()) {
        return;
    }
    
    glClear(...);
    sphereRenderer_->render(...);
}
```

**Плюсы:**
- Гарантирует что только ОДИН инстанс владеет OpenGL в момент времени
- Защищает от context switching race
- Простая реализация

**Минусы:**
- Сериализует рендеринг всех инстансов
- Но это OK! Они и так делят один GPU

---

## 🔴 ПРОБЛЕМА #3: TIMER CALLBACK USE-AFTER-FREE

### Текущее состояние

**Файл:** `src/vst3/plug_view.cpp`

```cpp
tresult PLUGIN_API MorfeyPlugView::removed() {
    stopRenderTimer();  // ✅ Останавливает timer
    
    // Save state...
    
    morfey::gui::GUIManager* toDelete = guiManager_;
    guiManager_ = nullptr;  // ❌ "Atomic" write? НЕТ ГАРАНТИЙ!
    
    if (controller_) {
        controller_->guiManager = nullptr;  // ❌ Без mutex
    }
    
    toDelete->shutdown();  // ❌ Может быть USE-AFTER-FREE!
    delete toDelete;
}

// Timer callback
VOID CALLBACK TimerProc(...) {
    if (view && view->guiManager_) {  // ❌ READ может быть ПОСЛЕ delete!
        view->guiManager_->render();   // ☠️ USE-AFTER-FREE!
    }
}
```

### Проблема

**Windows Timer НЕ ГАРАНТИРУЕТ мгновенную остановку!**

```
Thread A (VST3):                    Thread B (Timer):
1. KillTimer(...)                   
2. guiManager_ = nullptr            
3. delete toDelete                  
                                    4. Timer fires! (pending message)
                                    5. if (view->guiManager_) ← nullptr, OK
                                    
BUT WORSE:
1. KillTimer(...)                   
                                    2. Timer fires! (already in queue)
                                    3. auto* mgr = view->guiManager_
2. guiManager_ = nullptr            
3. delete toDelete                  
                                    4. mgr->render() ← ☠️ USE-AFTER-FREE!
```

### Решение: Flush Message Queue

```cpp
void MorfeyPlugView::stopRenderTimer() {
#ifdef _WIN32
    if (timerId_ != 0 && childWindow_) {
        KillTimer(childWindow_, timerId_);
        
        // ✅ CRITICAL: Flush pending WM_TIMER messages!
        MSG msg;
        while (PeekMessage(&msg, childWindow_, WM_TIMER, WM_TIMER, PM_REMOVE)) {
            // Discard pending timer messages
        }
        
        gTimerViews.erase(timerId_);
        timeEndPeriod(1);
        
        timerId_ = 0;
        childWindow_ = nullptr;
    }
#endif
}
```

---

## 🔴 ПРОБЛЕМА #4: RAW POINTERS ВЕЗДЕ (NO RAII)

### Текущее состояние

```cpp
// gui_manager.h
class GUIManager {
private:
    WindowsOpenGLWindow* window_ = nullptr;      // ❌ RAW POINTER
    SphereRenderer* sphereRenderer_ = nullptr;   // ❌ RAW POINTER
    LayerManager* layerManager_ = nullptr;       // ❌ RAW POINTER
    void* imguiContext_ = nullptr;               // ❌ void*!
};

// plug_view.h
class MorfeyPlugView {
    morfey::gui::GUIManager* guiManager_;  // ❌ RAW POINTER
    MorfeyController* controller_;         // ❌ RAW POINTER (не владеет)
};
```

### Проблемы

1. **Manual memory management** - легко забыть delete
2. **Exception safety** - если exception → leak
3. **No ownership semantics** - кто владеет?
4. **Double delete** возможен
5. **Use-after-free** легко сделать

### Решение: RAII + Smart Pointers

```cpp
// gui_manager.h
class GUIManager {
private:
    std::unique_ptr<WindowsOpenGLWindow> window_;     // ✅ Owns window
    std::unique_ptr<SphereRenderer> sphereRenderer_;  // ✅ Owns renderer
    std::unique_ptr<LayerManager> layerManager_;      // ✅ Owns layer mgr
    
    struct ImGuiContextDeleter {
        void operator()(ImGuiContext* ctx) const {
            if (ctx) ImGui::DestroyContext(ctx);
        }
    };
    std::unique_ptr<ImGuiContext, ImGuiContextDeleter> imguiContext_;  // ✅ RAII!
};

// Cleanup is AUTOMATIC in destructor!
GUIManager::~GUIManager() {
    shutdown();  // Optional explicit cleanup
    // All unique_ptr's auto-delete in correct order
}
```

```cpp
// plug_view.h
class MorfeyPlugView {
private:
    std::unique_ptr<morfey::gui::GUIManager> guiManager_;  // ✅ Owns
    MorfeyController* controller_;  // ✅ Clear: не владеет (observer)
};
```

---

## 🔴 ПРОБЛЕМА #5: ОПАСНЫЙ ПОРЯДОК SHUTDOWN

### Текущее состояние

**Файл:** `src/gui/gui_manager.cpp`

```cpp
void GUIManager::shutdown() {
    // ❌ ЧТО ЕСЛИ ВЫЗВАНО ДВА РАЗА?
    
    window_->makeContextCurrent();  // ← Может быть nullptr!
    
    ImGui_ImplOpenGL3_Shutdown();   // Uses OpenGL
    sphereRenderer_->shutdown();    // glDelete* calls
    
    window_->destroy();             // Deletes context
    delete window_;                 // ❌ Manual delete
    
    // ❌ НЕТ ЗАЩИТЫ ОТ DOUBLE-CALL!
}
```

### Проблемы

1. Если `shutdown()` вызван 2 раза → double delete
2. Если exception в середине → частичная cleanup
3. Порядок не гарантирован при exception

### Решение: Idempotent Shutdown + RAII

```cpp
void GUIManager::shutdown() {
    if (!initialized_) {
        return;  // ✅ Idempotent - safe to call multiple times
    }
    
    try {
        // Make context current for cleanup
        if (window_) {
            window_->makeContextCurrent();
        }
        
        // Cleanup in REVERSE order of initialization
        if (imguiContext_) {
            ImGui::SetCurrentContext(imguiContext_.get());
            ImGui_ImplOpenGL3_Shutdown();
            // imguiContext_ auto-destroyed by unique_ptr
        }
        
        // sphereRenderer_ auto-destroyed by unique_ptr
        // layerManager_ auto-destroyed by unique_ptr
        // window_ auto-destroyed by unique_ptr (calls destroy())
        
    } catch (const std::exception& e) {
        MORFEY_LOG_ERROR("Exception during shutdown: {}", e.what());
        // Continue cleanup - don't throw from destructor path
    }
    
    initialized_ = false;
}
```

---

## 🔴 ПРОБЛЕМА #6: НЕЯВНЫЕ ЗАВИСИМОСТИ

### Текущее состояние

```cpp
// plug_view.cpp - attached()
guiManager_ = new morfey::gui::GUIManager();
guiManager_->initialize(...);

if (controller_) {
    guiManager_->restoreState(controller_->guiState);  // ← Копирует state
    controller_->guiManager = guiManager_;  // ← Shared pointer!
}

// controller.cpp - getState()
if (guiManager) {  // ❌ Проверка на nullptr
    guiManager->saveState(guiState);
}
```

### Проблема

**Controller и PlugView знают друг о друге + shared GUIManager = циклические зависимости!**

```
Controller ──→ GUIManager ←── PlugView
     ↑                              │
     └──────────────────────────────┘
```

Если PlugView удаляется первым:
1. `controller_->guiManager = nullptr` (ломает Controller)
2. Controller пытается `saveState()` → crash

### Решение: Observer Pattern

```cpp
// controller.h
class MorfeyController {
private:
    GUIState guiState_;  // ✅ Owns state, NOT GUIManager!
    
public:
    // ✅ Callbacks вместо shared pointers
    void onGUIAttached(GUIManager* mgr) {
        if (mgr) {
            mgr->restoreState(guiState_);
        }
    }
    
    void onGUIDetached(GUIManager* mgr) {
        if (mgr) {
            mgr->saveState(guiState_);
        }
    }
    
    // ❌ НЕТ БОЛЬШЕ controller->guiManager!
};

// plug_view.cpp
guiManager_->initialize(...);
if (controller_) {
    controller_->onGUIAttached(guiManager_.get());  // ✅ Уведомление
}

// removed()
if (controller_) {
    controller_->onGUIDetached(guiManager_.get());  // ✅ Уведомление
}
```

---

## 🔴 ПРОБЛЕМА #7: ОТСУТСТВИЕ ERROR RECOVERY

### Текущее состояние

```cpp
bool GUIManager::initialize(...) {
    window_ = new WindowsOpenGLWindow();
    if (!window_->create(...)) {
        delete window_;  // ✅ Cleanup
        window_ = nullptr;
        return false;
    }
    
    // Load GLAD...
    sphereRenderer_ = new SphereRenderer();
    sphereRenderer_->initialize(...);  // ❌ ЧТО ЕСЛИ FAIL?
    
    // ❌ ЧАСТИЧНАЯ ИНИЦИАЛИЗАЦИЯ! window_ создан, renderer_ нет!
    // ❌ КТО УДАЛИТ window_?
}
```

### Проблема

Если инициализация fail в середине:
1. Частичный state (window_ != nullptr, но renderer_ == nullptr)
2. Непонятно что cleanup'ить
3. Destructor должен обрабатывать partial init

### Решение: RAII + Exception Safety

```cpp
bool GUIManager::initialize(...) {
    try {
        // ✅ Use local unique_ptr until fully initialized
        auto window = std::make_unique<WindowsOpenGLWindow>();
        if (!window->create(...)) {
            return false;  // ✅ Auto-cleanup
        }
        
        if (!window->makeContextCurrent()) {
            return false;  // ✅ Auto-cleanup
        }
        
        // Load GLAD...
        
        auto renderer = std::make_unique<SphereRenderer>();
        renderer->initialize(...);
        
        auto layers = std::make_unique<LayerManager>();
        
        // ✅ ALL initialized successfully - commit to member variables
        window_ = std::move(window);
        sphereRenderer_ = std::move(renderer);
        layerManager_ = std::move(layers);
        
        initialized_ = true;
        return true;
        
    } catch (const std::exception& e) {
        MORFEY_LOG_ERROR("Initialization failed: {}", e.what());
        return false;  // ✅ All local unique_ptr's auto-cleanup
    }
}
```

---

## 📋 ПРИОРИТИЗАЦИЯ ИСПРАВЛЕНИЙ

### 🔴 CRITICAL (делать СЕЙЧАС)

1. **Проблема #2: OpenGL Context Mutex** (30 мин)
   - Добавить `std::mutex g_opengl_context_mutex`
   - Lock в `GUIManager::render()`
   - **ПРИЧИНА:** Предотвращает context corruption

2. **Проблема #3: Timer Flush** (15 мин)
   - Добавить `PeekMessage()` в `stopRenderTimer()`
   - **ПРИЧИНА:** Предотвращает use-after-free

3. **Проблема #1: Controller Mutex** (1 час)
   - Заменить `controller->guiManager` на thread-safe accessor
   - **ПРИЧИНА:** Предотвращает race conditions

### ⚠️ HIGH (делать на этой неделе)

4. **Проблема #4: RAII** (2-3 часа)
   - Заменить raw pointers на `std::unique_ptr`
   - **ПРИЧИНА:** Упрощает cleanup, предотвращает leaks

5. **Проблема #5: Idempotent Shutdown** (1 час)
   - Добавить защиту от double-call
   - **ПРИЧИНА:** Безопасность при errors

### 🟡 MEDIUM (следующая версия)

6. **Проблема #6: Observer Pattern** (2-3 часа)
   - Убрать циклические зависимости
   - **ПРИЧИНА:** Чистая архитектура

7. **Проблема #7: Exception Safety** (2 часа)
   - Улучшить error recovery
   - **ПРИЧИНА:** Надёжность

---

## 🎯 PLAN OF ACTION

### ФАЗА 1: Срочные фиксы (2 часа)
```cpp
// 1. Global OpenGL mutex
namespace {
    std::mutex g_opengl_context_mutex;
}

void GUIManager::render() {
    std::lock_guard<std::mutex> lock(g_opengl_context_mutex);
    // ... existing code
}

// 2. Timer flush
void MorfeyPlugView::stopRenderTimer() {
    KillTimer(...);
    MSG msg;
    while (PeekMessage(&msg, childWindow_, WM_TIMER, WM_TIMER, PM_REMOVE)) {}
    // ... existing code
}

// 3. Controller mutex (basic)
class MorfeyController {
    std::mutex guiMutex_;
    GUIManager* guiManager_ = nullptr;
public:
    void setGUIManager(GUIManager* mgr) {
        std::lock_guard<std::mutex> lock(guiMutex_);
        guiManager_ = mgr;
    }
};
```

### ФАЗА 2: RAII (4 часа)
- Заменить все raw pointers на smart pointers
- Убрать manual delete
- Тестировать после каждого изменения

### ФАЗА 3: Архитектура (6 часов)
- Observer pattern для Controller-PlugView
- Exception safety
- Unit tests для lifecycle

---

## 🚨 РЕКОМЕНДАЦИИ

### DO:
✅ Тестируй каждое изменение отдельно  
✅ Используй RAII везде  
✅ Mutex для shared state  
✅ Smart pointers для ownership  
✅ Idempotent shutdown  
✅ Логируй ВСЁ  

### DON'T:
❌ НЕ меняй несколько вещей сразу  
❌ НЕ используй raw pointers для владения  
❌ НЕ полагайся на порядок вызовов  
❌ НЕ игнорируй threading  
❌ НЕ забывай про exception safety  

---

## 📊 МЕТРИКИ ТЕКУЩЕГО СОСТОЯНИЯ

| Метрика | Значение | Оценка |
|---------|----------|--------|
| Thread Safety | 20% | 🔴 Критично |
| Memory Safety | 40% | 🔴 Плохо |
| Exception Safety | 30% | 🔴 Плохо |
| RAII Coverage | 10% | 🔴 Критично |
| Architecture Quality | 50% | ⚠️ Средне |
| **ОБЩАЯ ОЦЕНКА** | **30%** | 🔴 **КРИТИЧНО** |

---

**Вывод:** Проект РАБОТАЕТ, но архитектура ХРУПКАЯ. Каждое изменение в GUIManager ломает что-то, потому что фундаментальные проблемы не решены.

**Рекомендация:** Внедрить ФАЗУ 1 (срочные фиксы) СЕЙЧАС, ФАЗУ 2 (RAII) на этой неделе.
