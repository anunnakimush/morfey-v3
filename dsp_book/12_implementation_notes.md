# Заметки по реализации и оптимизации

## ⚡ Real-Time обработка

### Латентность
```
Total_Latency = Input_Buffer + Processing + Output_Buffer

Минимум для VST3: 
Buffer_Size = 64-512 сэмплов

Примеры @ 48kHz:
64 samples  = 1.33 мс ✅ отлично
128 samples = 2.67 мс ✅ отлично  
256 samples = 5.33 мс ✅ хорошо
512 samples = 10.7 мс ⚠️ заметно
1024 samples = 21.3 мс ❌ слишком много для live
```

### CPU Budget
```
Целевое время обработки: < 70% от времени буфера

Для buffer_size=256 @ 48kHz:
Доступное время = 5.33 мс
CPU budget = 3.73 мс

Измерение:
auto start = std::chrono::high_resolution_clock::now();
ProcessAudio(buffer, size);
auto end = std::chrono::high_resolution_clock::now();
auto duration = std::chrono::duration_cast<std::chrono::microseconds>(end - start);
float cpu_usage = duration.count() / (buffer_size * 1000000.0f / sample_rate);
```

## 🚀 Оптимизация DSP

### 1. Избегай выделения памяти в audio thread

❌ **Плохо**:
```cpp
void ProcessAudio(float* buffer, int size) {
    std::vector<float> temp(size);  // Аллокация!
    // ...
}
```

✅ **Хорошо**:
```cpp
class Processor {
    std::vector<float> temp_buffer_;  // Выделяем один раз
    
public:
    void Prepare(int max_buffer_size) {
        temp_buffer_.resize(max_buffer_size);
    }
    
    void ProcessAudio(float* buffer, int size) {
        // Используем готовый буфер
        std::copy(buffer, buffer + size, temp_buffer_.data());
    }
};
```

### 2. Кэшируй тригонометрию

❌ **Плохо**:
```cpp
for (int i = 0; i < size; i++) {
    float phase = 2.0f * M_PI * i / size;
    float value = sinf(phase);  // Медленно!
}
```

✅ **Хорошо**:
```cpp
// Инициализация один раз
std::vector<float> sin_table(size);
for (int i = 0; i < size; i++) {
    sin_table[i] = sinf(2.0f * M_PI * i / size);
}

// В audio loop
for (int i = 0; i < size; i++) {
    float value = sin_table[i];  // Быстро!
}
```

### 3. SIMD (SSE/AVX)

```cpp
#include <immintrin.h>

// Обработка 4 сэмплов одновременно (SSE)
void ProcessSSE(float* buffer, int size) {
    for (int i = 0; i < size; i += 4) {
        __m128 x = _mm_load_ps(&buffer[i]);
        __m128 gain = _mm_set1_ps(0.5f);
        __m128 result = _mm_mul_ps(x, gain);
        _mm_store_ps(&buffer[i], result);
    }
}

// AVX: 8 сэмплов одновременно
void ProcessAVX(float* buffer, int size) {
    for (int i = 0; i < size; i += 8) {
        __m256 x = _mm256_load_ps(&buffer[i]);
        __m256 gain = _mm256_set1_ps(0.5f);
        __m256 result = _mm256_mul_ps(x, gain);
        _mm256_store_ps(&buffer[i], result);
    }
}
```

### 4. Используй FFT библиотеки

**FFTW** (самая быстрая):
```cpp
#include <fftw3.h>

fftwf_plan plan = fftwf_plan_dft_r2c_1d(
    N, input, output, FFTW_MEASURE);
    
// Создай plan один раз!
// В audio loop:
fftwf_execute(plan);
```

**pffft** (легковесная):
```cpp
#include "pffft.h"

PFFFT_Setup* setup = pffft_new_setup(N, PFFFT_REAL);
pffft_transform_ordered(setup, input, output, work, PFFFT_FORWARD);
```

### 5. Denormals prevention

Denormals могут замедлить CPU в 100 раз!

```cpp
// В начале audio thread
_MM_SET_FLUSH_ZERO_MODE(_MM_FLUSH_ZERO_ON);
_MM_SET_DENORMALS_ZERO_MODE(_MM_DENORMALS_ZERO_ON);

// Или добавляй малое число
const float DENORMAL_OFFSET = 1e-25f;
y[n] += DENORMAL_OFFSET;
```

## 🔒 Thread Safety

### Lock-free буферы

```cpp
#include <atomic>

template<typename T, size_t Size>
class LockFreeRingBuffer {
    std::array<T, Size> buffer_;
    std::atomic<size_t> write_pos_{0};
    std::atomic<size_t> read_pos_{0};
    
public:
    bool Push(const T& item) {
        size_t current_write = write_pos_.load(std::memory_order_relaxed);
        size_t next_write = (current_write + 1) % Size;
        
        if (next_write == read_pos_.load(std::memory_order_acquire)) {
            return false;  // Buffer full
        }
        
        buffer_[current_write] = item;
        write_pos_.store(next_write, std::memory_order_release);
        return true;
    }
    
    bool Pop(T& item) {
        size_t current_read = read_pos_.load(std::memory_order_relaxed);
        
        if (current_read == write_pos_.load(std::memory_order_acquire)) {
            return false;  // Buffer empty
        }
        
        item = buffer_[current_read];
        read_pos_.store((current_read + 1) % Size, std::memory_order_release);
        return true;
    }
};
```

