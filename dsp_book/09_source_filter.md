# Source-Filter Processing (Обработка источник-фильтр)

## 📖 Введение

Source-filter модель: звук = источник (source) + фильтр (vocal tract/resonance). Позволяет независимо изменять тембр и высоту.

## 🎤 LPC (Linear Predictive Coding)

Моделирует vocal tract как IIR фильтр.

### Основы LPC

**Идея**: Текущий сэмпл можно предсказать из предыдущих:

```
x[n] ≈ a₁·x[n-1] + a₂·x[n-2] + ... + aₚ·x[n-p]
```

где `p` — порядок LPC (обычно 10-20)

**Residual (ошибка предсказания)**:
```
e[n] = x[n] - ŷ[n]
```

### LPC Analysis

```cpp
class LPCAnalyzer {
private:
    int order_;
    std::vector<float> coeffs_;  // a1, a2, ..., ap
    
public:
    LPCAnalyzer(int order) : order_(order), coeffs_(order, 0.0f) {}
    
    void Analyze(const float* frame, int frame_size) {
        // Автокорреляция
        std::vector<float> r(order_ + 1, 0.0f);
        for (int lag = 0; lag <= order_; lag++) {
            for (int i = lag; i < frame_size; i++) {
                r[lag] += frame[i] * frame[i - lag];
            }
        }
        
        // Levinson-Durbin алгоритм
        std::vector<float> a(order_ + 1);
        std::vector<float> k(order_ + 1);  // Reflection coefficients
        
        a[0] = 1.0f;
        float error = r[0];
        
        for (int i = 1; i <= order_; i++) {
            float sum = 0.0f;
            for (int j = 1; j < i; j++) {
                sum += a[j] * r[i - j];
            }
            
            k[i] = (r[i] - sum) / error;
            a[i] = k[i];
            
            // Обновление коэффициентов
            for (int j = 1; j < i; j++) {
                float temp = a[j];
                a[j] = temp - k[i] * a[i - j];
            }
            
            error *= (1.0f - k[i] * k[i]);
        }
        
        // Сохраняем коэффициенты (без a[0])
        for (int i = 0; i < order_; i++) {
            coeffs_[i] = a[i + 1];
        }
    }
    
    const std::vector<float>& GetCoefficients() const {
        return coeffs_;
    }
};
```

### LPC Synthesis

```cpp
class LPCSynthesizer {
private:
    std::vector<float> coeffs_;
    std::vector<float> delay_line_;
    
public:
    void SetCoefficients(const std::vector<float>& coeffs) {
        coeffs_ = coeffs;
        delay_line_.resize(coeffs_.size(), 0.0f);
    }
    
    float Process(float excitation) {
        // Предсказание
        float prediction = 0.0f;
        for (int i = 0; i < coeffs_.size(); i++) {
            prediction += coeffs_[i] * delay_line_[i];
        }
        
        // Выход = excitation + prediction
        float output = excitation + prediction;
        
        // Обновление delay line
        for (int i = delay_line_.size() - 1; i > 0; i--) {
            delay_line_[i] = delay_line_[i - 1];
        }
        delay_line_[0] = output;
        
        return output;
    }
};
```

## 🎵 Vocoder

Комбинирует source (modulator) и filter (carrier).

### Channel Vocoder

Классический vocoder с полосовыми фильтрами.

```cpp
class ChannelVocoder {
private:
    static constexpr int NUM_BANDS = 16;
    
    struct Band {
        BiquadFilter modulator_bandpass;
        BiquadFilter carrier_bandpass;
        EnvelopeFollower envelope;
        BiquadFilter modulator_lowpass;  // Для envelope
    };
    
    std::vector<Band> bands_;
    
public:
    ChannelVocoder(float sample_rate) {
        bands_.resize(NUM_BANDS);
        
        // Логарифмическое распределение частот (50 Hz - 10 kHz)
        float min_freq = 50.0f;
        float max_freq = 10000.0f;
        float ratio = powf(max_freq / min_freq, 1.0f / NUM_BANDS);
        
        float freq = min_freq;
        for (int i = 0; i < NUM_BANDS; i++) {
            float center = freq;
            float bandwidth = freq * 0.3f;  // Q ≈ 3.33
            
            // Bandpass для modulator и carrier
            bands_[i].modulator_bandpass.SetBandpass(center, bandwidth, sample_rate);
            bands_[i].carrier_bandpass.SetBandpass(center, bandwidth, sample_rate);
            
            // Lowpass для envelope (20 Hz)
            bands_[i].modulator_lowpass.SetLowpass(20.0f, 0.707f, sample_rate);
            bands_[i].envelope.SetAttackRelease(10.0f, 50.0f, sample_rate);
            
            freq *= ratio;
        }
    }
    
    float Process(float modulator, float carrier) {
        float output = 0.0f;
        
        for (int i = 0; i < NUM_BANDS; i++) {
            Band& band = bands_[i];
            
            // Фильтруем modulator
            float mod_filtered = band.modulator_bandpass.Process(modulator);
            
            // Извлекаем envelope (RMS)
            float envelope = band.envelope.Process(mod_filtered);
            
            // Фильтруем carrier
            float car_filtered = band.carrier_bandpass.Process(carrier);
            
            // Применяем envelope к carrier
            output += car_filtered * envelope;
        }
        
        return output / NUM_BANDS;  // Нормализация
    }
};
```

## 🎼 Formant Shifting

Изменение формант без изменения высоты.

### Формула формант

**Formanты** — резонансные частоты vocal tract.

**Типичные значения для гласных** (Гц):
```
Vowel    F1     F2     F3
/a/      730    1090   2440
/e/      530    1840   2480
/i/      270    2290   3010
/o/      570    840    2410
/u/      300    870    2240
```

