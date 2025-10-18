# 🔬 Micro-Task 05a: FFTW3 Integration Test

**Status:** ✅ Completed  
**Estimated Time:** 1 hour  
**Actual Time:** 1 hour  
**Feature Flag:** None (test only)  
**Prerequisite:** None (first task)  

---

## 🎯 GOAL

Verify that FFTW3 library compiles and works correctly with a simple standalone test.  
**NO changes to main plugin code** - only add a test file.

---

## 📋 TASKS

- [x] Verify FFTW3 library exists (using vcpkg)
- [x] Create `tests/test_fft_simple.cpp`
- [x] Write simple FFT test (DC component, sine wave)
- [x] Ensure test compiles and passes
- [x] CMake finds FFTW3 correctly via vcpkg

---

## 📂 FILES TO CREATE

### `tests/test_fft_simple.cpp`
```cpp
#include <iostream>
#include <cmath>
#include <fftw3.h>

int main() {
    const int N = 128;
    
    // Allocate input/output arrays
    fftwf_complex* in = fftwf_alloc_complex(N);
    fftwf_complex* out = fftwf_alloc_complex(N);
    
    // Create FFT plan
    fftwf_plan plan = fftwf_plan_dft_1d(N, in, out, FFTW_FORWARD, FFTW_ESTIMATE);
    
    // Test 1: DC component (constant signal)
    std::cout << "Test 1: DC component\n";
    for (int i = 0; i < N; i++) {
        in[i][0] = 1.0f;  // real
        in[i][1] = 0.0f;  // imaginary
    }
    
    fftwf_execute(plan);
    
    // DC should be at bin 0
    float dc_magnitude = std::sqrt(out[0][0] * out[0][0] + out[0][1] * out[0][1]);
    std::cout << "  DC magnitude: " << dc_magnitude << " (expected: " << N << ")\n";
    
    if (dc_magnitude > N * 0.9f) {
        std::cout << "  ✅ DC test PASSED\n";
    } else {
        std::cout << "  ❌ DC test FAILED\n";
        return 1;
    }
    
    // Test 2: Sine wave (440Hz at 44100 sample rate)
    std::cout << "\nTest 2: 440Hz sine wave\n";
    const float sampleRate = 44100.0f;
    const float frequency = 440.0f;
    const int expectedBin = (int)(frequency * N / sampleRate + 0.5f);
    
    for (int i = 0; i < N; i++) {
        float t = i / sampleRate;
        in[i][0] = std::sin(2.0f * M_PI * frequency * t);
        in[i][1] = 0.0f;
    }
    
    fftwf_execute(plan);
    
    // Find peak bin
    int peakBin = 0;
    float peakMagnitude = 0.0f;
    for (int i = 0; i < N/2; i++) {
        float mag = std::sqrt(out[i][0] * out[i][0] + out[i][1] * out[i][1]);
        if (mag > peakMagnitude) {
            peakMagnitude = mag;
            peakBin = i;
        }
    }
    
    std::cout << "  Peak at bin " << peakBin << " (expected: ~" << expectedBin << ")\n";
    std::cout << "  Peak magnitude: " << peakMagnitude << "\n";
    
    if (std::abs(peakBin - expectedBin) <= 2) {
        std::cout << "  ✅ Sine wave test PASSED\n";
    } else {
        std::cout << "  ❌ Sine wave test FAILED\n";
        return 1;
    }
    
    // Cleanup
    fftwf_destroy_plan(plan);
    fftwf_free(in);
    fftwf_free(out);
    
    std::cout << "\n✅ All FFTW3 tests PASSED!\n";
    return 0;
}
```

---

## ✅ SUCCESS CRITERIA

Run the test:
```bash
cd build
.\bin\Release\test_fft_simple.exe
```

Expected output:
```
Test 1: DC component
  DC magnitude: 128 (expected: 128)
  ✅ DC test PASSED

Test 2: 440Hz sine wave
  Peak at bin 1 (expected: ~1)
  Peak magnitude: 64.123
  ✅ Sine wave test PASSED

✅ All FFTW3 tests PASSED!
```

---

## 🧪 TESTING

1. **Compile test:** Does `test_fft_simple.cpp` compile?
2. **Link test:** Does it link with FFTW3 library?
3. **Run test:** Do both tests pass?
4. **Main plugin:** Does morfey_v3 still build? (no changes made)

---

## 🔄 ROLLBACK PLAN

If this task fails:
1. Delete `tests/test_fft_simple.cpp`
2. Remove FFTW3 from CMakeLists.txt (revert changes)
3. Plugin remains v0.1 stable

**Rollback time:** < 1 minute

---

## ⚠️ KNOWN ISSUES

- **FFTW3 not found:** Check `third_party/fftw3/lib/libfftw3f-3.lib` exists
- **Link errors:** Ensure CMake finds correct library path
- **Wrong results:** Verify using single-precision `fftwf_*` functions, not double `fftw_*`

---

## 📊 NOTES

- This task is **100% safe** - no plugin code touched
- If FFTW3 doesn't work here, no point continuing to 05b
- Tests help understand FFTW3 API before using in plugin

---

## 🚀 NEXT TASK

If successful: [05b_fft_analyzer_class.md](05b_fft_analyzer_class.md)

---

**Date Started:** _________  
**Date Completed:** _________  
**Time Spent:** _____ hours
