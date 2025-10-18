# Критичные баги и их решения

> ⚠️ **ВАЖНО**: Этот документ содержит информацию о критичных багах которые было очень сложно найти и исправить. Перед изменением кода, описанного здесь, ОБЯЗАТЕЛЬНО перечитайте этот файл!

> 🔍 **НОВОЕ (18 октября 2025)**: Проведён глубокий анализ архитектуры. Обнаружено 7 критических проблем, которые делают код хрупким.
> 
> 📋 **Читайте:**
> - [ARCHITECTURE_ANALYSIS.md](ARCHITECTURE_ANALYSIS.md) - Полный анализ проблем
> - [ARCHITECTURE_FIX_PLAN.md](ARCHITECTURE_FIX_PLAN.md) - Конкретный план исправлений
>
> **TL;DR:** Код работает, но любое изменение в GUIManager может всё сломать из-за:
> 1. Отсутствия thread-safety
> 2. OpenGL context race conditions
> 3. Use-after-free в timer callbacks
> 4. Raw pointers вместо RAII
> 5. Неправильного lifecycle management
>
> **План:** Применить срочные фиксы (2 часа), затем RAII (3 часа). После этого код будет robust.

---

## 🔴 Bug #1: Multi-Instance Crash при закрытии GUI (2025-10-17/18)

**Время на решение**: ~12 часов отладки через множество сессий

### Симптомы
- При открытии нескольких инстансов плагина в Ableton (3-4 окна)
- Закрытие ОДНОГО инстанса крестиком → **весь Ableton крашит**
- Дополнительный симптом: "сфера пропала" - рендеринг в других инстансах останавливается
- Логи показывали что ВСЕ cleanup операции завершились успешно
- Краш происходил ПОСЛЕ последнего лога (~MorfeyPlugView() destructor)

### Причина
**OpenGL ресурсы удалялись БЕЗ активного контекста!**

Детали:
1. Все VST3 callbacks выполняются в ОДНОМ потоке (например, Thread 23360)
2. Каждый инстанс создаёт свой OpenGL контекст (HGLRC: 0x10001, 0x10002, 0x10003, etc.)
3. При закрытии инстанса вызывается `GUIManager::shutdown()`:
   ```cpp
   // СТАРЫЙ (НЕПРАВИЛЬНЫЙ) ПОРЯДОК:
   ImGui::DestroyContext()           // ← Использует OpenGL!
   sphereRenderer_->shutdown()       // ← glDeleteVertexArrays, glDeleteBuffers!
   window_->destroy()                // ← Удаляет OpenGL контекст
   ```

4. **Проблема**: `ImGui_ImplOpenGL3_Shutdown()` и `SphereRenderer::shutdown()` вызывают OpenGL функции:
   - `glDeleteVertexArrays()`
   - `glDeleteBuffers()`
   - `glDeleteProgram()`
   
5. Эти функции требуют АКТИВНОГО OpenGL контекста, но контекст ещё не был активирован для cleanup!

6. Результат:
   - OpenGL драйвер крашит при попытке удалить ресурсы без контекста
   - Или другие инстансы пытаются рендерить в это время и получают некорректное состояние
   - Windows/OpenGL driver crash → Ableton crash

### Решение

**КРИТИЧНО**: Вызвать `makeContextCurrent()` В НАЧАЛЕ `shutdown()` перед любыми OpenGL операциями!

#### Файл: `src/gui/gui_manager.cpp`

```cpp
void GUIManager::shutdown() {
    MORFEY_LOG_INFO("GUIManager::shutdown() - START (Thread ID: {})", GetCurrentThreadId());
    
    // ✅ КРИТИЧНО: Make context current BEFORE any OpenGL cleanup!
    // ImGui, SphereRenderer all need active context for cleanup
    if (window_) {
        MORFEY_LOG_INFO("GUIManager::shutdown() - Making context current for cleanup");
        if (!window_->makeContextCurrent()) {
            MORFEY_LOG_ERROR("GUIManager::shutdown() - Failed to make context current! OpenGL cleanup may fail!");
        } else {
            MORFEY_LOG_INFO("GUIManager::shutdown() - Context current for cleanup");
        }
    }
    
    // ⚠️ ТЕПЕРЬ БЕЗОПАСНО: контекст активен, можно удалять OpenGL ресурсы
    
    // Cleanup ImGui (uses OpenGL)
    if (initialized_ && imguiContext_) {
        ImGui::SetCurrentContext((ImGuiContext*)imguiContext_);
        ImGui_ImplOpenGL3_Shutdown();  // ← OpenGL calls!
        // ...
    }

    // Cleanup SphereRenderer (uses OpenGL)
    if (sphereRenderer_) {
        sphereRenderer_->shutdown();  // ← glDeleteVertexArrays, etc!
        // ...
    }

    // Destroy window and context LAST
    if (window_) {
        window_->destroy();  // ← Now safe to delete context
        // ...
    }
}
```

