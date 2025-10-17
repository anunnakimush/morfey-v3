# Быстрый справочник DSP

## 🎛️ Частоты и параметры

### Стандартные Sample Rates
```
44100 Hz - CD quality
48000 Hz - Professional (стандарт для VST)
96000 Hz - Hi-res
192000 Hz - Ultra hi-res
```

### Buffer Sizes (для low latency)
```
64 samples  = 1.33 ms @ 48kHz ⭐
128 samples = 2.67 ms @ 48kHz ⭐
256 samples = 5.33 ms @ 48kHz ✅
512 samples = 10.7 ms @ 48kHz ⚠️
```

### FFT Sizes
```
512   - Transient detection
1024  - Речь, drums
2048  - Музыка (стандарт) ⭐
4096  - Детальный анализ
8192  - Очень высокое разрешение
```

### Hop Size для STFT
```
N/2 - 50% overlap (минимум)
N/4 - 75% overlap (стандарт) ⭐
N/8 - 87.5% overlap (высокое качество)
```

## 🎚️ Типичные значения параметров

### Фильтры
```
Q factor:
  0.5 - Широкий, мягкий
  0.707 - Butterworth (flat)
  1.0 - Стандарт
  5.0 - Узкий, резонансный
  10+ - Очень узкий

Cutoff частоты:
  20-200 Hz - Низкие (bass)
  200-2000 Hz - Средние (vocals)
  2000-8000 Hz - Высокие (presence)
  8000-20000 Hz - Воздух (air)
```

### Компрессор
```
Threshold: -20 до -10 dB
Ratio: 2:1 до 10:1 (infinity = limiter)
Attack: 1-50 ms
Release: 50-500 ms
Knee: 0-12 dB
```

### Delay эффекты
```
Vibrato: 5-10 ms базовая задержка
Flanger: 0.5-5 ms
Chorus: 15-35 ms
Echo: 50-500 ms
```

### LFO частоты
```
Vibrato: 4-8 Hz
Tremolo: 2-10 Hz
Phaser/Flanger: 0.1-1 Hz
Wah: 0.5-2 Hz (manual control)
```

## 🔬 Ключевые формулы (одной строкой)

```cpp
// Частота → MIDI
midi = 69 + 12 * log2(freq / 440)

// MIDI → Частота
freq = 440 * pow(2, (midi - 69) / 12)

// Semitones → Ratio
ratio = pow(2, semitones / 12)

// dB → Linear
linear = pow(10, dB / 20)

// Linear → dB
dB = 20 * log10(linear)

// Частотный бин → Hz
freq_hz = bin * sample_rate / fft_size

// Hz → Частотный бин
bin = freq_hz * fft_size / sample_rate

// Normalized frequency (0-1)
norm_freq = freq / (sample_rate / 2)

// Omega (радианы)
omega = 2 * M_PI * freq / sample_rate

// Задержка мс → сэмплы
delay_samples = delay_ms * sample_rate / 1000

// Сэмплы → мс
delay_ms = delay_samples * 1000 / sample_rate
```

## 💻 Готовые сниппеты

### Биквадратный фильтр (универсальный)
```cpp
struct Biquad {
    float b0, b1, b2, a1, a2;
    float x1=0, x2=0, y1=0, y2=0;
    
    float process(float in) {
        float out = b0*in + b1*x1 + b2*x2 - a1*y1 - a2*y2;
        x2=x1; x1=in; y2=y1; y1=out;
        return out;
    }
};

// Lowpass
void setLowpass(float fc, float Q, float fs) {
    float w = 2*M_PI*fc/fs, c = cosf(w), s = sinf(w);
    float a = s/(2*Q);
    b0 = (1-c)/2; b1 = 1-c; b2 = (1-c)/2;
    float a0 = 1+a; a1 = -2*c; a2 = 1-a;
    b0/=a0; b1/=a0; b2/=a0; a1/=a0; a2/=a0;
}
```

### One-pole сглаживание
```cpp
float smooth(float target, float current, float coeff = 0.99f) {
    return target + coeff * (current - target);
}

// Или через время
float coeff = expf(-1.0f / (time_ms * 0.001f * sample_rate));
```

### Phase unwrapping
```cpp
float princarg(float phase) {
    while (phase > M_PI) phase -= 2*M_PI;
    while (phase < -M_PI) phase += 2*M_PI;
    return phase;
}
```

### Soft clip (tanh)
```cpp
float softClip(float x, float drive = 1.0f) {
    return tanhf(x * drive);
}
```

### Hard clip
```cpp
float hardClip(float x, float thresh = 1.0f) {
    return fmaxf(-thresh, fminf(thresh, x));
}
```

