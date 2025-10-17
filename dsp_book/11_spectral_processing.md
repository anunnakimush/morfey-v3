# Spectral Processing (Спектральная обработка)

## 📖 Введение

Spectral processing работает напрямую с частотным представлением сигнала (STFT), позволяя делать операции невозможные во временной области.

## 🎼 Sinusoidal Modeling

Представление звука как суммы синусоид.

### Peak Detection в спектре

```cpp
struct SpectralPeak {
    int bin;
    float frequency;
    float magnitude;
    float phase;
};

std::vector<SpectralPeak> DetectPeaks(const float* magnitude, 
                                      const float* phase,
                                      int size, float threshold) {
    std::vector<SpectralPeak> peaks;
    
    for (int i = 1; i < size - 1; i++) {
        // Локальный максимум
        if (magnitude[i] > magnitude[i - 1] &&
            magnitude[i] > magnitude[i + 1] &&
            magnitude[i] > threshold) {
            
            // Parabolic interpolation для точной частоты
            float alpha = magnitude[i - 1];
            float beta = magnitude[i];
            float gamma = magnitude[i + 1];
            
            float p = 0.5f * (alpha - gamma) / (alpha - 2.0f * beta + gamma);
            float interpolated_bin = i + p;
            
            SpectralPeak peak;
            peak.bin = i;
            peak.frequency = interpolated_bin * (sample_rate / fft_size);
            peak.magnitude = beta - 0.25f * (alpha - gamma) * p;
            peak.phase = phase[i];
            
            peaks.push_back(peak);
        }
    }
    
    return peaks;
}
```

### Peak Tracking между фреймами

```cpp
class PeakTracker {
private:
    struct Track {
        int id;
        std::vector<SpectralPeak> history;
        bool active;
    };
    
    std::vector<Track> tracks_;
    int next_id_;
    
public:
    void Update(const std::vector<SpectralPeak>& current_peaks) {
        // Matching peaks с предыдущими треками
        const float MAX_FREQ_DIFF = 50.0f;  // Hz
        
        std::vector<bool> matched(current_peaks.size(), false);
        
        // 1. Попытка match с существующими треками
        for (auto& track : tracks_) {
            if (!track.active || track.history.empty()) continue;
            
            const SpectralPeak& prev = track.history.back();
            
            // Найти ближайший peak
            float min_diff = MAX_FREQ_DIFF;
            int best_match = -1;
            
            for (int i = 0; i < current_peaks.size(); i++) {
                if (matched[i]) continue;
                
                float diff = fabsf(current_peaks[i].frequency - prev.frequency);
                if (diff < min_diff) {
                    min_diff = diff;
                    best_match = i;
                }
            }
            
            if (best_match >= 0) {
                track.history.push_back(current_peaks[best_match]);
                matched[best_match] = true;
            } else {
                track.active = false;  // Lost track
            }
        }
        
        // 2. Создаём новые треки для unmatched peaks
        for (int i = 0; i < current_peaks.size(); i++) {
            if (!matched[i]) {
                Track new_track;
                new_track.id = next_id_++;
                new_track.history.push_back(current_peaks[i]);
                new_track.active = true;
                tracks_.push_back(new_track);
            }
        }
    }
};
```

## 🎵 SMS (Spectral Modeling Synthesis)

Разделение на deterministic (harmonic) + stochastic (noise).

### SMS Analysis

```cpp
class SMSAnalyzer {
private:
    FFTProcessor fft_;
    PeakTracker tracker_;
    
public:
    struct SMSFrame {
        std::vector<SpectralPeak> harmonics;
        std::vector<float> residual_spectrum;  // Stochastic
    };
    
    SMSFrame Analyze(const float* audio_frame, int frame_size) {
        SMSFrame result;
        
        // 1. FFT
        std::vector<std::complex<float>> spectrum(frame_size);
        fft_.Forward(audio_frame, spectrum.data(), frame_size);
        
        // Magnitude & Phase
        std::vector<float> magnitude(frame_size / 2);
        std::vector<float> phase(frame_size / 2);
        for (int i = 0; i < frame_size / 2; i++) {
            magnitude[i] = std::abs(spectrum[i]);
            phase[i] = std::arg(spectrum[i]);
        }
        
        // 2. Peak detection (harmonics)
        float threshold = 0.01f;  // Адаптивный threshold
        result.harmonics = DetectPeaks(magnitude.data(), phase.data(),
                                      frame_size / 2, threshold);
        
        // 3. Вычисляем residual (stochastic)
        std::vector<float> harmonic_spectrum(frame_size / 2, 0.0f);
        for (const auto& peak : result.harmonics) {
            // Простое заполнение (реально нужна синтезированная синусоида)
            if (peak.bin < harmonic_spectrum.size()) {
                harmonic_spectrum[peak.bin] = peak.magnitude;
            }
        }
        
        result.residual_spectrum.resize(frame_size / 2);
        for (int i = 0; i < frame_size / 2; i++) {
            result.residual_spectrum[i] = 
                fmaxf(0.0f, magnitude[i] - harmonic_spectrum[i]);
        }
        
        return result;
    }
};
```