### Атомарные параметры

```cpp
class AudioProcessor {
    std::atomic<float> gain_{1.0f};
    std::atomic<bool> bypass_{false};
    
public:
    void SetGain(float g) {
        gain_.store(g, std::memory_order_relaxed);
    }
    
    void Process(float* buffer, int size) {
        float current_gain = gain_.load(std::memory_order_relaxed);
        bool is_bypassed = bypass_.load(std::memory_order_relaxed);
        
        if (is_bypassed) return;
        
        for (int i = 0; i < size; i++) {
            buffer[i] *= current_gain;
        }
    }
};
```

## 🎚️ Сглаживание параметров

Избегай щелчков при изменении параметров.

### One-pole фильтр
```cpp
class SmoothedValue {
    float current_value_;
    float target_value_;
    float coeff_;
    
public:
    SmoothedValue(float init_value = 0.0f) 
        : current_value_(init_value), 
          target_value_(init_value),
          coeff_(0.99f) {}
    
    void SetTarget(float target) {
        target_value_ = target;
    }
    
    void SetSmoothingTime(float time_ms, float sample_rate) {
        coeff_ = expf(-1.0f / (time_ms * 0.001f * sample_rate));
    }
    
    float GetNext() {
        current_value_ = target_value_ + coeff_ * (current_value_ - target_value_);
        return current_value_;
    }
};

// Использование:
SmoothedValue gain_smoother(1.0f);
gain_smoother.SetSmoothingTime(50.0f, 48000.0f);  // 50 мс

void Process(float* buffer, int size) {
    for (int i = 0; i < size; i++) {
        float gain = gain_smoother.GetNext();
        buffer[i] *= gain;
    }
}
```

### Линейная рампа
```cpp
class LinearRamp {
    float current_value_;
    float target_value_;
    float increment_;
    int remaining_samples_;
    
public:
    void SetTarget(float target, int ramp_samples) {
        target_value_ = target;
        remaining_samples_ = ramp_samples;
        increment_ = (target - current_value_) / ramp_samples;
    }
    
    float GetNext() {
        if (remaining_samples_ > 0) {
            current_value_ += increment_;
            remaining_samples_--;
        } else {
            current_value_ = target_value_;
        }
        return current_value_;
    }
};
```

## 🔢 Численная стабильность

### 1. Проверка коэффициентов фильтра

```cpp
bool IsBiquadStable(float a1, float a2) {
    // Полюса должны быть внутри единичной окружности
    return (fabsf(a2) < 1.0f) && (fabsf(a1) < 1.0f + a2);
}

void MakeStable(float& a1, float& a2) {
    if (fabsf(a2) >= 1.0f) {
        a2 = 0.99f * (a2 > 0 ? 1.0f : -1.0f);
    }
    
    if (fabsf(a1) >= 1.0f + a2) {
        a1 = 0.99f * (1.0f + a2) * (a1 > 0 ? 1.0f : -1.0f);
    }
}
```

### 2. DC blocker

Убирает постоянную составляющую:

```cpp
class DCBlocker {
    float x1_ = 0.0f;
    float y1_ = 0.0f;
    static constexpr float R = 0.995f;
    
public:
    float Process(float input) {
        float output = input - x1_ + R * y1_;
        x1_ = input;
        y1_ = output;
        return output;
    }
};
```

### 3. Защита от деления на ноль

```cpp
float SafeDivide(float numerator, float denominator) {
    const float EPSILON = 1e-10f;
    if (fabsf(denominator) < EPSILON) {
        return 0.0f;
    }
    return numerator / denominator;
}
```

## 🎯 Anti-Aliasing

### Oversampling

```cpp
class Oversampler {
    static const int FACTOR = 4;  // 4x oversampling
    std::vector<float> upsampled_;
    LowpassFilter aa_filter_;  // Anti-aliasing filter
    
public:
    void Process(float* input, float* output, int size) {
        // 1. Upsample (вставляем нули)
        for (int i = 0; i < size; i++) {
            upsampled_[i * FACTOR] = input[i] * FACTOR;
            for (int j = 1; j < FACTOR; j++) {
                upsampled_[i * FACTOR + j] = 0.0f;
            }
        }
        
        // 2. Фильтруем
        aa_filter_.SetCutoff(0.45f / FACTOR);  // fc = fs/(2*FACTOR)
        for (int i = 0; i < size * FACTOR; i++) {
            upsampled_[i] = aa_filter_.Process(upsampled_[i]);
        }
        
        // 3. Нелинейная обработка (distortion, etc.)
        for (int i = 0; i < size * FACTOR; i++) {
            upsampled_[i] = tanhf(upsampled_[i]);
        }
        
        // 4. Downsample
        for (int i = 0; i < size; i++) {
            output[i] = upsampled_[i * FACTOR];
        }
    }
};
```

