# MORFEY v3 - Wireframes & Mockups

**Версия:** 1.0  
**Дата:** 14 октября 2025

---

## 1. LAYER 1 - MAIN VIEW

```
┌────────────────────────────────────────────────────────────────────────┐
│ MORFEY v3                                    [Amplitude] [Stereo Width]│
├───┬────────────────────────────────────────────────────────────────┬───┤
│   │                                                                │   │
│ B │                        ╱─────────╲                             │ D │
│ R │                     ╱               ╲                          │ E │
│ U │                   ╱     *  *  *  *    ╲                        │ B │
│ S │                  │   *  ★  ★  ★  ★  *   │                      │ U │
│ H │                  │  *  ★  ★ ⭐ ★  ★  *  │                      │ G │
│   │                  │  *  ★  ★  ★  ★  *  │                      │   │
│ [ │                   ╲   *  *  *  *  *   ╱                        │ C │
│ W │                     ╲               ╱                          │ P │
│ A │                        ╲─────────╱                             │ U │
│ T │                                                                │   │
│ E │          Legend:                                               │ 1 │
│ R │          ⭐ = High Amplitude (bright stars)                    │ 5 │
│ ]│          ★ = Medium Amplitude                                  │ % │
│   │          * = Low Amplitude (dim stars)                         │   │
│ [ │          Cyan trail = Water brush stroke                       │   │
│ M │                                                                │   │
│ E │                                                                │   │
│ T │                                                                │   │
│ A │                                                                │   │
│ L │                                                                │   │
│ ]│                                                                │   │
│   │                                                                │   │
├───┴────────────────────────────────────────────────────────────────┴───┤
│ Timeline: ▓▓▓▓▓▓░░░░░░░░░░░░░░░░░░░░░░░░░░░░░░░░░░░░░░░░░░░░░░░░░ 12%│
├────────────────────────────────────────────────────────────────────────┤
│ Mouse Wheel: Zoom In/Out  │  TAB: Switch Maps  │  W/T: Select Brush  │
└────────────────────────────────────────────────────────────────────────┘

Notes:
- 3D sphere rotates on drag
- Stars pulsate with audio
- Cyan trail = Water brush
- Amber trail = Metal brush
- Scroll wheel zooms → Layer 2
```

---

## 2. LAYER 1 - WITH STROKE

```
┌────────────────────────────────────────────────────────────────────────┐
│ MORFEY v3                                    [●Amplitude] [○Stereo]   │
├───┬────────────────────────────────────────────────────────────────┬───┤
│   │                                                                │   │
│ [●│                        ╱─────────╲                             │ C │
│ W │                     ╱      ═══════╲═══                         │ P │
│ A │                   ╱     *  ║★  ★║ ★║ ╲                        │ U │
│ T │                  │   *  ★  ║★ ⭐║★  ║  │                      │   │
│ E │                  │  *  ★  ★║ ★  ║★  ║* │                      │ 2 │
│ R │                  │  *  ★  ★ ║★  ║★  * ║│                      │ 3 │
│ ]│                   ╲   *  *  ║*  ║*  ║ ╱                        │ % │
│   │                     ╲    ═══║═══║═══╱                          │   │
│ [ │                        ╲────║────╱                             │ S │
│ M │                            ║                                   │ T │
│ E │          Active Stroke:    ║ ← Cyan Water brush               │ R │
│ T │          Intensity: 75%    ║                                   │ O │
│ A │          Points: 12        ║                                   │ K │
│ L │          Click to edit     ║                                   │ E │
│ ]│                            ║                                   │ S │
│   │                            ╚═══════ Soft fade                  │   │
│   │                                                                │ 3 │
│   │         [Edit Intensity]  [Delete Stroke]  [Undo]             │   │
│   │                                                                │   │
├───┴────────────────────────────────────────────────────────────────┴───┤
│ Timeline: ▓▓▓▓▓▓▓▓░░░░░░░░░░░░░░░░░░░░░░░░░░░░░░░░░░░░░░░░░░░░░░ 18%│
│ Strokes:  [Cyan @ 0:05]  [Amber @ 0:12]                                │
└────────────────────────────────────────────────────────────────────────┘

Notes:
- Double-lined trail (═) = active stroke
- Click on stroke to edit
- Right panel shows stroke count
```

