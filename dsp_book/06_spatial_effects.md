# Пространственные эффекты (Spatial Effects)

## 📖 Введение

Spatial effects создают ощущение пространства, местоположения и глубины звука.

## 🎧 Основные концепции

### HRTF (Head-Related Transfer Function)

Функция передачи, описывающая как звук меняется от источника до уха.

**Применение**: 3D audio для наушников

**Параметры**:
- Azimuth (азимут): -180° до +180°
- Elevation (возвышение): -90° до +90°
- Distance (расстояние)

### ITD (Interaural Time Difference)

Разница во времени прихода звука к левому и правому уху.

**Формула**:
```
ITD ≈ (r/c) · sin(θ)
```
где:
- r = радиус головы (~8.75 см)
- c = скорость звука (343 м/с)
- θ = азимут

**Максимальный ITD**: ~0.65 мс

### ILD (Interaural Level Difference)

Разница в уровне между ушами.

**Эффект**: Заметен для высоких частот (> 1.5 kHz)

## 🎛️ Панорамирование

### Constant Power Panning

Сохраняет энергию при панорамировании.

```cpp
void ConstantPowerPan(float input, float pan, 
                     float& left, float& right) {
    // pan: -1 (left) to +1 (right)
    float angle = (pan + 1.0f) * M_PI / 4.0f;  // 0 to PI/2
    
    left = input * cosf(angle);
    right = input * sinf(angle);
}
```

**Коэффициенты для центра** (pan = 0):
```
L = R = 0.707  (-3 dB)
```

### Linear Panning

Проще, но не constant power.

```cpp
void LinearPan(float input, float pan, 
              float& left, float& right) {
    // pan: 0 (left) to 1 (right)
    left = input * (1.0f - pan);
    right = input * pan;
}
```

## 🌊 Реверберация (Reverb)

### Schroeder Reverb

Классическая архитектура: 4 allpass + 4 comb filters.

```cpp
class SchroederReverb {
private:
    // 4 параллельных comb фильтра
    CombFilter combs_[4];
    // 2 последовательных allpass
    AllpassFilter allpass_[2];
    
public:
    SchroederReverb(float sample_rate) {
        // Времена задержки в мс (простые числа)
        float comb_delays[] = {29.7f, 37.1f, 41.1f, 43.7f};
        float allpass_delays[] = {5.0f, 1.7f};
        
        for (int i = 0; i < 4; i++) {
            int delay_samples = comb_delays[i] * sample_rate / 1000.0f;
            combs_[i].SetDelay(delay_samples);
            combs_[i].SetFeedback(0.7f);
        }
        
        for (int i = 0; i < 2; i++) {
            int delay_samples = allpass_delays[i] * sample_rate / 1000.0f;
            allpass_[i].SetDelay(delay_samples);
            allpass_[i].SetFeedback(0.7f);
        }
    }
    
    float Process(float input) {
        // Параллельные comb
        float comb_sum = 0.0f;
        for (int i = 0; i < 4; i++) {
            comb_sum += combs_[i].Process(input);
        }
        comb_sum /= 4.0f;
        
        // Последовательные allpass
        float output = comb_sum;
        for (int i = 0; i < 2; i++) {
            output = allpass_[i].Process(output);
        }
        
        return output;
    }
};
```

### Freeverb

Улучшенная версия Schroeder.

**Особенности**:
- 8 параллельных comb с damping
- 4 последовательных allpass
- Stereo decorrelation

**Параметры**:
- Room size: 0-1 (контролирует feedback)
- Damping: 0-1 (high frequency damping)
- Wet/Dry mix

### Convolution Reverb

Используется impulse response (IR) реального пространства.

```cpp
class ConvolutionReverb {
private:
    std::vector<float> ir_;  // Impulse response
    std::vector<float> buffer_;
    int buffer_pos_;
    
public:
    void LoadIR(const float* ir, int length) {
        ir_.assign(ir, ir + length);
        buffer_.resize(length, 0.0f);
        buffer_pos_ = 0;
    }
    
    float Process(float input) {
        // Записываем в кольцевой буфер
        buffer_[buffer_pos_] = input;
        
        // Свертка
        float output = 0.0f;
        for (int i = 0; i < ir_.size(); i++) {
            int read_pos = (buffer_pos_ - i + buffer_.size()) % buffer_.size();
            output += buffer_[read_pos] * ir_[i];
        }
        
        buffer_pos_ = (buffer_pos_ + 1) % buffer_.size();
        
        return output;
    }
};
```

