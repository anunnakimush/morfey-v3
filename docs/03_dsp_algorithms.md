# MORFEY v3 - DSP Алгоритмы

**Версия:** 1.0  
**Дата:** 14 октября 2025

---

## 1. БАЗОВЫЕ DSP-МОДУЛИ

### 1.1 Distortion (Искажение)

#### Концепция
Нелинейная обработка для добавления гармоник.

#### Типы нелинейности

**1. Tape Saturation (Лента)**
```cpp
// Мягкое насыщение (tanh)
float processTape(float x, float drive) {
    x *= drive;
    return std::tanh(x);
}
```
- Добавляет нечетные гармоники
- Мягкий клиппинг
- "Теплый" характер

**2. Tube Saturation (Лампа)**
```cpp
// Асимметричное искажение
float processTube(float x, float drive) {
    x *= drive;
    if (x >= 0.0f) {
        return std::tanh(x);
    } else {
        return std::tanh(x * 0.7f);
    }
}
```
- Четные гармоники (asymmetry)
- Более агрессивно чем Tape
- "Ламповый" характер

**3. Fold Distortion (Фолд)**
```cpp
// Wave folding
float processFold(float x, float drive) {
    x *= drive;
    while (x > 1.0f) x = 2.0f - x;
    while (x < -1.0f) x = -2.0f - x;
    return x;
}
```
- Складывание волны
- Металлический характер
- Много гармоник

#### Параметры
- **Drive:** 1.0 - 10.0 (множитель усиления)
- **Mix:** 0.0 - 1.0 (dry/wet)

#### Оптимизация
- SIMD обработка (process 4 samples одновременно)
- Lookup tables для tanh (fast approximation)
- Oversample 2x для уменьшения aliasing

---

### 1.2 Tone-Shaper (Тембр)

#### Концепция
Спектральный наклон + резонансный фильтр.

#### Алгоритм

**1. Tilt Filter (Наклон)**
```cpp
// First-order shelving filters
class TiltFilter {
    float lowShelfGain;   // -24 до +24 dB
    float highShelfGain;  // противоположный знак
    
    float process(float x) {
        // Low shelf at 200 Hz
        float low = lowShelf.process(x);
        // High shelf at 2000 Hz
        float high = highShelf.process(low);
        return high;
    }
};
```

**2. Resonance (Резонанс)**
```cpp
// State Variable Filter (SVF)
class ResonantFilter {
    float frequency = 1000.0f; // Hz
    float Q = 0.707f;          // 0.5 - 10.0
    
    // SVF state
    float ic1eq = 0.0f, ic2eq = 0.0f;
    
    float process(float x) {
        float g = std::tan(M_PI * frequency / sampleRate);
        float k = 1.0f / Q;
        
        float v1 = (ic1eq + g * (x - ic2eq)) / (1.0f + g * (g + k));
        float v2 = ic2eq + g * v1;
        
        ic1eq = 2.0f * v1 - ic1eq;
        ic2eq = 2.0f * v2 - ic2eq;
        
        return v2; // Lowpass output
    }
};
```

**3. Smoothness (Гладкость)**
- One-pole lowpass фильтр на выходе
- Cutoff зависит от параметра Smoothness

#### Параметры
- **Tilt:** -24 до +24 dB/octave
- **Resonance:** 0-100% (Q = 0.5 - 5.0)
- **Smoothness:** 0-100% (cutoff 1kHz - 20kHz)

---

### 1.3 Delay (Задержка)

#### Концепция
Delay line с feedback и фильтром.

#### Алгоритм

**1. Basic Delay**
```cpp
class DelayLine {
    std::vector<float> buffer;
    int writePos = 0;
    int readPos = 0;
    
    float process(float input, int delayInSamples) {
        buffer[writePos] = input;
        writePos = (writePos + 1) % buffer.size();
        
        readPos = (writePos - delayInSamples + buffer.size()) 
                  % buffer.size();
        return buffer[readPos];
    }
};
```

**2. Interpolated Delay**
```cpp
// Linear interpolation для smooth модуляции
float processInterp(float input, float delayInSamples) {
    int d1 = (int)delayInSamples;
    int d2 = d1 + 1;
    float frac = delayInSamples - d1;
    
    float s1 = buffer[(writePos - d1 + size) % size];
    float s2 = buffer[(writePos - d2 + size) % size];
    
    return s1 + frac * (s2 - s1);
}
```

