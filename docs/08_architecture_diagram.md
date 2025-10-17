# MORFEY v3 - Архитектурная диаграмма (ASCII)

**Версия:** 1.0  
**Дата:** 14 октября 2025

---

## ПОЛНАЯ АРХИТЕКТУРА СИСТЕМЫ

```
┌──────────────────────────────────────────────────────────────────────────────┐
│                                                                              │
│                        VST3 HOST (DAW - Reaper/Ableton/FL)                  │
│                                                                              │
└────────────────────────────────────┬─────────────────────────────────────────┘
                                     │
                                     │ Audio Buffer + MIDI Events
                                     │
┌────────────────────────────────────┴─────────────────────────────────────────┐
│                                                                              │
│                             MORFEY V3 PLUGIN                                 │
│                                                                              │
│  ┌──────────────────────────────────────────────────────────────────────┐   │
│  │                                                                      │   │
│  │                   PLUGIN PROCESSOR (VST3 Entry)                      │   │
│  │                                                                      │   │
│  │  • processBlock() - main audio callback                             │   │
│  │  • prepareToPlay() - initialization                                 │   │
│  │  • getStateInformation() / setStateInformation() - presets          │   │
│  │                                                                      │   │
│  └────────────┬────────────────────────────────────────┬────────────────┘   │
│               │                                        │                    │
│               │ Audio                                  │ GUI Events         │
│               │                                        │                    │
│  ┌────────────┴────────────────────────┐  ┌───────────┴─────────────────┐  │
│  │                                     │  │                             │  │
│  │        AUDIO ENGINE                 │  │        GUI MANAGER          │  │
│  │        (Realtime Thread)            │  │        (GUI Thread)         │  │
│  │                                     │  │                             │  │
│  │  ┌──────────────────────────────┐   │  │  ┌───────────────────────┐  │  │
│  │  │                              │   │  │  │                       │  │  │
│  │  │     MODULE GRAPH             │   │  │  │   LAYER MANAGER       │  │  │
│  │  │                              │   │  │  │                       │  │  │
│  │  │  • Topological sort          │   │  │  │  • Current layer      │  │  │
│  │  │  • Audio routing             │   │  │  │  • Zoom level         │  │  │
│  │  │  • Latency compensation      │   │  │  │  • Transitions        │  │  │
│  │  │                              │   │  │  │                       │  │  │
│  │  │  ┌────────────────────────┐  │   │  │  └───────────┬───────────┘  │  │
│  │  │  │                        │  │   │  │              │              │  │
│  │  │  │   DSP MODULES          │  │   │  │     ┌────────┴────────┐     │  │
│  │  │  │                        │  │   │  │     │                 │     │  │
│  │  │  │  🔴 Distortion        │  │   │  │     │ Layer 1/2       │     │  │
│  │  │  │     - Tape/Tube/Fold  │  │   │  │     │ ┌─────────────┐ │     │  │
│  │  │  │                        │  │   │  │     │ │  SPHERE     │ │     │  │
│  │  │  │  🟡 Tone-Shaper       │  │   │  │     │ │  RENDERER   │ │     │  │
│  │  │  │     - Tilt/Res/Smooth │  │   │  │     │ │             │ │     │  │
│  │  │  │                        │  │   │  │     │ │  OpenGL 3D  │ │     │  │
│  │  │  │  🔵 Delay             │  │   │  │     │ │  • Sphere   │ │     │  │
│  │  │  │     - Time/FB/Filter  │  │   │  │     │ │  • Stars    │ │     │  │
│  │  │  │                        │  │   │  │     │ │  • Trails   │ │     │  │
│  │  │  │  🟣 Reverb            │  │   │  │     │ └─────────────┘ │     │  │
│  │  │  │     - Freeverb-based  │  │   │  │     │                 │     │  │
│  │  │  │                        │  │   │  │     └─────────────────┘     │  │
│  │  │  └────────────────────────┘  │   │  │              │              │  │
│  │  │                              │   │  │     ┌────────┴────────┐     │  │
│  │  └──────────────────────────────┘   │  │     │                 │     │  │
│  │                                     │  │     │ Layer 3         │     │  │
│  │  ┌──────────────────────────────┐   │  │     │ ┌─────────────┐ │     │  │
│  │  │                              │   │  │     │ │  MODULE     │ │     │  │
│  │  │     STROKE MANAGER           │   │  │     │ │  RENDERER   │ │     │  │
│  │  │                              │   │  │     │ │             │ │     │  │
│  │  │  • Active strokes (max 20)   │   │  │     │ │  OpenGL     │ │     │  │
│  │  │  • Intensity interpolation   │   │  │     │ │  • Stars    │ │     │  │
│  │  │  • Link to Module Graphs     │   │  │     │ │  • Bridges  │ │     │  │
│  │  │                              │   │  │     │ │  • Flows    │ │     │  │
│  │  └──────────────────────────────┘   │  │     │ └─────────────┘ │     │  │
│  │                                     │  │     │                 │     │  │
│  └──────────┬──────────────────────────┘  │     └─────────────────┘     │  │
│             │                             │                             │  │
│             │ Send data                   └─────────────────────────────┘  │
│             │ (thread-safe)                                                │
│  ┌──────────┴──────────────────────────┐                                   │
│  │                                     │                                   │
│  │     ANALYSIS THREAD                 │                                   │
│  │     (Lower priority)                │                                   │
│  │                                     │                                   │
│  │  ┌──────────────────────────────┐   │                                   │
│  │  │                              │   │                                   │
│  │  │     FFT ANALYZER             │   │                                   │
│  │  │                              │   │                                   │
│  │  │  • FFTW3 (2048 bins)        │   │                                   │
│  │  │  • Hann window              │   │                                   │
│  │  │  • Magnitude spectrum       │   │                                   │
│  │  │  • Smoothing                │   │                                   │
│  │  │                              │   │                                   │
│  │  └──────────────────────────────┘   │                                   │
│  │                                     │                                   │
│  │  ┌──────────────────────────────┐   │                                   │
│  │  │                              │   │                                   │
│  │  │   STEREO ANALYZER            │   │                                   │
│  │  │                              │   │                                   │
│  │  │  • Mid-Side analysis        │   │                                   │
│  │  │  • Per-band width           │   │                                   │
│  │  │  • Correlation              │   │                                   │
│  │  │                              │   │                                   │
│  │  └──────────────────────────────┘   │                                   │
│  │                                     │                                   │
│  └─────────────────────────────────────┘                                   │
│                                                                              │
│  ┌──────────────────────────────────────────────────────────────────────┐   │
│  │                                                                      │   │
│  │                     SERIALIZATION / STORAGE                          │   │
│  │                                                                      │   │
│  │  ┌─────────────────┐  ┌─────────────────┐  ┌─────────────────┐    │   │
│  │  │                 │  │                 │  │                 │    │   │
│  │  │  PRESET         │  │  BRUSH          │  │  TELEMETRY      │    │   │
│  │  │  MANAGER        │  │  MANAGER        │  │  DATABASE       │    │   │
│  │  │                 │  │                 │  │                 │    │   │
│  │  │  .morfey_preset │  │  .morfey_brush  │  │  telemetry.db   │    │   │
│  │  │  (JSON)         │  │  (JSON)         │  │  (SQLite)       │    │   │
│  │  │                 │  │                 │  │                 │    │   │
│  │  └─────────────────┘  └─────────────────┘  └─────────────────┘    │   │
│  │                                                                      │   │
│  └──────────────────────────────────────────────────────────────────────┘   │
│                                                                              │
│  ┌──────────────────────────────────────────────────────────────────────┐   │
│  │                                                                      │   │
│  │                     DEBUG & PROFILING                                │   │
│  │                                                                      │   │
│  │  ┌─────────────────┐  ┌─────────────────┐  ┌─────────────────┐    │   │
│  │  │                 │  │                 │  │                 │    │   │
│  │  │  LOGGER         │  │  PROFILER       │  │  PERFORMANCE    │    │   │
│  │  │  (spdlog)       │  │  (Tracy)        │  │  MONITOR        │    │   │
│  │  │                 │  │                 │  │                 │    │   │
│  │  │  morfey_v3.log  │  │  Chrome Tracing │  │  CPU/GPU/Memory │    │   │
│  │  │                 │  │  Export         │  │  Metrics        │    │   │
│  │  │                 │  │                 │  │                 │    │   │
│  │  └─────────────────┘  └─────────────────┘  └─────────────────┘    │   │
│  │                                                                      │   │
│  └──────────────────────────────────────────────────────────────────────┘   │
│                                                                              │
└──────────────────────────────────────────────────────────────────────────────┘
```

