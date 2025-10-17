# ЭТАП 8: Layer 2 & 3 навигация

**Статус:** ⏳ Ожидает  
**Приоритет:** 🟡 Средний  
**Оценка времени:** 4-5 дней  
**Зависимости:** ЭТАП 5, ЭТАП 6 завершены

---

## 🎯 ЦЕЛЬ

Реализовать систему zoom с тремя уровнями детализации: Layer 1 (обзор сферы), Layer 2 (детальный вид частот), Layer 3 (модульный граф).

## 📋 ЗАДАЧИ

### 8.1 Zoom переходы в LayerManager
- [ ] Smooth interpolation zoom level (LERP)
- [ ] Thresholds:
  - Layer 1: 1x - 100x
  - Layer 2: 100x - 500x
  - Layer 3: 500x+
- [ ] Callback `onLayerChanged()`
- [ ] Анимация transition (0.4s duration)

### 8.2 Layer 2 - детальный вид
- [ ] Zoom camera к surface сферы (ближе)
- [ ] Увеличить размер звезд (scale *= zoom)
- [ ] Показать частотную ось:
  - Вертикальные линии с метками Hz
  - Логарифмическая шкала (20Hz, 100Hz, 1kHz, 10kHz, 20kHz)
- [ ] Добавить сетку координат (latitude/longitude)
- [ ] Hover над звездой → tooltip с частотой в Hz

### 8.3 Layer 2 - интерактивность
- [ ] Click на звезду → highlight
- [ ] Показать amplitude в dB
- [ ] Показать список affecting strokes

### 8.4 Layer 3 - ModuleRenderer
- [ ] Создать `include/morfey/gui/module_renderer.h`
- [ ] Переключить renderer (не сфера)
- [ ] "Звезды" → rectangular ноды модулей
- [ ] Рендеринг нод:
  - ImGui styled boxes
  - Или OpenGL quads с текстом
- [ ] Color coding по типу: Distortion=red, Delay=blue, Reverb=purple

### 8.5 Layer 3 - Connections
- [ ] Рендеринг connections между модулями
- [ ] Bezier curves или прямые линии
- [ ] Audio flow анимация:
  - Частицы движутся по линиям
  - Скорость зависит от amplitude

### 8.6 Layer 3 - интерактивность
- [ ] Drag & drop для создания connections
- [ ] Click на модуль → ImGui окно с параметрами
- [ ] Real-time изменение параметров
- [ ] Delete connection (right-click)

### 8.7 Синхронизация GUI ↔ AudioEngine
- [ ] Lock-free command queue для изменений графа
- [ ] Команды: AddNode, RemoveNode, Connect, Disconnect, SetParameter
- [ ] Audio thread применяет команды в безопасные моменты
- [ ] GUI получает feedback (success/failure)

### 8.8 Тесты навигации
- [ ] Scroll wheel: Layer 1 → 2 → 3 плавно
- [ ] Back transition: Layer 3 → 2 → 1
- [ ] Анимации smooth (не рывками)

## 🧪 ТЕСТЫ

- [ ] Layer 2: Hover показывает частоту
- [ ] Layer 3: Создать connection → услышать эффект
- [ ] Layer 3: Изменить параметр → мгновенный feedback
- [ ] Transitions не вызывают lag

## 🎯 КРИТЕРИИ ЗАВЕРШЕНИЯ

- [ ] 3 layer работают корректно
- [ ] Zoom transitions плавные
- [ ] Layer 3 позволяет редактировать граф
- [ ] GUI ↔ Audio синхронизация thread-safe

**Следующий этап:** [09_preset_system.md](09_preset_system.md)

---

**Дата начала:** _________  
**Дата завершения:** _________
