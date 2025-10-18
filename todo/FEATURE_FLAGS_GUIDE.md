# 🚀 Feature Flags + Micro-Tasks System

**Created:** October 18, 2025  
**Purpose:** Safe, incremental development without breaking v0.1

---

## 🎯 WHY THIS SYSTEM?

### Before (Problems):
- ❌ Each new feature broke existing code
- ❌ Hours spent fixing and rolling back
- ❌ Unclear what caused the breakage
- ❌ v0.1 became unstable

### Now (Solutions):
- ✅ v0.1 always stable (feature flags OFF)
- ✅ New features isolated behind flags
- ✅ Micro-tasks = small, testable steps
- ✅ Easy rollback per task
- ✅ Clear progress tracking

---

## 🛡️ FEATURE FLAGS

Located in `CMakeLists.txt`:

```cmake
option(MORFEY_ENABLE_FFT "Enable FFT visualization" OFF)
option(MORFEY_ENABLE_STROKE_SYSTEM "Enable stroke/brush system" OFF)
option(MORFEY_ENABLE_PRESET_SYSTEM "Enable preset save/load" OFF)
```

### How to Use:

**Stable build (v0.1):**
```bash
cmake --preset=stable
cmake --build --preset=stable
```
All features OFF, guaranteed stable.

**Development build (v0.2 with FFT):**
```bash
cmake --preset=dev-fft
cmake --build --preset=dev-fft
```
FFT enabled for testing.

**All features enabled:**
```bash
cmake --preset=dev-all
cmake --build --preset=dev-all
```

---

## 🧩 MICRO-TASKS

Big stages broken into 1-2 hour tasks.

### Example: Stage 5 (FFT Visualization)

**Old approach:**
- One big task: "Add FFT visualization"
- 15 subtasks mixed together
- 3-4 days of work
- If breaks → lose all progress

**New approach:**
```
05a: FFTW3 Integration Test (1h)    ← Standalone test only
05b: FFTAnalyzer Class (2h)         ← Standalone class
05c: Audio Integration (2h)         ← First plugin change
05d: Thread-Safe Data (2h)          ← Lock-free transfer
05e: ImGui Debug (1h)               ← Debug visualization
05f: Point Rendering (2h)           ← Simple rendering
05g: Star Shaders (2h)              ← Beautiful shaders
05h: Optimization (2h)              ← Performance tuning
```

Each task:
- ✅ Independent and testable
- ✅ Can be rolled back individually
- ✅ Clear success criteria
- ✅ Estimated time

---

## 📂 FILE STRUCTURE

```
todo/
  00_INDEX.md                      ← Updated with new system
  PROGRESS.md                      ← Track progress here
  05_fft_visualization/
    00_overview.md                 ← Start here for Stage 5
    05a_fftw3_integration.md       ← Micro-task 1
    05b_fft_analyzer_class.md      ← Micro-task 2
    05c_audio_integration.md       ← Micro-task 3
    ...
```

---

## 🔄 WORKFLOW

### Starting a New Micro-Task:

1. **Read the micro-task file** (e.g., `05a_fftw3_integration.md`)
2. **Check prerequisites** - previous tasks completed?
3. **Follow instructions** - create files, modify code
4. **Test immediately** - does it work?
5. **Update PROGRESS.md** - mark task complete
6. **Commit** (optional but recommended)
7. **Move to next task**

### If Something Breaks:

1. **Check rollback section** in micro-task file
2. **Follow rollback plan** (usually delete files or disable flag)
3. **Rebuild stable:** `cmake --preset=stable`
4. **Try again** with different approach

---

## 🧪 TESTING STRATEGY

After EACH micro-task:

1. ✅ **Stable build still works:**
   ```bash
   cmake --preset=stable
   cmake --build --preset=stable
   ```

2. ✅ **Development build works:**
   ```bash
   cmake --preset=dev-fft
   cmake --build --preset=dev-fft
   ```

3. ✅ **Plugin loads in DAW**
4. ✅ **Audio still processes correctly**
5. ✅ **New feature behaves as expected**

