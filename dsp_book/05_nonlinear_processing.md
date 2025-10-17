# Нелинейная обработка (Distortion & Dynamics)

## 📖 Введение

Нелинейная обработка изменяет форму волны нелинейным образом. Включает:
- **Dynamics** - контроль динамического диапазона (компрессоры, лимитеры)
- **Distortion** - гармоническое искажение (overdrive, fuzz)

## 🎚️ Dynamic Range Control

### Компрессор

Уменьшает динамический диапазон, делая тихие звуки громче.

**Принцип**:
```
Если x_dB > threshold:
    gain_dB = threshold + (x_dB - threshold) / ratio
Иначе:
    gain_dB = x_dB

gain_reduction = x_dB - gain_dB
```

**Параметры**:
- **Threshold** (-40 to 0 dB): Уровень срабатывания
- **Ratio** (1:1 to ∞:1): Степень сжатия
  - 2:1 = мягкое
  - 4:1 = среднее
  - 10:1 = сильное
  - ∞:1 = limiter
- **Attack** (0.1-50 ms): Скорость реакции
- **Release** (50-500 ms): Скорость восстановления
- **Knee** (0-12 dB): Мягкость перехода

**Реализация**:
```cpp
class Compressor {
private:
    float threshold_db_;
    float ratio_;
    float attack_time_;
    float release_time_;
    float knee_db_;
    float envelope_;
    
    float attack_coeff_;
    float release_coeff_;
    
public:
    Compressor() : threshold_db_(-20.0f), ratio_(4.0f),
                   attack_time_(10.0f), release_time_(100.0f),
                   knee_db_(6.0f), envelope_(0.0f) {}
    
    void Prepare(float sample_rate) {
        attack_coeff_ = expf(-1.0f / (attack_time_ * 0.001f * sample_rate));
        release_coeff_ = expf(-1.0f / (release_time_ * 0.001f * sample_rate));
    }
    
    float Process(float input) {
        // Детекция уровня (RMS или peak)
        float input_level = fabsf(input);
        
        // Envelope следование с attack/release
        if (input_level > envelope_) {
            envelope_ = input_level + attack_coeff_ * (envelope_ - input_level);
        } else {
            envelope_ = input_level + release_coeff_ * (envelope_ - input_level);
        }
        
        // Конвертируем в dB
        float env_db = 20.0f * log10f(envelope_ + 1e-6f);
        
        // Вычисляем gain reduction
        float gain_db = 0.0f;
        
        if (env_db > threshold_db_) {
            // Soft knee
            float overshoot = env_db - threshold_db_;
            
            if (overshoot < knee_db_) {
                // В зоне knee
                float knee_factor = overshoot / knee_db_;
                gain_db = -overshoot * knee_factor * (1.0f - 1.0f/ratio_) / 2.0f;
            } else {
                // Выше knee - полная компрессия
                gain_db = threshold_db_ + (env_db - threshold_db_) / ratio_ - env_db;
            }
        }
        
        // Конвертируем gain обратно в linear
        float gain = powf(10.0f, gain_db / 20.0f);
        
        return input * gain;
    }
    
    float GetGainReduction() {
        // Для UI meter
        float env_db = 20.0f * log10f(envelope_ + 1e-6f);
        if (env_db <= threshold_db_) return 0.0f;
        return (env_db - threshold_db_) * (1.0f - 1.0f/ratio_);
    }
};
```

### Limiter

Жесткое ограничение пиков (ratio = ∞:1).

```cpp
class Limiter {
private:
    float threshold_;
    float attack_coeff_;
    float release_coeff_;
    float envelope_;
    
public:
    Limiter(float threshold = 0.9f) 
        : threshold_(threshold), envelope_(0.0f) {}
    
    void Prepare(float sample_rate) {
        // Очень быстрый attack для limiter
        attack_coeff_ = expf(-1.0f / (0.5f * 0.001f * sample_rate));
        release_coeff_ = expf(-1.0f / (50.0f * 0.001f * sample_rate));
    }
    
    float Process(float input) {
        float level = fabsf(input);
        
        // Envelope
        if (level > envelope_) {
            envelope_ = level + attack_coeff_ * (envelope_ - level);
        } else {
            envelope_ = level + release_coeff_ * (envelope_ - level);
        }
        
        // Gain reduction
        float gain = 1.0f;
        if (envelope_ > threshold_) {
            gain = threshold_ / envelope_;
        }
        
        return input * gain;
    }
};
```

