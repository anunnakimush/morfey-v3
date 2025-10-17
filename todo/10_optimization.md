# ЭТАП 10: Оптимизация и профилирование

**Статус:** ⏳ Ожидает  
**Приоритет:** 🟡 Средний  
**Оценка времени:** 3-4 дня  
**Зависимости:** ЭТАПЫ 2-9 завершены

---

## 🎯 ЦЕЛЬ

Оптимизировать производительность плагина: снизить CPU usage, устранить bottlenecks, убрать memory allocations из realtime path.

## 📋 ЗАДАЧИ

### 10.1 Tracy Profiler интеграция
- [ ] Добавить Tracy в CMake
- [ ] Включить Tracy client в проект
- [ ] Макросы `PROFILE_SCOPE(name)` в критических функциях:
  - `AudioEngine::process()`
  - `ModuleGraph::process()`
  - Каждый DSP модуль `process()`
  - `FFTAnalyzer::process()`
  - GUI render функции

### 10.2 Измерение производительности
- [ ] Запустить Tracy Profiler
- [ ] Записать session с воспроизведением музыки
- [ ] Анализ:
  - CPU usage audio thread (target < 50% одного ядра)
  - GUI framerate (target 60 FPS)
  - Memory allocations в audio thread (должны быть 0)
  - Самые медленные функции (hotspots)

### 10.3 SIMD оптимизации DSP
- [ ] **DistortionModule:** Обработка 4 samples за раз (SSE)
  ```cpp
  __m128 processTape_SIMD(__m128 x, float drive) {
      __m128 d = _mm_set1_ps(drive);
      x = _mm_mul_ps(x, d);
      // Fast tanh approximation
      return x;
  }
  ```
- [ ] **Filters:** Векторизация coefficient application
- [ ] Проверить автовекторизацию компилятора (`/arch:AVX`)
- [ ] Тесты: сравнить скорость scalar vs SIMD

### 10.4 GPU оптимизации
- [ ] **Instanced rendering:** Убедиться что используется для звезд
- [ ] **Reduce draw calls:** Batching похожих объектов
- [ ] **VAO/VBO persistent mapping:** Избегать повторных uploads
- [ ] **Frustum culling:** Не рендерить невидимые объекты
- [ ] Измерить GPU usage (не должен быть bottleneck)

### 10.5 Lock-free структуры
- [ ] Создать `LockFreeQueue<T>` для GUI↔Audio communication
- [ ] Triple buffering для FFT magnitude данных:
  ```cpp
  std::atomic<int> readIndex{0};
  std::atomic<int> writeIndex{1};
  float buffers[3][1024];
  ```
- [ ] Atomic operations для параметров (вместо mutex)
- [ ] Тесты: проверить thread safety

### 10.6 Memory allocations
- [ ] Профилирование allocations в audio thread
- [ ] Pre-allocate все буферы в `prepare()`
- [ ] Избегать `new`/`delete` в `process()`
- [ ] Использовать object pools для временных буферов
- [ ] Проверить: нет allocations в audio path

### 10.7 Latency optimization
- [ ] Измерить plugin latency (через плагин-анализатор)
- [ ] Минимизировать buffering
- [ ] Report latency в VST3:
  ```cpp
  int32 getLatencySamples() override {
      return audioEngine.getLatency();
  }
  ```
- [ ] Target: < 10ms @ 44.1kHz

### 10.8 GUI optimization
- [ ] Не обновлять visuals каждый frame если данные не изменились
- [ ] Level-of-detail для звезд (меньше звезд при zoom out)
- [ ] Сглаживание movement (не резкие скачки)
- [ ] Проверить overdraw (transparency)

## 🧪 ТЕСТЫ

### Performance tests
- [ ] Воспроизведение музыки 30 минут → CPU stable
- [ ] 20 одновременных strokes → нет lag
- [ ] Rapid parameter changes → нет glitches
- [ ] Измерить latency через DAW compensation
- [ ] Memory usage не растет (нет leaks)

### Stress tests
- [ ] Экстремальные sample rates (22kHz, 192kHz)
- [ ] Большие buffer sizes (2048, 4096)
- [ ] Открыть 10 instances плагина → суммарный CPU приемлемый

## 🎯 КРИТЕРИИ ЗАВЕРШЕНИЯ

- [ ] **CPU usage audio thread < 50% (@ 44.1kHz, 512 samples)**
- [ ] **GUI framerate 60 FPS**
- [ ] **Latency < 10ms**
- [ ] **Нет memory allocations в audio thread**
- [ ] **Memory leaks отсутствуют**
- [ ] **Tracy profile показывает оптимизированный код**

**Следующий этап:** [11_finalization.md](11_finalization.md)

---

**Дата начала:** _________  
**Дата завершения:** _________
