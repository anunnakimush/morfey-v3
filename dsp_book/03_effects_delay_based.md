# Эффекты на основе задержки

## 📖 Введение

Delay-based эффекты создают богатые звуковые текстуры через задержку и комбинирование сигналов.

## 🔬 Базовые структуры задержки

### Delay Line (Линия задержки)
Буфер для хранения предыдущих сэмплов.

```cpp
class DelayLine {
private:
    std::vector<float> buffer_;
    int write_pos_;
    int size_;
    
public:
    DelayLine(int max_delay_samples) {
        size_ = max_delay_samples;
        buffer_.resize(size_, 0.0f);
        write_pos_ = 0;
    }
    
    void Write(float input) {
        buffer_[write_pos_] = input;
        write_pos_ = (write_pos_ + 1) % size_;
    }
    
    float Read(int delay_samples) {
        int read_pos = (write_pos_ - delay_samples + size_) % size_;
        return buffer_[read_pos];
    }
    
    float ReadInterpolated(float delay_samples) {
        // Линейная интерполяция для дробной задержки
        int d1 = static_cast<int>(delay_samples);
        int d2 = d1 + 1;
        float frac = delay_samples - d1;
        
        float s1 = Read(d1);
        float s2 = Read(d2);
        
        return s1 + frac * (s2 - s1);
    }
};
```

### FIR Comb Filter
```
y[n] = x[n] + g · x[n - D]
```

где:
- D = задержка в сэмплах
- g = gain (обычно 0.5-0.7)

**Частотная характеристика**:
- Пики на частотах: f = k·fs/D (k = 0, 1, 2, ...)
- Провалы на: f = (k+0.5)·fs/D

### IIR Comb Filter
```
y[n] = x[n] + g · y[n - D]
```

**Осторожно**: Для стабильности |g| < 1

### Universal Comb Filter
Комбинация FIR и IIR:

```
y[n] = x[n] - a·x[n-D] + b·y[n-D]
```

Параметры:
- a = 0, b = g → IIR lowpass comb
- a = -g, b = 0 → FIR highpass comb
- a = g, b = g → allpass comb

## 🎵 Fractional Delay

Для точной настройки задержки используется интерполяция.

### Линейная интерполяция
```
y[n] = (1 - f)·x[n-D] + f·x[n-D-1]
```

где f = дробная часть задержки (0-1)

### Allpass интерполяция (лучшее качество)
```
H(z) = (a + z^-1) / (1 + a·z^-1)
```

где:
```
a = (1 - d) / (1 + d)
```
d = дробная задержка

**Код**:
```cpp
class AllpassDelay {
private:
    float a_;
    float x1_, y1_;
    
public:
    void SetDelay(float fractional_delay) {
        a_ = (1.0f - fractional_delay) / (1.0f + fractional_delay);
    }
    
    float Process(float input) {
        float output = a_ * input + x1_ - a_ * y1_;
        x1_ = input;
        y1_ = output;
        return output;
    }
};
```

## 🌊 Vibrato

Периодическое изменение высоты тона через модуляцию задержки.

**Формула**:
```
d(t) = d₀ + w · sin(2π·f_LFO·t)
```

где:
- d₀ = базовая задержка (обычно 5 мс)
- w = глубина модуляции (0-5 мс)
- f_LFO = частота вибрато (4-8 Hz)

**Реализация**:
```cpp
class Vibrato {
private:
    DelayLine delay_;
    float phase_;
    float lfo_freq_;
    float depth_;
    
public:
    Vibrato(int max_delay, float fs) 
        : delay_(max_delay), phase_(0), 
          lfo_freq_(5.0f), depth_(2.0f) {}
    
    float Process(float input, float fs) {
        // LFO
        float lfo = sinf(2.0f * M_PI * phase_);
        
        // Модулированная задержка
        float d_ms = 5.0f + depth_ * lfo;
        float d_samples = d_ms * fs / 1000.0f;
        
        // Запись в буфер
        delay_.Write(input);
        
        // Чтение с интерполяцией
        float output = delay_.ReadInterpolated(d_samples);
        
        // Обновляем фазу
        phase_ += lfo_freq_ / fs;
        if (phase_ >= 1.0f) phase_ -= 1.0f;
        
        return output;
    }
};
```

