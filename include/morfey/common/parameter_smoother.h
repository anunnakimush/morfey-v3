#pragma once

#include <cmath>

namespace Morfey {
namespace Common {

/**
 * Smooth parameter changes to avoid clicks/pops
 * Uses one-pole lowpass filter
 */
class ParameterSmoother
{
public:
    ParameterSmoother(float initialValue = 0.0f)
        : currentValue_(initialValue)
        , targetValue_(initialValue)
        , coefficient_(1.0f)
    {
    }
    
    /**
     * Set smoothing time in seconds
     */
    void setSmoothingTime(double sampleRate, float timeSeconds)
    {
        if (timeSeconds <= 0.0f)
        {
            coefficient_ = 1.0f;
            return;
        }
        
        // One-pole lowpass coefficient
        float samplesForSmooth = static_cast<float>(sampleRate) * timeSeconds;
        coefficient_ = 1.0f - std::exp(-1.0f / samplesForSmooth);
    }
    
    /**
     * Set target value (what we're smoothing towards)
     */
    void setTargetValue(float target)
    {
        targetValue_ = target;
    }
    
    /**
     * Get next smoothed sample
     */
    float getNextValue()
    {
        currentValue_ += (targetValue_ - currentValue_) * coefficient_;
        return currentValue_;
    }
    
    /**
     * Skip smoothing and jump to target immediately
     */
    void snapToTarget()
    {
        currentValue_ = targetValue_;
    }
    
    /**
     * Reset to value
     */
    void reset(float value)
    {
        currentValue_ = value;
        targetValue_ = value;
    }
    
    float getCurrentValue() const { return currentValue_; }
    float getTargetValue() const { return targetValue_; }
    bool isSmoothing() const 
    { 
        return std::abs(currentValue_ - targetValue_) > 0.0001f; 
    }
    
private:
    float currentValue_;
    float targetValue_;
    float coefficient_;
};

} // namespace Common
} // namespace Morfey