**3. Feedback с фильтром**
```cpp
float output = delayLine.process(input + feedback * filteredOutput);
filteredOutput = filter.process(output);
return output;
```

#### Параметры
- **Time:** 1-2000 ms (44-88200 samples @ 44.1kHz)
- **Feedback:** 0-95% (лимит для предотвращения runaway)
- **Filter:** LP/HP 20Hz-20kHz

---

### 1.4 Reverb (Реверберация)

#### Концепция
Freeverb-based алгоритм (Schroeder reverberator).

#### Алгоритм

**1. Структура**
```
Input → [8 parallel comb filters] → [4 series allpass] → Output
```

**2. Comb Filter**
```cpp
class CombFilter {
    DelayLine delay;
    float feedback;
    float damping;
    float filterState = 0.0f;
    
    float process(float input) {
        float output = delay.read();
        
        // One-pole lowpass для damping
        filterState = output * (1.0f - damping) 
                    + filterState * damping;
        
        delay.write(input + filterState * feedback);
        return output;
    }
};
```

**3. Allpass Filter**
```cpp
class AllpassFilter {
    DelayLine delay;
    float feedback = 0.5f;
    
    float process(float input) {
        float delayed = delay.read();
        float output = -input + delayed;
        delay.write(input + delayed * feedback);
        return output;
    }
};
```

**4. Параметры Freeverb**
```cpp
// Comb delays (samples @ 44.1kHz)
int combDelays[8] = {1116, 1188, 1277, 1356, 
                     1422, 1491, 1557, 1617};

// Allpass delays
int allpassDelays[4] = {556, 441, 341, 225};

// Scaling на sample rate
for (auto& d : combDelays) {
    d = (int)(d * sampleRate / 44100.0f);
}
```

#### Параметры
- **Size:** 0-100% (масштабирование всех delay times)
- **Decay:** 0.1-10 sec (feedback комбов 0.5-0.98)
- **Damping:** 0-100% (cutoff one-pole LPF)
- **Mix:** 0-100% (dry/wet)

---

## 2. КИСТИ (Цепочки модулей)

### 2.1 Кисть "Вода"

#### Состав
```
Input → Transient Softener → Stereo Widener → Spectral Blur → Output
```

#### Transient Softener
```cpp
// Envelope follower + downward expander на транзиентах
class TransientSoftener {
    EnvelopeFollower fast(1ms, 10ms);   // Атаки
    EnvelopeFollower slow(10ms, 100ms); // RMS
    
    float process(float x) {
        float envelope = fast.process(x);
        float rms = slow.process(x);
        
        // Если атака выше RMS - приглушить
        if (envelope > rms * 1.5f) {
            float reduction = 0.7f; // -3 dB
            return x * reduction;
        }
        return x;
    }
};
```

#### Stereo Widener
```cpp
// Mid-Side расширение
void processStereo(float& left, float& right, float width) {
    float mid = (left + right) * 0.5f;
    float side = (left - right) * 0.5f;
    
    side *= width; // width = 1.0 - 2.0
    
    left = mid + side;
    right = mid - side;
}
```

#### Spectral Blur
```cpp
// Малый reverb (размытие спектра)
Reverb blur;
blur.setSize(20.0f);      // Малая комната
blur.setDecay(0.3f);      // Короткий decay
blur.setMix(0.15f);       // 15% wet
```

---

### 2.2 Кисть "Металл"

#### Состав
```
Input → Transient Sharpener → Harmonic Enhancer → Mid Focuser → Output
```

#### Transient Sharpener
```cpp
// Envelope follower + upward compression
class TransientSharpener {
    EnvelopeFollower fast(0.5ms, 5ms);
    EnvelopeFollower slow(10ms, 100ms);
    
    float process(float x) {
        float envelope = fast.process(x);
        float rms = slow.process(x);
        
        // Если атака выше RMS - усилить
        if (envelope > rms * 1.5f) {
            float boost = 1.5f; // +3.5 dB
            return x * boost;
        }
        return x;
    }
};
```

#### Harmonic Enhancer
```cpp
// Добавление четных гармоник (subtle distortion)
class HarmonicEnhancer {
    Distortion dist;
    
    float process(float x) {
        dist.setType(TUBE);
        dist.setDrive(1.5f);     // Легкое искажение
        float wet = dist.process(x);
        return x * 0.85f + wet * 0.15f; // 15% mix
    }
};
```