---

## 3. LAYER 2 - ZOOMED DETAIL

```
┌────────────────────────────────────────────────────────────────────────┐
│ MORFEY v3 - Layer 2 (Zoomed 400%)           [Amplitude] [Stereo Width]│
├───┬────────────────────────────────────────────────────────────────┬───┤
│   │                                                                │   │
│ B │              ╔═══════════════════════════╗                     │ D │
│ R │              ║                           ║                     │ E │
│ U │              ║    * * * ⭐ ⭐ ⭐ ⭐ * *    ║                     │ T │
│ S │              ║   * ★ ★ ★ ★ ★ ★ ★ ★ *   ║                     │ A │
│ H │              ║  * ★ ★ ★ ⭐ ⭐ ⭐ ★ ★ *  ║                     │ I │
│   │              ║  * ★ ★ ⭐ ⭐ ⭐ ⭐ ⭐ ★ *  ║                     │ L │
│ [ │              ║  * ★ ★ ★ ⭐ ⭐ ⭐ ★ ★ *  ║                     │   │
│ W │              ║   * ★ ★ ★ ★ ★ ★ ★ *   ║                     │ F │
│ ]│              ║    * * * * * * * * *    ║                     │ R │
│   │              ║          ↓ 3.2 kHz      ║                     │ E │
│ [ │              ║     Resonance Peak      ║                     │ Q │
│ M │              ╚═══════════════════════════╝                     │   │
│ ]│                                                                │ 3 │
│   │  Frequency Range: 2.5 kHz - 4.0 kHz                           │ - │
│   │  Detail Level: High                                           │ 4 │
│   │  Visible Stars: 1247                                          │   │
│   │                                                                │ k │
│   │  [Create Micro-Stroke]  [Mark Problem Area]                   │ H │
│   │                                                                │ z │
│   │  Scroll Back: Return to Layer 1                               │   │
│   │  Scroll Forward: Enter Layer 3                                │   │
├───┴────────────────────────────────────────────────────────────────┴───┤
│ Timeline: ▓▓▓▓▓▓▓▓▓▓▓░░░░░░░░░░░░░░░░░░░░░░░░░░░░░░░░░░░░░░░░░░░ 24%│
└────────────────────────────────────────────────────────────────────────┘

Notes:
- Zoomed into specific frequency range
- More stars visible (higher density)
- Micro-strokes for surgical precision
```

---

## 4. LAYER 3 - MODULE SPACE

```
┌────────────────────────────────────────────────────────────────────────┐
│ MORFEY v3 - Layer 3 (Module Editor)                [L] Link Mode: OFF │
├────────────────────────────────────────────────────────────────────────┤
│                                                                        │
│                  🔴 Distortion                                         │
│                    [Drive: 65%]                                        │
│                    [Type: Tape]                                        │
│                       ║                                                │
│                       ║ ← Audio Flow                                   │
│                       ╚════════════╗                                   │
│                                    ↓                                   │
│                              🟡 Tone-Shaper                             │
│                                [Tilt: -6 dB]                           │
│                                [Res: 30%]                              │
│                                    ║                                   │
│                                    ╚════════════╗                      │
│                                                 ↓                      │
│                                           🔵 Delay                     │
│                                             [Time: 250ms]              │
│                                             [FB: 40%]                  │
│                                                 ║                      │
│                                                 ║                      │
│       🟣 Reverb                                 ║                      │
│         [Size: 70%] ←═══════════════════════════╝                      │
│         [Decay: 2.5s]                                                  │
│              ║                                                         │
│              ╚═══════════════════════► OUTPUT                          │
│                                                                        │
│                                                                        │
│  Module Library:                    Selected: Reverb                  │
│  [🔴 Distortion]  [🟡 ToneShaper]   ┌──────────────────────┐          │
│  [🔵 Delay]       [🟣 Reverb]       │ Size:    ▓▓▓▓▓▓▓░░░  │          │
│                                     │ Decay:   ▓▓▓▓▓░░░░░  │          │
│  [+ Create New Module]              │ Damping: ▓▓▓▓░░░░░░  │          │
│                                     │ Mix:     ▓▓▓▓▓░░░░░  │          │
│  Press [L] to draw connections      └──────────────────────┘          │
│  Right-click connection to remove                                     │
│                                                                        │
├────────────────────────────────────────────────────────────────────────┤
│ [Save as Brush]  [Test Audio]  [Reset Chain]  │  Scroll: Exit Layer 3│
└────────────────────────────────────────────────────────────────────────┘

Notes:
- Stars (🔴🟡🔵🟣) = DSP modules
- ║ ═ → = audio connections (light bridges)
- Pulsate on audio signal
- Parallel chains supported
```

