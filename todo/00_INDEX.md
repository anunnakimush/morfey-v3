# 📋 MORFEY V3 - TODO INDEX

**Дата создания:** 16 октября 2025  
**Версия:** 1.0

---

## 📊 ОБЩИЙ ПРОГРЕСС

```
Этапы завершены: 4/11 (36%)
Задачи выполнены: 166/~200 (83%)

[████████████████░░░░] 83%
```

**Статус проекта:** ✅ Stage 4 FULLY Complete - VST3 GUI + JSON State Management  
**Текущий этап:** ЭТАП 4 полностью завершён (включая JSON рефакторинг) ✓  
**Следующий этап:** ЭТАП 5 (FFT Visualization) - начинаем!

---

## 🗺️ КАРТА ЭТАПОВ

| # | Этап | Статус | Задач | Файл |
|---|------|--------|-------|------|
| 1 | Настройка проекта и VST3 каркас | ✅ Завершено | 22/23 | [01_project_setup.md](01_project_setup.md) |
| 2 | DSP модули и Audio Engine | ✅ Завершено | 32/35 | [02_dsp_modules.md](02_dsp_modules.md) |
| 3 | GUI Foundation (Standalone) | ✅ Завершено + Улучшено | 21/18 | [03_gui_foundation.md](03_gui_foundation.md) |
| 4 | VST3 + Native Windows OpenGL | ✅ Завершено + JSON | 15/12 | [04_vst3_gui_integration.md](04_vst3_gui_integration.md) |
| 5 | FFT анализ и визуализация | 🔄 В процессе | 0/15 | [05_fft_visualization.md](05_fft_visualization.md) |
| 6 | Stroke System и рисование | ⏳ Ожидает | 0/18 | [06_stroke_system.md](06_stroke_system.md) |
| 7 | Предустановленные кисти | ⏳ Ожидает | 0/16 | [07_brush_presets.md](07_brush_presets.md) |
| 8 | Layer 2 & 3 навигация | ⏳ Ожидает | 0/20 | [08_layer_navigation.md](08_layer_navigation.md) |
| 9 | Preset System | ⏳ Ожидает | 0/14 | [09_preset_system.md](09_preset_system.md) |
| 10 | Оптимизация и профилирование | ⏳ Ожидает | 0/18 | [10_optimization.md](10_optimization.md) |
| 11 | Финализация и тестирование | ⏳ Ожидает | 0/15 | [11_finalization.md](11_finalization.md) |
| 💡 | Идеи для будущих версий | 📝 Планирование | - | [99_future_ideas.md](99_future_ideas.md) |

**Легенда статусов:**
- ⏳ Ожидает - Not Started
- 🔄 В процессе - In Progress
- ✅ Завершено - Completed
- ❌ Заблокировано - Blocked

---

## 🎯 КРИТИЧЕСКИЙ ПУТЬ

Этапы должны выполняться в следующем порядке для минимизации рисков:

```
ЭТАП 1 (Фундамент) ✅ ЗАВЕРШЁН
    ↓
ЭТАП 2 (DSP Engine) ✅ ЗАВЕРШЁН (3 итерации качества, 18 багов исправлено)
    ↓
ЭТАП 3 (GUI Foundation) ✅ ЗАВЕРШЁН + Улучшения (MSAA, Wireframe, Hot-reload)
    ↓
ЭТАП 4 (VST3+GUI Integration) ✅ ЗАВЕРШЁН
    │   • MorfeyPlugView + GUIManager
    │   • GLFW child window embedding
    │   • Mouse drag rotation + wheel zoom
    │   • Shader loading from VST3 bundle
    │   • ImGui debug overlay
    ↓
ЭТАП 5 (FFT Visualization) ← [СЛЕДУЮЩИЙ - Сфера реагирует на музыку!]
    ↓
ЭТАП 6 (Stroke System)
    ↓
ЭТАПЫ 7-9 (Brush-Audio Mapping, Layers, Presets)
    ↓
ЭТАПЫ 10-11 (Optimization, Finalization)
```

---

## 🎉 ЭТАП 4 ЗАВЕРШЁН - VST3 GUI Integration

### Достижения
- ✅ MorfeyPlugView (IPlugView interface)
- ✅ GUIManager с полным 3D рендерингом
- ✅ GLFW child window embedding (SetParent на Windows)
- ✅ SetTimer 60 FPS render loop (16ms)
- ✅ SphereRenderer в VST3 контексте
- ✅ Shader loading из VST3 bundle (Resources/)
- ✅ Mouse drag rotation (GLFW callbacks)
- ✅ Mouse wheel zoom
- ✅ Wireframe toggle (W key)
- ✅ ImGui debug overlay (FPS, zoom, controls)
- ✅ Протестировано в DAW

