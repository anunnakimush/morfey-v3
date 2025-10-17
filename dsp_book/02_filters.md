# Фильтры и эквалайзеры

## 📖 Введение

Фильтры - основа формирования тембра в аудио. В Morfey используются для изменения звука при рисовании кистью.

## 🔬 Типы фильтров

### 1. Lowpass (Фильтр низких частот)
Пропускает низкие частоты, подавляет высокие.

**Биквадратные коэффициенты**:
```
ω₀ = 2π · fc / fs
α = sin(ω₀) / (2Q)

b₀ = (1 - cos(ω₀)) / 2
b₁ = 1 - cos(ω₀)
b₂ = (1 - cos(ω₀)) / 2
a₀ = 1 + α
a₁ = -2 · cos(ω₀)
a₂ = 1 - α
```

где:
- fc = частота среза (Hz)
- fs = частота дискретизации
- Q = резонанс (обычно 0.7071 для Butterworth)

### 2. Highpass (Фильтр высоких частот)
Пропускает высокие частоты, подавляет низкие.

**Биквадратные коэффициенты**:
```
b₀ = (1 + cos(ω₀)) / 2
b₁ = -(1 + cos(ω₀))
b₂ = (1 + cos(ω₀)) / 2
a₀ = 1 + α
a₁ = -2 · cos(ω₀)
a₂ = 1 - α
```

### 3. Bandpass (Полосовой фильтр)
Пропускает частоты в узкой полосе вокруг центральной.

**Биквадратные коэффициенты**:
```
b₀ = α
b₁ = 0
b₂ = -α
a₀ = 1 + α
a₁ = -2 · cos(ω₀)
a₂ = 1 - α
```

### 4. Notch (Режекторный фильтр)
Подавляет узкую полосу частот.

**Биквадратные коэффициенты**:
```
b₀ = 1
b₁ = -2 · cos(ω₀)
b₂ = 1
a₀ = 1 + α
a₁ = -2 · cos(ω₀)
a₂ = 1 - α
```

### 5. Allpass (Всепропускающий)
Не изменяет амплитуду, но сдвигает фазу.

**Биквадратные коэффициенты**:
```
b₀ = 1 - α
b₁ = -2 · cos(ω₀)
b₂ = 1 + α
a₀ = 1 + α
a₁ = -2 · cos(ω₀)
a₂ = 1 - α
```

## 🎚️ Эквалайзеры

### Low Shelf (Полочный НЧ)
Поднимает/опускает все частоты ниже fc.

**Формула**:
```
A = 10^(dB_gain / 40)
ω₀ = 2π · fc / fs
α = sin(ω₀)/2 · sqrt((A + 1/A) · (1/S - 1) + 2)
```

**Boost (усиление)**:
```
b₀ = A·((A+1) - (A-1)·cos(ω₀) + 2·sqrt(A)·α)
b₁ = 2A·((A-1) - (A+1)·cos(ω₀))
b₂ = A·((A+1) - (A-1)·cos(ω₀) - 2·sqrt(A)·α)
a₀ = (A+1) + (A-1)·cos(ω₀) + 2·sqrt(A)·α
a₁ = -2·((A-1) + (A+1)·cos(ω₀))
a₂ = (A+1) + (A-1)·cos(ω₀) - 2·sqrt(A)·α
```

### High Shelf (Полочный ВЧ)
Поднимает/опускает все частоты выше fc.

**Формула**: Аналогична Low Shelf, но знаки меняются:
```
b₀ = A·((A+1) + (A-1)·cos(ω₀) + 2·sqrt(A)·α)
b₁ = -2A·((A-1) + (A+1)·cos(ω₀))
b₂ = A·((A+1) + (A-1)·cos(ω₀) - 2·sqrt(A)·α)
a₀ = (A+1) - (A-1)·cos(ω₀) + 2·sqrt(A)·α
a₁ = 2·((A-1) - (A+1)·cos(ω₀))
a₂ = (A+1) - (A-1)·cos(ω₀) - 2·sqrt(A)·α
```

### Peaking EQ (Колокольный)
Поднимает/опускает узкую полосу вокруг fc.

**Формула**:
```
A = 10^(dB_gain / 40)
ω₀ = 2π · fc / fs
α = sin(ω₀) / (2Q)

b₀ = 1 + α·A
b₁ = -2·cos(ω₀)
b₂ = 1 - α·A
a₀ = 1 + α/A
a₁ = -2·cos(ω₀)
a₂ = 1 - α/A
```

## 🌀 State Variable Filter (SVF)

Универсальный фильтр, одновременно выдающий LP, BP, HP.

