#include "morfey/dsp/delay.h"
#include <algorithm>
#include <cmath>

namespace Morfey {
namespace DSP {

// ============================================================================
// DelayLine Implementation
// ============================================================================

DelayLine::DelayLine()
    : writePos_(0)
    , bufferSize_(0)
{
}

void DelayLine::prepare(double sampleRate, float maxDelaySeconds)
{
    bufferSize_ = static_cast<int>(sampleRate * maxDelaySeconds) + 1;
    buffer_.resize(bufferSize_, 0.0f);
    writePos_ = 0;
}

void DelayLine::reset()
{
    std::fill(buffer_.begin(), buffer_.end(), 0.0f);
    writePos_ = 0;
}

void DelayLine::write(float sample)
{
    buffer_[writePos_] = sample;
    writePos_ = (writePos_ + 1) % bufferSize_;
}

float DelayLine::read(float delaySamples) const
{
    if (bufferSize_ == 0)
        return 0.0f;
    
    // Linear interpolation for fractional delay
    float readPos = static_cast<float>(writePos_) - delaySamples;
    
    while (readPos < 0.0f)
        readPos += static_cast<float>(bufferSize_);
    
    int pos1 = static_cast<int>(readPos) % bufferSize_;
    int pos2 = (pos1 + 1) % bufferSize_;
    
    float frac = readPos - std::floor(readPos);
    
    return buffer_[pos1] * (1.0f - frac) + buffer_[pos2] * frac;
}

// ============================================================================
// DelayModule Implementation
// ============================================================================

DelayModule::DelayModule()
    : DSPModule()
    , timeMs_(250.0f)
    , feedback_(0.5f)
    , filterCutoff_(10000.0f)
    , mix_(0.3f)
    , filterCoefficient_(0.0f)
{
    filterStates_.fill(0.0f);
}

void DelayModule::prepare(double sampleRate, int maxBlockSize)
{
    DSPModule::prepare(sampleRate, maxBlockSize);
    
    // Prepare delay lines (max 2 seconds)
    for (auto& delayLine : delayLines_)
    {
        delayLine.prepare(sampleRate, 2.0f);
    }
    
    updateFilterCoefficient();
}

void DelayModule::reset()
{
    for (auto& delayLine : delayLines_)
    {
        delayLine.reset();
    }
    
    filterStates_.fill(0.0f);
}

void DelayModule::process(Common::AudioBuffer<float>& buffer)
{
    if (bypassed_)
        return;
    
    int numChannels = std::min(buffer.getNumChannels(), 2);
    int numSamples = buffer.getNumSamples();
    
    float delaySamples = (timeMs_ / 1000.0f) * static_cast<float>(sampleRate_);
    
    for (int channel = 0; channel < numChannels; ++channel)
    {
        float* channelData = buffer.getWritePointer(channel);
        
        for (int sample = 0; sample < numSamples; ++sample)
        {
            float input = channelData[sample];
            
            // Read delayed sample
            float delayed = delayLines_[channel].read(delaySamples);
            
            // Apply feedback filter (one-pole lowpass)
            filterStates_[channel] += filterCoefficient_ * (delayed - filterStates_[channel]);
            float filtered = filterStates_[channel];
            
            // Calculate feedback
            float feedbackSample = filtered * feedback_;
            
            // Write to delay line (input + feedback)
            delayLines_[channel].write(input + feedbackSample);
            
            // Mix dry/wet
            float output = input * (1.0f - mix_) + delayed * mix_;
            
            channelData[sample] = output;
        }
    }
}

void DelayModule::setParameter(int index, float value)
{
    value = std::clamp(value, 0.0f, 1.0f);
    
    switch (static_cast<DSPParamID>(index))
    {
        case DSPParamID::TIME:
            setTime(1.0f + value * 1999.0f); // 1 - 2000 ms
            break;
        
        case DSPParamID::FEEDBACK:
            setFeedback(value * 0.95f); // 0.0 - 0.95
            break;
        
        case DSPParamID::FILTER_CUTOFF:
        {
            // Logarithmic scale: 20Hz - 20kHz
            float logMin = std::log(20.0f);
            float logMax = std::log(20000.0f);
            float logCutoff = logMin + value * (logMax - logMin);
            setFilterCutoff(std::exp(logCutoff));
            break;
        }
        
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

float DelayModule::getParameter(int index) const
{
    switch (static_cast<DSPParamID>(index))
    {
        case DSPParamID::TIME:
            return (timeMs_ - 1.0f) / 1999.0f;
        
        case DSPParamID::FEEDBACK:
            return feedback_ / 0.95f;
        
        case DSPParamID::FILTER_CUTOFF:
        {
            float logMin = std::log(20.0f);
            float logMax = std::log(20000.0f);
            float logCutoff = std::log(filterCutoff_);
            return (logCutoff - logMin) / (logMax - logMin);
        }
        
        case DSPParamID::MIX:
            return mix_;
        
        case DSPParamID::BYPASS:
            return bypassed_ ? 1.0f : 0.0f;
        
        default:
            return 0.0f;
    }
}

void DelayModule::setTime(float timeMs)
{
    timeMs_ = std::clamp(timeMs, 1.0f, 2000.0f);
}

void DelayModule::setFeedback(float feedback)
{
    feedback_ = std::clamp(feedback, 0.0f, 0.95f);
}

void DelayModule::setFilterCutoff(float cutoff)
{
    filterCutoff_ = std::clamp(cutoff, 20.0f, 20000.0f);
    updateFilterCoefficient();
}

void DelayModule::setMix(float mix)
{
    mix_ = std::clamp(mix, 0.0f, 1.0f);
}

void DelayModule::updateFilterCoefficient()
{
    if (sampleRate_ > 0.0)
    {
        filterCoefficient_ = 1.0f - std::exp(-2.0f * 3.14159265359f * filterCutoff_ / 
                                              static_cast<float>(sampleRate_));
    }
}

} // namespace DSP
} // namespace Morfey
