#include "morfey/vst3/controller.h"
#include "morfey/vst3/plug_view.h"
#include "morfey/vst3/param_ids.h"
#include "morfey/utils/logger.h"
#include "base/source/fstreamer.h"
#include "pluginterfaces/base/ibstream.h"

namespace Morfey {
namespace Vst3 {

using namespace Steinberg;
using namespace Steinberg::Vst;

MorfeyController::MorfeyController()
{
    // Initialize logger (safe to call multiple times)
    Morfey::Utils::InitMorfeyLogger();
    MORFEY_LOG_INFO("MorfeyController() - Constructor");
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
    if (FIDStringsEqual(name, ViewType::kEditor)) {
        auto* view = new MorfeyPlugView(this);
        return view;
    }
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
    
    // Try to read GUI state as JSON string
    // New format: JSON for easy extensibility
    // Old format: raw floats (backward compatibility)
    
    // Peek next bytes to detect format
    int64 currentPos = 0;
    if (state->tell(&currentPos) == kResultOk) {
        float testFloat = 0.0f;
        if (streamer.readFloat(testFloat)) {
            // Old format detected - restore position and read old way
            state->seek(currentPos, IBStream::kIBSeekSet, nullptr);
            
            // Read old format (raw floats)
            float zoom, posX, posY, rotX, rotY, rotZ;
            if (streamer.readFloat(zoom) &&
                streamer.readFloat(posX) &&
                streamer.readFloat(posY) &&
                streamer.readFloat(rotX) &&
                streamer.readFloat(rotY) &&
                streamer.readFloat(rotZ)) {
                
                guiState.zoom = zoom;
                guiState.positionX = posX;
                guiState.positionY = posY;
                guiState.rotationX = rotX;
                guiState.rotationY = rotY;
                guiState.rotationZ = rotZ;
                
                MORFEY_LOG_INFO("MorfeyController::setState() - Restored GUI state (old format)");
                return kResultOk;
            }
        }
    }
    
    // Try new JSON format
    state->seek(currentPos, IBStream::kIBSeekSet, nullptr);
    
    char8 jsonStr[4096] = {0};
    if (streamer.readString8(jsonStr, 4096)) {
        try {
            auto json = nlohmann::json::parse(jsonStr);
            guiState.fromJson(json);
            
            MORFEY_LOG_INFO("MorfeyController::setState() - Restored GUI state from JSON: {}",
                           std::string(jsonStr).substr(0, 100)); // Log first 100 chars
            return kResultOk;
        } catch (const std::exception& e) {
            MORFEY_LOG_ERROR("MorfeyController::setState() - JSON parse error: {}", e.what());
        }
    }
    
    // If all fails, use defaults (not an error for backward compatibility)
    MORFEY_LOG_WARN("MorfeyController::setState() - No GUI state found, using defaults");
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
    
    // Save GUI state as JSON (new format)
    // Makes it easy to add parameters without breaking compatibility
    try {
        auto json = guiState.toJson();
        std::string jsonStr = json.dump();
        
        // Write JSON string
        if (!streamer.writeString8(jsonStr.c_str())) {
            MORFEY_LOG_ERROR("MorfeyController::getState() - Failed to write JSON string");
            return kResultFalse;
        }
        
        MORFEY_LOG_INFO("MorfeyController::getState() - Saved GUI state as JSON (version {}): {}",
                       guiState.version, jsonStr.substr(0, 100)); // Log first 100 chars
        
        return kResultOk;
        
    } catch (const std::exception& e) {
        MORFEY_LOG_ERROR("MorfeyController::getState() - JSON serialization error: {}", e.what());
        return kResultFalse;
    }
}

} // namespace Vst3
} // namespace Morfey
