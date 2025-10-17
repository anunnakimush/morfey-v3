#pragma once

#include "morfey/dsp/dsp_module.h"
#include <vector>
#include <array>

namespace Morfey {
namespace DSP {

/**
 * Comb filter with damping for reverb
 */
class CombFilter
{
public:
    CombFilter();
    
    void prepare(double sampleRate, int delaySamples);
    void reset();
    
    void setFeedback(float feedback);
    void setDamping(float damping);
    
    float process(float input);
    
private:
    std::vector<float> buffer_;
    int bufferSize_;
    int writePos_;
    
    float feedback_;
    float damping_;
    float filterState_;
};

/**
 * Allpass filter for reverb
 */
class AllpassFilter
{
public:
    AllpassFilter();
    
    void prepare(double sampleRate, int delaySamples);
    void reset();
    
    float process(float input);
    
private:
    std::vector<float> buffer_;
    int bufferSize_;
    int writePos_;
    
    static constexpr float feedback_ = 0.5f;
};

/**
 * Reverb Module (Freeverb algorithm)
 * Classic reverb with adjustable size, decay, damping
 */
class ReverbModule : public DSPModule
{
public:
    ReverbModule();
    ~ReverbModule() override = default;
    
    void prepare(double sampleRate, int maxBlockSize) override;
    void reset() override;
    void process(Common::AudioBuffer<float>& buffer) override;
    
    void setParameter(int index, float value) override;
    float getParameter(int index) const override;
    
    std::string getName() const override { return "Reverb"; }
    
    // Specific parameter setters
    void setSize(float size);         // 0.0 - 1.0 (room size)
    void setDecay(float decay);       // 0.1 - 10.0 seconds
    void setDamping(float damping);   // 0.0 - 1.0
    void setMix(float mix);           // 0.0 - 1.0
    
private:
    // Parameters
    float size_;
    float decay_;
    float damping_;
    float mix_;
    
    // Freeverb structure (per channel)
    static constexpr int NUM_COMBS = 8;
    static constexpr int NUM_ALLPASS = 4;
    
    std::array<std::array<CombFilter, NUM_COMBS>, 2> combFilters_;
    std::array<std::array<AllpassFilter, NUM_ALLPASS>, 2> allpassFilters_;
    
    // Base delay times (in samples at 44.1kHz) - will be scaled for actual sample rate
    static constexpr int combDelays[NUM_COMBS] = {1116, 1188, 1277, 1356, 1422, 1491, 1557, 1617};
    static constexpr int allpassDelays[NUM_ALLPASS] = {556, 441, 341, 225};
    
    void updateFilters();
};

} // namespace DSP
} // namespace Morfey
