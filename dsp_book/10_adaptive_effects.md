# Adaptive Audio Effects (Адаптивные аудио-эффекты)

## 📖 Введение

Adaptive effects автоматически меняют параметры на основе извлечённых музыкальных/акустических характеристик.

## 🎵 Feature Extraction (Извлечение признаков)

### Spectral Centroid

"Центр масс" спектра — яркость звука.

```cpp
float SpectralCentroid(const float* magnitude_spectrum, 
                       const float* frequencies, int size) {
    float weighted_sum = 0.0f;
    float total_magnitude = 0.0f;
    
    for (int i = 0; i < size; i++) {
        weighted_sum += magnitude_spectrum[i] * frequencies[i];
        total_magnitude += magnitude_spectrum[i];
    }
    
    return weighted_sum / (total_magnitude + 1e-10f);
}
```

**Применение**: Яркий звук → больше high-shelf EQ

### Spectral Flux

Изменение спектра между фреймами — detects onsets.

```cpp
class SpectralFlux {
private:
    std::vector<float> prev_spectrum_;
    
public:
    float Calculate(const float* spectrum, int size) {
        if (prev_spectrum_.empty()) {
            prev_spectrum_.assign(spectrum, spectrum + size);
            return 0.0f;
        }
        
        float flux = 0.0f;
        for (int i = 0; i < size; i++) {
            // Положительная разница (рост энергии)
            float diff = spectrum[i] - prev_spectrum_[i];
            if (diff > 0.0f) {
                flux += diff * diff;
            }
        }
        
        prev_spectrum_.assign(spectrum, spectrum + size);
        return sqrtf(flux);
    }
};
```

**Применение**: Onset detection для auto-gating, beat-sync effects

### Zero Crossing Rate (ZCR)

Количество переходов через 0 — индикатор noisiness.

```cpp
float ZeroCrossingRate(const float* audio, int length) {
    int crossings = 0;
    
    for (int i = 1; i < length; i++) {
        if ((audio[i - 1] >= 0 && audio[i] < 0) ||
            (audio[i - 1] < 0 && audio[i] >= 0)) {
            crossings++;
        }
    }
    
    return static_cast<float>(crossings) / length;
}
```

**Применение**: Высокий ZCR → меньше reverb (для noise/cymbals)

## 🥁 Beat Detection

### Energy-based beat detector

```cpp
class BeatDetector {
private:
    std::vector<float> energy_history_;
    static constexpr int HISTORY_SIZE = 43;  // ~1 sec @ 43 fps
    float threshold_multiplier_;
    
public:
    BeatDetector() : threshold_multiplier_(1.3f) {
        energy_history_.resize(HISTORY_SIZE, 0.0f);
    }
    
    bool DetectBeat(const float* frame, int frame_size) {
        // Вычисляем энергию фрейма
        float energy = 0.0f;
        for (int i = 0; i < frame_size; i++) {
            energy += frame[i] * frame[i];
        }
        energy /= frame_size;
        
        // Средняя энергия за последние фреймы
        float avg_energy = 0.0f;
        for (float e : energy_history_) {
            avg_energy += e;
        }
        avg_energy /= HISTORY_SIZE;
        
        // Variance для adaptive threshold
        float variance = 0.0f;
        for (float e : energy_history_) {
            float diff = e - avg_energy;
            variance += diff * diff;
        }
        variance /= HISTORY_SIZE;
        
        float threshold = threshold_multiplier_ * avg_energy;
        
        // Детект beat
        bool is_beat = (energy > threshold) && (variance > 0.01f);
        
        // Обновляем историю
        energy_history_.erase(energy_history_.begin());
        energy_history_.push_back(energy);
        
        return is_beat;
    }
};
```

### Tempo estimation (BPM)

