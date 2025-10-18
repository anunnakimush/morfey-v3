# 🔬 Micro-Task 05b: FFTAnalyzer Class

**Status:** ⏳ Not Started  
**Estimated Time:** 2 hours  
**Feature Flag:** None (standalone class)  
**Prerequisite:** 05a completed (FFTW3 works)  

---

## 🎯 GOAL

Create `FFTAnalyzer` class that performs FFT analysis in a clean, testable way.  
**Still NO integration** - class exists standalone with its own tests.

---

## 📋 TASKS

- [ ] Create `include/morfey/analysis/fft_analyzer.h`
- [ ] Create `src/analysis/fft_analyzer.cpp`
- [ ] Implement FFT with Hann window
- [ ] Create `tests/test_fft_analyzer.cpp`
- [ ] Test with sine waves, white noise
- [ ] Verify magnitude scaling

---

## 📂 FILES TO CREATE

### `include/morfey/analysis/fft_analyzer.h`
```cpp
#pragma once

#include <vector>
#include <memory>

// Forward declare FFTW types to avoid header pollution
typedef struct fftwf_plan_s* fftwf_plan;

namespace morfey {
namespace analysis {

/**
 * @brief Real-time FFT analyzer for audio signals
 * 
 * Uses FFTW3 library for efficient FFT computation.
 * Applies Hann window and provides magnitude spectrum.
 */
class FFTAnalyzer {
public:
    /**
     * @param fftSize FFT size (must be power of 2, default 2048)
     */
    explicit FFTAnalyzer(int fftSize = 2048);
    ~FFTAnalyzer();
    
    // Non-copyable
    FFTAnalyzer(const FFTAnalyzer&) = delete;
    FFTAnalyzer& operator=(const FFTAnalyzer&) = delete;
    
    /**
     * @brief Process audio samples and compute FFT
     * @param input Input audio buffer (mono)
     * @param numSamples Number of samples (must equal fftSize)
     */
    void process(const float* input, int numSamples);
    
    /**
     * @brief Get magnitude spectrum (half spectrum, DC to Nyquist)
     * @return Pointer to magnitude array [fftSize/2 + 1]
     */
    const float* getMagnitudes() const { return magnitudes_.data(); }
    
    /**
     * @brief Get number of magnitude bins
     * @return fftSize/2 + 1
     */
    int getNumBins() const { return static_cast<int>(magnitudes_.size()); }
    
    /**
     * @brief Get FFT size
     */
    int getFFTSize() const { return fftSize_; }
    
private:
    void generateHannWindow();
    
    int fftSize_;
    std::vector<float> window_;        // Hann window
    std::vector<float> magnitudes_;    // Output magnitude spectrum
    
    // FFTW resources
    float* fftInput_;                  // Time-domain input
    fftwf_plan plan_;                  // FFT plan
    void* fftOutput_;                  // Frequency-domain output (fftwf_complex*)
};

} // namespace analysis
} // namespace morfey
```

### `src/analysis/fft_analyzer.cpp`
```cpp
#include "morfey/analysis/fft_analyzer.h"
#include <fftw3.h>
#include <cmath>
#include <cstring>
#include <stdexcept>

namespace morfey {
namespace analysis {

FFTAnalyzer::FFTAnalyzer(int fftSize)
    : fftSize_(fftSize)
    , window_(fftSize)
    , magnitudes_(fftSize / 2 + 1, 0.0f)
    , fftInput_(nullptr)
    , plan_(nullptr)
    , fftOutput_(nullptr)
{
    if (fftSize <= 0 || (fftSize & (fftSize - 1)) != 0) {
        throw std::invalid_argument("FFT size must be a power of 2");
    }
    
    // Allocate FFTW arrays
    fftInput_ = fftwf_alloc_real(fftSize_);
    fftOutput_ = fftwf_alloc_complex(fftSize_);
    
    // Create FFT plan (Real to Complex)
    plan_ = fftwf_plan_dft_r2c_1d(
        fftSize_,
        fftInput_,
        reinterpret_cast<fftwf_complex*>(fftOutput_),
        FFTW_ESTIMATE  // Fast planning, good enough for real-time
    );
    
    generateHannWindow();
}

FFTAnalyzer::~FFTAnalyzer() {
    if (plan_) {
        fftwf_destroy_plan(plan_);
    }
    if (fftInput_) {
        fftwf_free(fftInput_);
    }
    if (fftOutput_) {
        fftwf_free(fftOutput_);
    }
}

void FFTAnalyzer::generateHannWindow() {
    for (int i = 0; i < fftSize_; i++) {
        window_[i] = 0.5f * (1.0f - std::cos(2.0f * M_PI * i / (fftSize_ - 1)));
    }
}

void FFTAnalyzer::process(const float* input, int numSamples) {
    if (numSamples != fftSize_) {
        // For now, require exact size match
        // TODO: Could implement buffering later
        return;
    }
    
    // Apply Hann window
    for (int i = 0; i < fftSize_; i++) {
        fftInput_[i] = input[i] * window_[i];
    }
    
    // Execute FFT
    fftwf_execute(plan_);
    
    // Compute magnitudes
    fftwf_complex* out = reinterpret_cast<fftwf_complex*>(fftOutput_);
    for (int i = 0; i < static_cast<int>(magnitudes_.size()); i++) {
        float real = out[i][0];
        float imag = out[i][1];
        magnitudes_[i] = std::sqrt(real * real + imag * imag);
    }
}

} // namespace analysis
} // namespace morfey
```

