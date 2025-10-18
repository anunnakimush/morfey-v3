# 🔬 Micro-Task 05c: Audio Thread Integration

**Status:** ⏳ Not Started  
**Estimated Time:** 2 hours  
**Feature Flag:** `MORFEY_ENABLE_FFT=ON` ⚠️ REQUIRED  
**Prerequisite:** 05a, 05b completed  

---

## 🎯 GOAL

Integrate FFTAnalyzer into audio processing thread.  
**FIRST modification to main plugin code** - but safely behind feature flag.

---

## 📋 TASKS

- [ ] Add `#ifdef MORFEY_ENABLE_FFT` guards in processor.h
- [ ] Include FFTAnalyzer header (behind flag)
- [ ] Create FFTAnalyzer instance in processor
- [ ] Call `process()` after DSP chain
- [ ] Log magnitude values to verify data flow
- [ ] NO GUI yet - just verify FFT runs in audio thread

---

## 📂 FILES TO MODIFY

### `src/vst3/processor.h`
```cpp
// Add at top
#ifdef MORFEY_ENABLE_FFT
    #include "morfey/analysis/fft_analyzer.h"
#endif

// In class private:
#ifdef MORFEY_ENABLE_FFT
    std::unique_ptr<morfey::analysis::FFTAnalyzer> fftAnalyzer_;
#endif
```

### `src/vst3/processor.cpp`
```cpp
// In initialize()
#ifdef MORFEY_ENABLE_FFT
    fftAnalyzer_ = std::make_unique<morfey::analysis::FFTAnalyzer>(2048);
    MORFEY_LOG_INFO("FFTAnalyzer initialized (2048 samples)");
#endif

// In process() - AFTER audioEngine_->process()
#ifdef MORFEY_ENABLE_FFT
    if (fftAnalyzer_ && outputBuffer[0]) {
        // Feed FFT with LEFT channel output
        fftAnalyzer_->process(outputBuffer[0], numSamples);
        
        // TODO: Remove this debug log later (05e will use ImGui)
        const float* mags = fftAnalyzer_->getMagnitudes();
        static int logCounter = 0;
        if (++logCounter % 100 == 0) {  // Log every 100 calls
            MORFEY_LOG_DEBUG("FFT: bin[0]={:.2f} bin[20]={:.2f}", 
                           mags[0], mags[20]);
        }
    }
#endif
```

### `src/vst3/CMakeLists.txt`
```cmake
# Add after other sources
if(MORFEY_ENABLE_FFT)
    target_sources(morfey_v3 PRIVATE
        ${CMAKE_SOURCE_DIR}/src/analysis/fft_analyzer.cpp
    )
    target_link_libraries(morfey_v3 PRIVATE ${FFTW3_LIBRARY})
    target_include_directories(morfey_v3 PRIVATE ${FFTW3_INCLUDE_DIR})
    target_compile_definitions(morfey_v3 PRIVATE MORFEY_ENABLE_FFT)
    message(STATUS "morfey_v3: FFT support ENABLED")
endif()
```

---

## ✅ SUCCESS CRITERIA

1. **Build with FFT OFF:**
   ```bash
   cmake --preset=stable
   cmake --build --preset=stable
   ```
   ✅ Should build without errors (FFT code not compiled)

2. **Build with FFT ON:**
   ```bash
   cmake --preset=dev-fft
   cmake --build --preset=dev-fft
   ```
   ✅ Should build and link with FFTW3

3. **Run in DAW:**
   - Play audio
   - Check logs for "FFT: bin[0]=... bin[20]=..."
   - Values should change with audio content

---

## 🧪 TESTING

- [ ] `cmake --preset=stable` builds (no FFT)
- [ ] `cmake --preset=dev-fft` builds (with FFT)
- [ ] Plugin loads in DAW
- [ ] Audio still works correctly
- [ ] Logs show FFT values changing
- [ ] No audio glitches or dropouts

---

## 🔄 ROLLBACK PLAN

1. Set `MORFEY_ENABLE_FFT=OFF` in CMake
2. Rebuild: all FFT code disappears
3. Or: revert changes to processor.h/cpp

**Rollback time:** < 2 minutes

---

## ⚠️ KNOWN ISSUES

- **Buffer size mismatch:** If DAW sends 512 samples but FFT expects 2048, need buffering (TODO: 05d)
- **Thread safety:** FFT runs in audio thread, GUI reads from RT thread (TODO: 05d)
- **Performance:** First run, check if FFT causes xruns

---

## 📊 NOTES

- This is the FIRST time we touch main plugin code for v0.2
- Feature flag ensures v0.1 stays untouched
- Logging is temporary - will be replaced by ImGui in 05e

---

## 🚀 NEXT TASK

If successful: [05d_thread_safe_data.md](05d_thread_safe_data.md)

---

**Date Started:** _________  
**Date Completed:** _________  
**Time Spent:** _____ hours
