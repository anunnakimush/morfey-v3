# ЭТАП 7: Предустановленные кисти

**Статус:** ⏳ Ожидает  
**Приоритет:** 🟡 Средний  
**Оценка времени:** 2-3 дня  
**Зависимости:** ЭТАП 6 завершен

---

## 🎯 ЦЕЛЬ

Создать предустановленные кисти "Water" и "Metal" с соответствующими DSP цепочками и визуальными стилями.

## 📋 ЗАДАЧИ

### 7.1 BrushDefinition структура
- [ ] Создать `include/morfey/serialization/brush_definition.h`
- [ ] `struct BrushDefinition`:
  - `std::string name`
  - `BrushType type`
  - `ModuleGraph moduleGraph` - DSP цепочка
  - `VisualProperties visual` (color, trailStyle, width, glow)

### 7.2 Water кисть - DSP
- [ ] Создать ModuleGraph:
  - **Transient Softener** (EnvelopeFollower + downward expander)
  - **Stereo Widener** (Mid-Side processing, увеличение Side)
  - **Spectral Blur** (малый reverb: Size=20%, Decay=0.3s, Mix=15%)
- [ ] Реализовать EnvelopeFollower утилиту
- [ ] Реализовать Mid-Side processor

### 7.3 Water кисть - визуал
- [ ] Цвет: cyan `(0.0, 0.7, 1.0, 0.8)`
- [ ] Trail style: soft (мягкие размытые края)
- [ ] Trail width: 0.05
- [ ] Glow intensity: 0.6

### 7.4 Metal кисть - DSP
- [ ] Создать ModuleGraph:
  - **Transient Sharpener** (EnvelopeFollower + upward compression)
  - **Harmonic Enhancer** (subtle tube distortion)
  - **Mid Focuser** (Mid-Side processing, уменьшение Side)

### 7.5 Metal кисть - визуал
- [ ] Цвет: amber `(1.0, 0.6, 0.0, 0.9)`
- [ ] Trail style: sharp (четкие резкие края)
- [ ] Trail width: 0.03
- [ ] Glow intensity: 0.9

### 7.6 BrushManager
- [ ] Создать `include/morfey/serialization/brush_manager.h`
- [ ] Загрузка `.morfey_brush` файлов из `resources/presets/`
- [ ] Методы: `getBrush(name)`, `saveBrush(definition, filepath)`
- [ ] JSON сериализация/десериализация

### 7.7 Сохранить кисти в файлы
- [ ] `resources/presets/water.morfey_brush` (JSON)
- [ ] `resources/presets/metal.morfey_brush` (JSON)
- [ ] Валидация schema

### 7.8 GUI выбор кисти
- [ ] ImGui список доступных кистей
- [ ] Preview иконки/цвета
- [ ] Hotkeys: W (Water), M (Metal)

## 🧪 ТЕСТЫ

- [ ] Загрузить Water кисть → звук становится "влажным"
- [ ] Загрузить Metal кисть → звук становится "металлическим"
- [ ] Сохранить custom кисть → загрузить → работает идентично

## 🎯 КРИТЕРИИ ЗАВЕРШЕНИЯ

- [ ] 2 предустановленные кисти работают
- [ ] JSON сериализация/десериализация
- [ ] Можно переключаться между кистями
- [ ] Визуал соответствует типу кисти

**Следующий этап:** [08_layer_navigation.md](08_layer_navigation.md)

---

**Дата начала:** _________  
**Дата завершения:** _________