#### Mid Focuser
```cpp
// Mid-Side сужение
void processStereo(float& left, float& right) {
    float mid = (left + right) * 0.5f;
    float side = (left - right) * 0.5f;
    
    side *= 0.6f; // Сужение на 40%
    
    left = mid + side;
    right = mid - side;
}
```

---

## 3. АНАЛИЗ АУДИО

### 3.1 FFT (Amplitude карта)

#### Параметры
- **Size:** 2048 samples
- **Window:** Hann window
- **Overlap:** 75% (512 samples hop)
- **Bins:** 1024 (Nyquist)

#### Алгоритм
```cpp
// FFTW3 использование
class FFTAnalyzer {
    fftwf_complex* fftOut;
    fftwf_plan plan;
    float* window; // Hann window
    
    void analyze(float* input, float* magnitudes) {
        // Apply window
        for (int i = 0; i < 2048; i++) {
            input[i] *= window[i];
        }
        
        // Execute FFT
        fftwf_execute(plan);
        
        // Magnitude spectrum
        for (int i = 0; i < 1024; i++) {
            float re = fftOut[i][0];
            float im = fftOut[i][1];
            magnitudes[i] = std::sqrt(re*re + im*im);
        }
    }
};
```

#### Mapping на сферу
```cpp
// Логарифмическая частотная ось
float binToFreq(int bin, float sampleRate) {
    return bin * sampleRate / 2048.0f;
}

float freqToSphereY(float freq) {
    // 20 Hz → -1.0 (низ сферы)
    // 20 kHz → +1.0 (верх сферы)
    float logFreq = std::log10(freq / 20.0f) / std::log10(1000.0f);
    return logFreq * 2.0f - 1.0f;
}
```

---

### 3.2 Mid-Side Analysis (Stereo Width карта)

#### Алгоритм
```cpp
class StereoAnalyzer {
    void analyze(float* left, float* right, 
                 float* widths, int numBands) {
        
        // FFT для L и R отдельно
        FFTAnalyzer fftL, fftR;
        float* magL = new float[1024];
        float* magR = new float[1024];
        
        fftL.analyze(left, magL);
        fftR.analyze(right, magR);
        
        // Stereo width per band
        for (int band = 0; band < numBands; band++) {
            int binStart = bandToBin(band);
            int binEnd = bandToBin(band + 1);
            
            float sumMid = 0.0f, sumSide = 0.0f;
            
            for (int i = binStart; i < binEnd; i++) {
                float mid = (magL[i] + magR[i]) * 0.5f;
                float side = std::abs(magL[i] - magR[i]) * 0.5f;
                
                sumMid += mid;
                sumSide += side;
            }
            
            // Width = Side / Mid ratio
            widths[band] = (sumMid > 0.001f) 
                         ? (sumSide / sumMid) 
                         : 0.0f;
        }
        
        delete[] magL;
        delete[] magR;
    }
};
```

#### Визуализация
```cpp
// Width → Depth на сфере
float widthToDepth(float width) {
    // 0.0 (моно) → Z = 0.0 (центр)
    // 2.0 (wide) → Z = 1.0 (передний край)
    return std::min(width / 2.0f, 1.0f);
}
```

---

## 4. ОПТИМИЗАЦИЯ DSP

### 4.1 SIMD (SSE/AVX)

```cpp
// Process 4 samples одновременно
__m128 processSIMD(__m128 input, float drive) {
    __m128 driven = _mm_mul_ps(input, _mm_set1_ps(drive));
    // Fast tanh approximation для SIMD
    return fastTanhSSE(driven);
}
```

### 4.2 Denormal Prevention

```cpp
// Добавляем DC offset для предотвращения denormals
inline float addDC(float x) {
    return x + 1.0e-18f;
}

// Или FTZ/DAZ флаги
_MM_SET_FLUSH_ZERO_MODE(_MM_FLUSH_ZERO_ON);
_MM_SET_DENORMALS_ZERO_MODE(_MM_DENORMALS_ZERO_ON);
```

### 4.3 Buffer Processing

```cpp
// Process блоками, не sample-by-sample
void processBlock(float** inputs, float** outputs, 
                  int numChannels, int numSamples) {
    for (int ch = 0; ch < numChannels; ch++) {
        for (int i = 0; i < numSamples; i++) {
            outputs[ch][i] = process(inputs[ch][i]);
        }
    }
}
```

---

**КОНЕЦ ДОКУМЕНТА**
