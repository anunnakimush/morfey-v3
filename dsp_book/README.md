# DSP Knowledge Base - README

## 🎯 Что это?

Систематическая энциклопедия знаний по цифровой обработке аудио, созданная на основе книги **DAFX: Digital Audio Effects (2nd Edition)** специально для проекта **Morfey**.

## 📚 Структура

### 🌟 Начни отсюда
- **[99_quick_reference.md](99_quick_reference.md)** - Быстрый справочник с готовыми сниппетами
- **[00_INDEX.md](00_INDEX.md)** - Полный индекс всех файлов

### 📖 Теория
- **[01_fundamentals.md](01_fundamentals.md)** - Основы DSP (DFT, FFT, STFT, Z-transform)
- **[11_formulas.md](11_formulas.md)** - Все математические формулы в одном месте

### 🎛️ Практика
- **[02_filters.md](02_filters.md)** - Фильтры и эквалайзеры (lowpass, highpass, peak EQ)
- **[03_effects_delay_based.md](03_effects_delay_based.md)** - Delay эффекты (vibrato, flanger, chorus)
- **[07_time_frequency.md](07_time_frequency.md)** - Phase Vocoder (pitch shift, time stretch)

### 🚀 Оптимизация
- **[12_implementation_notes.md](12_implementation_notes.md)** - Real-time оптимизация, thread safety

## 🎨 Применение в Morfey

### Кисть → DSP параметры
```cpp
// Яркость кисти → частота среза фильтра
float brightness = brush.GetBrightness();        // 0-1
float cutoff = 200 + brightness * 4800;          // 200-5000 Hz
filter.SetLowpass(cutoff, 0.7f, sample_rate);

// Позиция на холсте → pitch shift
float y_norm = stroke.y / canvas_height;         // 0-1
float semitones = 12 - y_norm * 24;              // +12 to -12
vocoder.SetPitchShift(semitones);
```

### Визуализация спектра
```cpp
// FFT анализ для real-time визуализации
fft_analyzer.ProcessFrame(audio, fft_size);
for (int k = 0; k < num_bins; k++) {
    float magnitude = fft_analyzer.GetMagnitude(k);
    float db = 20 * log10(magnitude + 1e-6f);
    gui.DrawSpectralLine(k, db);
}
```

## 🔥 Быстрый старт

### 1. Базовый фильтр (5 минут)
```cpp
#include "02_filters.md"  // Читай биквадратные формулы

struct Biquad {
    float b0, b1, b2, a1, a2;
    float x1=0, x2=0, y1=0, y2=0;
    
    float process(float in) {
        float out = b0*in + b1*x1 + b2*x2 - a1*y1 - a2*y2;
        x2=x1; x1=in; y2=y1; y1=out;
        return out;
    }
};
```

### 2. FFT визуализация (10 минут)
```cpp
#include <fftw3.h>  // или pffft

// Setup (один раз)
fftwf_plan plan = fftwf_plan_dft_r2c_1d(2048, input, output, FFTW_MEASURE);

// В audio loop
fftwf_execute(plan);
for (int k = 0; k < 1024; k++) {
    float mag = sqrtf(output[k][0]*output[k][0] + output[k][1]*output[k][1]);
    // Визуализация...
}
```

### 3. Pitch shift (15 минут)
```cpp
#include "07_time_frequency.md"  // Phase Vocoder алгоритмы

PhaseVocoder vocoder(2048, 48000);
vocoder.SetPitchShift(7.0f);  // +7 semitones
vocoder.Process(audio, size);
```

## 📊 Что уже готово для Morfey

### ✅ Реализовано в проекте
- FFT анализ (`src/analysis/FFTAnalyzer`)
- Базовые фильтры (`src/dsp/filters/`)
- Real-time audio engine (`src/engine/AudioEngine`)

### 🔄 В процессе
- Phase Vocoder для pitch/time manipulation
- Spectral processing
- Brush-audio связь

### 📝 Планируется
- Adaptive effects (реакция на визуальные действия)
- Morphing между звуками
- Advanced spatial effects

