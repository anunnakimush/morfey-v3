# ЭТАП 9: Preset System

**Статус:** ⏳ Ожидает  
**Приоритет:** 🟡 Средний  
**Оценка времени:** 2-3 дня  
**Зависимости:** ЭТАП 6, ЭТАП 7 завершены

---

## 🎯 ЦЕЛЬ

Реализовать систему сохранения и загрузки пресетов (состояний плагина) с сериализацией в JSON и интеграцией с VST3 state.

## 📋 ЗАДАЧИ

### 9.1 Preset структура
- [ ] Создать `include/morfey/serialization/preset.h`
- [ ] `struct Preset`:
  - `std::string version` ("1.0.0")
  - `Metadata metadata` (name, author, created, modified, tags, description)
  - `std::vector<Stroke> strokes`
  - `std::map<int, ModuleGraph> moduleGraphs`

### 9.2 PresetManager
- [ ] Создать `include/morfey/serialization/preset_manager.h`
- [ ] Методы:
  - `savePreset(const std::string& filepath, const Preset& preset)`
  - `loadPreset(const std::string& filepath) -> Preset`
  - `validatePreset(const json& data) -> bool`
- [ ] JSON сериализация через nlohmann/json
- [ ] Error handling (invalid JSON, missing fields)

### 9.3 Сериализация компонентов
- [ ] `Stroke::serialize()` / `deserialize()`
- [ ] `ModuleGraph::serialize()` / `deserialize()`
- [ ] `Connection::serialize()` / `deserialize()`
- [ ] Каждый DSP модуль: `serialize()` / `deserialize()`

### 9.4 Интеграция с VST3 state
- [ ] В `Processor::setState()`:
  ```cpp
  std::string json_str = readFromStream(state);
  Preset preset = PresetManager::loadFromString(json_str);
  audioEngine.applyPreset(preset);
  ```
- [ ] В `Processor::getState()`:
  ```cpp
  Preset preset = audioEngine.getCurrentPreset();
  std::string json_str = PresetManager::saveToString(preset);
  writeToStream(state, json_str);
  ```

### 9.5 Version migration
- [ ] Функция `migratePreset(json& data, const std::string& fromVersion)`
- [ ] Поддержка миграции с 1.0.0 → будущие версии
- [ ] Fallback для неизвестных полей

### 9.6 GUI Preset Browser
- [ ] ImGui окно "Preset Browser"
- [ ] Список пресетов из `resources/presets/`
- [ ] Кнопки: Load, Save, Save As, Delete
- [ ] Preview metadata (name, author, description)
- [ ] Search/filter по tags

### 9.7 Фабричные пресеты
- [ ] **"Clean"** - пустой preset без strokes
- [ ] **"Underwater"** - много Water кистей, focus на низкие частоты
- [ ] **"Metallic Storm"** - Metal кисти, focus на высокие частоты
- [ ] **"Hybrid"** - комбинация Water и Metal
- [ ] Сохранить в `resources/presets/*.morfey_preset`

### 9.8 Auto-save функция
- [ ] При закрытии плагина → auto-save в temp preset
- [ ] При открытии → предложить restore

## 🧪 ТЕСТЫ

- [ ] Создать custom preset → сохранить → загрузить → звук идентичен
- [ ] Сохранить проект DAW → закрыть → открыть → состояние восстановлено
- [ ] Загрузить каждый фабричный preset → звук соответствует описанию
- [ ] Симулировать старый формат → миграция работает

## 🎯 КРИТЕРИИ ЗАВЕРШЕНИЯ

- [ ] Preset сохранение/загрузка работает
- [ ] VST3 state интеграция
- [ ] GUI Preset Browser функционален
- [ ] 4 фабричных пресета доступны
- [ ] DAW проекты корректно сохраняют состояние

**Следующий этап:** [10_optimization.md](10_optimization.md)

---

**Дата начала:** _________  
**Дата завершения:** _________
