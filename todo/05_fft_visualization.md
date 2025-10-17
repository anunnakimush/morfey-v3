# ЭТАП 5: FFT Анализ и визуализация "звезд"

**Статус:** ⏳ Ожидает  
**Приоритет:** 🔴 Критический  
**Оценка времени:** 3-4 дня  
**Зависимости:** ЭТАП 2, ЭТАП 4 завершены

---

## 🎯 ЦЕЛЬ

Добавить FFT анализ аудио и визуализацию частотного спектра в виде "звезд" на 3D сфере.

## 📋 ЗАДАЧИ

### 5.1 FFTW3 интеграция ✅ ГОТОВО
- [x] Настроить CMake для линковки `libfftw3f-3.lib` (vcpkg)
- [x] Тест: простой FFT с синусоидой (440Hz PASSED)

### 5.2 FFTAnalyzer класс ✅ ГОТОВО (максимальная точность)
- [x] Создать `include/morfey/analysis/fft_analyzer.h`
- [x] Инициализация `fftwf_plan` (Real→Complex, size 2048)
- [x] Генерация Hann window
- [x] Метод `process(const float* samples, int numSamples)`
- [x] Метод `getMagnitudes()` - возвращает `float[1025]` (numBins = N/2+1)
- [x] Exponential moving average для сглаживания
- [x] Исправлена индексация fftwf_complex output
- [x] **ТОЧНАЯ нормализация с учётом Hann coherent gain**:
  - Обычные бины (1..N/2-1): 4.0f / N (компенсация окна + single-sided)
  - DC/Nyquist (0, N/2): 2.0f / N
  - Результат: -1.07 dB для unit sine 440Hz (±1dB точность)

### 5.3 Интеграция в AudioEngine
- [ ] Добавить `FFTAnalyzer` в `AudioEngine`
- [ ] Ring buffer для накопления 2048 samples
- [ ] Когда буфер полон → запуск FFT
- [ ] Расчет magnitude spectrum

### 5.4 Thread-safe передача данных
- [ ] Lock-free механизм (atomic pointer swap)
- [ ] Или triple buffering
- [ ] GUI читает последний готовый спектр без блокировки audio thread

### 5.5 Рендеринг звезд на сфере
- [ ] Создать `StarRenderer` класс
- [ ] Mapping: частота (Hz) → Y координата сферы (логарифмическая шкала)
- [ ] Mapping: amplitude (dB) → размер/яркость звезды
- [ ] Instanced rendering для 1024 точек
- [ ] Shader с point sprites или billboard quads
- [ ] Цветовая схема: холодный (низ) → теплый (верх)

### 5.6 Шейдер для звезд
- [ ] Файл: `resources/shaders/stars.vert`
- [ ] Vertex shader с instancing
- [ ] Файл: `resources/shaders/stars.frag`
- [ ] Fragment shader с glow эффектом

### 5.7 Интеграция в GUIManager
- [ ] `GUIManager` получает magnitude данные
- [ ] Метод `updateSpectrum(const float* magnitudes)`
- [ ] Рендеринг звезд после сферы

## 🧪 ТЕСТЫ

- [ ] Подать синусоиду 440Hz → яркая звезда на соответствующей высоте
- [ ] Музыка → звезды танцуют в реальном времени
- [ ] CPU usage FFT < 5%

## 🎯 КРИТЕРИИ ЗАВЕРШЕНИЯ

- [ ] FFT работает корректно
- [ ] 1024 звезды рендерятся на сфере
- [ ] Звезды реагируют на аудио
- [ ] Framerate стабильный (60 FPS)

**Следующий этап:** [06_stroke_system.md](06_stroke_system.md)

---

**Дата начала:** _________  
**Дата завершения:** _________
