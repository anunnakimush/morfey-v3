# Основы цифровой обработки сигналов (DSP)

## 📖 Введение

Digital Audio Effects (DAFX) - это программные или аппаратные инструменты для модификации аудиосигналов.

```
[Input Signal] → [DAFX] → [Output Signal]
                    ↑
              [Control Parameters]
```

## 🔬 Цифровые сигналы

### Дискретизация (Sampling)
Аналоговый сигнал x(t) преобразуется в дискретный x[n]:

```
x[n] = x(nT)
```
где:
- n = 0, 1, 2, ... (индекс сэмпла)
- T = 1/fs (период дискретизации)
- fs = частота дискретизации (Hz)

**Теорема Найквиста**: fs ≥ 2 × fmax (для предотвращения aliasing)

Стандартные частоты:
- 44100 Hz (CD quality)
- 48000 Hz (professional audio)
- 96000 Hz / 192000 Hz (hi-res audio)

### Квантование (Quantization)
Ограничение амплитуды дискретными уровнями:

Bit depth → Динамический диапазон:
- 16 bit → ~96 dB
- 24 bit → ~144 dB
- 32 bit float → ~1500 dB (практически неограничен)

## 📊 Спектральный анализ

### Дискретное преобразование Фурье (DFT)

**Прямое DFT**:
```
X[k] = Σ(n=0 to N-1) x[n] · e^(-j2πkn/N)
```

**Обратное DFT**:
```
x[n] = (1/N) · Σ(k=0 to N-1) X[k] · e^(j2πkn/N)
```

где:
- N = размер окна (window size)
- k = индекс частотного бина (0 to N-1)
- n = индекс временного сэмпла (0 to N-1)

### Быстрое преобразование Фурье (FFT)

FFT - это эффективный алгоритм вычисления DFT.

**Сложность**:
- DFT: O(N²)
- FFT: O(N log N)

**Условие**: N должно быть степенью 2 (512, 1024, 2048, 4096, ...)

**Связь частотного бина с частотой**:
```
f[k] = k · fs / N
```

**Частотное разрешение**:
```
Δf = fs / N
```

Пример для fs = 44100 Hz, N = 2048:
- Δf = 44100 / 2048 ≈ 21.5 Hz
- f[100] = 100 × 21.5 ≈ 2150 Hz

### Short-Time Fourier Transform (STFT)

Для анализа изменяющихся во времени сигналов:

```
X[m, k] = Σ(n=0 to N-1) x[n + mH] · w[n] · e^(-j2πkn/N)
```

где:
- m = индекс фрейма
- H = hop size (сдвиг между фреймами)
- w[n] = оконная функция

**Параметры STFT**:
- Window size (N): 1024-4096 сэмплов
- Hop size (H): N/2 или N/4 (50% или 75% overlap)
- Window type: Hann, Hamming, Blackman

## 🪟 Оконные функции (Window Functions)

Используются для уменьшения spectral leakage.

### Типы окон:

**Rectangular** (прямоугольное):
```
w[n] = 1
```

**Hann** (самое популярное):
```
w[n] = 0.5 · (1 - cos(2πn / (N-1)))
```

**Hamming**:
```
w[n] = 0.54 - 0.46 · cos(2πn / (N-1))
```

**Blackman**:
```
w[n] = 0.42 - 0.5·cos(2πn/(N-1)) + 0.08·cos(4πn/(N-1))
```

## 🎛️ Z-преобразование

Инструмент для анализа дискретных систем.

**Определение**:
```
X(z) = Σ(n=-∞ to +∞) x[n] · z^(-n)
```

**Передаточная функция системы**:
```
H(z) = Y(z) / X(z) = (b₀ + b₁z⁻¹ + b₂z⁻² + ...) / (1 + a₁z⁻¹ + a₂z⁻² + ...)
```

**Частотная характеристика**:
```
H(e^(jω)) = H(z)|_{z=e^(jω)}
```

где ω = 2πf/fs (нормализованная частота)

## 🎚️ Цифровые системы

### Разностное уравнение

Общий вид IIR фильтра:
```
y[n] = b₀·x[n] + b₁·x[n-1] + b₂·x[n-2] - a₁·y[n-1] - a₂·y[n-2]
```

### FIR фильтр (Finite Impulse Response)
```
y[n] = Σ(k=0 to M) bₖ · x[n-k]
```

Свойства:
- ✅ Всегда стабилен
- ✅ Линейная фаза (при симметричных коэффициентах)
- ❌ Требует больше коэффициентов для крутых срезов

