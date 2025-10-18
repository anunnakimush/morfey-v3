# ⚠️ КРИТИЧНО: АРХИТЕКТУРНЫЕ ПРОБЛЕМЫ ОБНАРУЖЕНЫ

**Дата:** 18 октября 2025  
**Статус:** 🔴 Требуется немедленное внимание

---

## 🎯 TL;DR

Проект **РАБОТАЕТ**, но архитектура **ХРУПКАЯ**. Каждое изменение в `GUIManager` может всё сломать.

**Обнаружено 7 критических проблем:**

1. ❌ **Нет thread-safety** для multi-instance
2. ❌ **OpenGL context race** → "сфера пропала"
3. ❌ **Timer use-after-free** → краши
4. ❌ **Raw pointers** → memory leaks
5. ❌ **Опасный shutdown** → double-delete
6. ❌ **Циклические зависимости** → сложный cleanup
7. ❌ **Нет error recovery** → partial init

---

## 📚 ГДЕ ЧИТАТЬ

1. **[docs/ARCHITECTURE_ANALYSIS.md](docs/ARCHITECTURE_ANALYSIS.md)**  
   Полный технический анализ всех проблем (30 мин чтения)

2. **[docs/ARCHITECTURE_FIX_PLAN.md](docs/ARCHITECTURE_FIX_PLAN.md)**  
   Пошаговый план исправлений с кодом (готов к применению)

3. **[docs/99_critical_bugs.md](docs/99_critical_bugs.md)**  
   История критических багов (обновлён)

---

## 🚨 ЧТО ДЕЛАТЬ СЕЙЧАС

### ФАЗА 1: Срочные фиксы (2 часа) 🔴

```cpp
// 1. Global OpenGL mutex (30 мин)
namespace {
    std::mutex g_opengl_context_mutex;
}

void GUIManager::render() {
    std::lock_guard<std::mutex> lock(g_opengl_context_mutex);  // ← ADD
    // ... existing code
}

// 2. Timer flush (15 мин)
void MorfeyPlugView::stopRenderTimer() {
    KillTimer(...);
    MSG msg;
    while (PeekMessage(&msg, childWindow_, WM_TIMER, WM_TIMER, PM_REMOVE)) {}  // ← ADD
    // ... existing code
}

// 3. Controller mutex (1 час)
class MorfeyController {
    std::mutex guiManagerMutex_;  // ← ADD
    void setGUIManager(GUIManager* mgr);  // ← ADD
    GUIManager* getGUIManager();  // ← ADD
};
```

### ФАЗА 2: RAII (3 часа) ⚠️

```cpp
// Заменить raw pointers на unique_ptr
class GUIManager {
    std::unique_ptr<WindowsOpenGLWindow> window_;
    std::unique_ptr<SphereRenderer> sphereRenderer_;
    std::unique_ptr<LayerManager> layerManager_;
    // ... auto-cleanup!
};
```

---

## ✅ ПОСЛЕ ФИКСОВ

- ✅ Thread-safe rendering
- ✅ No use-after-free
- ✅ No memory leaks
- ✅ Robust shutdown
- ✅ **Безопасно развивать дальше!**

---

## 🎓 ПОЧЕМУ ЭТО ВАЖНО

**Сейчас:** Bug #1 исправлен, но фундаментальные проблемы остались:
- Отсутствие мутексов → будущие race conditions
- Raw pointers → будущие memory leaks
- Опасный cleanup → будущие double-delete

**После фиксов:** Код станет robust, можно безопасно добавлять FFT, stroke system, etc.

---

## 📋 БЫСТРЫЙ СТАРТ

```powershell
# 1. Прочитай план
cat docs/ARCHITECTURE_FIX_PLAN.md

# 2. Примени FIX #1 (OpenGL mutex)
# Редактируй: src/gui/gui_manager.cpp
# Добавь: std::mutex g_opengl_context_mutex

# 3. Тестируй
cmake --build build --config Release
# Открой 4 инстанса в Ableton
# Закрой один → остальные работают?

# 4. Коммить если OK
git add -A
git commit -m "Fix: Add OpenGL context mutex (FIX #1)"

# 5. Повтори для FIX #2, #3, etc.
```

---

## 🚧 БЛОКЕРЫ ДЛЯ ДАЛЬНЕЙШЕЙ РАЗРАБОТКИ

**НЕ НАЧИНАЙ STAGE 5 (FFT) БЕЗ ФИКСОВ!**

Причины:
1. FFT добавит ещё больше threading → усугубит race conditions
2. Новые OpenGL ресурсы → больше cleanup проблем
3. Будет невозможно отдебажить что сломалось

**Сначала:** Исправь фундамент (5 часов)  
**Затем:** Безопасно добавляй FFT

---

## 📊 ПРИОРИТИЗАЦИЯ

| Фикс | Время | Приоритет | Когда |
|------|-------|-----------|-------|
| #1 OpenGL Mutex | 30 мин | 🔴 CRITICAL | Сейчас |
| #2 Timer Flush | 15 мин | 🔴 CRITICAL | Сейчас |
| #3 Controller Mutex | 1 час | 🔴 CRITICAL | Сегодня |
| #4 RAII | 2 часа | ⚠️ HIGH | Завтра |
| #5 Idempotent Shutdown | 30 мин | ⚠️ HIGH | Завтра |
| #6 Observer Pattern | 3 часа | 🟡 MEDIUM | v0.2 |

---

## 💡 ГЛАВНЫЙ УРОК

> **"Работающий код ≠ Правильный код"**

Проект работает благодаря Bug #1 fix, но архитектура требует усиления.  
5 часов работы сейчас = недели стабильной разработки потом.

---

**Следующий шаг:** Читай `docs/ARCHITECTURE_FIX_PLAN.md` и применяй фиксы по порядку.
