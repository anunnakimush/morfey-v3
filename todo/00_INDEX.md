# 📋 MORFEY V3 - TODO INDEX

**Дата создания:** 16 октября 2025  
**Версия:** 2.0 - Feature Flags + Micro-Tasks  
**Последнее обновление:** 18 октября 2025

---

## �️ НОВЫЙ ПОДХОД К РАЗРАБОТКЕ

**Проблема:** Каждое нововведение ломало существующий код, приходилось тратить время на откат.

**Решение:** Комбинация Feature Flags + Micro-Tasks

### ✅ Feature Flags
```cmake
option(MORFEY_ENABLE_FFT "Enable FFT" OFF)  # v0.2
option(MORFEY_ENABLE_STROKE_SYSTEM "Enable Strokes" OFF)  # v0.3
option(MORFEY_ENABLE_PRESET_SYSTEM "Enable Presets" OFF)  # v0.4
```

**Преимущества:**
- v0.1 всегда стабилен (все флаги OFF)
- Можно тестировать новые фичи без риска
- Легкий откат: `set(FLAG OFF)` и пересборка

### 🧩 Micro-Tasks
Большие этапы разбиты на задачи по 1-2 часа:
- Каждая задача независима
- Можно тестировать после каждой
- Легко откатить отдельную задачу

---

## 📊 ОБЩИЙ ПРОГРЕСС

**Текущая версия:** v0.1 (Stable Baseline) ✅  
**Следующая версия:** v0.2 (FFT Visualization) - 0/8 micro-tasks

Подробный прогресс: [PROGRESS.md](PROGRESS.md)

---

## 🗺️ КАРТА ВЕРСИЙ

| Ver | Название | Статус | Micro-Tasks | Feature Flag |
|-----|----------|--------|-------------|--------------|
| 0.1 | Stable Baseline | ✅ Complete | - | All OFF |
| 0.2 | FFT Visualization | ⏳ Not Started | 0/8 | `MORFEY_ENABLE_FFT` |
| 0.3 | Stroke System | ⏳ Planned | 0/?? | `MORFEY_ENABLE_STROKE_SYSTEM` |
| 0.4 | Layer Navigation | ⏳ Planned | 0/?? | - |
| 0.5 | Preset System | ⏳ Planned | 0/?? | `MORFEY_ENABLE_PRESET_SYSTEM` |
| 1.0 | Release | ⏳ Planned | 0/?? | All ON |

---

## 📚 НОВАЯ СТРУКТУРА TODO

### Старый подход (проблемный):
```
05_fft_visualization.md  ← 1 большой файл, 15 задач, 3-4 дня
```

### Новый подход (безопасный):
```
05_fft_visualization/
  00_overview.md           ← Обзор цели
  05a_fftw3_integration.md ← 1h, изолированный тест
  05b_fft_analyzer_class.md ← 2h, standalone класс
  05c_audio_integration.md  ← 2h, первое касание к plugin
  05d_thread_safe_data.md   ← 2h, lock-free передача
  05e_imgui_debug.md        ← 1h, debug визуализация
  05f_point_rendering.md    ← 2h, простой рендеринг
  05g_star_shaders.md       ← 2h, красивые шейдеры
  05h_optimization.md       ← 2h, профилирование
```

**Преимущества:**
- Каждая задача 1-2 часа
- Легко тестировать после каждой
- Легко откатить без потери всей работы
- Понятный прогресс (3/8 вместо "в процессе")

---

## 🚀 БЫСТРЫЙ СТАРТ

### Сборка Stable v0.1 (без новых фич)
```bash
cmake --preset=stable
cmake --build --preset=stable
```

### Сборка Development v0.2 (с FFT)
```bash
cmake --preset=dev-fft
cmake --build --preset=dev-fft
```

### Начать работу над FFT
1. Читай `todo/05_fft_visualization/00_overview.md`
2. Начни с `05a_fftw3_integration.md`
3. После каждой задачи обновляй `todo/PROGRESS.md`
4. Если что-то не работает → откат и попробуй снова

---

## 🎯 КРИТИЧЕСКИЙ ПУТЬ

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
