# 🔧 ПЛАН ИСПРАВЛЕНИЯ АРХИТЕКТУРЫ MORFEY V3

**Дата:** 18 октября 2025  
**Версия:** Критические фиксы v0.1.1  
**Приоритет:** 🔴 КРИТИЧНО

---

## 📋 OVERVIEW

Этот план содержит КОНКРЕТНЫЕ изменения для исправления 7 критических проблем.

**Стратегия:**
1. ✅ Делаем по одному фиксу за раз
2. ✅ Тестируем после каждого
3. ✅ Коммитим работающий код
4. ✅ Если что-то сломалось → откат

---

## 🚨 FIX #1: OPENGL CONTEXT MUTEX (30 минут)

### Проблема
Multiple instances вызывают `render()` одновременно → context switching race → corrupted rendering

### Решение

**Файл:** `src/gui/gui_manager.cpp`

```cpp
// ДОБАВИТЬ В НАЧАЛО ФАЙЛА (после includes)
namespace {
    // Global mutex to serialize OpenGL context switching across ALL instances
    // Prevents race condition when multiple instances try to render simultaneously
    std::mutex g_opengl_context_mutex;
}

// ИЗМЕНИТЬ GUIManager::render()
void GUIManager::render() {
    if (!initialized_ || !window_ || !sphereRenderer_) {
        return;
    }
    
    // ДОБАВИТЬ LOCK ЗДЕСЬ! ⬇️
    std::lock_guard<std::mutex> contextLock(g_opengl_context_mutex);
    
    // Prevent re-entrant calls (Windows message loop can cause nested render)
    if (isRendering_) {
        return;
    }
    isRendering_ = true;

    try {
        // ... existing code (без изменений)
    }
    catch (...) {
        std::cerr << "Exception in render()!" << std::endl;
    }
    
    isRendering_ = false;
}
```

**ДОБАВИТЬ include в начало файла:**
```cpp
#include <mutex>  // ← ADD THIS
```

### Тестирование
1. Собрать проект
2. Открыть 4 инстанса в Ableton
3. Проверить что все рендерят корректно
4. Закрыть один → остальные продолжают работать

### Критерий успеха
✅ Все инстансы рендерят корректно  
✅ "Сфера пропала" больше не воспроизводится  
✅ Нет OpenGL ошибок в логах

---

## 🚨 FIX #2: TIMER MESSAGE FLUSH (15 минут)

### Проблема
`KillTimer()` не гарантирует что pending WM_TIMER messages удалены → use-after-free

### Решение

**Файл:** `src/vst3/plug_view.cpp`

```cpp
void MorfeyPlugView::stopRenderTimer() {
#ifdef _WIN32
    if (timerId_ != 0 && childWindow_) {
        // Stop timer
        KillTimer(childWindow_, timerId_);
        
        // ✅ CRITICAL: Flush pending WM_TIMER messages from message queue!
        // KillTimer() doesn't remove messages already in queue, so we must
        // manually remove them to prevent use-after-free when guiManager_ is deleted.
        MSG msg;
        while (PeekMessage(&msg, childWindow_, WM_TIMER, WM_TIMER, PM_REMOVE)) {
            // Discard all pending WM_TIMER messages for this window
            MORFEY_LOG_INFO("stopRenderTimer() - Flushed pending WM_TIMER message");
        }
        
        gTimerViews.erase(timerId_);
        
        // Restore default timer resolution
        timeEndPeriod(1);
        
        MORFEY_LOG_INFO("MorfeyPlugView::stopRenderTimer() - Timer stopped (ID: {})", timerId_);
        timerId_ = 0;
        childWindow_ = nullptr;
    }
#endif
}
```

### Тестирование
1. Собрать
2. Открыть 4 инстанса
3. Закрыть один БЫСТРО (пока идёт рендеринг)
4. Проверить логи на отсутствие use-after-free

### Критерий успеха
✅ Нет крашей при закрытии инстанса  
✅ В логах видны "Flushed pending WM_TIMER message"  
✅ Ableton не крашит

