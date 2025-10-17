# Модуляторы и демодуляторы

## 📖 Введение

Модуляция - изменение одного сигнала другим. Используется для создания vintage эффектов, вокодеров и творческой обработки.

## 🔬 Типы модуляторов

### 1. Ring Modulator (Кольцевая модуляция)

Простое умножение двух сигналов.

**Формула**:
```
y[n] = x[n] · m[n]
```

где m[n] = модулирующий сигнал (обычно синус)

**Для синусоидального модулятора**:
```
m[n] = sin(2π · fm · n / fs)
y[n] = x[n] · sin(2π · fm · n / fs)
```

**Спектральный эффект**:
```
Если x(t) содержит частоту fc,
то y(t) содержит: fc + fm и fc - fm
```

**Реализация**:
```cpp
class RingModulator {
private:
    float phase_;
    float mod_freq_;
    
public:
    RingModulator() : phase_(0.0f), mod_freq_(440.0f) {}
    
    void SetModFreq(float freq) { mod_freq_ = freq; }
    
    float Process(float input, float sample_rate) {
        // Генерируем модулятор
        float modulator = sinf(2.0f * M_PI * phase_);
        
        // Кольцевая модуляция
        float output = input * modulator;
        
        // Инкремент фазы
        phase_ += mod_freq_ / sample_rate;
        if (phase_ >= 1.0f) phase_ -= 1.0f;
        
        return output;
    }
};
```

**Звук**: Металлический, негармоничный (inharmonic).

### 2. Amplitude Modulator (AM)

Модуляция амплитуды с DC offset.

**Формула**:
```
y[n] = x[n] · [1 + d · m[n]]
```

где:
- d = depth (глубина модуляции, 0-1)
- m[n] = модулятор (обычно LFO)

**С синусоидальным модулятором**:
```
y[n] = x[n] · [1 + d · sin(2π · fm · n / fs)]
```

**Реализация**:
```cpp
class AmplitudeModulator {
private:
    float phase_;
    float lfo_freq_;
    float depth_;
    
public:
    AmplitudeModulator() 
        : phase_(0.0f), lfo_freq_(5.0f), depth_(0.5f) {}
    
    void SetLFOFreq(float freq) { lfo_freq_ = freq; }
    void SetDepth(float d) { depth_ = clamp(d, 0.0f, 1.0f); }
    
    float Process(float input, float sample_rate) {
        // LFO
        float lfo = sinf(2.0f * M_PI * phase_);
        
        // AM модуляция
        float modulator = 1.0f + depth_ * lfo;
        float output = input * modulator;
        
        // Инкремент фазы
        phase_ += lfo_freq_ / sample_rate;
        if (phase_ >= 1.0f) phase_ -= 1.0f;
        
        return output;
    }
};
```

**Звук**: Tremolo эффект (пульсация амплитуды).

### 3. Frequency Modulation (FM)

Модуляция частоты несущей.

**Формула**:
```
y[n] = A · sin(2π · fc · n/fs + I · sin(2π · fm · n/fs))
```

где:
- fc = несущая частота (carrier)
- fm = модулирующая частота (modulator)
- I = индекс модуляции (modulation index)

**Спектр FM**:
```
Боковые полосы на частотах: fc ± k·fm (k = 1, 2, 3, ...)
Количество гармоник ≈ I
```

**Реализация**:
```cpp
class FMSynthesizer {
private:
    float carrier_phase_;
    float mod_phase_;
    
public:
    FMSynthesizer() : carrier_phase_(0.0f), mod_phase_(0.0f) {}
    
    float Process(float carrier_freq, float mod_freq, 
                 float mod_index, float sample_rate) {
        // Модулятор
        float modulator = sinf(2.0f * M_PI * mod_phase_);
        
        // Модуляция фазы несущей
        float mod_amount = mod_index * modulator;
        float output = sinf(2.0f * M_PI * carrier_phase_ + mod_amount);
        
        // Инкремент фаз
        carrier_phase_ += carrier_freq / sample_rate;
        mod_phase_ += mod_freq / sample_rate;
        
        // Wrap фазы
        if (carrier_phase_ >= 1.0f) carrier_phase_ -= 1.0f;
        if (mod_phase_ >= 1.0f) mod_phase_ -= 1.0f;
        
        return output;
    }
};
```

**FM параметры**:
```
I < 1    → Легкая модуляция (vibrato)
I = 1-5  → Умеренная (metallic bells)
I > 5    → Сильная (inharmonic, noise-like)

Гармоничный звук: fm/fc = целое число
Негармоничный: fm/fc = нецелое
```

### 4. Phase Modulation (PM)

Похоже на FM, но модулируется фаза напрямую.

