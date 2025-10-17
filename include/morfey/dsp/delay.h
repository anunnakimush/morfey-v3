#pragma once

#include "morfey/dsp/dsp_module.h"
#include <vector>
#include <array>
#include <cmath>

namespace Morfey {
namespace DSP {

/**
 * Circular delay line with interpolation
 */
class DelayLine
{
public:
    DelayLine();
    
    void prepare(double sampleRate, float maxDelaySeconds);
    void reset();
    
    void write(float sample);
    float read(float delaySamples) const;
    
private:
    std::vector<float> buffer_;
    int writePos_;
    int bufferSize_;
};

/**
 * Delay Module
 * Provides delay effect with feedback and filtering
 */
class DelayModule : public DSPModule
{
public:
    DelayModule();
    ~DelayModule() override = default;
    
    void prepare(double sampleRate, int maxBlockSize) override;
    void reset() override;
    void process(Common::AudioBuffer<float>& buffer) override;
    
    void setParameter(int index, float value) override;
    float getParameter(int index) const override;
    
    std::string getName() const override { return "Delay"; }
    
    // Specific parameter setters
    void setTime(float timeMs);           // 1.0 - 2000.0 ms
    void setFeedback(float feedback);     // 0.0 - 0.95
    void setFilterCutoff(float cutoff);   // 20.0 - 20000.0 Hz
    void setMix(float mix);               // 0.0 - 1.0
    
private:
    // Parameters
    float timeMs_;
    float feedback_;
    float filterCutoff_;
    float mix_;
    
    // Delay lines per channel (stereo)
    std::array<DelayLine, 2> delayLines_;
    
    // Feedback filters (one-pole lowpass)
    std::array<float, 2> filterStates_;
    float filterCoefficient_;
    
    void updateFilterCoefficient();
};

} // namespace DSP
} // namespace Morfey
