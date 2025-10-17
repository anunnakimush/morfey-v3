#pragma once

#include "public.sdk/source/vst/vstaudioeffect.h"
#include "morfey/engine/audio_engine.h"
#include "morfey/common/audio_buffer.h"
#include <memory>

namespace Morfey {
namespace Vst3 {

class MorfeyProcessor : public Steinberg::Vst::AudioEffect
{
public:
    MorfeyProcessor();
    ~MorfeyProcessor() override;

    // AudioEffect overrides
    Steinberg::tresult PLUGIN_API initialize(Steinberg::FUnknown* context) override;
    Steinberg::tresult PLUGIN_API terminate() override;
    Steinberg::tresult PLUGIN_API setActive(Steinberg::TBool state) override;
    Steinberg::tresult PLUGIN_API process(Steinberg::Vst::ProcessData& data) override;
    Steinberg::tresult PLUGIN_API setupProcessing(Steinberg::Vst::ProcessSetup& setup) override;
    
    Steinberg::tresult PLUGIN_API setState(Steinberg::IBStream* state) override;
    Steinberg::tresult PLUGIN_API getState(Steinberg::IBStream* state) override;

    // Factory
    static Steinberg::FUnknown* createInstance(void*)
    {
        return (Steinberg::Vst::IAudioProcessor*)new MorfeyProcessor();
    }

private:
    double sampleRate = 44100.0;
    Steinberg::int32 maxSamplesPerBlock = 1024;
    
    // Audio Engine
    Engine::AudioEngine audioEngine_;
    Common::AudioBuffer<float> audioBuffer_;
    
    // Node IDs for DSP modules
    int distortionNodeId_ = -1;
    int toneShaperNodeId_ = -1;
    int delayNodeId_ = -1;
    int reverbNodeId_ = -1;
    
    // State
    bool bypassState_ = false;
};

} // namespace Vst3
} // namespace Morfey