---

## 5. LAYER 3 - LINK MODE ACTIVE

```
┌────────────────────────────────────────────────────────────────────────┐
│ MORFEY v3 - Layer 3 (Module Editor)                [L] Link Mode: ON  │
├────────────────────────────────────────────────────────────────────────┤
│                                                                        │
│                  🔴 Distortion                                         │
│                    ⚡ Click to start                                   │
│                       ║                                                │
│                       ║                                                │
│                       ╚════════════╗                                   │
│                                    ↓                                   │
│                              🟡 Tone-Shaper                             │
│                                ⚡ Hover: Creates link                   │
│                                    ║                                   │
│                                    ╚═══....... (drawing)               │
│                                           ↓                            │
│         [Drawing Connection]        🔵 Delay                           │
│         From: Tone-Shaper             ⚡ Release here                  │
│         To: (hover target)                                             │
│                                                                        │
│                                                                        │
│       🟣 Reverb                                                        │
│         ⚡ Or release here                                             │
│              ║                                                         │
│              ╚═══════════════════════► OUTPUT                          │
│                                                                        │
│  ┌─────────────────────────────────────────┐                          │
│  │ Link Mode Active                        │                          │
│  │ • Click source module                   │                          │
│  │ • Drag to target module                 │                          │
│  │ • Release to create connection          │                          │
│  │ • Press [L] or [ESC] to exit            │                          │
│  └─────────────────────────────────────────┘                          │
│                                                                        │
├────────────────────────────────────────────────────────────────────────┤
│ [Cancel Link]  [Delete Mode]  │  Press [L] or [ESC] to exit link mode│
└────────────────────────────────────────────────────────────────────────┘

Notes:
- ⚡ = clickable/hoverable targets
- Dotted line shows drawing in progress
- Ghosted line follows cursor
```

---

## 6. DEBUG MODE OVERLAY

