#pragma once

#include <vector>
#include <cstring>
#include <algorithm>

// SIMD support
#ifdef _MSC_VER
#include <intrin.h>
#define MORFEY_USE_SIMD 1
#elif defined(__GNUC__) || defined(__clang__)
#include <x86intrin.h>
#define MORFEY_USE_SIMD 1
#endif

namespace Morfey {
namespace Common {

/**
 * Multi-channel audio buffer for DSP processing
 * Template class supporting float and double types
 */
template<typename SampleType>
class AudioBuffer
{
public:
    /**
     * Constructor
     * @param numChannels Number of audio channels
     * @param numSamples Number of samples per channel
     */
    AudioBuffer(int numChannels = 0, int numSamples = 0)
        : numChannels_(numChannels)
        , numSamples_(0)  // Инициализация в 0
    {
        if (numChannels > 0 && numSamples > 0)
        {
            allocate(numChannels, numSamples);
        }
    }

    /**
     * Destructor
     */
    ~AudioBuffer() = default;

    /**
     * Allocate buffer memory
     */
    void allocate(int numChannels, int numSamples)
    {
        numChannels_ = numChannels;
        numSamples_ = numSamples;
        
        channels_.resize(numChannels);
        for (auto& channel : channels_)
        {
            channel.resize(numSamples, SampleType(0));
        }
    }
    
    /**
     * Set number of active samples (without reallocation)
     * Used for variable block sizes
     */
    void setNumSamples(int numSamples)
    {
        // Safety check: don't set if channels not allocated
        if (!channels_.empty() && numSamples >= 0 && numSamples <= static_cast<int>(channels_[0].size()))
        {
            numSamples_ = numSamples;
        }
    }

    /**
     * Clear all samples to zero
     */
    void clear()
    {
        for (auto& channel : channels_)
        {
            std::fill(channel.begin(), channel.end(), SampleType(0));
        }
    }

    /**
     * Clear specific channel to zero
     */
    void clear(int channelIndex)
    {
        if (channelIndex >= 0 && channelIndex < numChannels_)
        {
            std::fill(channels_[channelIndex].begin(), channels_[channelIndex].end(), SampleType(0));
        }
    }

    /**
     * Copy samples from source to this buffer (SIMD optimized for float)
     * @param channelIndex Target channel index
     * @param source Source data pointer
     * @param numSamples Number of samples to copy
     */
    void copyFrom(int channelIndex, const SampleType* source, int numSamples)
    {
        if (channelIndex >= 0 && channelIndex < numChannels_ && source != nullptr)
        {
            int samplesToCopy = std::min(numSamples, numSamples_);
            SampleType* dest = channels_[channelIndex].data();
            
#if defined(MORFEY_USE_SIMD)
            // Используем if constexpr для compile-time branching
            if constexpr (std::is_same<SampleType, float>::value)
            {
                int simdSamples = (samplesToCopy / 4) * 4;
                
                for (int i = 0; i < simdSamples; i += 4)
                {
                    __m128 samples = _mm_loadu_ps(&source[i]);
                    _mm_storeu_ps(&dest[i], samples);
                }
                
                // Scalar fallback для оставшихся сэмплов
                for (int i = simdSamples; i < samplesToCopy; ++i)
                {
                    dest[i] = source[i];
                }
            }
            else
            {
                // Scalar fallback для non-float типов
                std::memcpy(dest, source, samplesToCopy * sizeof(SampleType));
            }
#else
            std::memcpy(dest, source, samplesToCopy * sizeof(SampleType));
#endif // MORFEY_USE_SIMD
        }
    }

    /**
     * Add (mix) samples from source to this buffer (SIMD optimized for float)
     * @param channelIndex Target channel index
     * @param source Source data pointer
     * @param numSamples Number of samples to add
     */
    void addFrom(int channelIndex, const SampleType* source, int numSamples)
    {
        if (channelIndex >= 0 && channelIndex < numChannels_ && source != nullptr)
        {
            int samplesToAdd = std::min(numSamples, numSamples_);
            SampleType* dest = channels_[channelIndex].data();
            
#if defined(MORFEY_USE_SIMD)
            if constexpr (std::is_same<SampleType, float>::value)
            {
                int simdSamples = (samplesToAdd / 4) * 4;
                
                for (int i = 0; i < simdSamples; i += 4)
                {
                    __m128 destSamples = _mm_loadu_ps(&dest[i]);
                    __m128 srcSamples = _mm_loadu_ps(&source[i]);
                    destSamples = _mm_add_ps(destSamples, srcSamples);
                    _mm_storeu_ps(&dest[i], destSamples);
                }
                
                // Scalar fallback для оставшихся сэмплов
                for (int i = simdSamples; i < samplesToAdd; ++i)
                    dest[i] += source[i];
            }
            else
            {
                // Scalar fallback для non-float типов
                for (int i = 0; i < samplesToAdd; ++i)
                    dest[i] += source[i];
            }
#else
            for (int i = 0; i < samplesToAdd; ++i)
            {
                dest[i] += source[i];
            }
#endif // MORFEY_USE_SIMD
        }
    }

    /**
     * Apply gain to specific channel (SIMD optimized for float)
     * @param channelIndex Target channel index
     * @param gain Gain multiplier
     */
    void applyGain(int channelIndex, SampleType gain)
    {
        if (channelIndex >= 0 && channelIndex < numChannels_)
        {
            SampleType* data = channels_[channelIndex].data();
            
#if defined(MORFEY_USE_SIMD)
            if constexpr (std::is_same<SampleType, float>::value)
            {
                int simdSamples = (numSamples_ / 4) * 4;
                __m128 gainVec = _mm_set1_ps(gain);
                
                for (int i = 0; i < simdSamples; i += 4)
                {
                    __m128 samples = _mm_loadu_ps(&data[i]);
                    samples = _mm_mul_ps(samples, gainVec);
                    _mm_storeu_ps(&data[i], samples);
                }
                
                // Scalar fallback для остатка
                for (int i = simdSamples; i < numSamples_; ++i)
                    data[i] *= gain;
            }
            else
            {
                // Scalar fallback для non-float типов
                for (int i = 0; i < numSamples_; ++i)
                    data[i] *= gain;
            }
#else
            for (int i = 0; i < numSamples_; ++i)
            {
                data[i] *= gain;
            }
#endif // MORFEY_USE_SIMD
        }
    }

    /**
     * Apply gain to all channels
     * @param gain Gain multiplier
     */
    void applyGain(SampleType gain)
    {
        for (int ch = 0; ch < numChannels_; ++ch)
        {
            applyGain(ch, gain);
        }
    }

    /**
     * Get write pointer to channel data
     * @param channelIndex Channel index
     * @return Pointer to writable sample data
     */
    SampleType* getWritePointer(int channelIndex)
    {
        if (channelIndex >= 0 && channelIndex < numChannels_)
        {
            return channels_[channelIndex].data();
        }
        return nullptr;
    }

    /**
     * Get read-only pointer to channel data
     * @param channelIndex Channel index
     * @return Pointer to read-only sample data
     */
    const SampleType* getReadPointer(int channelIndex) const
    {
        if (channelIndex >= 0 && channelIndex < numChannels_)
        {
            return channels_[channelIndex].data();
        }
        return nullptr;
    }

    /**
     * Get number of channels
     */
    int getNumChannels() const { return numChannels_; }

    /**
     * Get number of samples per channel
     */
    int getNumSamples() const { return numSamples_; }

private:
    int numChannels_;
    int numSamples_;
    std::vector<std::vector<SampleType>> channels_;
};

} // namespace Common
} // namespace Morfey