### Noise Gate

Убирает сигнал ниже порога.

```cpp
class NoiseGate {
private:
    float threshold_db_;
    float ratio_;  // Обычно 10:1 - 100:1
    float attack_time_;
    float release_time_;
    float envelope_;
    float gate_state_;
    
public:
    float Process(float input, float sample_rate) {
        float level = fabsf(input);
        
        // Envelope detection
        float coeff = (level > envelope_) ? attack_coeff_ : release_coeff_;
        envelope_ = level + coeff * (envelope_ - level);
        
        float env_db = 20.0f * log10f(envelope_ + 1e-6f);
        
        // Gate calculation
        if (env_db < threshold_db_) {
            // Ниже порога - подавляем
            float reduction = (threshold_db_ - env_db) / ratio_;
            gate_state_ = powf(10.0f, -reduction / 20.0f);
        } else {
            // Выше порога - открыто
            gate_state_ = 1.0f;
        }
        
        return input * gate_state_;
    }
};
```

## 🎸 Distortion (Искажение)

### Soft Clipping (tanh)

Мягкое ограничение, добавляет гармоники.

```cpp
float SoftClip(float x, float drive = 2.0f) {
    return tanhf(x * drive) / tanhf(drive);  // Нормализовано
}
```

**Характеристика**: S-образная кривая, плавный переход.

### Hard Clipping

Жесткое ограничение.

```cpp
float HardClip(float x, float threshold = 1.0f) {
    if (x > threshold) return threshold;
    if (x < -threshold) return -threshold;
    return x;
}
```

**Звук**: Harsh, много высоких гармоник.

### Cubic Distortion

Добавляет третью гармонику.

```cpp
float CubicDistortion(float x) {
    return x - x*x*x / 3.0f;
}
```

### Arctangent

Похоже на tanh, но другая кривая.

```cpp
float ArctanDistortion(float x, float drive = 1.0f) {
    return (2.0f / M_PI) * atanf(x * drive);
}
```

### Waveshaper (произвольная кривая)

```cpp
class Waveshaper {
private:
    std::vector<float> curve_;
    int table_size_;
    
public:
    Waveshaper(int size = 1024) : table_size_(size) {
        curve_.resize(size);
        // Заполняем таблицу
        for (int i = 0; i < size; i++) {
            float x = (i / (float)size) * 2.0f - 1.0f;  // -1 to 1
            curve_[i] = tanhf(x * 2.0f);  // Пример: tanh
        }
    }
    
    void SetCurve(std::function<float(float)> func) {
        for (int i = 0; i < table_size_; i++) {
            float x = (i / (float)table_size_) * 2.0f - 1.0f;
            curve_[i] = func(x);
        }
    }
    
    float Process(float input) {
        // Клэмп входа
        float x = fmaxf(-1.0f, fminf(1.0f, input));
        
        // Map к индексу таблицы
        float index = (x + 1.0f) * 0.5f * (table_size_ - 1);
        int i1 = static_cast<int>(index);
        int i2 = i1 + 1;
        float frac = index - i1;
        
        // Линейная интерполяция
        if (i2 < table_size_) {
            return curve_[i1] + frac * (curve_[i2] - curve_[i1]);
        }
        return curve_[i1];
    }
};
```

### Tube Saturation (ламповая эмуляция)

```cpp
float TubeSaturation(float x) {
    // Асимметричная кривая (четные гармоники)
    if (x > 0.0f) {
        return tanhf(x * 1.5f);
    } else {
        return tanhf(x * 2.0f) * 0.9f;  // Асимметрия
    }
}
```

### Bitcrusher (битовое понижение)