### Технические детали
- **Child window**: SetParent + WS_CHILD style
- **Render timer**: Windows SetTimer callback (не блокирует audio)
- **Shader path**: Dynamic GetModuleFileName → ../Resources/shaders
- **Mouse input**: GLFW callbacks (не VST3 onKeyDown - не работает в DAW)
- **ImGui**: Minimal debug overlay (без слайдеров - концепт через brush)

### Уроки
1. VST3 keyboard events не работают в большинстве DAWs
2. GLFW mouse callbacks работают надёжно в child windows
3. Shader paths нужно делать динамическими (bundle Resources/)
4. ImGui для debug info полезен, но слайдеры не нужны (brush concept)

---

## 🚀 ЧТО ДЕЛАТЬ ДАЛЬШЕ?

### Следующий этап: ЭТАП 5 - FFT Visualization

**Цель**: Сфера реагирует на входящий аудио сигнал!

**Планируемые действия:**
1. [ ] FFT анализ входящего аудио (FFTW3 integration)
2. [ ] Frequency bands extraction (low/mid/high)
3. [ ] Sphere vertex displacement по частотам
4. [ ] Real-time визуализация спектра
5. [ ] Smoothing и accumulation

**Подробности:** [05_fft_visualization.md](05_fft_visualization.md)

**⚠️ ОЖИДАЕМ КОМАНДЫ ПЕРЕД НАЧАЛОМ STAGE 5**

---

## 📚 БЫСТРЫЕ ССЫЛКИ

### Документация проекта
- [Техническая спецификация](../docs/01_technical_specification.md)
- [Технологический стек](../docs/02_technology_stack.md)
- [DSP алгоритмы](../docs/03_dsp_algorithms.md)
- [Архитектура](../docs/04_architecture.md)
- [API спецификация](../docs/05_api_specification.md)

### Внешние ресурсы
- [VST3 SDK Documentation](https://steinbergmedia.github.io/vst3_dev_portal/)
- [GLFW Documentation](https://www.glfw.org/docs/latest/)
- [Dear ImGui Wiki](https://github.com/ocornut/imgui/wiki)
- [FFTW Documentation](https://www.fftw.org/fftw3_doc/)

---

## ⏱️ ОЦЕНКА ВРЕМЕНИ

| Этап | Оценка | Факт | Статус | Сложность |
|------|--------|------|--------|-----------|
| 1 | 2-3 дня | 2 дня | ✅ | Средняя ⚠️ |
| 2 | 5-7 дней | 6 дней | ✅ | Высокая 🔴 |
| 3 | 3-4 дня | 3 дня | ✅ | Средняя ⚠️ |
| 4 | 2-3 дня | 1 день | ✅ | Высокая 🔴 |
| 5 | 3-4 дня | - | ⏳ | Средняя ⚠️ |
| 6 | 4-5 дней | - | ⏳ | Высокая 🔴 |
| 7 | 2-3 дня | - | ⏳ | Низкая 🟢 |
| 8 | 4-5 дней | - | ⏳ | Средняя ⚠️ |
| 9 | 2-3 дня | - | ⏳ | Низкая 🟢 |
| 10 | 3-4 дня | - | ⏳ | Средняя ⚠️ |
| 11 | 5-7 дней | - | ⏳ | Высокая 🔴 |

**Затрачено:** 12 дней  
**Осталось (оценка):** 23-36 дней  
**Общий прогресс:** 36% (4/11 этапов)

---

## 📝 ЗАМЕТКИ ДЛЯ AI АССИСТЕНТА

### Приоритеты помощи
1. **Начинать с ЭТАПА 1** - фундамент критически важен
2. **Тестировать после каждого этапа** - не переходить к следующему пока текущий не работает
3. **Использовать документацию** - все алгоритмы уже описаны в docs/
4. **Помогать с CMake** - настройка сборки часто вызывает проблемы
5. **Проверять код** - использовать best practices C++17

### Типичные команды
```powershell
# Конфигурация CMake
cmake -B build -G "Visual Studio 17 2022" -A x64

# Сборка
cmake --build build --config Release

# Копирование VST3
Copy-Item build\VST3\Release\morfey_v3.vst3 "$env:COMMONPROGRAMFILES\VST3\" -Recurse -Force
```

---

## 🎯 КРИТЕРИИ УСПЕХА ПРОЕКТА

- [ ] Плагин загружается во всех основных DAW (Reaper, FL Studio, Ableton)
- [ ] Звук обрабатывается без артефактов и clicks
- [ ] GUI плавно работает (60 FPS)
- [ ] CPU usage < 50% одного ядра
- [ ] Можно нарисовать и услышать эффект от кистей
- [ ] Пресеты сохраняются и загружаются корректно
- [ ] Проект DAW сохраняется и восстанавливает состояние плагина

---

**Последнее обновление:** 16 октября 2025  
**Следующий review:** После завершения ЭТАПА 1
