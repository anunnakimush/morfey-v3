# Математические формулы DSP

## 🔬 Преобразования

### Дискретное преобразование Фурье (DFT)
```
Прямое:  X[k] = Σ(n=0 to N-1) x[n] · e^(-j2πkn/N)

Обратное: x[n] = (1/N) · Σ(k=0 to N-1) X[k] · e^(j2πkn/N)
```

### Z-преобразование
```
X(z) = Σ(n=-∞ to +∞) x[n] · z^(-n)

Частотная характеристика: H(e^jω) = H(z)|_{z=e^jω}
```

## 🎛️ Биквадратные фильтры

### Общая форма
```
H(z) = (b₀ + b₁z⁻¹ + b₂z⁻²) / (1 + a₁z⁻¹ + a₂z⁻²)

Разностное уравнение:
y[n] = b₀x[n] + b₁x[n-1] + b₂x[n-2] - a₁y[n-1] - a₂y[n-2]
```

### Вспомогательные переменные
```
ω₀ = 2π · fc / fs
cos_ω₀ = cos(ω₀)
sin_ω₀ = sin(ω₀)
α = sin_ω₀ / (2Q)
A = 10^(dB_gain / 40)
```

## 📊 Lowpass Filter
```
b₀ = (1 - cos_ω₀) / 2
b₁ = 1 - cos_ω₀
b₂ = (1 - cos_ω₀) / 2
a₀ = 1 + α
a₁ = -2 · cos_ω₀
a₂ = 1 - α

Normalize: bᵢ /= a₀, aᵢ /= a₀
```

## 📊 Highpass Filter
```
b₀ = (1 + cos_ω₀) / 2
b₁ = -(1 + cos_ω₀)
b₂ = (1 + cos_ω₀) / 2
a₀ = 1 + α
a₁ = -2 · cos_ω₀
a₂ = 1 - α
```

## 📊 Bandpass Filter
```
b₀ = α
b₁ = 0
b₂ = -α
a₀ = 1 + α
a₁ = -2 · cos_ω₀
a₂ = 1 - α
```

## 📊 Notch Filter
```
b₀ = 1
b₁ = -2 · cos_ω₀
b₂ = 1
a₀ = 1 + α
a₁ = -2 · cos_ω₀
a₂ = 1 - α
```

## 📊 Allpass Filter
```
b₀ = 1 - α
b₁ = -2 · cos_ω₀
b₂ = 1 + α
a₀ = 1 + α
a₁ = -2 · cos_ω₀
a₂ = 1 - α
```

## 🎚️ Эквалайзеры

### Low Shelf (Boost)
```
α = sin_ω₀/2 · sqrt((A + 1/A)(1/S - 1) + 2)

b₀ = A((A+1) - (A-1)cos_ω₀ + 2√A·α)
b₁ = 2A((A-1) - (A+1)cos_ω₀)
b₂ = A((A+1) - (A-1)cos_ω₀ - 2√A·α)
a₀ = (A+1) + (A-1)cos_ω₀ + 2√A·α
a₁ = -2((A-1) + (A+1)cos_ω₀)
a₂ = (A+1) + (A-1)cos_ω₀ - 2√A·α
```

### High Shelf (Boost)
```
b₀ = A((A+1) + (A-1)cos_ω₀ + 2√A·α)
b₁ = -2A((A-1) + (A+1)cos_ω₀)
b₂ = A((A+1) + (A-1)cos_ω₀ - 2√A·α)
a₀ = (A+1) - (A-1)cos_ω₀ + 2√A·α
a₁ = 2((A-1) - (A+1)cos_ω₀)
a₂ = (A+1) - (A-1)cos_ω₀ - 2√A·α
```

### Peaking EQ
```
b₀ = 1 + α·A
b₁ = -2·cos_ω₀
b₂ = 1 - α·A
a₀ = 1 + α/A
a₁ = -2·cos_ω₀
a₂ = 1 - α/A
```

## 🪟 Оконные функции

### Rectangular
```
w[n] = 1
```

### Hann
```
w[n] = 0.5(1 - cos(2πn/(N-1)))
```

### Hamming
```
w[n] = 0.54 - 0.46cos(2πn/(N-1))
```

### Blackman
```
w[n] = 0.42 - 0.5cos(2πn/(N-1)) + 0.08cos(4πn/(N-1))
```

### Kaiser
```
w[n] = I₀(β√(1-(2n/(N-1)-1)²)) / I₀(β)
```
где I₀ = модифицированная функция Бесселя 0-го порядка

## ⏱️ Phase Vocoder

### STFT
```
X[m,k] = Σ(n=0 to N-1) x[n+mH] · w[n] · e^(-j2πkn/N)
```

### Мгновенная частота
```
Δφ[k] = princarg(φ[m][k] - φ[m-1][k])

ω_inst[k] = 2πk/N + (Δφ[k] - 2πkH/N) / H

f_inst[k] = ω_inst[k] · fs / (2π)
```

### Phase unwrapping (princarg)
```
princarg(φ) = φ - 2π·round(φ/(2π))
```

