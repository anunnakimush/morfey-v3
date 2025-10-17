#include "morfey/dsp/reverb.h"
#include <algorithm>
#include <cmath>

namespace Morfey {
namespace DSP {

// ============================================================================
// CombFilter Implementation
// ============================================================================

CombFilter::CombFilter()
    : bufferSize_(0)
    , writePos_(0)
    , feedback_(0.5f)
    , damping_(0.5f)
    , filterState_(0.0f)
{
}

void CombFilter::prepare(double sampleRate, int delaySamples)
{
    // Scale delay for current sample rate (delays are specified at 44.1kHz)
    bufferSize_ = static_cast<int>(delaySamples * (sampleRate / 44100.0));
    buffer_.resize(bufferSize_, 0.0f);
    writePos_ = 0;
    filterState_ = 0.0f;
}

void CombFilter::reset()
{
    std::fill(buffer_.begin(), buffer_.end(), 0.0f);
    filterState_ = 0.0f;
    writePos_ = 0;
}

void CombFilter::setFeedback(float feedback)
{
    feedback_ = std::clamp(feedback, 0.0f, 1.0f);
}

void CombFilter::setDamping(float damping)
{
    damping_ = std::clamp(damping, 0.0f, 1.0f);
}

float CombFilter::process(float input)
{
    if (bufferSize_ == 0)
        return input;
    
    // Read from delay line
    float output = buffer_[writePos_];
    
    // Apply damping filter (one-pole lowpass)
    // Use quadratic curve for smoother high-frequency roll-off
    float dampingCoeff = damping_ * damping_ * 0.5f; // Max 0.5 at damping=1.0
    filterState_ = output * (1.0f - dampingCoeff) + filterState_ * dampingCoeff;
    
    // Write to delay line with feedback
    buffer_[writePos_] = input + filterState_ * feedback_;
    
    // Advance write position
    writePos_ = (writePos_ + 1) % bufferSize_;
    
    return output;
}

// ============================================================================
// AllpassFilter Implementation
// ============================================================================

AllpassFilter::AllpassFilter()
    : bufferSize_(0)
    , writePos_(0)
{
}

void AllpassFilter::prepare(double sampleRate, int delaySamples)
{
    // Scale delay for current sample rate
    bufferSize_ = static_cast<int>(delaySamples * (sampleRate / 44100.0));
    buffer_.resize(bufferSize_, 0.0f);
    writePos_ = 0;
}

void AllpassFilter::reset()
{
    std::fill(buffer_.begin(), buffer_.end(), 0.0f);
    writePos_ = 0;
}

float AllpassFilter::process(float input)
{
    if (bufferSize_ == 0)
        return input;
    
    // Read from delay line
    float bufferOut = buffer_[writePos_];
    
    // Allpass calculation
    float output = -input + bufferOut;
    buffer_[writePos_] = input + bufferOut * feedback_;
    
    // Advance write position
    writePos_ = (writePos_ + 1) % bufferSize_;
    
    return output;
}

// ============================================================================
// ReverbModule Implementation
// ============================================================================

constexpr int ReverbModule::combDelays[NUM_COMBS];
constexpr int ReverbModule::allpassDelays[NUM_ALLPASS];

ReverbModule::ReverbModule()
    : DSPModule()
    , size_(0.5f)
    , decay_(2.0f)
    , damping_(0.5f)
    , mix_(0.3f)
{
}

void ReverbModule::prepare(double sampleRate, int maxBlockSize)
{
    DSPModule::prepare(sampleRate, maxBlockSize);
    
    // Prepare all filters for both channels
    for (int ch = 0; ch < 2; ++ch)
    {
        // Comb filters
        for (int i = 0; i < NUM_COMBS; ++i)
        {
            // Slightly detune left/right channels for stereo width
            int delaySamples = combDelays[i];
            if (ch == 1)
                delaySamples += 23; // Stereo spread
            
            combFilters_[ch][i].prepare(sampleRate, delaySamples);
        }
        
        // Allpass filters
        for (int i = 0; i < NUM_ALLPASS; ++i)
        {
            int delaySamples = allpassDelays[i];
            if (ch == 1)
                delaySamples += 11; // Stereo spread
            
            allpassFilters_[ch][i].prepare(sampleRate, delaySamples);
        }
    }
    
    updateFilters();
}

void ReverbModule::reset()
{
    for (int ch = 0; ch < 2; ++ch)
    {
        for (int i = 0; i < NUM_COMBS; ++i)
        {
            combFilters_[ch][i].reset();
        }
        
        for (int i = 0; i < NUM_ALLPASS; ++i)
        {
            allpassFilters_[ch][i].reset();
        }
    }
}

void ReverbModule::process(Common::AudioBuffer<float>& buffer)
{
    if (bypassed_)
        return;
    
    int numChannels = std::min(buffer.getNumChannels(), 2);
    int numSamples = buffer.getNumSamples();
    
    for (int channel = 0; channel < numChannels; ++channel)
    {
        float* channelData = buffer.getWritePointer(channel);
        
        for (int sample = 0; sample < numSamples; ++sample)
        {
            float input = channelData[sample];
            
            // Parallel comb filters (sum outputs)
            float combSum = 0.0f;
            for (int i = 0; i < NUM_COMBS; ++i)
            {
                combSum += combFilters_[channel][i].process(input);
            }
            
            // Normalize parallel sum (8 combs)
            combSum *= 0.125f;  // 1/8
            
            // Series allpass filters
            float output = combSum;
            for (int i = 0; i < NUM_ALLPASS; ++i)
            {
                output = allpassFilters_[channel][i].process(output);
            }
            
            // Mix dry/wet
            channelData[sample] = input * (1.0f - mix_) + output * mix_;
        }
    }
}

void ReverbModule::setParameter(int index, float value)
{
    value = std::clamp(value, 0.0f, 1.0f);
    
    switch (static_cast<DSPParamID>(index))
    {
        case DSPParamID::SIZE:
            setSize(value);
            break;
        
        case DSPParamID::DECAY:
            setDecay(0.1f + value * 9.9f); // 0.1 - 10.0 seconds
            break;
        
        case DSPParamID::DAMPING:
            setDamping(value);
            break;
        
        case DSPParamID::MIX:
            setMix(value);
            break;
        
        case DSPParamID::BYPASS:
            setBypassed(value > 0.5f);
            break;
        
        default:
            break;
    }
}

float ReverbModule::getParameter(int index) const
{
    switch (static_cast<DSPParamID>(index))
    {
        case DSPParamID::SIZE:
            return size_;
        
        case DSPParamID::DECAY:
            return (decay_ - 0.1f) / 9.9f;
        
        case DSPParamID::DAMPING:
            return damping_;
        
        case DSPParamID::MIX:
            return mix_;
        
        case DSPParamID::BYPASS:
            return bypassed_ ? 1.0f : 0.0f;
        
        default:
            return 0.0f;
    }
}

void ReverbModule::setSize(float size)
{
    size_ = std::clamp(size, 0.0f, 1.0f);
    updateFilters();
}

void ReverbModule::setDecay(float decay)
{
    decay_ = std::clamp(decay, 0.1f, 10.0f);
    updateFilters();
}

void ReverbModule::setDamping(float damping)
{
    damping_ = std::clamp(damping, 0.0f, 1.0f);
    updateFilters();
}

void ReverbModule::setMix(float mix)
{
    mix_ = std::clamp(mix, 0.0f, 1.0f);
}

void ReverbModule::updateFilters()
{
    // Calculate feedback from decay time
    // Use quadratic curve to reduce metallic resonances
    
    float decayScale = std::clamp(decay_ / 10.0f, 0.0f, 1.0f); // 0.0 - 1.0
    
    // Quadratic curve: feedback = 0.2 + (decayScale^2) * 0.65
    // This gives 0.2-0.85 range with smoother low-end response
    float feedback = 0.2f + (decayScale * decayScale) * 0.65f;
    
    // NOTE: Size affects ONLY delay times, NOT feedback
    // This keeps size and decay independent as expected
    
    for (int ch = 0; ch < 2; ++ch)
    {
        for (int i = 0; i < NUM_COMBS; ++i)
        {
            combFilters_[ch][i].setFeedback(feedback);
            combFilters_[ch][i].setDamping(damping_);
        }
    }
}

} // namespace DSP
} // namespace Morfey
