# Time-Frequency обработка (Phase Vocoder)

## 📖 Введение

Phase Vocoder - мощный инструмент для манипуляции аудио в частотно-временной области. Позволяет независимо изменять pitch и tempo.

## 🔬 Short-Time Fourier Transform (STFT)

### Прямое STFT
```
X[m, k] = Σ(n=0 to N-1) x[n + mH] · w[n] · e^(-j2πkn/N)
```

где:
- m = индекс фрейма
- k = частотный бин (0 to N/2)
- H = hop size (сдвиг между фреймами)
- w[n] = оконная функция

### Обратное STFT (Overlap-Add)
```
y[n] = Σ(m) ŷ[n - mH] · w[n - mH]
```

где ŷ[n] = IFFT(X[m, k])

### Критическое условие: Perfect Reconstruction

Для идеального восстановления:
```
Σ(m) w²[n - mH] = const
```

**Для окна Hann**:
- Hop = N/2 → идеально
- Hop = N/4 → идеально (75% overlap)

## 📐 Параметры STFT

### Размер окна (Window Size)
```
N = 2048 сэмплов (@ 48kHz ≈ 43 мс)
```

**Компромисс**:
- Большое N → лучшее частотное разрешение (Δf = fs/N)
- Маленькое N → лучшее временное разрешение

**Рекомендации**:
- Музыка: 2048-4096
- Речь: 1024-2048
- Transient detection: 512-1024

### Hop Size
```
H = N/4  (75% overlap - стандарт)
```

**Правило**: Больше overlap = лучше качество, но дороже CPU.

### Выбор окна
**Hann** (лучший выбор для Phase Vocoder):
```
w[n] = 0.5 · (1 - cos(2πn / (N-1)))
```

## 🎚️ Phase Vocoder: Анализ

### Извлечение магнитуды и фазы
```cpp
for (int k = 0; k < N/2; k++) {
    float real = fft_data[k].real();
    float imag = fft_data[k].imag();
    
    magnitude[k] = sqrtf(real*real + imag*imag);
    phase[k] = atan2f(imag, real);
}
```

### Вычисление мгновенной частоты

**Разность фаз**:
```
Δφ[k] = φ[m][k] - φ[m-1][k]
```

**Unwrapped phase** (развертка фазы):
```
Δφ[k] = princarg(Δφ[k])  // приведение к [-π, π]
```

**Функция princarg**:
```cpp
float princarg(float phase) {
    while (phase > M_PI) phase -= 2.0f * M_PI;
    while (phase < -M_PI) phase += 2.0f * M_PI;
    return phase;
}
```

**Мгновенная частота**:
```
ω_inst[k] = ω_k + (Δφ[k] - ω_k·H) / H
```

где ω_k = 2πk/N (expected phase advance)

**В Герцах**:
```
f_inst[k] = ω_inst[k] · fs / (2π)
```

## ⏱️ Time Stretching (изменение темпа без pitch)

### Принцип
Изменяем hop size при синтезе, но сохраняем фазовые соотношения.

**Алгоритм**:
1. Анализ с hop_a
2. Синтез с hop_s = hop_a · stretch_factor
3. Корректируем фазу для связности

### Фазовая коррекция
```
φ_synth[m][k] = φ_synth[m-1][k] + ω_inst[k] · hop_s
```

### Реализация
```cpp
class TimeStretcher {
private:
    int N_;           // FFT size
    int hop_a_;       // анализ hop
    int hop_s_;       // синтез hop
    float* window_;
    complex<float>* fft_in_;
    complex<float>* fft_out_;
    float* phase_accum_;  // накопленная фаза
    float* last_phase_;   // предыдущая фаза
    
public:
    void SetStretchFactor(float factor) {
        hop_s_ = hop_a_ * factor;
    }
    
    void ProcessFrame(float* input, float* output) {
        // 1. Оконная функция и FFT
        for (int n = 0; n < N_; n++) {
            fft_in_[n] = input[n] * window_[n];
        }
        FFT(fft_in_, N_);
        
        // 2. Анализ магнитуды и фазы
        for (int k = 0; k < N_/2; k++) {
            float mag = abs(fft_in_[k]);
            float phase = arg(fft_in_[k]);
            
            // 3. Вычисляем приращение фазы
            float phase_diff = phase - last_phase_[k];
            last_phase_[k] = phase;
            
            // Unwrap
            phase_diff = princarg(phase_diff);
            
            // 4. Мгновенная частота
            float omega_k = 2.0f * M_PI * k / N_;
            float delta_phi = phase_diff - omega_k * hop_a_;
            float inst_freq = omega_k + delta_phi / hop_a_;
            
            // 5. Фаза синтеза (накапливаем с новым hop)
            phase_accum_[k] += inst_freq * hop_s_;
            
            // 6. Готовим для IFFT
            fft_out_[k] = polar(mag, phase_accum_[k]);
        }
        
        // 7. IFFT
        IFFT(fft_out_, N_);
        
        // 8. Overlap-add с окном
        for (int n = 0; n < N_; n++) {
            output[n] += fft_out_[n].real() * window_[n];
        }
    }
};
```

