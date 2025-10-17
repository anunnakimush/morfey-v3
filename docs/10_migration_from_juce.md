# MORFEY v3 - Миграция с JUCE на чистый C++

**Дата:** 16 октября 2025  
**Версия:** 1.0

---

## ОБЗОР ИЗМЕНЕНИЙ

Проект **MORFEY v3** был переработан для использования **чистого C++** вместо фреймворка JUCE.

---

## ЧТО ИЗМЕНИЛОСЬ

### 1. VST3 Plugin Framework

**Было (JUCE):**
```cpp
class MorfeyProcessor : public juce::AudioProcessor {
    void processBlock(AudioBuffer<float>& buffer);
};
```

**Стало (чистый VST3 SDK):**
```cpp
class MorfeyProcessor : public Steinberg::Vst::AudioEffect {
    tresult PLUGIN_API process(Vst::ProcessData& data);
};
```

### 2. GUI Framework

**Было (JUCE):**
- `juce::Component` для UI
- `juce::OpenGLContext` для 3D
- `juce::Button`, `juce::Slider` и т.д.

**Стало:**
- **GLFW 3.3+** для управления окном и input
- **OpenGL 3.3+** напрямую для 3D rendering
- **Dear ImGui 1.89+** для UI controls и debug

### 3. DSP Processing

**Было (JUCE):**
- `juce::dsp::ProcessorChain`
- `juce::dsp::IIR::Filter`
- `juce::dsp::DelayLine`
- `juce::dsp::Reverb`

**Стало (чистый C++):**
- Собственные реализации всех DSP модулей
- SIMD оптимизации (SSE/AVX)
- Lock-free структуры для realtime audio
- **libsamplerate** для качественного resampling

### 4. Threading & Sync

**Было (JUCE):**
- `juce::Thread`
- `juce::CriticalSection`
- `juce::MessageManager`

**Стало (STL C++17):**
- `std::thread`
- `std::mutex`, `std::atomic`
- Собственные lock-free очереди

---

## НОВЫЕ БИБЛИОТЕКИ

| Библиотека | Назначение | Лицензия |
|------------|------------|----------|
| **VST3 SDK 3.7.7+** | Plugin framework | Proprietary (бесплатно) |
| **GLFW 3.3+** | Window & input | Zlib |
| **GLAD 2.0** | OpenGL loader | Public Domain |
| **Dear ImGui 1.89+** | GUI controls | MIT |
| **libsamplerate 0.2.2** | Resampling | BSD-2-Clause |
| **RtAudio 5.2+** | Audio I/O (тестирование) | MIT |

---

## ПРЕИМУЩЕСТВА НОВОЙ АРХИТЕКТУРЫ

### ✅ Размер бинарника
- **Было:** ~5-10 MB (с JUCE)
- **Стало:** ~1-2 MB (без JUCE)
- **Улучшение:** 70-80% меньше

### ✅ Время компиляции
- **Было:** Медленное (JUCE headers огромные)
- **Стало:** Быстрое (меньше зависимостей)
- **Улучшение:** В 2-3 раза быстрее

### ✅ Контроль над кодом
- **Было:** Много абстракций JUCE
- **Стало:** Прямой доступ ко всем API
- **Улучшение:** Полная прозрачность

### ✅ Отладка
- **Было:** Сложно из-за оберток JUCE
- **Стало:** Прямые вызовы API
- **Улучшение:** Проще найти баги

### ✅ Лицензирование
- **Было:** GPL-3.0 или коммерческая лицензия JUCE (~€50/месяц)
- **Стало:** GPL-2.0 (из-за FFTW3) или BSD/MIT/Public Domain
- **Улучшение:** Нет платы за JUCE

---

## НЕДОСТАТКИ

### ⚠️ Больше boilerplate кода
- Нужно самостоятельно реализовывать VST3 интерфейсы
- Больше низкоуровневой работы с OpenGL
- Нет готовых DSP модулей

### ⚠️ Кривая обучения
- Требуется знание VST3 SDK API
- Требуется знание OpenGL
- Требуется понимание audio programming patterns

---

## СТРУКТУРА ПРОЕКТА (НОВАЯ)

