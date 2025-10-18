# 🔬 Micro-Tasks 05d-05h: Quick Reference

**Note:** Full detailed versions can be created when needed. Here are the summaries:

---

## 05d: Thread-Safe Data Transfer (2h)

**Goal:** Lock-free mechanism for audio thread → GUI thread data transfer

**Key Points:**
- Triple buffering or atomic pointer swap
- Audio thread writes FFT results
- GUI thread reads without blocking
- No mutexes in audio thread!

**Files:**
- `include/morfey/analysis/fft_data_channel.h`
- Modify processor.cpp, gui_manager.cpp

**Test:** GUI reads data while audio plays, no glitches

---

## 05e: ImGui Debug Visualization (1h)

**Goal:** Display FFT magnitudes in ImGui as text/simple bars

**Key Points:**
- Read from thread-safe channel
- Display first 64 bins
- Simple bar graph or text
- Verify data matches audio content

**Files:**
- Modify gui_manager.cpp (ImGui window)

**Test:** Sine wave → peak at correct frequency

---

## 05f: Simple Point Rendering (2h)

**Goal:** Render FFT bins as simple GL_POINTS on sphere

**Key Points:**
- Map frequency → Y coordinate (log scale)
- Map magnitude → point size/color
- Use basic glDrawArrays
- No fancy shaders yet

**Files:**
- Create `src/gui/star_renderer.h/cpp`
- Integrate into gui_manager

**Test:** Points visible, move with audio

---

## 05g: Star Shaders (2h)

**Goal:** Beautiful star rendering with glow effect

**Key Points:**
- Vertex shader with point sprite
- Fragment shader with radial gradient
- Color gradient (cold → warm by frequency)
- Billboard quads for soft edges

**Files:**
- `resources/shaders/stars.vert`
- `resources/shaders/stars.frag`
- Enhance star_renderer

**Test:** Stars look beautiful, glow nicely

---

## 05h: Performance Optimization (2h)

**Goal:** Ensure FFT system uses < 5% CPU

**Key Points:**
- Profile with Tracy or similar
- Optimize hot paths
- Reduce allocations
- Verify 60 FPS stable

**Files:**
- Whatever needs optimization

**Test:** CPU usage acceptable, no frame drops

---

## 📋 COMPLETION CHECKLIST

After finishing all 05a-05h:

- [ ] v0.2 builds with `MORFEY_ENABLE_FFT=ON`
- [ ] v0.1 builds with `MORFEY_ENABLE_FFT=OFF`
- [ ] FFT visualizes audio in real-time
- [ ] Stars dance to music
- [ ] 60 FPS maintained
- [ ] CPU usage < 5%
- [ ] No audio glitches
- [ ] Code is clean and documented
- [ ] Tests pass

**Then:** Update `todo/PROGRESS.md` → Version 0.2 COMPLETE ✅

---

**Next Stage:** Move to Stroke System (Stage 6)