```cpp
class Bitcrusher {
private:
    int bits_;
    float sample_rate_factor_;
    float phase_;
    float last_output_;
    
public:
    Bitcrusher() : bits_(8), sample_rate_factor_(1.0f), 
                   phase_(0.0f), last_output_(0.0f) {}
    
    void SetBits(int b) { bits_ = clamp(b, 1, 16); }
    void SetSampleRateReduction(float factor) { 
        sample_rate_factor_ = clamp(factor, 0.1f, 1.0f); 
    }
    
    float Process(float input) {
        // Sample rate reduction
        phase_ += sample_rate_factor_;
        if (phase_ >= 1.0f) {
            phase_ -= 1.0f;
            
            // Bit depth reduction
            float levels = powf(2.0f, bits_);
            float quantized = floorf(input * levels + 0.5f) / levels;
            
            last_output_ = quantized;
        }
        
        return last_output_;
    }
};
```

## ⚡ Anti-Aliasing для Distortion

При нелинейной обработке появляется aliasing!

**Решение**: Oversampling

```cpp
class OversampledDistortion {
private:
    static const int OS_FACTOR = 4;
    std::vector<float> upsampled_;
    BiquadFilter aa_filter_;
    
public:
    void Prepare(int max_buffer_size, float sample_rate) {
        upsampled_.resize(max_buffer_size * OS_FACTOR);
        
        // Anti-aliasing lowpass на fs/(2*OS_FACTOR)
        float cutoff = sample_rate / (2.0f * OS_FACTOR) * 0.9f;
        aa_filter_.SetLowpass(cutoff, 0.707f, sample_rate * OS_FACTOR);
    }
    
    void Process(float* buffer, int size) {
        // 1. Upsample (вставляем нули)
        for (int i = 0; i < size; i++) {
            upsampled_[i * OS_FACTOR] = buffer[i] * OS_FACTOR;
            for (int j = 1; j < OS_FACTOR; j++) {
                upsampled_[i * OS_FACTOR + j] = 0.0f;
            }
        }
        
        // 2. Anti-aliasing filter
        for (int i = 0; i < size * OS_FACTOR; i++) {
            upsampled_[i] = aa_filter_.Process(upsampled_[i]);
        }
        
        // 3. Distortion
        for (int i = 0; i < size * OS_FACTOR; i++) {
            upsampled_[i] = tanhf(upsampled_[i] * 2.0f);
        }
        
        // 4. Anti-aliasing filter снова
        for (int i = 0; i < size * OS_FACTOR; i++) {
            upsampled_[i] = aa_filter_.Process(upsampled_[i]);
        }
        
        // 5. Downsample
        for (int i = 0; i < size; i++) {
            buffer[i] = upsampled_[i * OS_FACTOR];
        }
    }
};
```

## 🎨 Применение в Morfey

### Brush pressure → Distortion
```cpp
void ApplyBrushDistortion(AudioBuffer& audio, float pressure) {
    // Давление → drive
    float drive = 1.0f + pressure * 4.0f;  // 1-5x
    
    for (int i = 0; i < audio.GetSize(); i++) {
        audio[i] = tanhf(audio[i] * drive);
    }
}
```

### Dynamic brush compression
```cpp
class DynamicBrush {
private:
    Compressor compressor_;
    
public:
    void ProcessStroke(AudioBuffer& audio, const Stroke& stroke) {
        // Быстрые мазки → сильная компрессия
        float velocity = stroke.GetVelocity();
        compressor_.SetRatio(1.0f + velocity * 9.0f);  // 1:1 - 10:1
        
        compressor_.SetThreshold(-20.0f + velocity * 10.0f);  // -20 to -10 dB
        
        for (int i = 0; i < audio.GetSize(); i++) {
            audio[i] = compressor_.Process(audio[i]);
        }
    }
};
```

## ⚠️ Важные замечания

1. **Компрессор перед distortion** - контролирует уровень
2. **Limiter после всего** - защита от перегрузки
3. **Oversampling для distortion** - избегай aliasing
4. **Makeup gain после компрессии** - компенсируй уменьшение громкости
5. **DC blocker после distortion** - убирай постоянную составляющую

## 📊 Типичные цепочки

```
Guitar → Compressor → Distortion → EQ → Delay → Reverb

Vocals → Noise Gate → Compressor → De-esser → EQ → Reverb

Master → Compressor → EQ → Limiter → Output
```

---
*Источник: DAFX Chapter 4 "Nonlinear Processing"*  
*Страницы: 101-138*