```
┌────────────────────────────────────────────────────────────────────────┐
│ MORFEY v3 - DEBUG MODE                          [Ctrl+Shift+D] to hide│
├───┬────────────────────────────────────────────────────────────────────┤
│ D │                        ╱─────────╲                                 │
│ E │                     ╱               ╲                              │
│ B │                   ╱     *  *  *  *    ╲                            │
│ U │                  │   *  ★  ★  ★  ★  *   │                          │
│ G │                  │  *  ★  ★ ⭐ ★  ★  *  │                          │
│   │                  │  *  ★  ★  ★  ★  *  │                          │
│ M │                   ╲   *  *  *  *  *   ╱                            │
│ E │                     ╲               ╱                              │
│ T │                        ╲─────────╱                                 │
│ R │                                                                    │
│ I │  ┌────────── PERFORMANCE ──────────┐                               │
│ C │  │ CPU Usage:    [▓▓▓▓▓░░░] 15.2%  │                               │
│ S │  │ GPU FPS:      60 fps             │                               │
│   │  │ Audio Thread: [▓▓▓░░░░░] 8.3%   │                               │
│ C │  │ Latency:      9.7 ms             │                               │
│ P │  │ Buffer:       512 samples        │                               │
│ U │  │ Underruns:    0                  │                               │
│   │  └──────────────────────────────────┘                               │
│ 1 │                                                                    │
│ 5 │  ┌────────── ANALYSIS ──────────────┐                               │
│ % │  │ FFT Bins:     1024               │                               │
│   │  │ Active Stars: 847                │                               │
│ G │  │ Peak Freq:    3.2 kHz (-12 dB)   │                               │
│ P │  │ RMS Level:    -18 dBFS           │                               │
│ U │  └──────────────────────────────────┘                               │
│   │                                                                    │
│ 6 │  ┌────────── DSP GRAPH ─────────────┐                               │
│ 0 │  │ Active Strokes: 3 / 20           │                               │
│   │  │ Modules:        7                │                               │
│ f │  │ Connections:    6                │                               │
│ p │  │ Graph Valid:    ✓ Yes            │                               │
│ s │  └──────────────────────────────────┘                               │
│   │                                                                    │
│ M │  ┌────────── MEMORY ────────────────┐                               │
│ E │  │ Allocated:  347 MB               │                               │
│ M │  │ Peak:       412 MB               │                               │
│   │  │ Buffers:    18 MB                │                               │
│ 3 │  └──────────────────────────────────┘                               │
│ 4 │                                                                    │
│ 7 │  [Export Tracy] [Export CSV] [Reset]                               │
│   │                                                                    │
│ M │                                                                    │
│ B │                                                                    │
└───┴────────────────────────────────────────────────────────────────────┘

Notes:
- Overlay doesn't interfere with interaction
- Real-time metrics update
- Export profiling data
```

---

## 7. COLOR LEGEND

### Amplitude Map Colors
```
Dark Blue (#001133) → Low amplitude (-60 dB to -40 dB)
Blue      (#0033FF) → Medium-low (-40 dB to -20 dB)
Cyan      (#00FFFF) → Medium (-20 dB to -10 dB)
Yellow    (#FFFF00) → Medium-high (-10 dB to -5 dB)
White     (#FFFFFF) → High amplitude (-5 dB to 0 dB)
```

### Stereo Width Map Colors
```
Orange    (#FF8800) → Mono (0% width)
Yellow    (#FFFF00) → Narrow (25% width)
Green     (#00FF00) → Normal (50% width)
Cyan      (#00FFFF) → Wide (100% width)
Blue      (#0088FF) → Extra wide (150%+ width)
```

### Brush Trail Colors
```
Water:  Cyan   (#00FFFF) with soft alpha blend
Metal:  Amber  (#FFAA00) with sharp edges
```

### Module Colors (Layer 3)
```
🔴 Distortion:  Red      (#FF0000)
🟡 ToneShaper:  Yellow   (#FFFF00)
🔵 Delay:       Blue     (#0000FF)
🟣 Reverb:      Purple   (#AA00FF)
```

---

## 8. INTERACTION FLOW DIAGRAM

```
       ┌─────────────┐
       │ Plugin Load │
       └──────┬──────┘
              ↓
       ┌─────────────┐
       │  LAYER 1    │  ← Default start
       │  (Overview) │
       └──────┬──────┘
              │
      ┌───────┴───────┐
      │ User Action?  │
      └───┬───────┬───┘
          │       │
    Draw  │       │ Scroll Wheel
    Stroke│       │ (Zoom)
          ↓       ↓
    ┌─────────┐ ┌─────────┐
    │ Create  │ │ LAYER 2 │
    │ Stroke  │ │ (Detail)│
    └─────────┘ └────┬────┘
                     │
              Scroll More
                     ↓
              ┌─────────┐
              │ LAYER 3 │
              │(Modules)│
              └────┬────┘
                   │
          ┌────────┴────────┐
          │ Edit Chain      │
          │ • Add modules   │
          │ • Draw links    │
          │ • Test audio    │
          └────┬────────────┘
               │
       ┌───────┴────────┐
       │ Save as Brush? │
       └───────┬────────┘
               ↓ Yes
        ┌─────────────┐
        │ New brush   │
        │ available   │
        │ in Layer 1  │
        └─────────────┘
```

---

**КОНЕЦ ДОКУМЕНТА**