## 🎵 Pitch Shifting (изменение высоты без tempo)

### Принцип
Time stretching + Resampling

**Алгоритм**:
1. Time stretch на factor α
2. Resample на 1/α

### Прямой Phase Vocoder Pitch Shift

Вместо resampling, сдвигаем бины напрямую:

```cpp
void PitchShift(float semitones) {
    float factor = powf(2.0f, semitones / 12.0f);
    
    for (int k = 0; k < N_/2; k++) {
        float mag = magnitude_[k];
        float phase = phase_[k];
        
        // Новый индекс бина
        float k_new = k * factor;
        int k_int = static_cast<int>(k_new);
        
        if (k_int < N_/2) {
            // Добавляем в новый бин
            output_magnitude_[k_int] += mag;
            
            // Фаза масштабируется
            output_phase_[k_int] = phase * factor;
        }
    }
}
```

**Проблема**: "Фазовая рассогласованность" между гармониками.

### Улучшенный метод: Peak-based

1. Находим пики в спектре (harmonics)
2. Сдвигаем пики с окружением
3. Сохраняем фазовые соотношения внутри группы

```cpp
struct SpectralPeak {
    int bin;
    float magnitude;
    float phase;
    float frequency;
};

std::vector<SpectralPeak> FindPeaks(float* magnitude, int size) {
    std::vector<SpectralPeak> peaks;
    
    for (int k = 2; k < size - 2; k++) {
        // Локальный максимум
        if (magnitude[k] > magnitude[k-1] && 
            magnitude[k] > magnitude[k+1] &&
            magnitude[k] > threshold) {
            
            // Параболическая интерполяция для точной частоты
            float alpha = magnitude[k-1];
            float beta = magnitude[k];
            float gamma = magnitude[k+1];
            
            float offset = 0.5f * (alpha - gamma) / 
                          (alpha - 2.0f*beta + gamma);
            
            SpectralPeak peak;
            peak.bin = k;
            peak.magnitude = beta;
            peak.frequency = (k + offset) * fs / N_;
            
            peaks.push_back(peak);
        }
    }
    
    return peaks;
}
```

## 🎭 Robotization (эффект робота)

Убираем фазовую информацию → металлический звук.

```cpp
void Robotize() {
    for (int k = 0; k < N_/2; k++) {
        // Оставляем только магнитуду, фазу обнуляем
        phase_[k] = 0.0f;
        // или: phase_[k] = random_phase();
    }
}
```

## 👻 Whisperization (шепот)

Рандомизируем фазу, сохраняя магнитуду.

```cpp
void Whisperize() {
    for (int k = 0; k < N_/2; k++) {
        // Сохраняем магнитуду
        float mag = magnitude_[k];
        
        // Случайная фаза
        float random_phase = 
            (rand() / (float)RAND_MAX) * 2.0f * M_PI - M_PI;
        
        fft_data_[k] = polar(mag, random_phase);
    }
}
```

## 🌈 Spectral Filtering

Манипуляции со спектром напрямую.

### Spectral Gate
```cpp
void SpectralGate(float threshold_dB) {
    float threshold = powf(10.0f, threshold_dB / 20.0f);
    
    for (int k = 0; k < N_/2; k++) {
        if (magnitude_[k] < threshold) {
            magnitude_[k] = 0.0f;
        }
    }
}
```

### Spectral Blur
```cpp
void SpectralBlur(int blur_size) {
    std::vector<float> blurred(N_/2);
    
    for (int k = 0; k < N_/2; k++) {
        float sum = 0.0f;
        int count = 0;
        
        for (int i = -blur_size; i <= blur_size; i++) {
            int idx = k + i;
            if (idx >= 0 && idx < N_/2) {
                sum += magnitude_[idx];
                count++;
            }
        }
        
        blurred[k] = sum / count;
    }
    
    // Копируем обратно
    std::copy(blurred.begin(), blurred.end(), magnitude_);
}
```

### Frequency Shift (не pitch shift!)
```cpp
void FrequencyShift(float shift_hz) {
    int shift_bins = shift_hz * N_ / sample_rate_;
    
    std::vector<float> temp_mag(N_/2);
    std::vector<float> temp_phase(N_/2);
    
    for (int k = 0; k < N_/2; k++) {
        int k_new = k + shift_bins;
        if (k_new >= 0 && k_new < N_/2) {
            temp_mag[k_new] = magnitude_[k];
            temp_phase[k_new] = phase_[k];
        }
    }
    
    std::copy(temp_mag.begin(), temp_mag.end(), magnitude_);
    std::copy(temp_phase.begin(), temp_phase.end(), phase_);
}
```