---

## 🚨 FIX #3: CONTROLLER GUIMANAGER MUTEX (1 час)

### Проблема
`controller->guiManager` пишется/читается без синхронизации → race condition

### Решение - ВАРИАНТ A (простой)

**Файл:** `include/morfey/vst3/controller.h`

```cpp
#include <mutex>  // ← ADD

class MorfeyController : public Steinberg::Vst::EditController
{
public:
    // ... existing methods
    
    // ✅ Thread-safe GUI manager access
    void setGUIManager(morfey::gui::GUIManager* mgr) {
        std::lock_guard<std::mutex> lock(guiManagerMutex_);
        guiManager_ = mgr;
    }
    
    morfey::gui::GUIManager* getGUIManager() {
        std::lock_guard<std::mutex> lock(guiManagerMutex_);
        return guiManager_;
    }

private:
    std::mutex guiManagerMutex_;  // ✅ Protects guiManager_
    morfey::gui::GUIManager* guiManager_ = nullptr;  // ✅ Now private
    
    // ... existing members
};
```

**Файл:** `src/vst3/plug_view.cpp`

```cpp
// В attached() - ЗАМЕНИТЬ:
// OLD:
if (controller_) {
    controller_->guiManager = guiManager_;
}

// NEW:
if (controller_) {
    controller_->setGUIManager(guiManager_);  // ✅ Thread-safe
}

// В removed() - ЗАМЕНИТЬ:
// OLD:
if (controller_) {
    controller_->guiManager = nullptr;
}

// NEW:
if (controller_) {
    controller_->setGUIManager(nullptr);  // ✅ Thread-safe
}
```

**Файл:** `src/vst3/controller.cpp`

```cpp
// В setState() и getState() - ИСПОЛЬЗОВАТЬ ACCESSOR:

// OLD:
if (guiManager) {
    guiManager->saveState(guiState);
}

// NEW:
auto* guiMgr = getGUIManager();  // ✅ Thread-safe
if (guiMgr) {
    guiMgr->saveState(guiState);
}
```

### Тестирование
1. Собрать
2. Открыть несколько инстансов
3. Сохранить проект DAW
4. Закрыть/открыть инстансы
5. Загрузить проект

### Критерий успеха
✅ Нет race conditions  
✅ State сохраняется корректно  
✅ Никаких крашей

---

## ⚠️ FIX #4: RAII - PHASE 1 (2 часа)

### Проблема
Raw pointers требуют manual cleanup → легко забыть delete → leaks

### Решение

**Файл:** `include/morfey/gui/gui_manager.h`

```cpp
#include <memory>  // ← ADD

class GUIManager {
public:
    // ... existing methods
    
private:
    // ✅ CHANGE: Raw pointers → unique_ptr
    std::unique_ptr<WindowsOpenGLWindow> window_;
    std::unique_ptr<SphereRenderer> sphereRenderer_;
    std::unique_ptr<LayerManager> layerManager_;
    
    // ✅ RAII for ImGui context
    struct ImGuiContextDeleter {
        void operator()(ImGuiContext* ctx) const {
            if (ctx) {
                ImGui::SetCurrentContext(ctx);
                ImGui_ImplOpenGL3_Shutdown();
#ifdef _WIN32
                ImGui_ImplWin32_Shutdown();
#endif
                ImGui::DestroyContext(ctx);
            }
        }
    };
    std::unique_ptr<ImGuiContext, ImGuiContextDeleter> imguiContext_;
    
    // ... rest unchanged
};
```

**Файл:** `src/gui/gui_manager.cpp`

