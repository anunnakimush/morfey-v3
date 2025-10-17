#include "morfey/dsp/tone_shaper.h"
#include <algorithm>
#include <cmath>

namespace Morfey {
namespace DSP {

// ============================================================================
// StateVariableFilter Implementation
// ============================================================================

StateVariableFilter::StateVariableFilter()
    : sampleRate_(44100.0)
    , frequency_(1000.0f)
    , q_(0.707f)
    , g_(0.0f)
    , k_(0.0f)
    , a1_(0.0f), a2_(0.0f), a3_(0.0f)
    , ic1eq_(0.0f), ic2eq_(0.0f)
{
}

void StateVariableFilter::prepare(double sampleRate)
{
    sampleRate_ = sampleRate;
    updateCoefficients();
}

void StateVariableFilter::reset()
{
    ic1eq_ = 0.0f;
    ic2eq_ = 0.0f;
}

void StateVariableFilter::setFrequency(float frequency)
{
    frequency_ = std::clamp(frequency, 20.0f, 20000.0f);
    updateCoefficients();
}

void StateVariableFilter::setQ(float q)
{
    q_ = std::clamp(q, 0.5f, 10.0f);
    updateCoefficients();
}

void StateVariableFilter::updateCoefficients()
{
    g_ = std::tan(3.14159265359f * frequency_ / static_cast<float>(sampleRate_));
    k_ = 1.0f / q_;
    a1_ = 1.0f / (1.0f + g_ * (g_ + k_));
    a2_ = g_ * a1_;
    a3_ = g_ * a2_;
}

void StateVariableFilter::process(float input, float& lowpass, float& highpass, float& bandpass)
{
    float v3 = input - ic2eq_;
    float v1 = a1_ * ic1eq_ + a2_ * v3;
    float v2 = ic2eq_ + a2_ * ic1eq_ + a3_ * v3;
    
    ic1eq_ = 2.0f * v1 - ic1eq_;
    ic2eq_ = 2.0f * v2 - ic2eq_;
    
    lowpass = v2;
    bandpass = v1;
    highpass = input - k_ * v1 - v2;
}

// ============================================================================
// BiquadFilter Implementation
// ============================================================================

BiquadFilter::BiquadFilter()
    : sampleRate_(44100.0)
    , b0_(1.0f), b1_(0.0f), b2_(0.0f)
    , a1_(0.0f), a2_(0.0f)
    , z1_(0.0f), z2_(0.0f)
{
}

void BiquadFilter::prepare(double sampleRate)
{
    sampleRate_ = sampleRate;
}

void BiquadFilter::reset()
{
    z1_ = 0.0f;
    z2_ = 0.0f;
}

void BiquadFilter::setLowShelf(float frequency, float gainDB)
{
    float A = std::pow(10.0f, gainDB / 40.0f);
    float w0 = 2.0f * 3.14159265359f * frequency / static_cast<float>(sampleRate_);
    float cosw0 = std::cos(w0);
    float sinw0 = std::sin(w0);
    float alpha = sinw0 / 2.0f * std::sqrt((A + 1.0f / A) * (1.0f / 0.707f - 1.0f) + 2.0f);
    
    float a0 = (A + 1.0f) + (A - 1.0f) * cosw0 + 2.0f * std::sqrt(A) * alpha;
    b0_ = (A * ((A + 1.0f) - (A - 1.0f) * cosw0 + 2.0f * std::sqrt(A) * alpha)) / a0;
    b1_ = (2.0f * A * ((A - 1.0f) - (A + 1.0f) * cosw0)) / a0;
    b2_ = (A * ((A + 1.0f) - (A - 1.0f) * cosw0 - 2.0f * std::sqrt(A) * alpha)) / a0;
    a1_ = (-2.0f * ((A - 1.0f) + (A + 1.0f) * cosw0)) / a0;
    a2_ = ((A + 1.0f) + (A - 1.0f) * cosw0 - 2.0f * std::sqrt(A) * alpha) / a0;
}

void BiquadFilter::setHighShelf(float frequency, float gainDB)
{
    float A = std::pow(10.0f, gainDB / 40.0f);
    float w0 = 2.0f * 3.14159265359f * frequency / static_cast<float>(sampleRate_);
    float cosw0 = std::cos(w0);
    float sinw0 = std::sin(w0);
    float alpha = sinw0 / 2.0f * std::sqrt((A + 1.0f / A) * (1.0f / 0.707f - 1.0f) + 2.0f);
    
    float a0 = (A + 1.0f) - (A - 1.0f) * cosw0 + 2.0f * std::sqrt(A) * alpha;
    b0_ = (A * ((A + 1.0f) + (A - 1.0f) * cosw0 + 2.0f * std::sqrt(A) * alpha)) / a0;
    b1_ = (-2.0f * A * ((A - 1.0f) + (A + 1.0f) * cosw0)) / a0;
    b2_ = (A * ((A + 1.0f) + (A - 1.0f) * cosw0 - 2.0f * std::sqrt(A) * alpha)) / a0;
    a1_ = (2.0f * ((A - 1.0f) - (A + 1.0f) * cosw0)) / a0;
    a2_ = ((A + 1.0f) - (A - 1.0f) * cosw0 - 2.0f * std::sqrt(A) * alpha) / a0;
}

float BiquadFilter::process(float input)
{
    float output = b0_ * input + z1_;
    z1_ = b1_ * input - a1_ * output + z2_;
    z2_ = b2_ * input - a2_ * output;
    return output;
}

// ============================================================================
// OnePoleFilter Implementation
// ============================================================================

OnePoleFilter::OnePoleFilter()
    : sampleRate_(44100.0)
    , cutoff_(10000.0f)
    , coefficient_(0.0f)
    , state_(0.0f)
{
}

void OnePoleFilter::prepare(double sampleRate)
{
    sampleRate_ = sampleRate;
    setCutoff(cutoff_);
}

void OnePoleFilter::reset()
{
    state_ = 0.0f;
}

void OnePoleFilter::setCutoff(float frequency)
{
    cutoff_ = std::clamp(frequency, 20.0f, 20000.0f);
    coefficient_ = 1.0f - std::exp(-2.0f * 3.14159265359f * cutoff_ / static_cast<float>(sampleRate_));
}

float OnePoleFilter::process(float input)
{
    state_ += coefficient_ * (input - state_);
    return state_;
}

// ============================================================================
// ToneShaperModule Implementation
// ============================================================================

ToneShaperModule::ToneShaperModule()
    : DSPModule()
    , tilt_(0.0f)
    , resonance_(0.0f)
    , smoothness_(0.5f)
    , mix_(1.0f)  // Default 100% wet
    , tiltSmoother_(0.0f)      // Initialize with current tilt
    , resonanceSmoother_(0.0f) // Initialize with current resonance
{
}

void ToneShaperModule::prepare(double sampleRate, int maxBlockSize)
{
    DSPModule::prepare(sampleRate, maxBlockSize);
    
    // Prepare all filters
    for (int ch = 0; ch < 2; ++ch)
    {
        lowShelfFilters_[ch].prepare(sampleRate);
        highShelfFilters_[ch].prepare(sampleRate);
        resonantFilters_[ch].prepare(sampleRate);
        smoothnessFilters_[ch].prepare(sampleRate);
    }
    
    // Initialize smoothers
    tiltSmoother_.setSmoothingTime(sampleRate, 0.030f);      // 30ms
    resonanceSmoother_.setSmoothingTime(sampleRate, 0.030f); // 30ms
    
    // Initialize filter parameters
    setTilt(tilt_);
    setResonance(resonance_);
    setSmoothness(smoothness_);
}

void ToneShaperModule::reset()
{
    for (int ch = 0; ch < 2; ++ch)
    {
        lowShelfFilters_[ch].reset();
        highShelfFilters_[ch].reset();
        resonantFilters_[ch].reset();
        smoothnessFilters_[ch].reset();
    }
    
    tiltSmoother_.reset(tilt_);
    resonanceSmoother_.reset(resonance_);
}

void ToneShaperModule::process(Common::AudioBuffer<float>& buffer)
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
            
