#pragma once

#include "morfey/common/audio_buffer.h"
#include "morfey/common/parameter_smoother.h"
#include <string>
#include <unordered_map>

namespace Morfey {
namespace DSP {

/**
 * Standard DSP parameter IDs
 */
enum class DSPParamID
{
    BYPASS = 0,
    MIX,
    GAIN,
    DRIVE,
    TYPE,
    TIME,
    FEEDBACK,
    SIZE,
    DECAY,
    DAMPING,
    TILT,
    RESONANCE,
    SMOOTHNESS,
    FILTER_CUTOFF
};

/**
 * Abstract base class for all DSP processing modules
 * Provides common interface for audio processing
 */
class DSPModule
{
public:
    DSPModule() 
        : sampleRate_(44100.0)
        , maxBlockSize_(512)
        , bypassed_(false)
    {
    }

    virtual ~DSPModule() = default;

    /**
     * Prepare module for processing
     * Called before processing starts or when sample rate changes
     * @param sampleRate Current sample rate in Hz
     * @param maxBlockSize Maximum number of samples per processing block
     */
    virtual void prepare(double sampleRate, int maxBlockSize)
    {
        sampleRate_ = sampleRate;
        maxBlockSize_ = maxBlockSize;
        
        // Initialize smoothers with 10ms smoothing time
        for (auto& pair : smoothers_)
        {
            pair.second.setSmoothingTime(sampleRate, 0.01f);
        }
    }

    /**
     * Reset module state (clear delays, filters, etc.)
     * Called when playback stops or starts
     */
    virtual void reset() = 0;

    /**
     * Process audio buffer
     * Main processing method - must be implemented by derived classes
     * @param buffer Audio buffer to process (in-place)
     */
    virtual void process(Common::AudioBuffer<float>& buffer) = 0;

    /**
     * Set parameter value
     * @param index Parameter index (can use DSPParamID)
     * @param value Normalized value (0.0 - 1.0)
     */
    virtual void setParameter(int index, float value) = 0;

    /**
     * Get parameter value
     * @param index Parameter index
     * @return Normalized value (0.0 - 1.0)
     */
    virtual float getParameter(int index) const = 0;

    /**
     * Set bypass state
     * @param shouldBypass True to bypass processing
     */
    void setBypassed(bool shouldBypass)
    {
        bypassed_ = shouldBypass;
    }

    /**
     * Check if module is bypassed
     * @return True if bypassed
     */
    bool isBypassed() const
    {
        return bypassed_;
    }

    /**
     * Get module name (for debugging/UI)
     * @return Module name string
     */
    virtual std::string getName() const = 0;

protected:
    /**
     * Get smoothed parameter value (call per-sample in process loop)
     */
    float getSmoothedParameter(int index)
    {
        auto it = smoothers_.find(index);
        if (it != smoothers_.end())
        {
            return it->second.getNextValue();
        }
        return 0.0f;
    }
    
    double sampleRate_;
    int maxBlockSize_;
    bool bypassed_;
    std::unordered_map<int, Common::ParameterSmoother> smoothers_;
};

} // namespace DSP
} // namespace Morfey