**Оптимизация**: Используй FFT convolution для больших IR.

## 🎪 Doppler Effect

Изменение частоты при движении источника.

```cpp
class DopplerEffect {
private:
    DelayLine delay_;
    float source_distance_;
    float source_velocity_;
    
public:
    float Process(float input, float listener_pos, 
                 float sample_rate) {
        // Вычисляем distance
        float distance = fabsf(source_distance_ - listener_pos);
        
        // Doppler shift
        const float SPEED_OF_SOUND = 343.0f;  // м/с
        float doppler_factor = SPEED_OF_SOUND / 
                              (SPEED_OF_SOUND + source_velocity_);
        
        // Delay модуляция
        float delay_ms = (distance / SPEED_OF_SOUND) * 1000.0f;
        float delay_samples = delay_ms * sample_rate / 1000.0f;
        
        delay_.Write(input);
        return delay_.ReadInterpolated(delay_samples) * doppler_factor;
    }
};
```

## 🎯 3D Positioning

### Простой 3D panner

```cpp
struct Vector3 { float x, y, z; };

class Simple3DPanner {
public:
    void Process(float input, const Vector3& source_pos,
                const Vector3& listener_pos,
                float& left, float& right) {
        // Вектор от слушателя к источнику
        Vector3 dir = {
            source_pos.x - listener_pos.x,
            source_pos.y - listener_pos.y,
            source_pos.z - listener_pos.z
        };
        
        // Дистанция
        float distance = sqrtf(dir.x*dir.x + dir.y*dir.y + dir.z*dir.z);
        
        // Attenuation
        float attenuation = 1.0f / fmaxf(1.0f, distance);
        
        // Азимут (горизонтальный угол)
        float azimuth = atan2f(dir.x, dir.z);
        
        // Панорамирование на основе азимута
        float pan = azimuth / M_PI;  // -1 to 1
        ConstantPowerPan(input * attenuation, pan, left, right);
    }
};
```

## 🎨 Применение в Morfey

### Spatial brush strokes

```cpp
void ApplySpatialBrush(AudioBuffer& audio_L, AudioBuffer& audio_R,
                       const Stroke& stroke) {
    // X-позиция → панорамирование
    float x_norm = stroke.x / canvas_width;  // 0-1
    float pan = x_norm * 2.0f - 1.0f;  // -1 to 1
    
    for (int i = 0; i < audio_L.GetSize(); i++) {
        float input = (audio_L[i] + audio_R[i]) * 0.5f;
        ConstantPowerPan(input, pan, audio_L[i], audio_R[i]);
    }
}
```

### Distance-based reverb

```cpp
void ApplyDistanceReverb(AudioBuffer& audio, float depth) {
    // Глубина (0-1) → wet/dry mix
    float wet = depth * 0.7f;  // Максимум 70% wet
    float dry = 1.0f - wet;
    
    for (int i = 0; i < audio.GetSize(); i++) {
        float input = audio[i];
        float reverb_out = reverb_.Process(input);
        audio[i] = dry * input + wet * reverb_out;
    }
}
```

## ⚠️ Важные замечания

1. **Reverb latency**: Convolution reverb добавляет задержку
2. **CPU heavy**: Convolution с большими IR требует FFT
3. **Early reflections**: Важны для реализма
4. **Stereo width**: Decorrelation для stereo reverb
5. **Tail length**: Длинный tail → больше памяти и CPU

## 📊 Типичные параметры Reverb

```
Room Size:
  Small: 0.3-0.5
  Medium: 0.5-0.7
  Large: 0.7-0.9
  
RT60 (Reverb Time):
  Small room: 0.3-0.8 s
  Medium room: 0.8-1.5 s
  Large hall: 1.5-3.0 s
  Cathedral: 3.0-10 s

Pre-delay: 0-100 ms (ощущение размера)
Damping: 0.3-0.8 (high frequency rolloff)
```

---
*Источник: DAFX Chapter 5 "Spatial Effects"*  
*Страницы: 139-184*