            // Get smoothed parameters
            float smoothedTilt = tiltSmoother_.getNextValue();
            float smoothedResonance = resonanceSmoother_.getNextValue();
            
            // Temporarily update parameters for processing
            float originalTilt = tilt_;
            float originalResonance = resonance_;
            tilt_ = smoothedTilt;
            resonance_ = smoothedResonance;
            
            // Update filters if parameters changed significantly
            static float lastTilt = 0.0f;
            static float lastResonance = 0.0f;
            if (std::abs(smoothedTilt - lastTilt) > 0.01f)
            {
                setTilt(smoothedTilt);
                lastTilt = smoothedTilt;
            }
            if (std::abs(smoothedResonance - lastResonance) > 0.01f)
            {
                setResonance(smoothedResonance);
                lastResonance = smoothedResonance;
            }
            
            float output = input;
            
            // Apply tilt (shelving filters)
            output = lowShelfFilters_[channel].process(output);
            output = highShelfFilters_[channel].process(output);
            
            // Apply resonance if enabled
            if (resonance_ > 0.01f)
            {
                float lp, hp, bp;
                resonantFilters_[channel].process(output, lp, hp, bp);
                output = lp + bp * resonance_ * 0.5f; // Mix in bandpass for resonance
            }
            
            // Apply smoothness filter
            output = smoothnessFilters_[channel].process(output);
            
