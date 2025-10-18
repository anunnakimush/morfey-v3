# 📋 Stage 5: FFT Visualization - Overview

**Version:** 0.2  
**Feature Flag:** `MORFEY_ENABLE_FFT`  
**Status:** ⏳ Not Started  
**Estimated Time:** 14 hours  

---

## 🎯 GOAL

Add real-time FFT audio analysis and visualize frequency spectrum as "stars" on the 3D sphere.

---

## 🧩 MICRO-TASKS BREAKDOWN

This stage is split into **8 atomic micro-tasks**, each taking 1-2 hours and independently testable:

| # | Micro-Task | Time | Status | Feature Flag |
|---|------------|------|--------|--------------|
| 05a | FFTW3 Integration Test | 1h | ✅ | None (test only) |
| 05b | FFTAnalyzer Class | 2h | ⏳ | None (standalone) |
| 05c | Audio Thread Integration | 2h | ⏳ | `MORFEY_ENABLE_FFT` |
| 05d | Thread-Safe Data Transfer | 2h | ⏳ | `MORFEY_ENABLE_FFT` |
| 05e | ImGui Debug Visualization | 1h | ⏳ | `MORFEY_ENABLE_FFT` |
| 05f | Simple Point Rendering | 2h | ⏳ | `MORFEY_ENABLE_FFT` |
| 05g | Star Shaders | 2h | ⏳ | `MORFEY_ENABLE_FFT` |
| 05h | Performance Optimization | 2h | ⏳ | `MORFEY_ENABLE_FFT` |

---

## 🎯 WHY MICRO-TASKS?

**Before (problematic):**
- One big task "Add FFT Visualization"
- Changes in 5+ files simultaneously
- Hard to debug when broken
- Impossible to rollback cleanly

**Now (safe):**
- Each task is 1-2 hours max
- Can test after each step
- Easy rollback (delete test file or disable feature flag)
- v0.1 stays untouched until ready

---

## 🚦 WORKFLOW

```
┌─────────────────────────────────────────────────────────────┐
│ v0.1 STABLE (MORFEY_ENABLE_FFT=OFF)                        │
│ ✅ Always working, always buildable                         │
└─────────────────────────────────────────────────────────────┘
                            │
                            ↓
        ┌───────────────────────────────────┐
        │ 05a: Test FFTW3 works?            │ ← Standalone test
        └───────────────────┬───────────────┘
                            ↓
        ┌───────────────────────────────────┐
        │ 05b: FFTAnalyzer class works?     │ ← Standalone class
        └───────────────────┬───────────────┘
                            ↓
        ┌───────────────────────────────────┐
        │ 05c: Gets audio data?             │ ← #ifdef protected
        └───────────────────┬───────────────┘
                            ↓
        ┌───────────────────────────────────┐
        │ 05d: Thread-safe transfer?        │ ← Lock-free
        └───────────────────┬───────────────┘
                            ↓
        ┌───────────────────────────────────┐
        │ 05e: Data visible in ImGui?       │ ← Debug output
        └───────────────────┬───────────────┘
                            ↓
        ┌───────────────────────────────────┐
        │ 05f: Points render?               │ ← Simple rendering
        └───────────────────┬───────────────┘
                            ↓
        ┌───────────────────────────────────┐
        │ 05g: Beautiful shaders?           │ ← Polish
        └───────────────────┬───────────────┘
                            ↓
        ┌───────────────────────────────────┐
        │ 05h: Performance OK?              │ ← Optimize
        └───────────────────┬───────────────┘
                            ↓
┌─────────────────────────────────────────────────────────────┐
│ v0.2 COMPLETE (MORFEY_ENABLE_FFT=ON)                       │
│ ✅ FFT visualization works                                  │
└─────────────────────────────────────────────────────────────┘
```

---

## 📦 DELIVERABLES

- ✅ FFTW3 integrated and tested
- ✅ FFTAnalyzer class with unit tests
- ✅ Audio thread → FFT pipeline
- ✅ Lock-free data transfer to GUI
- ✅ Real-time frequency visualization
- ✅ Beautiful star rendering with shaders
- ✅ CPU usage < 5%
- ✅ 60 FPS stable

---

## 🛡️ SAFETY GUARANTEES

1. **v0.1 stays stable** - Feature flag OFF by default
2. **Easy rollback** - Each step can be reverted
3. **Incremental testing** - Test after each micro-task
4. **No breaking changes** - All code behind `#ifdef MORFEY_ENABLE_FFT`

---

## 📚 FILES STRUCTURE

```
todo/05_fft_visualization/
  00_overview.md         ← You are here
  05a_fftw3_integration.md
  05b_fft_analyzer_class.md
  05c_audio_integration.md
  05d_thread_safe_data.md
  05e_imgui_debug.md
  05f_point_rendering.md
  05g_star_shaders.md
  05h_optimization.md
```

---

## 🚀 NEXT STEP

Start with: [05a_fftw3_integration.md](05a_fftw3_integration.md)

**Command to use:**
```bash
# Stable build (v0.1, no FFT)
cmake --preset=stable
cmake --build --preset=stable

# Development build (FFT enabled)
cmake --preset=dev-fft
cmake --build --preset=dev-fft
```

---

**Date Started:** _________  
**Date Completed:** _________
