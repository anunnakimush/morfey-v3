#pragma once

#include "morfey/dsp/dsp_module.h"
#include "morfey/common/parameter_smoother.h"
#include <array>
#include <cmath>

namespace Morfey {
namespace DSP {

/**
 * State Variable Filter (SVF)
 * Provides lowpass, highpass, bandpass outputs simultaneously
 */
class StateVariableFilter
{
public:
    StateVariableFilter();
    
    void prepare(double sampleRate);
    void reset();
    
    void setFrequency(float frequency);
    void setQ(float q);
    
    void process(float input, float& lowpass, float& highpass, float& bandpass);
    
private:
    double sampleRate_;
    float frequency_;
    float q_;
    
    // Filter coefficients
    float g_;  // tan(pi * freq / sampleRate)
    float k_;  // 1 / Q
    float a1_, a2_, a3_;
    
    // State
    float ic1eq_, ic2eq_;  // integrator states
    
    void updateCoefficients();
};

/**
 * Biquad filter for shelving
 */
class BiquadFilter
{
public:
    enum class Type
    {
        LowShelf,
        HighShelf,
        Peak
    };
    
    BiquadFilter();
    
    void prepare(double sampleRate);
    void reset();
    
    void setLowShelf(float frequency, float gainDB);
    void setHighShelf(float frequency, float gainDB);
    
    float process(float input);
    
private:
    double sampleRate_;
    
    // Coefficients
    float b0_, b1_, b2_;
    float a1_, a2_;
    
    // State
    float z1_, z2_;
};

/**
 * One-pole lowpass filter
 */
class OnePoleFilter
{
public:
    OnePoleFilter();
    
    void prepare(double sampleRate);
    void reset();
    
    void setCutoff(float frequency);
    float process(float input);
    
private:
    double sampleRate_;
    float cutoff_;
    float coefficient_;
    float state_;
};

/**
 * Tone Shaper Module
 * Advanced tone control with tilt, resonance, and smoothness
 */
class ToneShaperModule : public DSPModule
{
public:
    ToneShaperModule();
    ~ToneShaperModule() override = default;
    
    void prepare(double sampleRate, int maxBlockSize) override;
    void reset() override;
    void process(Common::AudioBuffer<float>& buffer) override;
    
    void setParameter(int index, float value) override;
    float getParameter(int index) const override;
    
    std::string getName() const override { return "ToneShaper"; }
    
    // Specific parameter setters
    void setTilt(float tilt);         // -24.0 to +24.0 dB/oct
    void setResonance(float resonance); // 0.0 to 1.0
    void setSmoothness(float smoothness); // 0.0 to 1.0
    void setMix(float mix);           // 0.0 to 1.0 (dry/wet)
    
private:
    // Parameters
    float tilt_;        // -24.0 to +24.0 dB/oct
    float resonance_;   // 0.0 to 1.0
    float smoothness_;  // 0.0 to 1.0
    float mix_;         // 0.0 to 1.0 (dry/wet)
    
    // Filters per channel (stereo)
    std::array<BiquadFilter, 2> lowShelfFilters_;
    std::array<BiquadFilter, 2> highShelfFilters_;
    std::array<StateVariableFilter, 2> resonantFilters_;
    std::array<OnePoleFilter, 2> smoothnessFilters_;
    
    // Parameter smoothing (30ms for tilt and resonance)
    Common::ParameterSmoother tiltSmoother_;
    Common::ParameterSmoother resonanceSmoother_;
};

} // namespace DSP
} // namespace Morfey