**Разностные уравнения**:
```
LP[n] = LP[n-1] + f · BP[n-1]
HP[n] = input[n] - LP[n] - q · BP[n]
BP[n] = BP[n-1] + f · HP[n]
```

где:
```
f = 2 · sin(π · fc / fs)
q = 1 / Q
```

**Выходы**:
- LP[n] = lowpass
- BP[n] = bandpass
- HP[n] = highpass
- Notch = LP[n] + HP[n]

## ⚡ Time-Varying фильтры

### Wah-Wah
Движущийся bandpass фильтр.

**Модуляция частоты**:
```
fc(t) = fc_min + (fc_max - fc_min) · (1 + sin(2πf_LFO·t)) / 2
```

Типичные параметры:
- fc_min = 300 Hz
- fc_max = 3000 Hz
- f_LFO = 0.5-2 Hz (частота "качания")
- Q = 2-10 (резонанс)

### Phaser
Цепочка allpass фильтров с обратной связью.

**Структура**:
```
Allpass1 → Allpass2 → ... → AllpassN
   ↑                              ↓
   └──────────── feedback ────────┘
```

**Модуляция**:
```
fc(t) = fc_center · (1 + depth · sin(2πf_LFO·t))
```

Параметры:
- N = 4-12 (количество стадий)
- fc_center = 200-2000 Hz
- depth = 0.5-1.0
- f_LFO = 0.1-1 Hz
- feedback = 0-0.7

## 💻 Реализация

### Биквадратный фильтр (Direct Form I)
```cpp
class BiquadFilter {
private:
    // Коэффициенты
    float b0, b1, b2;  // feedforward
    float a1, a2;      // feedback (a0 нормализован к 1)
    
    // Состояние (задержки)
    float x1, x2;  // входные
    float y1, y2;  // выходные
    
public:
    void SetCoefficients(float b0_, float b1_, float b2_,
                        float a0_, float a1_, float a2_) {
        // Нормализуем к a0
        b0 = b0_ / a0_;
        b1 = b1_ / a0_;
        b2 = b2_ / a0_;
        a1 = a1_ / a0_;
        a2 = a2_ / a0_;
    }
    
    float Process(float input) {
        // Вычисляем выход
        float output = b0*input + b1*x1 + b2*x2 
                               - a1*y1 - a2*y2;
        
        // Обновляем состояние
        x2 = x1;
        x1 = input;
        y2 = y1;
        y1 = output;
        
        return output;
    }
    
    void Reset() {
        x1 = x2 = y1 = y2 = 0.0f;
    }
};
```

### Lowpass фильтр
```cpp
void SetLowpass(float fc, float Q, float fs) {
    float w0 = 2.0f * M_PI * fc / fs;
    float cos_w0 = cosf(w0);
    float sin_w0 = sinf(w0);
    float alpha = sin_w0 / (2.0f * Q);
    
    float b0 = (1.0f - cos_w0) / 2.0f;
    float b1 = 1.0f - cos_w0;
    float b2 = (1.0f - cos_w0) / 2.0f;
    float a0 = 1.0f + alpha;
    float a1 = -2.0f * cos_w0;
    float a2 = 1.0f - alpha;
    
    SetCoefficients(b0, b1, b2, a0, a1, a2);
}
```

### Peak EQ
```cpp
void SetPeakEQ(float fc, float Q, float dB_gain, float fs) {
    float A = powf(10.0f, dB_gain / 40.0f);
    float w0 = 2.0f * M_PI * fc / fs;
    float cos_w0 = cosf(w0);
    float sin_w0 = sinf(w0);
    float alpha = sin_w0 / (2.0f * Q);
    
    float b0 = 1.0f + alpha * A;
    float b1 = -2.0f * cos_w0;
    float b2 = 1.0f - alpha * A;
    float a0 = 1.0f + alpha / A;
    float a1 = -2.0f * cos_w0;
    float a2 = 1.0f - alpha / A;
    
    SetCoefficients(b0, b1, b2, a0, a1, a2);
}
```

### State Variable Filter
```cpp
class SVFilter {
private:
    float lp, bp;  // состояние
    float f, q;    // параметры
    
public:
    void SetParams(float fc, float Q, float fs) {
        f = 2.0f * sinf(M_PI * fc / fs);
        q = 1.0f / Q;
    }
    
    void Process(float input, float& lowpass, 
                float& bandpass, float& highpass) {
        // State variable filter algorithm
        lp = lp + f * bp;
        highpass = input - lp - q * bp;
        bp = bp + f * highpass;
        
        lowpass = lp;
        bandpass = bp;
    }
    
    void Reset() {
        lp = bp = 0.0f;
    }
};
```