**Формула**:
```
y[n] = A · sin(2π · fc · n/fs + I · m[n])
```

**Практически идентична FM**, но в цифровом виде легче реализовать.

## 🎛️ Демодуляторы

### Envelope Detector

Извлекает огибающую (envelope) из сигнала.

**Peak detector** (простейший):
```cpp
class EnvelopeDetector {
private:
    float envelope_;
    float attack_coeff_;
    float release_coeff_;
    
public:
    EnvelopeDetector(float attack_ms, float release_ms, float fs) {
        SetAttack(attack_ms, fs);
        SetRelease(release_ms, fs);
        envelope_ = 0.0f;
    }
    
    void SetAttack(float time_ms, float fs) {
        attack_coeff_ = expf(-1.0f / (time_ms * 0.001f * fs));
    }
    
    void SetRelease(float time_ms, float fs) {
        release_coeff_ = expf(-1.0f / (time_ms * 0.001f * fs));
    }
    
    float Process(float input) {
        float rectified = fabsf(input);
        
        if (rectified > envelope_) {
            // Attack
            envelope_ = rectified + attack_coeff_ * (envelope_ - rectified);
        } else {
            // Release
            envelope_ = rectified + release_coeff_ * (envelope_ - rectified);
        }
        
        return envelope_;
    }
};
```

**RMS detector** (более точный):
```cpp
class RMSDetector {
private:
    std::vector<float> buffer_;
    int write_pos_;
    float sum_squares_;
    
public:
    RMSDetector(int window_size) 
        : buffer_(window_size, 0.0f), 
          write_pos_(0), 
          sum_squares_(0.0f) {}
    
    float Process(float input) {
        // Убираем старое значение
        sum_squares_ -= buffer_[write_pos_] * buffer_[write_pos_];
        
        // Добавляем новое
        buffer_[write_pos_] = input;
        sum_squares_ += input * input;
        
        // Сдвигаем позицию
        write_pos_ = (write_pos_ + 1) % buffer_.size();
        
        // RMS
        return sqrtf(sum_squares_ / buffer_.size());
    }
};
```

## 🎵 Применения модуляции

### 1. Tremolo (AM модуляция)

**Параметры**:
```
LFO freq: 2-10 Hz
Depth: 0.3-0.8
Waveform: Sine (smooth) или Triangle
```

**Код**:
```cpp
class Tremolo {
private:
    AmplitudeModulator am_;
    
public:
    void SetRate(float hz) { am_.SetLFOFreq(hz); }
    void SetDepth(float d) { am_.SetDepth(d); }
    
    float Process(float input, float fs) {
        return am_.Process(input, fs);
    }
};
```

### 2. Vibrato (FM модуляция с малым индексом)

**Параметры**:
```
LFO freq: 4-8 Hz
Depth: 0-50 cents (0-0.5 semitones)
```

**Через delay modulation**:
```cpp
class Vibrato {
private:
    DelayLine delay_;
    float phase_;
    float rate_;
    float depth_;  // в мс
    
public:
    float Process(float input, float fs) {
        // LFO
        float lfo = sinf(2.0f * M_PI * phase_);
        
        // Модулируем задержку: 5ms ± depth
        float d_ms = 5.0f + depth_ * lfo;
        float d_samples = d_ms * fs / 1000.0f;
        
        delay_.Write(input);
        float output = delay_.ReadInterpolated(d_samples);
        
        phase_ += rate_ / fs;
        if (phase_ >= 1.0f) phase_ -= 1.0f;
        
        return output;
    }
};
```

### 3. Vocoder (Channel Vocoder)

Накладывает спектральную огибающую одного сигнала на другой.

**Принцип**:
1. Разделяем оба сигнала на N полос (bandpass filters)
2. Извлекаем envelope из каждой полосы modulator
3. Применяем envelope к соответствующей полосе carrier
4. Суммируем все полосы

**Упрощенная схема**:
```cpp
class SimpleVocoder {
private:
    static const int NUM_BANDS = 16;
    BiquadFilter mod_filters_[NUM_BANDS];
    BiquadFilter car_filters_[NUM_BANDS];
    EnvelopeDetector envelopes_[NUM_BANDS];
    
public:
    SimpleVocoder(float fs) {
        // Создаем полосы от 100 Hz до 8000 Hz (log scale)
        float freq_min = 100.0f;
        float freq_max = 8000.0f;
        float ratio = powf(freq_max / freq_min, 1.0f / NUM_BANDS);
        
        for (int i = 0; i < NUM_BANDS; i++) {
            float fc = freq_min * powf(ratio, i);
            float bw = fc * 0.5f;  // 50% bandwidth
            
            mod_filters_[i].SetBandpass(fc, fc/bw, fs);
            car_filters_[i].SetBandpass(fc, fc/bw, fs);
            envelopes_[i] = EnvelopeDetector(10.0f, 50.0f, fs);
        }
    }
    
    float Process(float modulator, float carrier) {
        float output = 0.0f;
        
        for (int i = 0; i < NUM_BANDS; i++) {
            // Фильтруем
            float mod_band = mod_filters_[i].Process(modulator);
            float car_band = car_filters_[i].Process(carrier);
            
            // Извлекаем envelope
            float env = envelopes_[i].Process(mod_band);
            
            // Применяем к carrier
            output += car_band * env;
        }
        
        return output / NUM_BANDS;
    }
};
```