```cpp
// В initialize() - ЗАМЕНИТЬ:

// OLD:
window_ = new WindowsOpenGLWindow();
if (!window_->create(...)) {
    delete window_;
    window_ = nullptr;
    return false;
}

// NEW:
window_ = std::make_unique<WindowsOpenGLWindow>();
if (!window_->create(parentWindow, width, height)) {
    // ✅ Auto-cleanup if fail
    return false;
}

// Аналогично для sphereRenderer_ и layerManager_:
sphereRenderer_ = std::make_unique<SphereRenderer>();
layerManager_ = std::make_unique<LayerManager>();

// ImGui:
// OLD:
imguiContext_ = ImGui::CreateContext();

// NEW:
imguiContext_.reset(ImGui::CreateContext());  // ✅ RAII

// В shutdown() - УДАЛИТЬ manual delete:

// OLD:
if (sphereRenderer_) {
    sphereRenderer_->shutdown();
    delete sphereRenderer_;
    sphereRenderer_ = nullptr;
}

// NEW:
if (sphereRenderer_) {
    sphereRenderer_->shutdown();
    sphereRenderer_.reset();  // ✅ Explicit reset, auto-delete
}

// Или просто вызвать shutdown() и всё - unique_ptr сам удалит в деструкторе!
```

### Тестирование
1. Собрать
2. Открыть/закрыть инстансы много раз
3. Проверить memory leaks (Task Manager)
4. Проверить что всё работает

### Критерий успеха
✅ Нет memory leaks  
✅ Нет double-delete крашей  
✅ Всё работает как раньше

---

## ⚠️ FIX #5: IDEMPOTENT SHUTDOWN (30 минут)

### Проблема
`shutdown()` можно вызвать 2 раза → double delete → crash

### Решение

**Файл:** `src/gui/gui_manager.cpp`

```cpp
void GUIManager::shutdown() {
    // ✅ IDEMPOTENT: Safe to call multiple times
    if (!initialized_) {
        MORFEY_LOG_WARN("GUIManager::shutdown() - Already shut down");
        return;
    }
    
    MORFEY_LOG_INFO("GUIManager::shutdown() - START (Thread ID: {})", GetCurrentThreadId());
    
    try {
        // Make context current for cleanup (CRITICAL!)
        if (window_) {
            MORFEY_LOG_INFO("GUIManager::shutdown() - Making context current for cleanup");
            if (!window_->makeContextCurrent()) {
                MORFEY_LOG_ERROR("GUIManager::shutdown() - Failed to make context current!");
            }
        }
        
        // Cleanup ImGui (uses OpenGL)
        if (imguiContext_) {
            MORFEY_LOG_INFO("GUIManager::shutdown() - Shutting down ImGui");
            ImGui::SetCurrentContext(imguiContext_.get());
            // Deleter will handle cleanup
            imguiContext_.reset();
        }

        // Cleanup renderers
        if (sphereRenderer_) {
            MORFEY_LOG_INFO("GUIManager::shutdown() - Shutting down SphereRenderer");
            sphereRenderer_->shutdown();
            sphereRenderer_.reset();
        }

        if (layerManager_) {
            MORFEY_LOG_INFO("GUIManager::shutdown() - Deleting LayerManager");
            layerManager_.reset();
        }

        // Destroy window LAST
        if (window_) {
            MORFEY_LOG_INFO("GUIManager::shutdown() - Destroying OpenGL window");
            window_->destroy();
            window_.reset();
        }
        
    } catch (const std::exception& e) {
        MORFEY_LOG_ERROR("GUIManager::shutdown() - Exception: {}", e.what());
        // Don't throw - we're likely in destructor path
    }
    
    initialized_ = false;
    MORFEY_LOG_INFO("GUIManager::shutdown() - COMPLETE");
}
```

### Тестирование
1. Вызвать `shutdown()` дважды
2. Вызвать в деструкторе и до деструктора
3. Проверить логи

### Критерий успеха
✅ Второй вызов игнорируется  
✅ Нет крашей  
✅ Логи показывают "Already shut down"

---

## 🟡 FIX #6: OBSERVER PATTERN (3 часа) - OPTIONAL

### Проблема
Циклические зависимости Controller ↔ PlugView ↔ GUIManager

### Решение

**ЭТО МОЖНО СДЕЛАТЬ ПОЗЖЕ!** Не критично для стабильности.