### Wah-Wah эффект
```cpp
class WahWah {
private:
    BiquadFilter filter_;
    float phase_;
    float lfo_freq_;
    
public:
    WahWah() : phase_(0.0f), lfo_freq_(1.0f) {}
    
    void SetLFOFreq(float freq) { lfo_freq_ = freq; }
    
    float Process(float input, float fs) {
        // Модуляция частоты среза
        float lfo = sinf(2.0f * M_PI * phase_);
        float fc = 300.0f + 1350.0f * (1.0f + lfo) / 2.0f;
        
        // Обновляем фильтр
        filter_.SetBandpass(fc, 5.0f, fs);
        
        // Обрабатываем
        float output = filter_.Process(input);
        
        // Инкремент фазы LFO
        phase_ += lfo_freq_ / fs;
        if (phase_ >= 1.0f) phase_ -= 1.0f;
        
        return output;
    }
};
```

## 🎨 Применение в Morfey

### Тембр кисти через фильтрацию
```cpp
// В BrushEngine
void BrushEngine::ApplyBrushFilter(float* audio, int size) {
    // Параметры кисти определяют фильтр
    float brightness = brush_.GetBrightness();  // 0-1
    
    // Яркость → частота среза
    float fc = 200.0f + brightness * 4800.0f;  // 200-5000 Hz
    
    // Текстура → резонанс
    float Q = 0.7f + brush_.GetTexture() * 4.3f;  // 0.7-5.0
    
    // Применяем lowpass
    filter_.SetLowpass(fc, Q, sample_rate_);
    
    for (int i = 0; i < size; i++) {
        audio[i] = filter_.Process(audio[i]);
    }
}
```

### Динамический EQ при рисовании
```cpp
void ProcessStroke(const StrokeData& stroke) {
    // Скорость мазка → высокие частоты
    float velocity = stroke.velocity;  // 0-1
    float high_gain = -12.0f + velocity * 18.0f;  // -12 to +6 dB
    
    // Давление → низкие частоты  
    float pressure = stroke.pressure;  // 0-1
    float low_gain = -6.0f + pressure * 12.0f;  // -6 to +6 dB
    
    // Цепочка EQ
    low_shelf_.SetLowShelf(200.0f, 0.7f, low_gain, sample_rate_);
    high_shelf_.SetHighShelf(4000.0f, 0.7f, high_gain, sample_rate_);
    
    // Обработка
    float sample = GenerateBrushAudio();
    sample = low_shelf_.Process(sample);
    sample = high_shelf_.Process(sample);
}
```

## ⚠️ Важные замечания

1. **Стабильность**: Проверяй полюса внутри единичной окружности
   ```cpp
   // Простая проверка
   if (fabsf(a2) >= 1.0f) {
       a2 = 0.99f * (a2 > 0 ? 1.0f : -1.0f);
   }
   ```

2. **Денормализация**: Добавь малое число для избежания denormals
   ```cpp
   const float DENORMAL_OFFSET = 1e-25f;
   output += DENORMAL_OFFSET;
   ```

3. **Частота Найквиста**: fc < fs/2 всегда!
   ```cpp
   fc = fminf(fc, fs * 0.495f);
   ```

4. **Q factor**: Слишком большой Q → нестабильность
   ```cpp
   Q = fminf(Q, 20.0f);  // Ограничение
   ```

5. **Smooth parameter changes**: Для избежания щелчков
   ```cpp
   target_fc = new_fc;
   current_fc += (target_fc - current_fc) * 0.01f;  // Сглаживание
   ```

## 📊 Частотные характеристики

**Визуализация АЧХ**:
```cpp
void PlotFrequencyResponse(BiquadFilter& filter, float fs) {
    for (int k = 0; k < num_points; k++) {
        float freq = k * fs / (2.0f * num_points);
        float omega = 2.0f * M_PI * freq / fs;
        
        // H(e^jω) = (b0 + b1·e^-jω + b2·e^-j2ω) / 
        //           (1 + a1·e^-jω + a2·e^-j2ω)
        
        complex<float> numerator = 
            b0 + b1*exp(-1if*omega) + b2*exp(-2if*omega);
        complex<float> denominator = 
            1.0f + a1*exp(-1if*omega) + a2*exp(-2if*omega);
            
        float magnitude = abs(numerator / denominator);
        float dB = 20.0f * log10(magnitude);
        
        // Рисуем график
        DrawPoint(freq, dB);
    }
}
```

---
*Источник: DAFX Chapter 2 "Filters and Delays"*  
*Страницы: 47-82*