### Formant Filter

```cpp
class FormantFilter {
private:
    struct Formant {
        float frequency;
        float bandwidth;
        float gain;
        BiquadFilter filter;
    };
    
    std::vector<Formant> formants_;
    
public:
    void AddFormant(float freq, float bandwidth, float gain_db, 
                   float sample_rate) {
        Formant f;
        f.frequency = freq;
        f.bandwidth = bandwidth;
        f.gain = powf(10.0f, gain_db / 20.0f);
        
        // Resonant bandpass
        float Q = freq / bandwidth;
        f.filter.SetBandpass(freq, bandwidth, sample_rate);
        
        formants_.push_back(f);
    }
    
    void ShiftFormants(float shift_ratio) {
        // shift_ratio: 1.0 = no change, 1.1 = +10%
        for (auto& f : formants_) {
            f.frequency *= shift_ratio;
            // Пересчитываем фильтр (требуется sample_rate)
        }
    }
    
    float Process(float input) {
        float output = 0.0f;
        for (auto& f : formants_) {
            output += f.filter.Process(input) * f.gain;
        }
        return output;
    }
};
```

## 🎯 Cepstrum

Преобразование для разделения source и filter.

### Real Cepstrum

```cpp
void RealCepstrum(const float* spectrum, float* cepstrum, int size) {
    // 1. Log magnitude spectrum
    std::vector<float> log_spectrum(size);
    for (int i = 0; i < size; i++) {
        log_spectrum[i] = logf(fabsf(spectrum[i]) + 1e-10f);
    }
    
    // 2. IFFT
    // (упрощённо, используй FFT библиотеку)
    // cepstrum = IFFT(log_spectrum)
}

void LifterCepstrum(float* cepstrum, int size, int cutoff) {
    // Низкие quefrencies = vocal tract (envelope)
    // Высокие quefrencies = pitch (fine structure)
    
    // Сохраняем только низкие quefrencies (< cutoff)
    for (int i = cutoff; i < size - cutoff; i++) {
        cepstrum[i] = 0.0f;
    }
}
```

## 🎨 Применение в Morfey

### LPC-based voice morphing

```cpp
void MorphVoiceTimbres(AudioBuffer& audio, 
                      const LPCCoefficients& target_voice,
                      float morph_amount) {
    LPCAnalyzer analyzer(12);
    LPCSynthesizer synth;
    
    // Фреймовая обработка
    int frame_size = 512;
    int hop_size = 256;
    
    for (int i = 0; i < audio.GetSize() - frame_size; i += hop_size) {
        // Анализ текущего фрейма
        analyzer.Analyze(&audio[i], frame_size);
        auto current_coeffs = analyzer.GetCoefficients();
        
        // Интерполяция с target
        std::vector<float> morphed_coeffs(current_coeffs.size());
        for (int j = 0; j < current_coeffs.size(); j++) {
            morphed_coeffs[j] = 
                current_coeffs[j] * (1.0f - morph_amount) +
                target_voice[j] * morph_amount;
        }
        
        // Синтез с новыми коэффициентами
        synth.SetCoefficients(morphed_coeffs);
        for (int j = 0; j < hop_size; j++) {
            audio[i + j] = synth.Process(audio[i + j]);
        }
    }
}
```

### Brush-controlled vocoder

```cpp
void ApplyVocoderBrush(AudioBuffer& modulator, 
                       AudioBuffer& carrier,
                       const Stroke& stroke) {
    ChannelVocoder vocoder(modulator.GetSampleRate());
    
    // Давление → vocoder mix
    float pressure = stroke.pressure;
    float wet = pressure;
    float dry = 1.0f - wet;
    
    for (int i = 0; i < modulator.GetSize(); i++) {
        float vocoded = vocoder.Process(modulator[i], carrier[i]);
        modulator[i] = dry * modulator[i] + wet * vocoded;
    }
}
```

## ⚡ Оптимизация

### 1. Кэш LPC коэффициентов
```cpp
struct LPCFrame {
    int position;
    std::vector<float> coeffs;
};
std::vector<LPCFrame> lpc_cache_;
```

### 2. Reduced order LPC
```cpp
// Для real-time: order = 10-12 вместо 20
static constexpr int REALTIME_ORDER = 10;
```

### 3. Pre-computed formant banks
```cpp
void PrecomputeFormantBank() {
    // Создаём набор типичных формант заранее
    formant_presets_["vowel_a"] = {730, 1090, 2440};
    formant_presets_["vowel_e"] = {530, 1840, 2480};
    // ...
}
```

## 📊 Типичные параметры

```
LPC:
  Order: 10-20 (10 for speech, 20 for music)
  Frame size: 20-40 ms (882-1764 samples @ 44.1kHz)
  Hop size: 5-10 ms (overlap 50-75%)
  
Vocoder:
  Bands: 8-32 (16 типично)
  Frequency range: 50 Hz - 10 kHz
  Envelope smoothing: 10-50 ms
  
Formants:
  Male F1: 270-730 Hz
  Female F1: 310-850 Hz
  Bandwidth: 50-200 Hz
```

## ⚠️ Важные замечания

1. **Pitch estimation**: LPC требует pitch-adaptive framing
2. **Stability**: LPC фильтры могут стать нестабильными
3. **Artifacts**: Vocoder создаёт robotic sound (это фича!)
4. **Latency**: Фреймовая обработка добавляет задержку
5. **Transients**: Source-filter плохо работает для ударных

---
*Источник: DAFX Chapter 8 "Source-Filter Processing"*  
*Страницы: 279-320*
