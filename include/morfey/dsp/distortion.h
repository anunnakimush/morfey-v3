#pragma once

#include "morfey/dsp/dsp_module.h"
#include "morfey/common/parameter_smoother.h"
#include <cmath>
#include <algorithm>

namespace Morfey {
namespace DSP {

/**
 * Types of distortion algorithms
 */
enum class DistortionType
{
    TAPE,    // Soft tape saturation (tanh)
    TUBE,    // Asymmetric tube saturation
    FOLD     // Wave folding distortion
};

/**
 * Distortion/Saturation module
 * Provides various distortion algorithms for creative sound shaping
 */
class DistortionModule : public DSPModule
{
public:
    DistortionModule();
    ~DistortionModule() override = default;

    void prepare(double sampleRate, int maxBlockSize) override;
    void reset() override;
    void process(Common::AudioBuffer<float>& buffer) override;
    
    void setParameter(int index, float value) override;
    float getParameter(int index) const override;
    
    std::string getName() const override { return "Distortion"; }

    // Specific parameter setters
    void setDrive(float drive);      // 1.0 - 10.0
    void setMix(float mix);          // 0.0 - 1.0
    void setType(DistortionType type);

private:
    // Parameters
    float drive_;           // 1.0 - 10.0
    float mix_;             // 0.0 - 1.0 (dry/wet)
    DistortionType type_;
    
    // Parameter smoothing (15ms for drive)
    Common::ParameterSmoother driveSmoother_;
};

} // namespace DSP
} // namespace Morfey