```cpp
class TempoEstimator {
private:
    std::vector<float> onset_times_;
    std::vector<float> ioi_histogram_;  // Inter-Onset Interval
    
public:
    void AddOnset(float time_seconds) {
        onset_times_.push_back(time_seconds);
        
        // Ограничиваем историю
        if (onset_times_.size() > 100) {
            onset_times_.erase(onset_times_.begin());
        }
    }
    
    float EstimateBPM() {
        if (onset_times_.size() < 4) return 120.0f;  // Default
        
        // Вычисляем интервалы между onsets
        std::vector<float> intervals;
        for (int i = 1; i < onset_times_.size(); i++) {
            float interval = onset_times_[i] - onset_times_[i - 1];
            // Фильтруем слишком короткие/длинные
            if (interval > 0.3f && interval < 2.0f) {
                intervals.push_back(interval);
            }
        }
        
        if (intervals.empty()) return 120.0f;
        
        // Медиана интервала
        std::sort(intervals.begin(), intervals.end());
        float median_interval = intervals[intervals.size() / 2];
        
        // BPM = 60 / interval
        float bpm = 60.0f / median_interval;
        
        // Кратные темпы (handle half/double time)
        while (bpm < 80.0f) bpm *= 2.0f;
        while (bpm > 160.0f) bpm /= 2.0f;
        
        return bpm;
    }
};
```

## 🎚️ Adaptive Parameter Mapping

### RMS to Compressor Threshold

```cpp
class AdaptiveCompressor {
private:
    Compressor compressor_;
    RMSDetector rms_detector_;
    
public:
    float Process(float input) {
        // Текущий уровень сигнала
        float rms = rms_detector_.Process(input);
        float rms_db = 20.0f * log10f(rms + 1e-10f);
        
        // Adaptive threshold: тише сигнал → ниже threshold
        float target_threshold = rms_db - 10.0f;  // -10 dB от RMS
        
        // Smooth threshold change
        float current_threshold = compressor_.GetThreshold();
        float smoothed = current_threshold * 0.99f + target_threshold * 0.01f;
        compressor_.SetThreshold(smoothed);
        
        return compressor_.Process(input);
    }
};
```

### Brightness to Filter Cutoff

```cpp
class AdaptiveFilter {
private:
    BiquadFilter lowpass_;
    SpectralCentroid centroid_calculator_;
    
public:
    float Process(float input, const float* spectrum, int size) {
        // Вычисляем яркость
        float centroid = centroid_calculator_.Calculate(spectrum, size);
        
        // Mapping: яркий сигнал (high centroid) → выше cutoff
        float min_cutoff = 500.0f;
        float max_cutoff = 10000.0f;
        float min_centroid = 1000.0f;
        float max_centroid = 8000.0f;
        
        float normalized = (centroid - min_centroid) / 
                          (max_centroid - min_centroid);
        normalized = fmaxf(0.0f, fminf(1.0f, normalized));
        
        float cutoff = min_cutoff + normalized * (max_cutoff - min_cutoff);
        
        lowpass_.SetLowpass(cutoff, 0.707f, sample_rate_);
        return lowpass_.Process(input);
    }
};
```

## 🎭 Auto-Mixing

### Ducking (автоматическое понижение фона)

```cpp
class Ducker {
private:
    EnvelopeFollower sidechain_envelope_;
    float threshold_db_;
    float ratio_;
    
public:
    Ducker() : threshold_db_(-20.0f), ratio_(3.0f) {
        sidechain_envelope_.SetAttackRelease(1.0f, 100.0f, 44100.0f);
    }
    
    float Process(float input, float sidechain) {
        // Следим за уровнем sidechain (например, вокал)
        float sidechain_level = sidechain_envelope_.Process(fabsf(sidechain));
        float sidechain_db = 20.0f * log10f(sidechain_level + 1e-10f);
        
        // Если sidechain громкий → уменьшаем input (музыку)
        if (sidechain_db > threshold_db_) {
            float reduction_db = (sidechain_db - threshold_db_) / ratio_;
            float gain = powf(10.0f, -reduction_db / 20.0f);
            return input * gain;
        }
        
        return input;
    }
};
```

## 🎨 Применение в Morfey

### Beat-synced brush effects