### 4. Rotary Speaker (Leslie)

Эмуляция вращающегося динамика через AM + FM.

**Параметры**:
```
Rotation speed: 0.5-10 Hz
AM depth: 0.3
FM depth: 0.5 Hz (pitch variation)
```

**Код**:
```cpp
class RotarySpeaker {
private:
    float phase_;
    float rotation_speed_;
    DelayLine delay_;
    AmplitudeModulator am_;
    
public:
    RotarySpeaker(float fs) : phase_(0), rotation_speed_(2.0f) {
        delay_ = DelayLine(fs * 0.05f);  // 50ms max delay
    }
    
    void SetSpeed(float hz) { rotation_speed_ = hz; }
    
    float Process(float input, float fs) {
        // LFO для вращения
        float lfo = sinf(2.0f * M_PI * phase_);
        
        // Doppler эффект (FM)
        float delay_mod = 5.0f + 2.0f * lfo;  // 3-7 ms
        delay_.Write(input);
        float delayed = delay_.ReadInterpolated(delay_mod * fs / 1000.0f);
        
        // AM (изменение яркости)
        float brightness = 1.0f + 0.3f * lfo;
        float output = delayed * brightness;
        
        // Обновляем фазу
        phase_ += rotation_speed_ / fs;
        if (phase_ >= 1.0f) phase_ -= 1.0f;
        
        return output;
    }
};
```

## 🎨 Применение в Morfey

### 1. Brush modulation
```cpp
class BrushModulator {
private:
    RingModulator ring_mod_;
    AmplitudeModulator am_;
    
public:
    void ProcessStroke(AudioBuffer& audio, const Stroke& stroke) {
        // Скорость мазка → частота модуляции
        float velocity = stroke.GetVelocity();
        float mod_freq = 50.0f + velocity * 450.0f;  // 50-500 Hz
        
        ring_mod_.SetModFreq(mod_freq);
        
        // Давление → глубина AM
        float pressure = stroke.GetPressure();
        am_.SetDepth(pressure * 0.7f);
        
        for (int i = 0; i < audio.GetSize(); i++) {
            // Ring modulation для текстуры
            float sample = audio[i];
            sample = ring_mod_.Process(sample, sample_rate_);
            
            // AM для динамики
            sample = am_.Process(sample, sample_rate_);
            
            audio[i] = sample;
        }
    }
};
```

### 2. Vocoder для "голосовой" кисти
```cpp
void ApplyVocoderBrush(AudioBuffer& audio) {
    // Используем brush sound как modulator
    // Синтезированный тон как carrier
    
    SimpleVocoder vocoder(sample_rate_);
    
    for (int i = 0; i < audio.GetSize(); i++) {
        float modulator = audio[i];  // brush sound
        float carrier = GenerateTone(440.0f, i);  // синус 440 Hz
        
        audio[i] = vocoder.Process(modulator, carrier);
    }
}
```

## ⚠️ Важные замечания

1. **Aliasing в FM**: При высоком индексе модуляции используй oversampling
   ```cpp
   // 2x oversampling для FM
   float output = 0.0f;
   for (int i = 0; i < 2; i++) {
       output += ProcessFM(fc, fm, I, sample_rate * 2);
   }
   output /= 2.0f;
   ```

2. **Envelope следование**: Attack должен быть быстрым, release медленным
   ```cpp
   attack_time = 1-10 ms
   release_time = 50-200 ms
   ```

3. **Vocoder bands**: 8-32 полосы (16 оптимально)

4. **Ring mod может быть громким**: добавь limiter после

5. **LFO сглаживание**: Избегай щелчков при изменении параметров

## 📊 Визуализация модуляции

```cpp
void VisualizeModulation(float input, float modulator) {
    // Рисуем входной сигнал
    DrawWaveform(input, Color::Blue);
    
    // Рисуем модулятор
    DrawWaveform(modulator, Color::Green);
    
    // Рисуем результат
    float output = input * modulator;
    DrawWaveform(output, Color::Red);
}
```

---
*Источник: DAFX Chapter 3 "Modulators and Demodulators"*  
*Страницы: 83-100*
