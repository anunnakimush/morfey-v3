# ЭТАП 3: GUI Foundation (Standalone)

**Статус:** ✅ Завершено  
**Приоритет:** 🟡 Средний  
**Оценка времени:** 3-4 дня  
**Зависимости:** ЭТАП 1 завершен (можно делать параллельно с ЭТАПОМ 2)

---

## 🎯 ЦЕЛЬ ЭТАПА

Создать standalone приложение с 3D сферой на OpenGL, которое можно вращать мышью. Это будет основа для GUI плагина. Пока без интеграции в VST3.

## 📦 DELIVERABLES

- [x] Standalone приложение запускается
- [x] GLFW окно с OpenGL context
- [x] ImGui интегрирован и работает
- [x] 3D сфера рендерится в центре экрана
- [x] Сфера вращается при drag мыши
- [x] LayerManager управляет zoom level
- [x] Framerate стабильный (60 FPS)

---

## 📋 ЗАДАЧИ

### 3.1 Настройка GLFW + GLAD + ImGui

#### 3.1.1 Создать standalone main.cpp
- [x] Файл: `src/gui/standalone_main.cpp`

#### 3.1.2 Инициализация GLFW
- [x] `glfwInit()`
- [x] Window hints для OpenGL 3.3 Core
- [x] Создать окно 1024x768
- [x] **Критерий:** Окно открывается ✓

#### 3.1.3 Загрузка GLAD
- [x] `#include <glad/gl.h>` (до GLFW!)
- [x] После создания context: `gladLoadGL(glfwGetProcAddress)`
- [x] **Критерий:** OpenGL функции доступны ✓

#### 3.1.4 Инициализация ImGui
- [x] Создать ImGui context
- [x] Инициализировать backends (GLFW + OpenGL3)
- [x] **Критерий:** ImGui ready ✓

#### 3.1.5 Основной render loop
- [x] Реализован с ImGui и 3D рендерингом ✓

#### 3.1.6 Cleanup
- [x] Корректный shutdown всех ресурсов ✓

#### 3.1.7 Настроить CMake для standalone
- [x] Файл: `src/gui/CMakeLists.txt` ✓

#### 3.1.8 Тест
- [x] Приложение запускается и работает ✓

---

### 3.2 SphereRenderer - базовая версия

#### 3.2.1 Создать sphere_renderer.h
- [x] Файл: `include/morfey/gui/sphere_renderer.h` ✓

#### 3.2.2 Генерация UV sphere mesh
- [x] 64 segments, 32 rings для гладкой сферы ✓

#### 3.2.3 VAO/VBO/EBO setup
- [x] Настроены vertex attributes ✓

#### 3.2.4 Создать простые шейдеры
- [x] `resources/shaders/sphere.vert` ✓
- [x] `resources/shaders/sphere.frag` ✓

#### 3.2.5 Shader loading и компиляция
- [x] Загрузка и компиляция работает ✓

#### 3.2.6 Реализовать render()
- [x] Рендеринг сферы с матрицами ✓

#### 3.2.7 Setup камеры
- [x] Perspective projection + view matrix ✓

#### 3.2.8 Интегрировать в render loop
- [x] Сфера рендерится в main loop ✓

#### 3.2.9 Тест
- [x] Сфера видна с освещением ✓

---

### 3.3 Вращение сферы

#### 3.3.1 Добавить mouse callbacks
- [x] Mouse button callback ✓
- [x] Cursor position callback ✓

#### 3.3.2 Обработка mouse drag
- [x] Детектирование drag состояния ✓

#### 3.3.3 Расчет rotation
- [x] GLM rotation matrices ✓

#### 3.3.4 Применить rotation в render
- [x] Передача rotation в renderer ✓

#### 3.3.5 Тест
- [x] Smooth вращение мышью ✓

---

### 3.4 LayerManager (упрощенная версия)

#### 3.4.1 Создать layer_manager.h
- [x] Файл: `include/morfey/gui/layer_manager.h` ✓

#### 3.4.2 Реализовать LayerManager
- [x] Zoom thresholds для 3 layers ✓

#### 3.4.3 Добавить scroll callback
- [x] Scroll wheel изменяет zoom ✓

#### 3.4.4 Отобразить zoom в ImGui
- [x] Debug window показывает zoom и layer ✓

#### 3.4.5 Тест
- [x] Zoom работает корректно ✓

---

## 🧪 ТЕСТИРОВАНИЕ

### Standalone приложение
- [x] Запустить `morfey_standalone.exe`
- [x] **Checklist:**
  - ✅ Окно 1024x768 открывается
  - ✅ Сфера видна в центре
  - ✅ Сфера вращается при drag
  - ✅ ImGui окно показывает zoom/layer
  - ✅ Scroll wheel изменяет zoom
  - ✅ FPS стабильный (~60)
  - ✅ Нет memory leaks

---

## 🎯 КРИТЕРИИ ЗАВЕРШЕНИЯ ЭТАПА

- [x] **Standalone приложение компилируется и запускается**
- [x] **3D сфера рендерится корректно**
- [x] **Вращение мышью работает плавно**
- [x] **ImGui интерфейс функционирует**
- [x] **LayerManager управляет zoom**
- [x] **FPS стабильный (60 FPS)**
- [x] **Нет memory leaks**

---

## 💡 УЛУЧШЕНИЯ ОТ COPILOT

После реализации базовой функциональности, возможные оптимизации:

1. **Shader hot-reload** → Редактировать шейдеры без перезапуска
   - Watch файлы shader'ов
   - Автоматическая перекомпиляция
   - Польза: Быстрая итерация визуалов

2. **Anti-aliasing (MSAA)** → Сглаживание краев сферы
   - Включить MSAA в GLFW (samples=4)
   - Польза: +качество визуала

3. **Wireframe mode** → Переключение на каркасный режим
   - Клавиша для `glPolygonMode(GL_FRONT_AND_BACK, GL_LINE)`
   - Польза: Отладка mesh'а

**Применить какое-то улучшение?**

---

**Дата начала:** 17 октября 2025  
**Дата завершения:** 17 октября 2025  
**Затраченное время:** ~1 час  
**Заметки:** Быстрая реализация благодаря готовой инфраструктуре. GLAD API изменился (использовать `gladLoadGL` вместо `gladLoadGLLoader`). Шейдеры загружаются относительно working directory.