```cpp
class BeatSyncEffect {
private:
    BeatDetector beat_detector_;
    float beat_phase_;  // 0.0 - 1.0
    float bpm_;
    
public:
    void Process(AudioBuffer& audio, float sample_rate) {
        int frame_size = 512;
        int hop = 256;
        
        for (int i = 0; i < audio.GetSize(); i += hop) {
            bool is_beat = beat_detector_.DetectBeat(&audio[i], 
                                                     frame_size);
            
            if (is_beat) {
                beat_phase_ = 0.0f;
                // Trigger эффект на beat
                TriggerBeatEffect(audio, i);
            }
            
            // Обновляем фазу
            float beat_duration = 60.0f / bpm_;  // секунды
            float phase_increment = hop / sample_rate / beat_duration;
            beat_phase_ += phase_increment;
            if (beat_phase_ > 1.0f) beat_phase_ -= 1.0f;
        }
    }
    
    void TriggerBeatEffect(AudioBuffer& audio, int position) {
        // Например, burst of delay на каждый beat
        for (int i = 0; i < 2048 && position + i < audio.GetSize(); i++) {
            audio[position + i] *= 1.5f;  // Boost
        }
    }
};
```

### Stroke dynamics to reverb size

```cpp
void ApplyAdaptiveReverb(AudioBuffer& audio, const Stroke& stroke) {
    // Скорость мазка → размер reverb
    float velocity = stroke.velocity;  // 0-1
    
    float room_size = 0.3f + velocity * 0.6f;  // 0.3-0.9
    reverb_.SetRoomSize(room_size);
    
    // Давление → wet mix
    float pressure = stroke.pressure;
    float wet = pressure * 0.5f;  // Max 50%
    
    for (int i = 0; i < audio.GetSize(); i++) {
        float reverb_out = reverb_.Process(audio[i]);
        audio[i] = audio[i] * (1.0f - wet) + reverb_out * wet;
    }
}
```

### Spectral content to distortion amount

```cpp
void ApplyAdaptiveDistortion(AudioBuffer& audio, 
                             const float* spectrum, int spectrum_size) {
    // Высокая яркость → меньше distortion (избегаем harshness)
    float centroid = SpectralCentroid(spectrum, frequencies, spectrum_size);
    
    float brightness = (centroid - 1000.0f) / 7000.0f;  // Нормализация
    brightness = fmaxf(0.0f, fminf(1.0f, brightness));
    
    float drive = 1.0f + (1.0f - brightness) * 5.0f;  // 1-6x
    
    for (int i = 0; i < audio.GetSize(); i++) {
        audio[i] = tanhf(audio[i] * drive) / drive;
    }
}
```

## ⚡ Оптимизация

### 1. Downsample для feature extraction
```cpp
// Анализ на 11 kHz вместо 44.1 kHz
void DownsampleForAnalysis(const float* audio, float* downsampled, 
                          int length, int factor) {
    for (int i = 0; i < length / factor; i++) {
        downsampled[i] = audio[i * factor];
    }
}
```

### 2. Batch feature calculation
```cpp
struct FeatureSet {
    float rms;
    float centroid;
    float flux;
    float zcr;
};

FeatureSet CalculateAllFeatures(const float* audio, int length) {
    // Вычисляем все сразу за один проход
    // ...
}
```

### 3. Temporal smoothing
```cpp
float SmoothParameter(float current, float target, float smoothing) {
    // Одно касание вместо множества updates
    return current * smoothing + target * (1.0f - smoothing);
}
```

## 📊 Типичные параметры

```
Feature Extraction:
  Frame size: 1024-4096 samples
  Hop size: 512-2048 samples (50-75% overlap)
  Analysis rate: 20-100 Hz
  
Beat Detection:
  History window: 1-2 seconds
  Energy threshold: 1.2-1.5x average
  Min beat interval: 300 ms (200 BPM)
  
Parameter Smoothing:
  Attack: 10-50 ms
  Release: 50-500 ms
  Smoothing coefficient: 0.95-0.99
```

## ⚠️ Важные замечания

1. **Latency**: Feature extraction добавляет задержку (frame size)
2. **CPU**: Spectral analysis — expensive, делай downsampling
3. **Smoothing**: Резкие changes параметров → artefacts, smooth transitions
4. **Calibration**: Adaptive thresholds требуют калибровки под жанр
5. **Transients**: Onset detection может давать false positives

---
*Источник: DAFX Chapter 9 "Adaptive Digital Audio Effects"*  
*Страницы: 321-392*