## 🎨 Применение в Morfey

### Real-time Pitch Control
```cpp
class BrushPitchShifter {
private:
    PhaseVocoder vocoder_;
    
public:
    void ProcessBrushStroke(AudioBuffer& audio, const Stroke& stroke) {
        // Y-координата мазка → pitch shift
        float y_normalized = stroke.y / canvas_height_;  // 0-1
        
        // Снизу (1.0) = -12 semitones, сверху (0.0) = +12
        float semitones = -12.0f + y_normalized * 24.0f;
        
        vocoder_.SetPitchShift(semitones);
        vocoder_.Process(audio.GetData(), audio.GetSize());
    }
};
```

### Spectral Brush Effect
```cpp
void ApplySpectralBrush(AudioBuffer& audio) {
    // STFT анализ
    stft_.Analyze(audio);
    
    // Параметры кисти → спектральная модификация
    for (int frame = 0; frame < num_frames; frame++) {
        auto spectrum = stft_.GetFrame(frame);
        
        // Текстура → spectral blur
        float blur = brush_.GetTexture() * 10.0f;
        ApplyBlur(spectrum, blur);
        
        // Яркость → spectral tilt
        float tilt = brush_.GetBrightness();
        ApplyTilt(spectrum, tilt);
        
        stft_.SetFrame(frame, spectrum);
    }
    
    // Синтез
    stft_.Synthesize(audio);
}
```

### Freeze Effect (заморозка спектра)
```cpp
class SpectralFreezer {
private:
    std::vector<float> frozen_magnitude_;
    bool is_frozen_;
    
public:
    void Process(float* magnitude, int size) {
        if (!is_frozen_) {
            // Обычный режим - захватываем текущий спектр
            frozen_magnitude_.assign(magnitude, magnitude + size);
        } else {
            // Frozen - используем захваченный спектр
            std::copy(frozen_magnitude_.begin(), 
                     frozen_magnitude_.end(), 
                     magnitude);
        }
    }
    
    void Freeze() { is_frozen_ = true; }
    void Unfreeze() { is_frozen_ = false; }
};
```

### Spectral Visualization
```cpp
void VisualizeSpectrum(const PhaseVocoder& pv) {
    for (int k = 0; k < num_bins; k++) {
        float freq = k * sample_rate_ / fft_size_;
        float mag = pv.GetMagnitude(k);
        float db = 20.0f * log10f(mag + 1e-6f);
        
        // Цвет по фазе
        float phase = pv.GetPhase(k);
        float hue = (phase + M_PI) / (2.0f * M_PI);  // 0-1
        
        // Рисуем спектральную линию
        DrawSpectralLine(freq, db, HSVtoRGB(hue, 1.0, 1.0));
    }
}
```

## ⚠️ Важные замечания

1. **Window overlap**: Минимум 75% для хорошего качества
   ```cpp
   hop_size = window_size / 4;
   ```

2. **Latency**: N + H сэмплов минимум
   ```cpp
   latency_ms = (N + H) / sample_rate * 1000.0f;
   ```

3. **Phase unwrapping**: Критически важно!
   ```cpp
   phase_diff = princarg(phase_diff);
   ```

4. **Transient preservation**: Используй OLA для атак
   ```cpp
   if (IsTransient(frame)) {
       // Простое overlap-add без phase vocoder
   }
   ```

5. **Normalization**: Корректируй gain после overlap-add
   ```cpp
   float norm_factor = 1.0f / (2.0f / 3.0f);  // для Hann 75%
   output *= norm_factor;
   ```

## 📊 Оптимизация производительности

### FFT только на половину спектра
```cpp
// Используй rfft (real FFT)
fftwf_plan plan = fftwf_plan_dft_r2c_1d(N, input, output, FFTW_MEASURE);
```

### Кэширование тригонометрии
```cpp
std::vector<float> cos_table(N);
std::vector<float> sin_table(N);

for (int k = 0; k < N; k++) {
    cos_table[k] = cosf(2.0f * M_PI * k / N);
    sin_table[k] = sinf(2.0f * M_PI * k / N);
}
```

### SIMD для фазовых вычислений
```cpp
#include <immintrin.h>

void ProcessPhases(__m128 phase_vec, __m128 last_phase_vec) {
    __m128 diff = _mm_sub_ps(phase_vec, last_phase_vec);
    // ... princarg с SIMD
}
```

## 🔬 Продвинутые техники

### Transient/Steady Separation
```cpp
bool IsTransient(float* magnitude, int size) {
    float energy = 0.0f;
    for (int k = 0; k < size; k++) {
        energy += magnitude[k] * magnitude[k];
    }
    
    float energy_ratio = energy / last_energy_;
    last_energy_ = energy;
    
    return energy_ratio > 2.0f;  // Резкий рост энергии
}
```

---
*Источник: DAFX Chapter 7 "Time-Frequency Processing"*  
*Страницы: 219-278*