### Фаза синтеза
```
φ_synth[m][k] = φ_synth[m-1][k] + ω_inst[k] · H_synth
```

## 🎵 Музыкальные преобразования

### MIDI → Частота
```
f = 440 · 2^((midi - 69)/12)
```

### Частота → MIDI
```
midi = 69 + 12 · log₂(f/440)
```

### Semitones → Ratio
```
ratio = 2^(semitones/12)
```

### Cents → Ratio
```
ratio = 2^(cents/1200)
```

## 🔊 Децибелы

### Amplitude → dB
```
dB = 20 · log₁₀(amplitude)
```

### dB → Amplitude
```
amplitude = 10^(dB/20)
```

### Power → dB
```
dB = 10 · log₁₀(power)
```

## 📈 Динамическая обработка

### Компрессия
```
Если x_dB > threshold:
    gain_dB = threshold + (x_dB - threshold) / ratio
Иначе:
    gain_dB = x_dB

gain_linear = 10^((gain_dB - x_dB) / 20)
y = x · gain_linear
```

### Limiter (бесконечное сжатие)
```
Если |x| > threshold:
    y = threshold · sign(x)
Иначе:
    y = x
```

## 🌊 Delay effects

### Vibrato
```
d(t) = d₀ + w · sin(2πf_LFO·t)
y[n] = x[n - d(t)]
```

### Flanger
```
d(t) = 2ms + 2ms · sin(2πf_LFO·t)
y[n] = x[n] + g · x[n - d(t)]
```

### Comb Filter (FIR)
```
y[n] = x[n] + g · x[n - D]

Частоты пиков: f_k = k · fs/D
```

### Comb Filter (IIR)
```
y[n] = x[n] + g · y[n - D]

Для стабильности: |g| < 1
```

## 🎚️ Distortion

### Soft Clipping (tanh)
```
y = tanh(k · x)

где k = gain/drive
```

### Hard Clipping
```
y = {
    threshold,   если x > threshold
    x,           если -threshold ≤ x ≤ threshold
    -threshold,  если x < -threshold
}
```

### Cubic distortion
```
y = x - (x³/3)
```

### Арктангенс
```
y = (2/π) · atan(k · x)
```

## 🔈 RMS и Peak detection

### RMS (Root Mean Square)
```
RMS = √(1/N · Σ(n=0 to N-1) x²[n])
```

### Peak hold
```
peak[n] = max(|x[n]|, peak[n-1] · decay)
```

### Envelope follower
```
env[n] = {
    attack · env[n-1] + (1-attack) · |x[n]|,   если |x[n]| > env[n-1]
    release · env[n-1],                         иначе
}
```

## 🎛️ Panning

### Constant Power Pan (Law)
```
L = cos(θ) · input
R = sin(θ) · input

где θ = π/4 · (pan + 1)
pan ∈ [-1, 1]: -1=left, 0=center, 1=right
```

### Linear Pan
```
L = (1 - pan) · input
R = pan · input

где pan ∈ [0, 1]
```

## 🌀 LFO (Low Frequency Oscillator)

### Синус
```
lfo[n] = A · sin(2π · f_LFO · n / fs + φ₀)
```

### Треугольник
```
lfo[n] = 2A/π · asin(sin(2π · f_LFO · n / fs))
```

### Пила
```
phase += f_LFO / fs
if phase >= 1: phase -= 1
lfo = 2 · phase - 1  // -1 to 1
```

## 📐 Интерполяция

### Линейная
```
y = (1-t) · y₀ + t · y₁

где t ∈ [0, 1]
```

### Кубическая (Hermite)
```
y = y₁ + 0.5t(y₂ - y₀ + t(2y₀ - 5y₁ + 4y₂ - y₃ + t(3(y₁ - y₂) + y₃ - y₀)))
```

### Allpass (для fractional delay)
```
H(z) = (a + z⁻¹) / (1 + a·z⁻¹)

где a = (1-d)/(1+d), d = дробная задержка
```

## 🎯 Частотное разрешение

### DFT/FFT
```
Δf = fs / N

f[k] = k · fs / N
```

### Период анализа
```
T = N / fs
```

### Nyquist частота
```
f_nyquist = fs / 2
```

## ⚡ Сглаживание параметров

### One-pole lowpass
```
y[n] = y[n-1] + α(x[n] - y[n-1])

где α = 1 - e^(-2πfc/fs)
```

### Exponential moving average
```
y[n] = α · x[n] + (1-α) · y[n-1]
```

## 🔬 Утилиты

### Клэмпинг (ограничение)
```
clamp(x, min, max) = {
    min,  если x < min
    x,    если min ≤ x ≤ max
    max,  если x > max
}
```

### Линейное отображение
```
map(x, in_min, in_max, out_min, out_max) = 
    out_min + (x - in_min) · (out_max - out_min) / (in_max - in_min)
```

### Denormal protection
```
x += 1e-25f  // Добавляем микроскопическое смещение
```

---
*Источник: DAFX - Сборник всех глав*  
*Формулы готовы к прямой реализации в коде*
