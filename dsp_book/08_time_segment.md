# Time-Segment Processing (Обработка временных сегментов)

## 📖 Введение

Time-segment processing — методы изменения высоты тона и темпа независимо друг от друга через манипуляции временными сегментами.

## 🎵 PSOLA (Pitch-Synchronous Overlap-Add)

Один из лучших методов для pitch shifting вокала.

### Алгоритм PSOLA

**Основная идея**: Разбить сигнал на pitch-периоды, изменить расстояние между ними.

**Этапы**:
1. Pitch detection (найти периоды)
2. Извлечение сегментов (windowed)
3. Overlap-add с новым интервалом

```cpp
class PSOLA {
private:
    std::vector<int> pitch_marks_;  // Позиции периодов
    std::vector<float> buffer_;
    
public:
    void DetectPitchMarks(const float* audio, int length, 
                         float sample_rate) {
        // Автокорреляция для pitch detection
        pitch_marks_.clear();
        
        // Упрощённо: предполагаем известную частоту
        float pitch_hz = 200.0f;  // Пример
        float period_samples = sample_rate / pitch_hz;
        
        for (int i = 0; i < length; i += period_samples) {
            pitch_marks_.push_back(i);
        }
    }
    
    void PitchShift(const float* input, float* output, 
                   int length, float shift_factor) {
        // shift_factor: 0.5 = octave down, 2.0 = octave up
        
        std::vector<float> temp(length, 0.0f);
        
        for (int i = 0; i < pitch_marks_.size() - 1; i++) {
            int mark_pos = pitch_marks_[i];
            int next_mark = pitch_marks_[i + 1];
            int period = next_mark - mark_pos;
            
            // Hanning window для сегмента
            std::vector<float> segment(period * 2);
            for (int j = 0; j < period * 2 && mark_pos - period + j < length; j++) {
                int read_pos = mark_pos - period + j;
                if (read_pos >= 0 && read_pos < length) {
                    float hann = 0.5f * (1.0f - cosf(2.0f * M_PI * j / (period * 2)));
                    segment[j] = input[read_pos] * hann;
                }
            }
            
            // Новая позиция с учётом shift
            int new_pos = static_cast<int>(mark_pos / shift_factor);
            
            // Overlap-add
            for (int j = 0; j < segment.size() && new_pos + j < length; j++) {
                temp[new_pos + j] += segment[j];
            }
        }
        
        // Копируем результат
        memcpy(output, temp.data(), length * sizeof(float));
    }
};
```

## 🎼 Time Stretching

Изменение темпа без изменения высоты.

### WSOLA (Waveform Similarity Overlap-Add)

Выбирает наилучшие overlap позиции на основе сходства waveform.

```cpp
class WSOLA {
private:
    float sample_rate_;
    int analysis_hop_;  // Исходный hop
    int synthesis_hop_;  // Новый hop (для stretching)
    
public:
    WSOLA(float sample_rate) : sample_rate_(sample_rate) {
        analysis_hop_ = 512;  // ~11 ms at 44.1 kHz
    }
    
    void TimeStretch(const float* input, float* output,
                    int input_length, int output_length,
                    float stretch_factor) {
        // stretch_factor: 0.5 = 2x faster, 2.0 = 2x slower
        
        synthesis_hop_ = static_cast<int>(analysis_hop_ * stretch_factor);
        int window_size = analysis_hop_ * 2;
        
        int in_pos = 0;
        int out_pos = 0;
        
        while (out_pos < output_length && in_pos < input_length) {
            // Поиск лучшего совпадения в окне поиска
            int search_region = analysis_hop_ / 2;
            int best_offset = 0;
            float best_correlation = -1.0f;
            
            for (int offset = -search_region; offset <= search_region; offset++) {
                int test_pos = in_pos + offset;
                if (test_pos < 0 || test_pos + window_size > input_length)
                    continue;
                
                // Cross-correlation
                float correlation = 0.0f;
                for (int i = 0; i < window_size; i++) {
                    correlation += input[test_pos + i] * input[in_pos + i];
                }
                
                if (correlation > best_correlation) {
                    best_correlation = correlation;
                    best_offset = offset;
                }
            }
            
            // Overlap-add с Hanning window
            int best_pos = in_pos + best_offset;
            for (int i = 0; i < window_size && out_pos + i < output_length; i++) {
                float hann = 0.5f * (1.0f - cosf(2.0f * M_PI * i / window_size));
                output[out_pos + i] += input[best_pos + i] * hann;
            }
            
            in_pos += analysis_hop_;
            out_pos += synthesis_hop_;
        }
    }
};
```

## 🔊 Granular Synthesis

Разбиение звука на микро-сегменты (grains) 5-100 мс.