---

## THREADING MODEL

```
┌─────────────────────────────────────────────────────────────────┐
│                                                                 │
│  AUDIO THREAD (Realtime Priority)                              │
│  ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━  │
│                                                                 │
│  • processBlock() - NO allocations                             │
│  • Module Graph processing                                     │
│  • Stroke application                                          │
│  • Lock-free where possible                                    │
│                                                                 │
│  Budget: 11.6 ms (512 samples @ 44.1kHz)                       │
│           60% → DSP (7 ms)                                     │
│           10% → Logic (1.2 ms)                                 │
│           30% → Reserve (3.5 ms)                               │
│                                                                 │
└─────────────────────────────────────────────────────────────────┘

┌─────────────────────────────────────────────────────────────────┐
│                                                                 │
│  GUI THREAD (Normal Priority)                                  │
│  ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━  │
│                                                                 │
│  • OpenGL rendering (60 fps)                                   │
│  • Input handling (mouse, keyboard)                            │
│  • Layer transitions                                           │
│  • UI updates                                                  │
│                                                                 │
│  Target: 16.67 ms per frame (60 fps)                           │
│           30% from CPU budget (5 ms GPU work)                  │
│                                                                 │
└─────────────────────────────────────────────────────────────────┘

┌─────────────────────────────────────────────────────────────────┐
│                                                                 │
│  ANALYSIS THREAD (Lower Priority)                              │
│  ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━  │
│                                                                 │
│  • FFT processing (FFTW3)                                      │
│  • Stereo width calculation                                    │
│  • Data smoothing                                              │
│  • Triple buffering for thread safety                          │
│                                                                 │
│  Can afford delays (not realtime critical)                     │
│                                                                 │
└─────────────────────────────────────────────────────────────────┘
```

