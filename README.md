# MORFEY v3 VST3 Plugin

<div align="center">

![Status](https://img.shields.io/badge/status-stable-green)
![VST3](https://img.shields.io/badge/VST3-validated-blue)
![Platform](https://img.shields.io/badge/platform-Windows-blue)
![Tests](https://img.shields.io/badge/tests-47%2F47-success)

**Professional audio plugin with real-time FFT visualization and advanced DSP effects**

[Features](#features) • [Building](#building) • [Documentation](#documentation) • [License](#license)

</div>

---

## 🎯 Overview

MORFEY v3 is a professional-grade VST3 audio effect plugin featuring real-time FFT visualization and a comprehensive suite of DSP effects. Built from scratch with modern C++ and OpenGL, it delivers high-performance audio processing with an intuitive visual interface.

## ✨ Features

### 🎛️ DSP Effects
- **Distortion** - Waveshaping with multiple algorithms (soft clip, hard clip, tube, etc.)
- **Tone Control** - State-variable filter with tilt EQ
- **Delay** - Stereo delay with feedback and modulation
- **Reverb** - Schroeder reverb with adjustable size and damping

### 📊 Visualization
- **Real-time FFT Analysis** - High-performance frequency spectrum display
- **OpenGL Rendering** - Hardware-accelerated graphics with ImGui
- **Layer Management** - Multi-layer visualization system

### 🏗️ Architecture
- **VST3 SDK** - Full compliance with Steinberg VST3 standard
- **Modern C++17** - Clean, maintainable codebase
- **Cross-platform Ready** - Windows support, macOS/Linux compatible structure
- **Real-time Safe** - Lock-free audio processing

## 🔧 Technology Stack

### Core
- **VST3 SDK** - Plugin framework
- **FFTW3** - Fast Fourier Transform library
- **OpenGL 3.3** - Graphics rendering
- **ImGui** - Immediate mode GUI

### Audio DSP
- **Custom DSP modules** - Optimized audio effects
- **libsamplerate** - High-quality resampling
- **State-variable filters** - Flexible tone control

### Build System
- **CMake** - Cross-platform build configuration
- **vcpkg** - C++ dependency management
- **MSBuild** - Windows compilation

## 📦 Building

### Prerequisites
- Visual Studio 2022 (or 2019)
- CMake 3.20+
- vcpkg (included in `third_party/`)
- Git

### Build Steps

```powershell
# Clone repository
git clone https://github.com/anunnakimush/morfey-v3.git
cd morfey-v3

# Bootstrap vcpkg
cd third_party/vcpkg_tool
.\bootstrap-vcpkg.bat
cd ../..

# Install dependencies
.\third_party\vcpkg_tool\vcpkg install fftw3:x64-windows libsamplerate:x64-windows

# Generate build files
cmake -B build -S . -DCMAKE_BUILD_TYPE=Release

# Build
cmake --build build --config Release

# Install to VST3 folder
cmake --install build --config Release
```

The plugin will be installed to `C:\Program Files\Common Files\VST3\morfey_v3.vst3`

## 🎨 Parameters

| Parameter | Range | Default | Description |
|-----------|-------|---------|-------------|
| Bypass | On/Off | Off | Bypass processing |
| Drive | 0-100% | 22% | Distortion intensity |
| Dist Mix | 0-100% | 70% | Distortion dry/wet mix |
| Dist Type | 0-5 | 0 | Distortion algorithm |
| Tilt | ±12dB | 0dB | Tilt EQ balance |
| Tone Resonance | 0-100% | 30% | Filter resonance |
| Smoothness | 0-100% | 50% | Filter smoothing |
| Tone Mix | 0-100% | 100% | Tone dry/wet mix |
| Delay Time | 1-2000ms | 500ms | Delay time |
| Delay Feedback | 0-100% | 30% | Delay feedback |
| Delay Mix | 0-100% | 30% | Delay dry/wet mix |
| Reverb Size | 0-100% | 50% | Room size |
| Reverb Decay | 0.1-10s | 2s | Decay time |
| Reverb Damping | 0-100% | 50% | High frequency damping |
| Reverb Mix | 0-100% | 30% | Reverb dry/wet mix |

## 📚 Documentation

Comprehensive documentation is available in the `/docs` folder:

- **[Technical Specification](docs/01_technical_specification.md)** - System requirements and specifications
- **[Technology Stack](docs/02_technology_stack.md)** - Detailed technology overview
- **[DSP Algorithms](docs/03_dsp_algorithms.md)** - Audio processing implementation
- **[Architecture](docs/04_architecture.md)** - System design and structure
- **[VST3 Integration](docs/09_vst3_integration.md)** - VST3 implementation details

### DSP Book

The `/dsp_book` folder contains a complete reference guide:

- **[Fundamentals](dsp_book/01_fundamentals.md)** - Core DSP concepts
- **[Filters](dsp_book/02_filters.md)** - Filter implementations
- **[Effects](dsp_book/03_effects_delay_based.md)** - Delay-based effects
- **[Quick Reference](dsp_book/99_quick_reference.md)** - Formulas and constants

## 🧪 Testing

The plugin has been validated with the official VST3 validator:

```
✓ 47/47 tests passed
✓ All VST3 compliance tests successful
✓ Audio processing validated at multiple sample rates
✓ Parameter automation tested
```

Run tests:
```powershell
.\build\bin\Release\validator.exe ".\build\VST3\Release\morfey_v3.vst3"
```

## 🗂️ Project Structure

```
morfey_v3/
├── src/               # Source code
│   ├── vst3/         # VST3 implementation
│   ├── dsp/          # DSP modules
│   ├── gui/          # OpenGL/ImGui interface
│   ├── analysis/     # FFT analysis
│   └── utils/        # Utilities and logging
├── include/          # Header files
├── docs/             # Documentation
├── dsp_book/         # DSP reference
├── resources/        # Assets (shaders, presets, fonts)
├── third_party/      # Dependencies
└── tests/            # Unit tests
```

## 🎯 Roadmap

- [x] Core VST3 implementation
- [x] DSP effects (Distortion, Tone, Delay, Reverb)
- [x] FFT analysis
- [x] OpenGL GUI foundation
- [ ] Advanced visualization (spectrograms, 3D)
- [ ] Preset management system
- [ ] MIDI learn
- [ ] Automation curves
- [ ] macOS/Linux support

## 📄 License

This project is licensed under the MIT License - see the LICENSE file for details.

## 🙏 Acknowledgments

- **Steinberg VST3 SDK** - Plugin framework
- **FFTW** - Fastest Fourier Transform in the West
- **Dear ImGui** - Immediate mode GUI
- **vcpkg** - C++ package management

---

<div align="center">
Made with ❤️ by MORFEY Audio
</div>