## 📊 Профилирование

### Измерение CPU usage

```cpp
class CPUMeter {
    std::chrono::high_resolution_clock::time_point start_;
    float smoothed_usage_ = 0.0f;
    
public:
    void Start() {
        start_ = std::chrono::high_resolution_clock::now();
    }
    
    float Stop(int buffer_size, float sample_rate) {
        auto end = std::chrono::high_resolution_clock::now();
        auto duration = std::chrono::duration_cast<std::chrono::microseconds>(
            end - start_);
        
        float available_time = buffer_size * 1000000.0f / sample_rate;
        float usage = duration.count() / available_time;
        
        // Сглаживание
        smoothed_usage_ = 0.95f * smoothed_usage_ + 0.05f * usage;
        
        return smoothed_usage_ * 100.0f;  // В процентах
    }
};
```

### Логирование перформанса

```cpp
#ifdef DEBUG_PERFORMANCE
    #define PROFILE_SCOPE(name) ScopedTimer timer##__LINE__(name)
    
    class ScopedTimer {
        const char* name_;
        std::chrono::high_resolution_clock::time_point start_;
        
    public:
        ScopedTimer(const char* name) : name_(name) {
            start_ = std::chrono::high_resolution_clock::now();
        }
        
        ~ScopedTimer() {
            auto end = std::chrono::high_resolution_clock::now();
            auto duration = std::chrono::duration_cast<std::chrono::microseconds>(
                end - start_);
            printf("%s: %lld μs\n", name_, duration.count());
        }
    };
#else
    #define PROFILE_SCOPE(name)
#endif

// Использование:
void ProcessAudio() {
    PROFILE_SCOPE("FFT");
    PerformFFT();
    
    PROFILE_SCOPE("Filtering");
    ApplyFilters();
}
```

## 🎨 Применение в Morfey

### Структура обработки

```cpp
class MorfeyAudioEngine {
    // Пре-аллоцированные буферы
    std::vector<float> fft_buffer_;
    std::vector<complex<float>> spectrum_;
    std::vector<float> temp_buffer_;
    
    // Сглаженные параметры
    SmoothedValue master_gain_;
    SmoothedValue filter_cutoff_;
    
    // Оптимизированные процессоры
    FFTProcessor fft_;
    BiquadFilter filters_[8];
    DCBlocker dc_blocker_;
    
public:
    void PrepareToPlay(float sample_rate, int max_buffer_size) {
        // Выделяем память один раз
        fft_buffer_.resize(max_buffer_size * 4);  // для oversampling
        spectrum_.resize(max_buffer_size * 2);
        temp_buffer_.resize(max_buffer_size);
        
        // Настраиваем сглаживание
        master_gain_.SetSmoothingTime(50.0f, sample_rate);
        filter_cutoff_.SetSmoothingTime(20.0f, sample_rate);
        
        // Инициализируем FFT
        fft_.Prepare(max_buffer_size);
    }
    
    void ProcessBlock(float** buffers, int num_samples) {
        PROFILE_SCOPE("MorfeyAudioEngine::ProcessBlock");
        
        // 1. DC blocking
        {
            PROFILE_SCOPE("DC Blocking");
            for (int i = 0; i < num_samples; i++) {
                buffers[0][i] = dc_blocker_.Process(buffers[0][i]);
            }
        }
        
        // 2. DSP цепочка
        {
            PROFILE_SCOPE("DSP Chain");
            for (int i = 0; i < num_samples; i++) {
                float sample = buffers[0][i];
                
                // Сглаженные параметры
                float gain = master_gain_.GetNext();
                float cutoff = filter_cutoff_.GetNext();
                
                // Обработка
                sample *= gain;
                sample = filters_[0].Process(sample);
                
                buffers[0][i] = sample;
            }
        }
        
        // 3. Отправка спектра в GUI (не каждый блок!)
        static int frame_counter = 0;
        if (++frame_counter >= 4) {  // Каждый 4-й блок
            frame_counter = 0;
            UpdateVisualization(buffers[0], num_samples);
        }
    }
    
private:
    void UpdateVisualization(float* audio, int size) {
        // Lock-free отправка в GUI thread
        if (viz_buffer_.Push({audio, size})) {
            // Успешно отправлено
        }
    }
};
```

## ⚠️ Checklist для Real-Time кода

- [ ] Нет аллокаций в audio thread
- [ ] Нет locks/mutexes в audio thread (используй atomics)
- [ ] Нет системных вызовов (printf, file I/O)
- [ ] Нет исключений (exceptions)
- [ ] Denormals отключены
- [ ] Параметры сглажены
- [ ] Фильтры стабильны
- [ ] DC blocker установлен
- [ ] Anti-aliasing для нелинейных эффектов
- [ ] CPU usage < 70%
- [ ] Latency < 10 мс
- [ ] Нет buffer overruns
- [ ] Thread-safe коммуникация с GUI

---
*Практические рекомендации на основе DAFX и реальных проектов*
