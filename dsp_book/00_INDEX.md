# DSP Knowledge Encyclopedia - Index

## Источник
**Книга**: DAFX: Digital Audio Effects (Second Edition)  
**Редактор**: Udo Zölzer  
**Страниц**: 613  
**Издатель**: John Wiley & Sons, Ltd (2011)

## Структура энциклопедии

### Основные разделы

1. **[01_fundamentals.md](01_fundamentals.md)** - Основы DSP
   - Цифровые сигналы
   - Спектральный анализ
   - Z-преобразование
   - Дискретное преобразование Фурье (DFT/FFT)

2. **[02_filters.md](02_filters.md)** - Фильтры и задержки
   - Базовые фильтры (lowpass, highpass, bandpass, notch)
   - Эквалайзеры (shelving, peak)
   - FIR и IIR фильтры
   - Comb фильтры
   - Time-varying фильтры (wah-wah, phaser)

3. **[03_effects_delay_based.md](03_effects_delay_based.md)** - Эффекты на основе задержки
   - Vibrato
   - Flanger
   - Chorus
   - Echo
   - Fractional delay

4. **[04_modulators.md](04_modulators.md)** - Модуляторы и демодуляторы
   - Ring modulator
   - Amplitude modulator
   - SSB modulator
   - FM/PM модуляция
   - Vocoder

5. **[05_nonlinear_processing.md](05_nonlinear_processing.md)** - Нелинейная обработка
   - Компрессия/экспандирование
   - Лимитеры
   - Noise gate
   - Distortion/Overdrive
   - Tube saturation
   - Exciters/Enhancers

6. **[06_spatial_effects.md](06_spatial_effects.md)** - Пространственные эффекты
   - HRTF и бинауральное аудио
   - Панорамирование
   - Реверберация
   - 3D аудио
   - Doppler эффект

7. **[07_time_frequency.md](07_time_frequency.md)** - Time-Frequency обработка
   - Phase vocoder
   - STFT (Short-Time Fourier Transform)
   - Time stretching
   - Pitch shifting
   - Spectral filtering

8. **[08_time_segment.md](08_time_segment.md)** - Time-Segment обработка
   - PSOLA (Pitch-Synchronous Overlap-Add)
   - WSOLA (Waveform Similarity Overlap-Add)
   - Granular synthesis
   - Time stretching без изменения pitch

9. **[09_source_filter.md](09_source_filter.md)** - Source-Filter обработка
   - LPC (Linear Predictive Coding)
   - Cepstrum
   - Formant processing
   - Vocoding

10. **[10_adaptive_effects.md](10_adaptive_effects.md)** - Адаптивные эффекты
    - Feature extraction
    - Beat detection
    - Pitch detection
    - Adaptive mapping

11. **[11_spectral_processing.md](11_spectral_processing.md)** - Спектральная обработка
    - Sinusoidal modeling
    - SMS (Spectral Modeling Synthesis)
    - Peak detection/tracking
    - Harmonic + Residual model
    - Spectral morphing

12. **[11_formulas.md](11_formulas.md)** - Математические формулы
    - Ключевые уравнения
    - Передаточные функции
    - Биквадратные коэффициенты

13. **[12_implementation_notes.md](12_implementation_notes.md)** - Заметки по реализации
    - Оптимизация производительности
    - Real-time considerations
    - Численная стабильность
    - Anti-aliasing
    - Thread safety
    - Профилирование

14. **[99_quick_reference.md](99_quick_reference.md)** - Быстрый справочник ⭐
    - Частые значения параметров
    - Готовые сниппеты кода
    - Performance tips
    - Полезные константы

## Применение для проекта Morfey

### Приоритетные модули для реализации:
1. ✅ FFT/STFT анализ → визуализация спектра
2. ✅ Фильтры → формирование звука кистью
3. ✅ Модуляция → brush-controlled AM/FM/ring mod
4. ✅ Нелинейная обработка → компрессия и дисторшн для кисти
5. ✅ Пространственные эффекты → 3D панорамирование, reverb
6. 🔄 Time-frequency → изменение pitch/tempo в реальном времени
7. 🔄 Адаптивные эффекты → реакция на beat, яркость звука
8. 🔄 Spectral processing → морфинг между звуками, freeze, gate

### Связь с архитектурой проекта:
- `src/dsp/` → реализация алгоритмов из книги
- `src/analysis/` → FFT, spectral analysis, feature extraction
- `src/engine/` → real-time обработка
- `src/gui/` → визуализация спектра

## Обозначения

📖 - Теоретический материал  
🔬 - Математические формулы  
💻 - Примеры кода/псевдокод  
⚡ - Real-time оптимизации  
🎨 - Применение в Morfey  
⚠️ - Важные замечания

---
*Создано: 2025-01-17*  
*Последнее обновление: 2025-01-17 (добавлены главы 4-6, 8-11 после полного реанализа книги)*