## 🎸 Flanger

Короткая задержка (0.1-10 мс) с обратной связью.

**Формула**:
```
d(t) = d₀ + w · sin(2π·f_LFO·t)
y[n] = x[n] + g · x[n - d(t)]
```

Параметры:
- d₀ = 0.5-5 мс (короткая задержка!)
- w = 0.5-3 мс (depth)
- f_LFO = 0.1-1 Hz (медленная модуляция)
- g = 0.5-0.9 (mix)

**Реализация**:
```cpp
class Flanger {
private:
    DelayLine delay_;
    float phase_;
    float lfo_freq_;
    float depth_;
    float feedback_;
    float mix_;
    float last_output_;
    
public:
    float Process(float input, float fs) {
        // LFO
        float lfo = sinf(2.0f * M_PI * phase_);
        
        // Короткая задержка: 0.5-3.5 мс
        float d_ms = 2.0f + depth_ * 1.5f * lfo;
        float d_samples = d_ms * fs / 1000.0f;
        
        // Входной сигнал + feedback
        float delayed_input = input + feedback_ * last_output_;
        delay_.Write(delayed_input);
        
        // Читаем задержанный сигнал
        float delayed = delay_.ReadInterpolated(d_samples);
        
        // Микс
        float output = input + mix_ * delayed;
        last_output_ = output;
        
        // Обновляем LFO
        phase_ += lfo_freq_ / fs;
        if (phase_ >= 1.0f) phase_ -= 1.0f;
        
        return output;
    }
};
```

## 🎹 Chorus

Множественные задержки с разными LFO для "хорового" эффекта.

**Принцип**: 3-4 копии сигнала с разными задержками и модуляцией.

```cpp
class Chorus {
private:
    static const int NUM_VOICES = 3;
    DelayLine delays_[NUM_VOICES];
    float phases_[NUM_VOICES];
    float lfo_freqs_[NUM_VOICES];
    
public:
    Chorus(float fs) {
        // Разные частоты LFO для каждого "голоса"
        lfo_freqs_[0] = 0.5f;
        lfo_freqs_[1] = 0.7f;
        lfo_freqs_[2] = 0.9f;
        
        // Разные начальные фазы
        phases_[0] = 0.0f;
        phases_[1] = 0.33f;
        phases_[2] = 0.66f;
        
        for (int i = 0; i < NUM_VOICES; i++) {
            delays_[i] = DelayLine(fs * 0.05f);  // 50 мс макс
        }
    }
    
    float Process(float input, float fs) {
        float output = input * 0.5f;  // Dry signal
        
        for (int i = 0; i < NUM_VOICES; i++) {
            // Разные LFO для каждого голоса
            float lfo = sinf(2.0f * M_PI * phases_[i]);
            
            // Задержка: 15-35 мс
            float d_ms = 25.0f + 10.0f * lfo;
            float d_samples = d_ms * fs / 1000.0f;
            
            delays_[i].Write(input);
            float delayed = delays_[i].ReadInterpolated(d_samples);
            
            // Суммируем
            output += delayed * 0.33f / NUM_VOICES;
            
            // Обновляем фазу
            phases_[i] += lfo_freqs_[i] / fs;
            if (phases_[i] >= 1.0f) phases_[i] -= 1.0f;
        }
        
        return output;
    }
};
```

## 🔊 Echo / Delay

Дискретные повторения с затуханием.

**Простой эхо**:
```
y[n] = x[n] + g · x[n - D]
```

**С обратной связью**:
```
y[n] = x[n] + g · y[n - D]
```

Параметры:
- D = 50-500 мс (заметная задержка)
- g = 0.3-0.7 (feedback для повторений)

**Ping-Pong Delay** (стерео):
```cpp
class PingPongDelay {
private:
    DelayLine left_delay_;
    DelayLine right_delay_;
    float feedback_;
    
public:
    void ProcessStereo(float input_L, float input_R,
                      float& output_L, float& output_R,
                      float delay_ms, float fs) {
        int delay_samples = delay_ms * fs / 1000.0f;
        
        // Левый канал получает правую задержку
        float delayed_R = right_delay_.Read(delay_samples);
        output_L = input_L + feedback_ * delayed_R;
        left_delay_.Write(output_L);
        
        // Правый канал получает левую задержку
        float delayed_L = left_delay_.Read(delay_samples);
        output_R = input_R + feedback_ * delayed_L;
        right_delay_.Write(output_R);
    }
};
```