```
morfey_v3/
├── src/
│   ├── vst3/              # VST3 SDK integration (НОВОЕ!)
│   │   ├── processor.cpp  # IAudioProcessor
│   │   ├── controller.cpp # IEditController
│   │   ├── plug_view.cpp  # GLFW integration
│   │   └── factory.cpp    # Plugin factory
│   ├── gui/               # GLFW + ImGui + OpenGL (ИЗМЕНЕНО!)
│   │   ├── window.cpp     # GLFW window
│   │   ├── ui_controls.cpp# ImGui widgets
│   │   └── ...
│   ├── dsp/               # Чистый C++ DSP (ИЗМЕНЕНО!)
│   │   ├── filters.cpp    # Custom filters
│   │   ├── simd_utils.cpp # SSE/AVX
│   │   └── ...
│   └── ...
│
├── third_party/
│   ├── vst3sdk/           # НОВОЕ! (вместо JUCE)
│   ├── glfw/              # НОВОЕ!
│   ├── glad/              # НОВОЕ!
│   ├── imgui/             # НОВОЕ!
│   ├── libsamplerate/     # НОВОЕ!
│   └── ...
```

---

## ОБНОВЛЕННЫЕ ДОКУМЕНТЫ

1. ✅ **02_technology_stack.md** - полностью переработан
2. ✅ **04_architecture.md** - обновлен Plugin Processor
3. ✅ **09_vst3_integration.md** - новый документ с примерами
4. ✅ **00_INDEX.md** - добавлена ссылка на новый документ

---

## СЛЕДУЮЩИЕ ШАГИ

1. **Изучить** `docs/09_vst3_integration.md` для понимания VST3 API
2. **Скачать** VST3 SDK 3.7.7+ с [Steinberg](https://www.steinberg.net/vst3sdk)
3. **Скачать** GLFW, GLAD, ImGui, libsamplerate
4. **Настроить** CMake проект согласно `docs/09_vst3_integration.md`
5. **Реализовать** базовый VST3 plugin (processor + controller)
6. **Интегрировать** GLFW окно в VST3
7. **Портировать** DSP код из спецификации в чистый C++

---

## МИГРАЦИОННАЯ ТАБЛИЦА API

| JUCE API | Замена без JUCE |
|----------|-----------------|
| `AudioProcessor` | `Vst::AudioEffect` (VST3 SDK) |
| `AudioBuffer<float>` | Собственный класс + `Vst::ProcessData` |
| `juce::OpenGLContext` | GLFW + GLAD + OpenGL |
| `juce::Component` | Dear ImGui widgets |
| `juce::dsp::IIR::Filter` | Собственная реализация + SIMD |
| `juce::dsp::DelayLine` | Собственная реализация |
| `juce::dsp::Reverb` | Freeverb алгоритм (собственный) |
| `juce::Thread` | `std::thread` |
| `juce::CriticalSection` | `std::mutex` / `std::atomic` |
| `juce::XmlElement` | `nlohmann/json` |

---

## ВОПРОСЫ И ОТВЕТЫ

**Q: Зачем отказываться от JUCE?**
A: Меньше размер, больше контроль, нет лицензионных ограничений, быстрее компиляция.

**Q: Сложнее ли разрабатывать без JUCE?**
A: Да, требуется больше низкоуровневого кода, но вы получаете полный контроль.

**Q: Что делать с DSP модулями?**
A: Реализовать самостоятельно на чистом C++ с SIMD оптимизациями или использовать готовые библиотеки (не JUCE).

**Q: Как тестировать плагин без DAW?**
A: Создать standalone хост на RtAudio для быстрого тестирования DSP.

**Q: Можно ли вернуться к JUCE?**
A: Да, но придется переписать VST3 integration, GUI и возможно DSP части.

---

## ССЫЛКИ

- [VST3 SDK Documentation](https://steinbergmedia.github.io/vst3_dev_portal/)
- [GLFW Documentation](https://www.glfw.org/documentation.html)
- [Dear ImGui Wiki](https://github.com/ocornut/imgui/wiki)
- [OpenGL Tutorial](https://learnopengl.com/)
- [libsamplerate](http://www.mega-nerd.com/SRC/)

---

**КОНЕЦ ДОКУМЕНТА**