Основная идея:
- Controller хранит ТОЛЬКО `GUIState`
- НЕ хранит `GUIManager*`
- PlugView уведомляет Controller через callbacks

---

## 📝 ПОРЯДОК ПРИМЕНЕНИЯ ФИКСОВ

### ШАГ 1: Срочные фиксы (сегодня)
```
✅ FIX #1: OpenGL Context Mutex (30 мин)
✅ FIX #2: Timer Flush (15 мин)
✅ FIX #3: Controller Mutex (1 час)
```
**Общее время:** ~2 часа  
**Тестирование:** 30 минут  
**Итого:** 2.5 часа

### ШАГ 2: RAII (завтра)
```
✅ FIX #4: RAII Phase 1 (2 часа)
✅ FIX #5: Idempotent Shutdown (30 мин)
```
**Общее время:** 2.5 часа  
**Тестирование:** 1 час  
**Итого:** 3.5 часа

### ШАГ 3: Архитектура (опционально)
```
🟡 FIX #6: Observer Pattern (3 часа)
```
**Можно отложить до v0.2**

---

## 🧪 ТЕСТОВЫЙ СЦЕНАРИЙ

После каждого фикса выполнить:

1. **Сборка:**
   ```powershell
   cmake --build build --config Release
   Copy-Item build\VST3\Release\morfey_v3.vst3 "$env:COMMONPROGRAMFILES\VST3\" -Recurse -Force
   ```

2. **Базовый тест:**
   - Открыть Ableton
   - Загрузить 4 инстанса Morfey
   - Проверить что все рендерят
   - Закрыть один инстанс крестиком
   - Остальные должны продолжать работать

3. **Stress test:**
   - Открыть/закрыть инстансы 10 раз
   - Сохранить/загрузить проект
   - Проверить CPU usage
   - Проверить memory (Task Manager)

4. **Проверка логов:**
   ```powershell
   cat C:\morfey_v3\morfey_v3.log | Select-String "ERROR|FAIL|CRASH"
   ```
   Должно быть пусто!

---

## ✅ CHECKLIST ПЕРЕД КОММИТОМ

После всех фиксов:

- [ ] Все фиксы применены
- [ ] Проект собирается без warnings
- [ ] Базовый тест пройден
- [ ] Stress test пройден
- [ ] Нет ошибок в логах
- [ ] Нет memory leaks (по Task Manager)
- [ ] CPU usage нормальный (<50% на инстанс)
- [ ] Документация обновлена (99_critical_bugs.md)

---

## 📊 ОЖИДАЕМЫЕ РЕЗУЛЬТАТЫ

### До фиксов (текущее):
- ❌ Context corruption при multi-instance
- ❌ Possible use-after-free в timer
- ❌ Race conditions в controller
- ❌ Memory leaks возможны
- ❌ Хрупкий код

### После фиксов:
- ✅ Thread-safe OpenGL rendering
- ✅ No use-after-free
- ✅ Thread-safe controller access
- ✅ No memory leaks (RAII)
- ✅ Robust shutdown
- ✅ **Можно безопасно развивать дальше!**

---

## 🚨 ЧТО ДЕЛАТЬ ЕСЛИ ЧТО-ТО СЛОМАЛОСЬ

1. **НЕ ПАНИКУЙ!**
2. Проверь логи: `cat C:\morfey_v3\morfey_v3.log`
3. Откати последний фикс: `git revert HEAD`
4. Проверь что старая версия работает
5. Изучи что пошло не так
6. Попробуй снова с изменениями

**ВАЖНО:** Делай по ОДНОМУ фиксу за раз, тестируй, коммить!

---

## 📚 ССЫЛКИ

- [99_critical_bugs.md](99_critical_bugs.md) - История багов
- [ARCHITECTURE_ANALYSIS.md](ARCHITECTURE_ANALYSIS.md) - Детальный анализ
- [TODO Index](../todo/00_INDEX.md) - План разработки

---

**Последнее обновление:** 18 октября 2025  
**Статус:** Готов к применению
