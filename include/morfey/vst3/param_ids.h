#pragma once

namespace Morfey {
namespace Vst3 {

/**
 * VST3 Parameter IDs for all DSP modules
 */
enum ParamID
{
    // Global
    kBypass = 0,
    
    // Distortion (1-3)
    kDistortionDrive = 1,
    kDistortionMix = 2,
    kDistortionType = 3,
    
    // ToneShaper (4-7)
    kToneShaperTilt = 4,        // -12 to +12 dB
    kToneShaperResonance = 5,   // 0-100%
    kToneShaperSmoothness = 6,  // 0-100%
    kToneShaperMix = 7,         // 0-100%
    
    // Delay (8-10)
    kDelayTime = 8,             // 0-2000 ms
    kDelayFeedback = 9,         // 0-95%
    kDelayMix = 10,             // 0-100%
    
    // Reverb (11-14)
    kReverbSize = 11,           // 0-100%
    kReverbDecay = 12,          // 0.1-10s
    kReverbDamping = 13,        // 0-100%
    kReverbMix = 14             // 0-100%
};

} // namespace Vst3
} // namespace Morfey
