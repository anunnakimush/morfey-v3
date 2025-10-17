# ЭТАП 6: Stroke System и рисование

**Статус:** ⏳ Ожидает  
**Приоритет:** 🔴 Критический  
**Оценка времени:** 4-5 дней  
**Зависимости:** ЭТАП 5 завершен

---

## 🎯 ЦЕЛЬ

Реализовать систему "мазков кистью" - возможность рисовать по сфере и применять DSP эффекты к соответствующим частотам.

## 📋 ЗАДАЧИ

### 6.1 Stroke структура
- [ ] Создать `include/morfey/common/stroke.h`
- [ ] `struct Stroke`:
  - `int id`
  - `BrushType brushType` (WATER/METAL)
  - `std::vector<glm::vec3> points` - путь на сфере
  - `float intensity` (0-1)
  - `int moduleGraphId` - ссылка на DSP цепочку

### 6.2 StrokeManager класс
- [ ] Создать `include/morfey/engine/stroke_manager.h`
- [ ] `std::vector<Stroke> activeStrokes` (max 20)
- [ ] Методы:
  - `addStroke(points, brushType, intensity)`
  - `removeStroke(id)`
  - `getAffectingStrokes(frequency)` - какие strokes влияют
  - `interpolateIntensity(frequency)` - wet/dry mix

### 6.3 Raycasting для рисования
- [ ] Создать `Raycaster` утилиту
- [ ] Screen coords → 3D ray
- [ ] Ray-sphere intersection
- [ ] Возвращает 3D точку на сфере (или nullopt)

### 6.4 Интерактивность
- [ ] Mouse down → начать новый stroke
- [ ] Mouse drag → добавлять точки в `currentStroke`
- [ ] Mouse up → сохранить stroke в `StrokeManager`
- [ ] Клавиши W/M для выбора кисти

### 6.5 BrushTrail renderer
- [ ] Создать `include/morfey/gui/brush_trail.h`
- [ ] Line strip rendering для визуализации пути
- [ ] Разные цвета: cyan (Water), amber (Metal)
- [ ] Fade-out анимация после создания
- [ ] Glow эффект (bloom или alpha blending)

### 6.6 Интеграция в Audio Engine
- [ ] `StrokeManager` в `AudioEngine`
- [ ] Для каждого frequency bin:
  - Определить affecting strokes
  - Применить соответствующие moduleGraphs
  - Интерполяция intensity как wet/dry
- [ ] Band processing (обработка диапазонов частот)

### 6.7 GUI выбор кисти
- [ ] ImGui panel с выбором кисти
- [ ] Preview иконки
- [ ] Hotkeys: W (Water), M (Metal)

## 🧪 ТЕСТЫ

- [ ] Нарисовать Water stroke → услышать reverb на затронутых частотах
- [ ] Нарисовать Metal stroke → услышать distortion
- [ ] 20 одновременных strokes → нет performance issues
- [ ] Удалить stroke → эффект пропадает

## 🎯 КРИТЕРИИ ЗАВЕРШЕНИЯ

- [ ] Можно рисовать по сфере мышью
- [ ] Strokes визуализируются
- [ ] DSP эффекты применяются к частотам
- [ ] CPU usage приемлемый

**Следующий этап:** [07_brush_presets.md](07_brush_presets.md)

---

**Дата начала:** _________  
**Дата завершения:** _________