### IIR фильтр (Infinite Impulse Response)
```
y[n] = Σ(k=0 to M) bₖ·x[n-k] - Σ(k=1 to N) aₖ·y[n-k]
```

Свойства:
- ✅ Эффективен (меньше коэффициентов)
- ✅ Аналогичен аналоговым фильтрам
- ❌ Может быть нестабилен
- ❌ Нелинейная фаза

## 💻 Псевдокод базовых операций

### FFT анализ
```cpp
// Параметры
const int N = 2048;         // размер FFT
const int hop = N / 4;      // hop size (75% overlap)
float window[N];            // окно Hann
complex<float> fft_data[N];

// Инициализация окна
for (int n = 0; n < N; n++) {
    window[n] = 0.5f * (1.0f - cos(2.0f * M_PI * n / (N - 1)));
}

// Обработка фрейма
void ProcessFrame(float* input) {
    // Применяем окно
    for (int n = 0; n < N; n++) {
        fft_data[n] = input[n] * window[n];
    }
    
    // FFT
    fft(fft_data, N);
    
    // Вычисляем магнитуду
    for (int k = 0; k < N/2; k++) {
        float magnitude = abs(fft_data[k]);
        float phase = arg(fft_data[k]);
        
        // Обработка спектра...
    }
    
    // IFFT для синтеза
    ifft(fft_data, N);
    
    // Overlap-add
    for (int n = 0; n < N; n++) {
        output[n] += fft_data[n].real() * window[n];
    }
}
```

### Биквадратный фильтр
```cpp
class BiquadFilter {
    float b0, b1, b2;  // feedforward коэффициенты
    float a1, a2;      // feedback коэффициенты
    float x1, x2;      // входные задержки
    float y1, y2;      // выходные задержки
    
public:
    float Process(float input) {
        float output = b0*input + b1*x1 + b2*x2 
                               - a1*y1 - a2*y2;
        
        // Сдвигаем задержки
        x2 = x1;
        x1 = input;
        y2 = y1;
        y1 = output;
        
        return output;
    }
};
```

## ⚡ Real-time соображения

### Латентность (Latency)
```
Total_Latency = Buffer_Size / Sample_Rate

Пример:
Buffer = 512 сэмплов, fs = 48000 Hz
Latency = 512 / 48000 ≈ 10.7 мс
```

**Целевые значения**:
- < 10 мс → отлично для live
- 10-20 мс → приемлемо
- > 30 мс → заметно

### Оптимизация
- Использовать SIMD (SSE, AVX)
- Минимизировать выделение памяти в audio thread
- Использовать lock-free структуры
- Кэшировать тригонометрические функции

## 🎨 Применение в Morfey

### Визуализация спектра
```cpp
// В AnalysisEngine::UpdateSpectrum()
void UpdateSpectrum(const float* audio, int size) {
    // FFT анализ
    ProcessFFT(audio, size, spectrum_data_);
    
    // Нормализация для визуализации
    for (int k = 0; k < num_bins_; k++) {
        float magnitude = spectrum_data_[k];
        float db = 20.0f * log10(magnitude + 1e-6f);
        
        // Отправляем в GUI
        gui_->DrawSpectralLine(k, db);
    }
}
```

### Real-time обработка
```cpp
void AudioEngine::ProcessBlock(float** buffers, int num_samples) {
    for (int i = 0; i < num_samples; i++) {
        // Применяем DSP цепочку
        float sample = buffers[0][i];
        
        sample = filter_.Process(sample);
        sample = ApplyDistortion(sample);
        sample = delay_.Process(sample);
        
        buffers[0][i] = sample;
    }
}
```

## ⚠️ Важные замечания

1. **Aliasing**: Всегда используй oversampling для нелинейных эффектов
2. **Numerical stability**: Проверяй коэффициенты фильтра на стабильность
3. **DC offset**: Добавляй DC blocker в начало цепи
4. **Denormals**: Используй flush-to-zero для избежания CPU проблем
5. **Phase coherence**: При STFT синтезе сохраняй фазовые соотношения

## 📚 Дополнительные ресурсы

**Книги**:
- Smith, J.O. "Introduction to Digital Filters with Audio Applications"
- Oppenheim & Schafer "Discrete-Time Signal Processing"

**Онлайн**:
- https://ccrma.stanford.edu/~jos/ (Julius O. Smith)
- https://www.dspguide.com/

---
*Источник: DAFX Chapter 1 "Introduction"*  
*Страницы: 1-46*