---

## 📊 PROGRESS TRACKING

Update `todo/PROGRESS.md` after each task:

```markdown
### Version 0.2 - FFT Visualization

| ID | Task | Time | Status | Date |
|----|------|------|--------|------|
| 05a | FFTW3 Integration | 1h / 1h | ✅ | 2025-10-18 |
| 05b | FFTAnalyzer Class | 2h / 2h | ✅ | 2025-10-18 |
| 05c | Audio Integration | 0h / 2h | ⏳ | - |
```

---

## 🎓 EXAMPLE: FFT Development

### Day 1: Foundation (3 hours)

**Morning:**
```bash
# Task 05a (1h): Test FFTW3
# - Create test_fft_simple.cpp
# - Verify FFTW3 works
# - NO plugin changes
✅ Test passes → commit
```

**Afternoon:**
```bash
# Task 05b (2h): FFTAnalyzer class
# - Create fft_analyzer.h/cpp
# - Create test_fft_analyzer.cpp
# - Still NO plugin integration
✅ Tests pass → commit
```

**Status:** v0.1 still stable, FFT components ready

### Day 2: Integration (4 hours)

**Morning:**
```bash
# Task 05c (2h): Audio integration
# - Enable MORFEY_ENABLE_FFT
# - Modify processor.cpp (behind #ifdef)
# - Log FFT values
✅ Logs show FFT working → commit
```

**Afternoon:**
```bash
# Task 05d (2h): Thread-safe data
# - Create FftDataChannel
# - GUI reads FFT data
✅ No race conditions → commit
```

### Day 3: Visualization (5 hours)

**Morning:**
```bash
# Task 05e (1h): ImGui debug
# - Display FFT in ImGui
✅ Data visible → commit

# Task 05f (2h): Point rendering
# - Render points on sphere
✅ Points visible → commit
```

**Afternoon:**
```bash
# Task 05g (2h): Beautiful shaders
# - Add glow effects
✅ Looks amazing → commit
```

### Day 4: Polish (2 hours)

```bash
# Task 05h (2h): Optimization
# - Profile and optimize
✅ < 5% CPU → commit

# Version 0.2 COMPLETE! 🎉
```

---

## 🛡️ SAFETY GUARANTEES

1. **v0.1 untouchable:**
   - `cmake --preset=stable` always builds v0.1
   - Feature flags OFF by default

2. **Easy rollback:**
   - Per task: delete files, revert changes
   - Global: `MORFEY_ENABLE_FFT=OFF`

3. **Incremental testing:**
   - Test after each 1-2 hour task
   - Catch problems early

4. **Clear progress:**
   - Know exactly where you are (task 3/8)
   - Know exactly what's left

---

## 📋 PRESETS REFERENCE

| Preset | Description | Use Case |
|--------|-------------|----------|
| `stable` | v0.1, all OFF | Production, safe baseline |
| `dev-fft` | FFT ON | Testing Stage 5 |
| `dev-all` | All ON | Testing everything |
| `release-minimal` | No debug | Final release |

---

## 🎯 NEXT STEPS

1. Read `todo/00_INDEX.md` - understand new system
2. Read `todo/PROGRESS.md` - see current status
3. Read `todo/05_fft_visualization/00_overview.md` - FFT overview
4. Start `todo/05_fft_visualization/05a_fftw3_integration.md` - first task

**Good luck! v0.1 is safe, experiment freely! 🚀**

---

## ❓ FAQ

**Q: What if I break something?**  
A: Rollback to stable: `cmake --preset=stable`

**Q: Can I skip a micro-task?**  
A: No, they build on each other sequentially.

**Q: What if a task takes longer than estimated?**  
A: That's OK, estimates are approximate. Update PROGRESS.md with actual time.

**Q: What if I have a better idea for implementation?**  
A: Great! Document it in the micro-task file, then implement.

**Q: Can I work on multiple tasks in parallel?**  
A: Not recommended. Finish one task fully before starting next.

---

**Remember:** Small steps, frequent testing, easy rollback = success! 🎉