### ❌ НЕ УДАЛЯТЬ / НЕ ИЗМЕНЯТЬ

**Этот код спас нас от краша:**

1. **В `GUIManager::shutdown()`** - makeContextCurrent() ПЕРЕД cleanup:
   ```cpp
   if (window_) {
       if (!window_->makeContextCurrent()) {
           MORFEY_LOG_ERROR("Failed to make context current!");
       }
   }
   ```
   **Причина**: Без этого все OpenGL cleanup операции крашат!

2. **Порядок cleanup в shutdown()**:
   ```cpp
   // 1. Активировать контекст
   window_->makeContextCurrent();
   
   // 2. Cleanup ImGui (OpenGL ресурсы)
   ImGui_ImplOpenGL3_Shutdown();
   
   // 3. Cleanup SphereRenderer (OpenGL ресурсы)
   sphereRenderer_->shutdown();
   
   // 4. Cleanup LayerManager (не использует OpenGL)
   
   // 5. ПОСЛЕДНИМ удаляем window и контекст
   window_->destroy();
   ```
   **Причина**: Контекст должен быть ПОСЛЕДНИМ что удаляется!

3. **В `SphereRenderer::shutdown()`** - все glDelete* вызовы:
   ```cpp
   void SphereRenderer::shutdown() {
       // ⚠️ Предполагается что контекст УЖЕ активен!
       // GUIManager::shutdown() вызывает makeContextCurrent() перед этим
       if (vao_) glDeleteVertexArrays(1, &vao_);
       if (vbo_) glDeleteBuffers(1, &vbo_);
       if (ebo_) glDeleteBuffers(1, &ebo_);
       if (shaderProgram_) glDeleteProgram(shaderProgram_);
   }
   ```
   **Причина**: Эти функции требуют активный контекст!

### Дополнительные изменения

**Logging cleanup** (для избежания спама):

В `windows_opengl_window.cpp` убран INFO logging из `makeContextCurrent()`:
```cpp
bool WindowsOpenGLWindow::makeContextCurrent() {
    // Don't log every call - only failures (this is called 200 times/sec per instance!)
    BOOL result = wglMakeCurrent(hdc_, hglrc_);
    if (result != TRUE) {
        MORFEY_LOG_ERROR("wglMakeCurrent FAILED! ..."); // ← Логируем только ошибки
    }
    return (result == TRUE);
}
```
**Причина**: При 200 FPS * 4 инстанса = 800 логов/сек, файл перегружен.

### Как это обнаружили

1. **Попытка 1-7**: Думали что проблема в GLAD loading → исправили, но краш остался
2. **Попытка 8-9**: Думали что Timer race condition → исправили shutdown порядок, краш остался
3. **Попытка 10**: Добавили comprehensive logging → все логи показывали SUCCESS, но краш происходил ПОСЛЕ
4. **Попытка 11**: Добавили детальное логирование Windows API → всё успешно, краш после
5. **Попытка 12-13**: Пользователь сказал "попробуй прологировать в целом все файлы проекта, возможно проблема выяснится неожиданно"
6. **Решение**: Проанализировали ВСЕ файлы проекта, нашли что `SphereRenderer::shutdown()` вызывает `glDelete*()` без проверки контекста!

### Уроки

1. **OpenGL требует активный контекст для ВСЕХ операций**, даже для cleanup!
2. **Comprehensive logging критично** - без логов мы бы не поняли что краш после наших операций
3. **Думай о неочевидном** - проблема была не в Windows API или timer, а в базовом правиле OpenGL
4. **Анализ всех файлов** иногда лучше чем фокус на подозрительных участках

### Тестирование

Для проверки что баг не вернулся:
1. Открыть 4 инстанса плагина в Ableton
2. Закрыть любой инстанс крестиком
3. Остальные должны продолжать рендерить
4. Ableton НЕ должен крашить

---

## Добавление новых багов

При обнаружении критичного бага добавьте секцию по шаблону:

```markdown
## 🔴 Bug #N: [Короткое описание] (YYYY-MM-DD)

**Время на решение**: [время]

### Симптомы
[Что видел пользователь]

### Причина
[Техническая причина]

### Решение
[Код и объяснение]

### ❌ НЕ УДАЛЯТЬ / НЕ ИЗМЕНЯТЬ
[Критичный код с комментариями]

### Как это обнаружили
[Процесс отладки]

### Уроки
[Что узнали]
```