### `tests/test_fft_analyzer.cpp`
```cpp
#include "morfey/analysis/fft_analyzer.h"
#include <iostream>
#include <cmath>
#include <vector>

bool testInitialization() {
    std::cout << "Test: Initialization\n";
    
    morfey::analysis::FFTAnalyzer fft(2048);
    
    if (fft.getFFTSize() != 2048) {
        std::cout << "  ❌ FAILED: Wrong FFT size\n";
        return false;
    }
    
    if (fft.getNumBins() != 1025) {  // 2048/2 + 1
        std::cout << "  ❌ FAILED: Wrong number of bins\n";
        return false;
    }
    
    std::cout << "  ✅ PASSED\n";
    return true;
}

bool testDC() {
    std::cout << "Test: DC Component\n";
    
    morfey::analysis::FFTAnalyzer fft(2048);
    
    // DC signal (constant 1.0)
    std::vector<float> signal(2048, 1.0f);
    fft.process(signal.data(), 2048);
    
    const float* mags = fft.getMagnitudes();
    
    // DC should be dominant at bin 0
    if (mags[0] < mags[1] * 10.0f) {
        std::cout << "  ❌ FAILED: DC not dominant (bin0=" << mags[0] << " bin1=" << mags[1] << ")\n";
        return false;
    }
    
    std::cout << "  DC magnitude: " << mags[0] << "\n";
    std::cout << "  ✅ PASSED\n";
    return true;
}

bool testSineWave() {
    std::cout << "Test: 440Hz Sine Wave\n";
    
    morfey::analysis::FFTAnalyzer fft(2048);
    
    const float sampleRate = 44100.0f;
    const float frequency = 440.0f;
    const int expectedBin = static_cast<int>(frequency * 2048 / sampleRate + 0.5f);
    
    std::vector<float> signal(2048);
    for (int i = 0; i < 2048; i++) {
        float t = i / sampleRate;
        signal[i] = std::sin(2.0f * M_PI * frequency * t);
    }
    
    fft.process(signal.data(), 2048);
    
    const float* mags = fft.getMagnitudes();
    
    // Find peak bin
    int peakBin = 0;
    float peakMag = 0.0f;
    for (int i = 0; i < fft.getNumBins(); i++) {
        if (mags[i] > peakMag) {
            peakMag = mags[i];
            peakBin = i;
        }
    }
    
    std::cout << "  Peak at bin " << peakBin << " (expected: ~" << expectedBin << ")\n";
    std::cout << "  Peak magnitude: " << peakMag << "\n";
    
    if (std::abs(peakBin - expectedBin) > 2) {
        std::cout << "  ❌ FAILED: Peak too far from expected bin\n";
        return false;
    }
    
    std::cout << "  ✅ PASSED\n";
    return true;
}

int main() {
    std::cout << "=== FFTAnalyzer Tests ===\n\n";
    
    int passed = 0;
    int total = 0;
    
    if (testInitialization()) passed++;
    total++;
    
    if (testDC()) passed++;
    total++;
    
    if (testSineWave()) passed++;
    total++;
    
    std::cout << "\n=== Results: " << passed << "/" << total << " tests passed ===\n";
    
    return (passed == total) ? 0 : 1;
}
```

---

## ✅ SUCCESS CRITERIA

```bash
cd build
.\bin\Release\test_fft_analyzer.exe
```

Expected output:
```
=== FFTAnalyzer Tests ===

Test: Initialization
  ✅ PASSED

Test: DC Component
  DC magnitude: 1024
  ✅ PASSED

Test: 440Hz Sine Wave
  Peak at bin 20 (expected: ~20)
  Peak magnitude: 512.4
  ✅ PASSED

=== Results: 3/3 tests passed ===
```

---

## 🧪 TESTING

1. **Class compiles:** No compilation errors
2. **All tests pass:** 3/3 tests green
3. **Main plugin builds:** morfey_v3 still works (no integration yet)
4. **No memory leaks:** FFTW resources cleaned up

---

## 🔄 ROLLBACK PLAN

If this fails:
1. Delete `include/morfey/analysis/fft_analyzer.h`
2. Delete `src/analysis/fft_analyzer.cpp`
3. Delete `tests/test_fft_analyzer.cpp`
4. Plugin remains v0.1

**Rollback time:** < 1 minute

---

## 📊 NOTES

- Class is fully standalone - can be used in any project
- FFTW plan creation is done once in constructor (efficient)
- Hann window reduces spectral leakage
- Magnitude scaling may need adjustment in 05e

---

## 🚀 NEXT TASK

If successful: [05c_audio_integration.md](05c_audio_integration.md)

---

**Date Started:** _________  
**Date Completed:** _________  
**Time Spent:** _____ hours