### SMS Synthesis

```cpp
class SMSSynthesizer {
public:
    void Synthesize(const SMSFrame& frame, float* output, 
                   int output_size, float sample_rate) {
        memset(output, 0, output_size * sizeof(float));
        
        // 1. Синтез harmonic части (additive synthesis)
        for (const auto& peak : frame.harmonics) {
            float freq = peak.frequency;
            float amp = peak.magnitude;
            float phase = peak.phase;
            
            for (int i = 0; i < output_size; i++) {
                float t = i / sample_rate;
                output[i] += amp * sinf(2.0f * M_PI * freq * t + phase);
            }
        }
        
        // 2. Синтез stochastic части (filtered noise)
        std::vector<float> noise(output_size);
        for (int i = 0; i < output_size; i++) {
            noise[i] = (rand() / float(RAND_MAX)) * 2.0f - 1.0f;
        }
        
        // IFFT residual spectrum → filter
        // (упрощено, нужен spectral shaping filter)
        for (int i = 0; i < output_size; i++) {
            output[i] += noise[i] * 0.1f;  // Placeholder
        }
    }
};
```

## 🎚️ Spectral Effects

### Spectral Gate

Убирает frequency bins ниже threshold.

```cpp
void SpectralGate(std::complex<float>* spectrum, int size, 
                 float threshold_db) {
    float threshold_lin = powf(10.0f, threshold_db / 20.0f);
    
    for (int i = 0; i < size; i++) {
        float magnitude = std::abs(spectrum[i]);
        
        if (magnitude < threshold_lin) {
            spectrum[i] = 0.0f;  // Mute bin
        }
    }
}
```

### Spectral Freeze

"Замораживает" текущий спектр.

```cpp
class SpectralFreezer {
private:
    std::vector<std::complex<float>> frozen_spectrum_;
    bool is_frozen_;
    
public:
    void Process(std::complex<float>* spectrum, int size) {
        if (is_frozen_) {
            // Используем замороженный спектр
            if (!frozen_spectrum_.empty()) {
                memcpy(spectrum, frozen_spectrum_.data(), 
                      size * sizeof(std::complex<float>));
            }
        } else {
            // Сохраняем текущий спектр
            frozen_spectrum_.assign(spectrum, spectrum + size);
        }
    }
    
    void SetFreeze(bool freeze) { is_frozen_ = freeze; }
};
```

### Spectral Blur

Размывает спектр (convolution в частотной области).

```cpp
void SpectralBlur(float* magnitude, int size, int blur_amount) {
    std::vector<float> blurred(size);
    
    for (int i = 0; i < size; i++) {
        float sum = 0.0f;
        int count = 0;
        
        // Averaging window
        for (int j = -blur_amount; j <= blur_amount; j++) {
            int idx = i + j;
            if (idx >= 0 && idx < size) {
                sum += magnitude[idx];
                count++;
            }
        }
        
        blurred[i] = sum / count;
    }
    
    memcpy(magnitude, blurred.data(), size * sizeof(float));
}
```

## 🔮 Morphing

Интерполяция между двумя спектрами.

```cpp
void SpectralMorph(std::complex<float>* spectrum_a,
                  const std::complex<float>* spectrum_b,
                  int size, float morph_amount) {
    // morph_amount: 0 = A, 1 = B
    
    for (int i = 0; i < size; i++) {
        float mag_a = std::abs(spectrum_a[i]);
        float mag_b = std::abs(spectrum_b[i]);
        
        float phase_a = std::arg(spectrum_a[i]);
        float phase_b = std::arg(spectrum_b[i]);
        
        // Linear interpolation magnitude
        float mag = mag_a * (1.0f - morph_amount) + mag_b * morph_amount;
        
        // Phase interpolation (shortest path)
        float phase_diff = phase_b - phase_a;
        while (phase_diff > M_PI) phase_diff -= 2.0f * M_PI;
        while (phase_diff < -M_PI) phase_diff += 2.0f * M_PI;
        
        float phase = phase_a + phase_diff * morph_amount;
        
        // Reconstruct
        spectrum_a[i] = std::polar(mag, phase);
    }
}
```

## 🎨 Применение в Morfey