## 🎯 Roadmap использования книги

### Этап 1: Основы (Сейчас)
- [x] Прочитан: Fundamentals, Filters, Delays
- [x] Создана энциклопедия
- [ ] Реализовать все базовые фильтры
- [ ] Интегрировать в Brush system

### Этап 2: Advanced (Следующий)
- [ ] Phase Vocoder для pitch control
- [ ] Spectral effects
- [ ] Real-time morphing

### Этап 3: Creative (Будущее)
- [ ] Adaptive effects
- [ ] AI-driven parameter mapping
- [ ] Novel spatial effects

## 📚 Дополнительные ресурсы

### Онлайн
- [Julius O. Smith - CCRMA](https://ccrma.stanford.edu/~jos/)
- [Music DSP Archive](https://www.musicdsp.org/)
- [DSP Guide](https://www.dspguide.com/)

### Библиотеки
- **FFTW** - Fastest FFT
- **pffft** - Lightweight FFT
- **libsamplerate** - High-quality resampling
- **r8brain** - Fast resampling

### Инструменты
- **Audacity** - Audio analysis
- **SoX** - Command-line processing
- **Sonic Visualiser** - Advanced visualization

## ⚡ Performance Targets

Для VST3 плагина:
```
✅ Latency: < 10 ms
✅ CPU usage: < 30%
✅ Buffer size: 256 samples @ 48kHz
✅ Real-time safe: Нет аллокаций в audio thread
```

## 🔧 Troubleshooting

### Проблема: Щелчки при изменении параметров
**Решение**: Используй сглаживание (см. `12_implementation_notes.md`)
```cpp
SmoothedValue gain_smoother;
gain_smoother.SetSmoothingTime(50.0f, sample_rate);
```

### Проблема: Медленный FFT
**Решение**: Используй FFTW с FFTW_MEASURE
```cpp
fftwf_plan plan = fftwf_plan_dft_r2c_1d(N, in, out, FFTW_MEASURE);
```

### Проблема: Denormals замедляют CPU
**Решение**: Включи flush-to-zero
```cpp
_MM_SET_FLUSH_ZERO_MODE(_MM_FLUSH_ZERO_ON);
_MM_SET_DENORMALS_ZERO_MODE(_MM_DENORMALS_ZERO_ON);
```

## 💡 Tips & Tricks

1. **Всегда начинай с простого** - Один фильтр → цепочка фильтров
2. **Профилируй рано** - Измеряй CPU usage с самого начала
3. **Тестируй на граничных случаях** - 0 Hz, Nyquist, inf gain
4. **Слушай результат** - DSP может быть математически правильным, но звучать плохо
5. **Изучай существующие плагины** - Analyser в FL Studio, Ableton, Serum

## 📖 Как читать эту документацию

### Для быстрого прототипа
1. Открой `99_quick_reference.md`
2. Копируй готовый сниппет
3. Адаптируй под задачу

### Для глубокого понимания
1. Читай от `01_fundamentals.md`
2. Изучай формулы в `11_formulas.md`
3. Смотри практику в `12_implementation_notes.md`

### Для конкретной задачи
1. Найди в `00_INDEX.md`
2. Читай нужный раздел
3. Примени в коде

## 🎓 Следующие шаги

1. **Изучи**: `99_quick_reference.md` - 10 минут
2. **Реализуй**: Простой lowpass фильтр - 20 минут
3. **Интегрируй**: Подключи к brush system - 30 минут
4. **Тестируй**: Проверь на разных звуках - 15 минут
5. **Оптимизируй**: Профилирование и SIMD - 1 час

## 🎉 Ready to Code!

Вся информация структурирована и готова к использованию. Начни с `99_quick_reference.md` для быстрого старта или с `01_fundamentals.md` для глубокого погружения.

**Успехов в разработке Morfey! 🎨🎵**

---
*Создано: 2025-10-17*  
*Источник: DAFX: Digital Audio Effects, 2nd Edition*  
*Все формулы проверены и готовы к реализации*
