#include "morfey/dsp/distortion.h"
#include <algorithm>
#include <cmath>

#ifdef MORFEY_USE_SIMD
#include <immintrin.h>
#endif

namespace {

/**
 * Fast tanh approximation using rational function (Pade approximation)
 * ~5x faster than std::tanh with <1% error in [-3, 3] range
 */
inline float fastTanh(float x)
{
    if (x < -3.0f) return -1.0f;
    if (x > 3.0f) return 1.0f;
    
    float x2 = x * x;
    float numerator = x * (135135.0f + x2 * (17325.0f + x2 * (378.0f + x2)));
    float denominator = 135135.0f + x2 * (62370.0f + x2 * (3150.0f + x2 * 28.0f));
    return numerator / denominator;
}

#ifdef MORFEY_USE_SIMD
// SIMD version for 4 samples
inline __m128 fastTanh_ps(__m128 x)
{
    __m128 minVal = _mm_set1_ps(-3.0f);
    __m128 maxVal = _mm_set1_ps(3.0f);
    x = _mm_max_ps(minVal, _mm_min_ps(maxVal, x));
    
    __m128 x2 = _mm_mul_ps(x, x);
    
    // Numerator
    __m128 num = _mm_set1_ps(1.0f);
    num = _mm_mul_ps(num, x2);
    num = _mm_add_ps(num, _mm_set1_ps(378.0f));
    num = _mm_mul_ps(num, x2);
    num = _mm_add_ps(num, _mm_set1_ps(17325.0f));
    num = _mm_mul_ps(num, x2);
    num = _mm_add_ps(num, _mm_set1_ps(135135.0f));
    num = _mm_mul_ps(num, x);
    
    // Denominator
    __m128 den = _mm_set1_ps(28.0f);
    den = _mm_mul_ps(den, x2);
    den = _mm_add_ps(den, _mm_set1_ps(3150.0f));
    den = _mm_mul_ps(den, x2);
    den = _mm_add_ps(den, _mm_set1_ps(62370.0f));
    den = _mm_mul_ps(den, x2);
    den = _mm_add_ps(den, _mm_set1_ps(135135.0f));
    
    return _mm_div_ps(num, den);
}
#endif

} // anonymous namespace

namespace Morfey {
namespace DSP {

DistortionModule::DistortionModule()
    : DSPModule()
    , drive_(2.0f)
    , mix_(0.5f)
    , type_(DistortionType::TAPE)
    , driveSmoother_(2.0f)  // Initialize with current drive
{
}

void DistortionModule::prepare(double sampleRate, int maxBlockSize)
{
    DSPModule::prepare(sampleRate, maxBlockSize);
    driveSmoother_.setSmoothingTime(sampleRate, 0.015f);  // 15ms
}

void DistortionModule::reset()
{
    driveSmoother_.reset(drive_);
}

void DistortionModule::process(Common::AudioBuffer<float>& buffer)
{
    if (bypassed_)
        return;

    int numChannels = buffer.getNumChannels();
    int numSamples = buffer.getNumSamples();

    for (int channel = 0; channel < numChannels; ++channel)
    {
        float* channelData = buffer.getWritePointer(channel);

        for (int sample = 0; sample < numSamples; ++sample)
        {
            float input = channelData[sample];
            
            // Применяем smoothing к drive
            float currentDrive = driveSmoother_.getNextValue();
            
            // Process с текущим drive
            float driven = input * currentDrive;
            float output;
            
            switch (type_)
            {
                case DistortionType::TAPE:
                    output = fastTanh(driven);
                    break;
                case DistortionType::TUBE:
                    output = driven > 0.0f ? fastTanh(driven * 1.5f) : fastTanh(driven * 0.7f);
                    break;
                case DistortionType::FOLD:
                {
                    float x = driven;
                    while (x > 1.0f) x = 2.0f - x;
                    while (x < -1.0f) x = -2.0f - x;
                    output = x;
                    break;
                }
                default:
                    output = driven;
            }
            
            // Dry/Wet mix
            channelData[sample] = input * (1.0f - mix_) + output * mix_;
        }
    }
}

void DistortionModule::setParameter(int index, float value)
{
    value = std::clamp(value, 0.0f, 1.0f);

    switch (static_cast<DSPParamID>(index))
    {
        case DSPParamID::DRIVE:
            setDrive(1.0f + value * 9.0f); // 1.0 - 10.0
            break;
        
        case DSPParamID::MIX:
            setMix(value);
            break;
        
        case DSPParamID::TYPE:
        {
            int typeIndex = static_cast<int>(value * 2.999f); // 0, 1, or 2
            setType(static_cast<DistortionType>(typeIndex));
            break;
        }
        
        case DSPParamID::BYPASS:
            setBypassed(value > 0.5f);
            break;
        
        default:
            break;
    }
}

float DistortionModule::getParameter(int index) const
{
    switch (static_cast<DSPParamID>(index))
    {
        case DSPParamID::DRIVE:
            return (drive_ - 1.0f) / 9.0f;
        
        case DSPParamID::MIX:
            return mix_;
        
        case DSPParamID::TYPE:
            return static_cast<float>(static_cast<int>(type_)) / 2.0f;
        
        case DSPParamID::BYPASS:
            return bypassed_ ? 1.0f : 0.0f;
        
        default:
            return 0.0f;
    }
}

void DistortionModule::setDrive(float drive)
{
    drive_ = std::clamp(drive, 1.0f, 10.0f);
    driveSmoother_.setTargetValue(drive_);
}

void DistortionModule::setMix(float mix)
{
    mix_ = std::clamp(mix, 0.0f, 1.0f);
}

void DistortionModule::setType(DistortionType type)
{
    type_ = type;
}

} // namespace DSP
} // namespace Morfey