---

## DATA FLOW: AUDIO PROCESSING

```
  DAW (Host)
      │
      │ Input Buffer (L/R)
      ▼
┌──────────────────┐
│ Plugin Processor │
└────────┬─────────┘
         │
         │ Copy to engine
         ▼
   ┌────────────┐
   │Audio Engine│
   └─────┬──────┘
         │
         ├────────────────────────┐
         │                        │
         │ Send to Analysis       │ Process Audio
         │                        │
         ▼                        ▼
   ┌──────────────┐      ┌─────────────────┐
   │ Analysis     │      │ Stroke Manager  │
   │ Thread       │      │                 │
   │              │      │ • Get affecting │
   │ • FFT        │      │   strokes       │
   │ • Stereo     │      │ • Interpolate   │
   │              │      │   parameters    │
   └──────────────┘      └────────┬────────┘
                                  │
                                  │ Apply strokes
                                  ▼
                         ┌─────────────────┐
                         │  Module Graph   │
                         │                 │
                         │  Execution      │
                         │  Order:         │
                         │                 │
                         │  Node 0 (Dist)  │
                         │      ↓          │
                         │  Node 1 (Tone)  │
                         │      ↓          │
                         │  Node 2 (Delay) │
                         │      ↓          │
                         │  Node 3 (Reverb)│
                         │                 │
                         └────────┬────────┘
                                  │
                                  │ Processed audio
                                  ▼
                         ┌─────────────────┐
                         │ Output Buffer   │
                         └────────┬────────┘
                                  │
                                  ▼
                              DAW (Host)
```

---

## DATA FLOW: VISUALIZATION

```
   Analysis Thread                GUI Thread
         │                            │
         │ FFT Results                │
         ├───────────────────────────>│
         │ (triple buffer)            │
         │                            │
         │ Stereo Data                │
         ├───────────────────────────>│
         │ (triple buffer)            │
         │                            │
                                      │
                                      ▼
                             ┌────────────────┐
                             │ Layer Manager  │
                             │                │
                             │ Current: Layer?│
                             └────────┬───────┘
                                      │
                    ┌─────────────────┼─────────────────┐
                    │                 │                 │
              Layer 1/2           Layer 3           Debug
                    │                 │                 │
                    ▼                 ▼                 ▼
           ┌────────────────┐  ┌────────────┐  ┌──────────────┐
           │Sphere Renderer │  │   Module   │  │ Debug Overlay│
           │                │  │  Renderer  │  │              │
           │ • Update stars │  │            │  │ • CPU graph  │
           │ • Apply colors │  │ • Stars    │  │ • Metrics    │
           │ • Render       │  │ • Bridges  │  │ • Profiler   │
           │                │  │ • Pulses   │  │              │
           └────────────────┘  └────────────┘  └──────────────┘
                    │                 │                 │
                    └─────────────────┼─────────────────┘
                                      │
                                      ▼
                              OpenGL Context
                                      │
                                      ▼
                                   Screen
```

---

## MODULE GRAPH EXAMPLE