## 🎨 Применение в Morfey

### Brush Echo Effect
```cpp
class BrushEchoEffect {
private:
    DelayLine delay_;
    float feedback_;
    
public:
    void ApplyToStroke(AudioBuffer& audio, const Stroke& stroke) {
        // Длина мазка → время задержки
        float length = stroke.GetLength();  // pixels
        float delay_ms = 50.0f + length * 0.5f;  // 50-300 мс
        
        // Прозрачность → feedback
        float opacity = stroke.GetOpacity();  // 0-1
        feedback_ = opacity * 0.5f;  // 0-0.5
        
        int delay_samples = delay_ms * sample_rate_ / 1000.0f;
        
        for (int i = 0; i < audio.GetSize(); i++) {
            float input = audio[i];
            delay_.Write(input);
            float delayed = delay_.Read(delay_samples);
            audio[i] = input + feedback_ * delayed;
        }
    }
};
```

### Chorus для "толстого" звука кисти
```cpp
void BrushEngine::ApplyChorusEffect(AudioBuffer& audio) {
    // Размер кисти → количество голосов хоруса
    int brush_size = brush_.GetSize();
    int num_voices = 2 + brush_size / 10;  // 2-5 voices
    
    chorus_.SetVoiceCount(num_voices);
    chorus_.SetDepth(brush_.GetTexture());  // текстура → глубина
    
    for (int i = 0; i < audio.GetSize(); i++) {
        audio[i] = chorus_.Process(audio[i], sample_rate_);
    }
}
```

### Time-based визуализация
```cpp
void VisualizationEngine::DrawDelayedSpectrum() {
    // Показываем задержанные копии спектра
    for (int delay = 0; delay < 5; delay++) {
        float alpha = 1.0f / (delay + 1);  // Затухание
        
        // Читаем старый спектр
        auto old_spectrum = delay_buffer_.Read(delay * hop_size_);
        
        // Рисуем с прозрачностью
        for (int k = 0; k < num_bins_; k++) {
            float x = BinToX(k);
            float y = MagnitudeToY(old_spectrum[k]);
            DrawPoint(x, y, alpha);
        }
    }
}
```

## ⚠️ Важные замечания

1. **Максимальная задержка**: Выделяй буфер заранее
   ```cpp
   // Для 500 мс @ 48 kHz
   int max_samples = 0.5f * 48000 = 24000;
   ```

2. **Интерполяция**: Обязательна для модулированных задержек
   - Линейная = быстро, но артефакты
   - Allpass = лучше качество

3. **Denormals**: Добавляй малое смещение
   ```cpp
   output = delayed + 1e-20f;
   ```

4. **Feedback stability**: Ограничивай |g| < 1
   ```cpp
   feedback_ = std::clamp(feedback_, -0.99f, 0.99f);
   ```

5. **LFO сглаживание**: Предотвращай щелчки при модуляции
   ```cpp
   // Сглаживай изменения задержки
   current_delay += (target_delay - current_delay) * 0.01f;
   ```

## 📊 Визуализация Comb Filter

```
Frequency Response:
     |     ^   ^   ^   ^
Gain |    / \ / \ / \ / \
     |   /   V   V   V   \
     |__/_______________\__
        0    fs/D  2fs/D   f
```

Пики расположены на гармониках базовой частоты fs/D.

## 🔬 Расчет параметров

### Для музыкальной ноты
```cpp
float NoteToDelay(float midi_note, float fs) {
    float freq = 440.0f * powf(2.0f, (midi_note - 69.0f) / 12.0f);
    float period = 1.0f / freq;
    return period * fs;  // delay в сэмплах
}
```

### BPM синхронизация
```cpp
float BPMToDelay(float bpm, float beats, float fs) {
    float beat_duration = 60.0f / bpm;  // секунды
    float delay_sec = beat_duration * beats;
    return delay_sec * fs;  // delay в сэмплах
}
```

---
*Источник: DAFX Chapter 2.5-2.6 "Delay Structures and Effects"*  
*Страницы: 70-79*