            // Restore original parameters
            tilt_ = originalTilt;
            resonance_ = originalResonance;
            
            // Dry/Wet mix
            channelData[sample] = input * (1.0f - mix_) + output * mix_;
        }
    }
}

void ToneShaperModule::setParameter(int index, float value)
{
    value = std::clamp(value, 0.0f, 1.0f);
    
    switch (static_cast<DSPParamID>(index))
    {
        case DSPParamID::TILT:
            setTilt(-24.0f + value * 48.0f); // -24 to +24 dB/oct
            break;
        
        case DSPParamID::RESONANCE:
            setResonance(value);
            break;
        
        case DSPParamID::SMOOTHNESS:
            setSmoothness(value);
            break;
        
        case DSPParamID::BYPASS:
            setBypassed(value > 0.5f);
            break;
        
        default:
            break;
    }
}

float ToneShaperModule::getParameter(int index) const
{
    switch (static_cast<DSPParamID>(index))
    {
        case DSPParamID::TILT:
            return (tilt_ + 24.0f) / 48.0f;
        
        case DSPParamID::RESONANCE:
            return resonance_;
        
        case DSPParamID::SMOOTHNESS:
            return smoothness_;
        
        case DSPParamID::BYPASS:
            return bypassed_ ? 1.0f : 0.0f;
        
        default:
            return 0.0f;
    }
}

void ToneShaperModule::setTilt(float tilt)
{
    tilt_ = std::clamp(tilt, -24.0f, 24.0f);
    tiltSmoother_.setTargetValue(tilt_);
    
    // Configure shelving filters based on tilt
    // Positive tilt = boost highs, cut lows
    // Negative tilt = boost lows, cut highs
    for (int ch = 0; ch < 2; ++ch)
    {
        lowShelfFilters_[ch].setLowShelf(100.0f, -tilt_ * 0.5f);
        highShelfFilters_[ch].setHighShelf(10000.0f, tilt_ * 0.5f);
    }
}

void ToneShaperModule::setResonance(float resonance)
{
    resonance_ = std::clamp(resonance, 0.0f, 1.0f);
    resonanceSmoother_.setTargetValue(resonance_);
    
    // Update resonant filter Q
    float q = 0.5f + resonance_ * 4.5f; // Q from 0.5 to 5.0
    for (int ch = 0; ch < 2; ++ch)
    {
        resonantFilters_[ch].setQ(q);
        resonantFilters_[ch].setFrequency(1000.0f + resonance_ * 3000.0f); // 1k-4kHz
    }
}

void ToneShaperModule::setSmoothness(float smoothness)
{
    smoothness_ = std::clamp(smoothness, 0.0f, 1.0f);
    
    // Update smoothness filter cutoff (inverse: more smoothness = lower cutoff)
    float cutoff = 20000.0f - smoothness_ * 19000.0f; // 20kHz down to 1kHz
    for (int ch = 0; ch < 2; ++ch)
    {
        smoothnessFilters_[ch].setCutoff(cutoff);
    }
}

void ToneShaperModule::setMix(float mix)
{
    mix_ = std::clamp(mix, 0.0f, 1.0f);
}

} // namespace DSP
} // namespace Morfey