```
Кисть "Вода" (Module Graph ID: 1)

  Input Signal
       │
       ▼
  ┌────────────────┐
  │ Transient      │  Node 0
  │ Softener       │  (Custom DSP)
  └────────┬───────┘
           │
           ▼
  ┌────────────────┐
  │ Stereo         │  Node 1
  │ Widener        │  (Mid-Side)
  └────────┬───────┘
           │
           ▼
  ┌────────────────┐
  │ Spectral       │  Node 2
  │ Blur           │  (Small Reverb)
  │ (Mini Reverb)  │
  └────────┬───────┘
           │
           ▼
     Output Signal


Кисть "Металл" (Module Graph ID: 2)

  Input Signal
       │
       ▼
  ┌────────────────┐
  │ Transient      │  Node 0
  │ Sharpener      │  (Envelope)
  └────────┬───────┘
           │
           ▼
  ┌────────────────┐
  │ Harmonic       │  Node 1
  │ Enhancer       │  (Distortion)
  └────────┬───────┘
           │
           ▼
  ┌────────────────┐
  │ Mid            │  Node 2
  │ Focuser        │  (Mid-Side)
  └────────┬───────┘
           │
           ▼
     Output Signal
```

---

## PARALLEL CHAIN EXAMPLE (Layer 3)

```
                    Input
                      │
                      ▼
              ┌───────────────┐
              │  Distortion   │
              └───────┬───────┘
                      │
            ┌─────────┴─────────┐
            │                   │
            ▼                   ▼
    ┌──────────────┐    ┌──────────────┐
    │  Delay       │    │  Reverb      │
    │  (Short)     │    │  (Long)      │
    └──────┬───────┘    └──────┬───────┘
           │                   │
           └─────────┬─────────┘
                     │
                     ▼
             ┌──────────────┐
             │ Tone-Shaper  │
             └──────┬───────┘
                    │
                    ▼
                 Output

Это возможно на Layer 3!
Пользователь рисует связи кистью связей (L).
```

---

## FILE STRUCTURE (After Development)

```
morfey_v3/
│
├── CMakeLists.txt
├── README.md
├── SUMMARY.md
├── LICENSE
│
├── docs/                           # Documentation
│   ├── 00_INDEX.md
│   ├── 01_technical_specification.md
│   ├── 02_technology_stack.md
│   ├── 03_dsp_algorithms.md
│   ├── 04_architecture.md
│   ├── 05_api_specification.md
│   ├── 06_data_formats.md
│   └── 07_wireframes_mockups.md
│
├── src/                            # Source code
│   ├── plugin/
│   │   └── morfey_processor.cpp   # VST3 entry
│   ├── engine/
│   │   ├── audio_engine.cpp
│   │   ├── module_graph.cpp
│   │   └── stroke_manager.cpp
│   ├── dsp/
│   │   ├── distortion.cpp
│   │   ├── tone_shaper.cpp
│   │   ├── delay.cpp
│   │   └── reverb.cpp
│   ├── gui/
│   │   ├── gui_manager.cpp
│   │   ├── layer_manager.cpp
│   │   ├── sphere_renderer.cpp
│   │   ├── module_renderer.cpp
│   │   └── brush_trail.cpp
│   ├── analysis/
│   │   ├── fft_analyzer.cpp
│   │   └── stereo_analyzer.cpp
│   ├── serialization/
│   │   ├── preset_manager.cpp
│   │   └── brush_manager.cpp
│   └── utils/
│       ├── logger.cpp
│       ├── profiler.cpp
│       └── math_utils.cpp
│
├── include/morfey/                 # Headers
│   ├── engine/
│   ├── dsp/
│   ├── gui/
│   ├── analysis/
│   └── utils/
│
├── resources/                      # Assets
│   ├── shaders/
│   │   ├── sphere.vert
│   │   ├── sphere.frag
│   │   ├── stars.vert
│   │   ├── stars.frag
│   │   └── trails.geom
│   ├── presets/
│   │   └── default.morfey_preset
│   └── brushes/
│       ├── water.morfey_brush
│       └── metal.morfey_brush
│
├── tests/                          # Unit tests
│   ├── dsp_tests.cpp
│   ├── graph_tests.cpp
│   └── serialization_tests.cpp
│
├── third_party/                    # External libs
│   ├── JUCE/
│   ├── vst3sdk/
│   ├── fftw3/
│   ├── nlohmann_json/
│   ├── spdlog/
│   ├── tracy/
│   └── glm/
│
└── build/                          # Build output (git ignore)
    ├── Debug/
    │   └── MORFEY_V3.vst3
    └── Release/
        └── MORFEY_V3.vst3
```

---

**КОНЕЦ ДИАГРАММЫ**
