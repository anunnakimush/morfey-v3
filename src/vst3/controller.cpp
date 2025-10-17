#include "morfey/vst3/controller.h"
#include "morfey/vst3/param_ids.h"
#include "base/source/fstreamer.h"
#include "pluginterfaces/base/ibstream.h"

namespace Morfey {
namespace Vst3 {

using namespace Steinberg;
using namespace Steinberg::Vst;

MorfeyController::MorfeyController()
{
}

MorfeyController::~MorfeyController()
{
}

tresult PLUGIN_API MorfeyController::initialize(FUnknown* context)
{
    tresult result = EditController::initialize(context);
    if (result != kResultOk)
        return result;

    // === Global ===
    parameters.addParameter(STR16("Bypass"), nullptr, 1, 0,
        ParameterInfo::kCanAutomate | ParameterInfo::kIsBypass, kBypass);

    // === Distortion ===
    parameters.addParameter(STR16("Drive"), STR16(""), 0, 0.2222, // default = 3.0 (normalized)
        ParameterInfo::kCanAutomate, kDistortionDrive);
    
    parameters.addParameter(STR16("Dist Mix"), STR16("%"), 0, 0.7,
        ParameterInfo::kCanAutomate, kDistortionMix);
    
    auto* distTypeParam = new StringListParameter(STR16("Dist Type"), kDistortionType, nullptr,
        ParameterInfo::kCanAutomate | ParameterInfo::kIsList);
    distTypeParam->appendString(STR16("Tape"));
    distTypeParam->appendString(STR16("Tube"));
    distTypeParam->appendString(STR16("Fold"));
    parameters.addParameter(distTypeParam);

    // === ToneShaper ===
    parameters.addParameter(STR16("Tilt"), STR16("dB"), 0, 0.5, // -12 to +12, default 0
        ParameterInfo::kCanAutomate, kToneShaperTilt);
    
    parameters.addParameter(STR16("Tone Resonance"), STR16("%"), 0, 0.3,
        ParameterInfo::kCanAutomate, kToneShaperResonance);
    
    parameters.addParameter(STR16("Smoothness"), STR16("%"), 0, 0.5,
        ParameterInfo::kCanAutomate, kToneShaperSmoothness);
    
    parameters.addParameter(STR16("Tone Mix"), STR16("%"), 0, 1.0,
        ParameterInfo::kCanAutomate, kToneShaperMix);

    // === Delay ===
    parameters.addParameter(STR16("Delay Time"), STR16("ms"), 0, 0.25, // 0-2000ms, default 500ms
        ParameterInfo::kCanAutomate, kDelayTime);
    
    parameters.addParameter(STR16("Delay Feedback"), STR16("%"), 0, 0.3,
        ParameterInfo::kCanAutomate, kDelayFeedback);
    
    parameters.addParameter(STR16("Delay Mix"), STR16("%"), 0, 0.3,
        ParameterInfo::kCanAutomate, kDelayMix);

    // === Reverb ===
    parameters.addParameter(STR16("Reverb Size"), STR16("%"), 0, 0.5,
        ParameterInfo::kCanAutomate, kReverbSize);
    
    parameters.addParameter(STR16("Reverb Decay"), STR16("s"), 0, 0.2, // 0.1-10s, default ~2s
        ParameterInfo::kCanAutomate, kReverbDecay);
    
    parameters.addParameter(STR16("Reverb Damping"), STR16("%"), 0, 0.5,
        ParameterInfo::kCanAutomate, kReverbDamping);
    
    parameters.addParameter(STR16("Reverb Mix"), STR16("%"), 0, 0.3,
        ParameterInfo::kCanAutomate, kReverbMix);

    return kResultOk;
}

tresult PLUGIN_API MorfeyController::terminate()
{
    return EditController::terminate();
}

IPlugView* PLUGIN_API MorfeyController::createView(FIDString name)
{
    // Пока без GUI
    return nullptr;
}

tresult PLUGIN_API MorfeyController::setParamNormalized(Steinberg::Vst::ParamID id, ParamValue value)
{
    tresult result = EditController::setParamNormalized(id, value);
    
    if (id == kBypass)
    {
        bypass = value > 0.5;
    }

    return result;
}

tresult PLUGIN_API MorfeyController::getParamStringByValue(Steinberg::Vst::ParamID id, 
    ParamValue valueNormalized, String128 string)
{
    return EditController::getParamStringByValue(id, valueNormalized, string);
}

tresult PLUGIN_API MorfeyController::setState(IBStream* state)
{
    if (!state)
        return kResultFalse;
    
    IBStreamer streamer(state, kLittleEndian);
    int32 bypassInt = 0;
    
    if (!streamer.readInt32(bypassInt))
        return kResultFalse;
    
    bypass = (bypassInt != 0);
    setParamNormalized(kBypass, bypass ? 1.0 : 0.0);
    
    return kResultOk;
}

tresult PLUGIN_API MorfeyController::getState(IBStream* state)
{
    if (!state)
        return kResultFalse;
    
    IBStreamer streamer(state, kLittleEndian);
    int32 bypassInt = bypass ? 1 : 0;
    
    if (!streamer.writeInt32(bypassInt))
        return kResultFalse;
    
    return kResultOk;
}

} // namespace Vst3
} // namespace Morfey