```cpp
struct Grain {
    float* samples;
    int length;
    int position;
    float amplitude;
    int start_offset;  // В исходном аудио
};

class GranularEngine {
private:
    std::vector<Grain> active_grains_;
    const float* source_audio_;
    int source_length_;
    float sample_rate_;
    
public:
    void SetSource(const float* audio, int length) {
        source_audio_ = audio;
        source_length_ = length;
    }
    
    void SpawnGrain(int source_pos, int grain_length, float amp) {
        Grain grain;
        grain.length = grain_length;
        grain.samples = new float[grain_length];
        grain.position = 0;
        grain.amplitude = amp;
        grain.start_offset = source_pos;
        
        // Копируем сегмент с Hanning envelope
        for (int i = 0; i < grain_length; i++) {
            int read_pos = (source_pos + i) % source_length_;
            float hann = 0.5f * (1.0f - cosf(2.0f * M_PI * i / grain_length));
            grain.samples[i] = source_audio_[read_pos] * hann * amp;
        }
        
        active_grains_.push_back(grain);
    }
    
    float Process() {
        float output = 0.0f;
        
        // Воспроизведение всех активных grains
        for (auto it = active_grains_.begin(); it != active_grains_.end(); ) {
            Grain& grain = *it;
            
            if (grain.position < grain.length) {
                output += grain.samples[grain.position];
                grain.position++;
                ++it;
            } else {
                // Grain закончился
                delete[] grain.samples;
                it = active_grains_.erase(it);
            }
        }
        
        return output;
    }
    
    void Update(float grain_density) {
        // Автоматическое порождение grains
        // grain_density: количество grains в секунду
        static int frame_counter = 0;
        int frames_per_grain = sample_rate_ / grain_density;
        
        if (frame_counter++ >= frames_per_grain) {
            frame_counter = 0;
            
            // Случайные параметры
            int random_pos = rand() % source_length_;
            int grain_length = 2048 + (rand() % 2048);  // 2048-4096 samples
            float amp = 0.3f + (rand() % 100) / 200.0f;  // 0.3-0.8
            
            SpawnGrain(random_pos, grain_length, amp);
        }
    }
};
```

## 🎛️ Применение в Morfey

### Time-stretch для loop синхронизации

```cpp
void SyncLoopToBPM(AudioBuffer& loop, float current_bpm, 
                   float target_bpm) {
    float stretch_factor = current_bpm / target_bpm;
    
    WSOLA wsola(loop.GetSampleRate());
    
    int new_length = static_cast<int>(loop.GetSize() * stretch_factor);
    AudioBuffer stretched(new_length, loop.GetSampleRate());
    
    wsola.TimeStretch(loop.GetData(), stretched.GetData(),
                     loop.GetSize(), new_length, stretch_factor);
    
    loop = stretched;
}
```

### Granular brush effect

```cpp
void ApplyGranularBrush(AudioBuffer& audio, const Stroke& stroke) {
    GranularEngine granular;
    granular.SetSource(audio.GetData(), audio.GetSize());
    
    // Скорость мазка → grain density
    float speed = stroke.velocity;
    float grain_density = 10.0f + speed * 90.0f;  // 10-100 grains/sec
    
    // Давление → grain size
    float pressure = stroke.pressure;
    int grain_size = 1024 + static_cast<int>(pressure * 3072);  // 1024-4096
    
    AudioBuffer output(audio.GetSize(), audio.GetSampleRate());
    output.Clear();
    
    for (int i = 0; i < audio.GetSize(); i++) {
        granular.Update(grain_density / audio.GetSampleRate());
        output[i] = granular.Process();
    }
    
    audio = output;
}
```

## ⚡ Оптимизация

### 1. Fixed-size grain pool
```cpp
static constexpr int MAX_GRAINS = 64;
Grain grain_pool_[MAX_GRAINS];
int active_count_ = 0;
```

### 2. Pre-computed windows
```cpp
std::vector<float> hann_window_;

void PrecomputeWindow(int size) {
    hann_window_.resize(size);
    for (int i = 0; i < size; i++) {
        hann_window_[i] = 0.5f * (1.0f - cosf(2.0f * M_PI * i / size));
    }
}
```

### 3. SIMD для overlap-add
```cpp
#include <immintrin.h>

void OverlapAddSSE(float* output, const float* input, 
                   const float* window, int length) {
    for (int i = 0; i < length; i += 4) {
        __m128 in = _mm_loadu_ps(&input[i]);
        __m128 win = _mm_loadu_ps(&window[i]);
        __m128 out = _mm_loadu_ps(&output[i]);
        
        __m128 result = _mm_add_ps(out, _mm_mul_ps(in, win));
        _mm_storeu_ps(&output[i], result);
    }
}
```

## 📊 Типичные параметры

```
PSOLA:
  Window: 2-3x pitch period
  Overlap: 50%
  Max shift: ±12 semitones
  
WSOLA:
  Analysis hop: 10-20 ms
  Search region: ±5-10 ms
  Window: 2x hop size
  
Granular:
  Grain size: 10-100 ms (441-4410 samples @ 44.1kHz)
  Grain density: 10-100 grains/sec
  Overlap: 50-75%
  Randomness: ±20% size, ±10% pitch
```

## ⚠️ Важные замечания

1. **Artifacts**: Overlap-add может создавать phasiness
2. **Pitch detection**: PSOLA требует точного pitch detection для вокала
3. **Transients**: Грейновые методы могут размывать атаки
4. **Latency**: WSOLA добавляет задержку = window size
5. **CPU**: Granular с многими grains — CPU-intensive

---
*Источник: DAFX Chapter 6 "Time-Segment Processing"*  
*Страницы: 185-218*