### Spectral brush painting

```cpp
class SpectralBrush {
private:
    FFTProcessor fft_;
    SpectralFreezer freezer_;
    
public:
    void Apply(AudioBuffer& audio, const Stroke& stroke) {
        int frame_size = 2048;
        int hop = frame_size / 4;
        
        std::vector<std::complex<float>> spectrum(frame_size);
        
        for (int i = 0; i < audio.GetSize() - frame_size; i += hop) {
            // FFT
            fft_.Forward(&audio[i], spectrum.data(), frame_size);
            
            // Эффект на основе положения stroke
            float x_pos = stroke.x / canvas_width;  // 0-1
            
            if (x_pos < 0.33f) {
                // Left: Spectral gate
                SpectralGate(spectrum.data(), frame_size, -40.0f);
            } else if (x_pos < 0.66f) {
                // Center: Spectral freeze
                freezer_.Process(spectrum.data(), frame_size);
            } else {
                // Right: Spectral blur
                std::vector<float> mag(frame_size);
                for (int j = 0; j < frame_size; j++) {
                    mag[j] = std::abs(spectrum[j]);
                }
                SpectralBlur(mag.data(), frame_size, 3);
                // Reconstruct с новой magnitude...
            }
            
            // IFFT
            fft_.Inverse(spectrum.data(), &audio[i], frame_size);
        }
    }
};
```

### Harmonic/noise separation для visualization

```cpp
void SeparateHarmonicNoise(const AudioBuffer& input,
                          AudioBuffer& harmonic_out,
                          AudioBuffer& noise_out) {
    SMSAnalyzer analyzer;
    SMSSynthesizer synth;
    
    int frame_size = 2048;
    int hop = 512;
    
    harmonic_out.Resize(input.GetSize());
    noise_out.Resize(input.GetSize());
    
    for (int i = 0; i < input.GetSize() - frame_size; i += hop) {
        auto sms_frame = analyzer.Analyze(&input[i], frame_size);
        
        // Синтез только harmonic
        std::vector<float> harmonic_frame(hop);
        SMSFrame harmonic_only;
        harmonic_only.harmonics = sms_frame.harmonics;
        synth.Synthesize(harmonic_only, harmonic_frame.data(), 
                        hop, input.GetSampleRate());
        
        // Синтез только noise
        std::vector<float> noise_frame(hop);
        SMSFrame noise_only;
        noise_only.residual_spectrum = sms_frame.residual_spectrum;
        synth.Synthesize(noise_only, noise_frame.data(),
                        hop, input.GetSampleRate());
        
        // Overlap-add
        for (int j = 0; j < hop && i + j < input.GetSize(); j++) {
            harmonic_out[i + j] += harmonic_frame[j];
            noise_out[i + j] += noise_frame[j];
        }
    }
}
```

## ⚡ Оптимизация

### 1. FFT с нулевым padding для скорости
```cpp
int NextPowerOf2(int n) {
    int power = 1;
    while (power < n) power *= 2;
    return power;
}
```

### 2. Magnitude-only processing
```cpp
// Многие эффекты работают только с magnitude, фаза остаётся
void ProcessMagnitudeOnly(std::complex<float>* spectrum, int size) {
    for (int i = 0; i < size; i++) {
        float mag = std::abs(spectrum[i]);
        float phase = std::arg(spectrum[i]);
        
        // Обработка mag
        mag = ProcessMagnitude(mag);
        
        spectrum[i] = std::polar(mag, phase);
    }
}
```

### 3. Reduced peak count для real-time
```cpp
const int MAX_PEAKS = 50;  // Ограничиваем количество peaks
```

## 📊 Типичные параметры

```
STFT для spectral processing:
  Frame size: 2048-8192 samples (лучше разрешение по частоте)
  Hop size: 25-50% overlap (больше для лучшего качества)
  Window: Hann или Blackman-Harris
  
SMS:
  Peak threshold: -60 to -40 dB
  Max peaks: 50-200
  Frequency deviation: ±10-50 Hz
  
Spectral Effects:
  Gate threshold: -60 to -20 dB
  Blur amount: 1-10 bins
  Freeze time: 100 ms - infinity
```

## ⚠️ Важные замечания

1. **Latency**: Большие FFT размеры → большая задержка
2. **Phase coherence**: Spectral processing может нарушать фазу
3. **Artifacts**: Резкие изменения magnitude → pre-echo, metallic sound
4. **Overlap**: Больше overlap → лучше качество, больше CPU
5. **Transients**: Spectral processing размывает transients

---
*Источник: DAFX Chapter 10 "Spectral Processing"*  
*Страницы: 393-446*