### RMS detector
```cpp
float rms(const float* buffer, int size) {
    float sum = 0;
    for (int i = 0; i < size; i++) sum += buffer[i] * buffer[i];
    return sqrtf(sum / size);
}
```

### Peak detector
```cpp
float peak(float in, float last_peak, float decay = 0.999f) {
    return fmaxf(fabsf(in), last_peak * decay);
}
```

### DC blocker
```cpp
struct DCBlocker {
    float x1=0, y1=0;
    float process(float in, float R = 0.995f) {
        float out = in - x1 + R*y1;
        x1 = in; y1 = out;
        return out;
    }
};
```

### Linear interpolation
```cpp
float lerp(float a, float b, float t) {
    return a + t * (b - a);
}
```

### Map range
```cpp
float map(float x, float in_min, float in_max, float out_min, float out_max) {
    return out_min + (x - in_min) * (out_max - out_min) / (in_max - in_min);
}
```

### Clamp
```cpp
float clamp(float x, float min_val, float max_val) {
    return fmaxf(min_val, fminf(max_val, x));
}
```

## 🎨 Morfey Quick Patterns

### Brush parameter → Filter
```cpp
float brightness = brush.GetBrightness();  // 0-1
float cutoff = 200 + brightness * 4800;    // 200-5000 Hz
filter.SetLowpass(cutoff, 0.7f, sample_rate);
```

### Stroke velocity → Gain
```cpp
float velocity = stroke.GetVelocity();  // 0-1
float gain_db = -20 + velocity * 26;    // -20 to +6 dB
float gain = powf(10, gain_db / 20);
```

### Canvas position → Pitch
```cpp
float y_norm = stroke.y / canvas_height;    // 0-1 (top to bottom)
float semitones = 12 - y_norm * 24;         // +12 to -12
phase_vocoder.SetPitchShift(semitones);
```

### Brush size → Chorus voices
```cpp
int brush_size = brush.GetSize();           // pixels
int num_voices = 2 + brush_size / 20;       // 2-7 voices
chorus.SetVoices(clamp(num_voices, 2, 7));
```

## ⚠️ Важные константы

```cpp
const float EPSILON = 1e-10f;           // Для защиты от деления на 0
const float DENORMAL_OFFSET = 1e-25f;   // Для denormals
const float M_PI = 3.14159265358979323846f;
const float TWO_PI = 6.28318530717958647692f;
const float SQRT2 = 1.41421356237309504880f;
const float INV_SQRT2 = 0.70710678118654752440f;  // 1/√2

// dB конверсии
const float DB_TO_LINEAR = 0.05f;       // 1/20 для amplitude
const float LINEAR_TO_DB = 20.0f;
```

## 🚀 Performance Tips (одной строкой)

```cpp
// Денормалы
_MM_SET_FLUSH_ZERO_MODE(_MM_FLUSH_ZERO_ON);

// Кэш тригонометрии
sin_table[i] = sinf(2*M_PI*i/N);

// SIMD
__m128 x4 = _mm_load_ps(&buffer[i]);

// Избегай в audio thread:
// ❌ new/delete, malloc/free
// ❌ locks/mutexes
// ❌ printf, file I/O
// ❌ exceptions
// ❌ std::vector::push_back() если не reserve()

// Используй:
// ✅ std::atomic для параметров
// ✅ lock-free ring buffers
// ✅ pre-allocated buffers
// ✅ SIMD когда возможно
```

## 📊 Debug макросы

```cpp
#ifdef DEBUG_DSP
    #define DSP_ASSERT(cond) if(!(cond)) { printf("DSP Assert: " #cond "\n"); }
    #define DSP_LOG(msg) printf("DSP: %s\n", msg)
    #define DSP_VALUE(name, val) printf("%s = %f\n", name, val)
#else
    #define DSP_ASSERT(cond)
    #define DSP_LOG(msg)
    #define DSP_VALUE(name, val)
#endif

// Использование:
DSP_ASSERT(sample_rate > 0);
DSP_LOG("Processing started");
DSP_VALUE("cutoff", cutoff_freq);
```

## 🔧 Typical DSP Chain

```
Input → DC Blocker → EQ → Compressor → Effects → Limiter → Output
         ↓            ↓     ↓           ↓         ↓
      [Remove DC]  [Tone] [Dynamics] [Creative] [Safety]
```

## 📚 Полезные ссылки

```
Формулы фильтров: https://www.musicdsp.org/
Julius O. Smith: https://ccrma.stanford.edu/~jos/
DSP Guide: https://www.dspguide.com/
FFTW: https://www.fftw.org/
VST3 SDK: https://steinbergmedia.github.io/vst3_dev_portal/
```

---
*Все что нужно под рукой для быстрой разработки*
