#pragma once

#include "public.sdk/source/vst/vsteditcontroller.h"

namespace Morfey {
namespace Vst3 {

class MorfeyController : public Steinberg::Vst::EditController
{
public:
    MorfeyController();
    ~MorfeyController() override;

    // EditController overrides
    Steinberg::tresult PLUGIN_API initialize(Steinberg::FUnknown* context) override;
    Steinberg::tresult PLUGIN_API terminate() override;
    
    Steinberg::IPlugView* PLUGIN_API createView(Steinberg::FIDString name) override;
    
    Steinberg::tresult PLUGIN_API setParamNormalized(Steinberg::Vst::ParamID id, 
        Steinberg::Vst::ParamValue value) override;
    
    Steinberg::tresult PLUGIN_API getParamStringByValue(Steinberg::Vst::ParamID id, 
        Steinberg::Vst::ParamValue valueNormalized, 
        Steinberg::Vst::String128 string) override;
    
    Steinberg::tresult PLUGIN_API setState(Steinberg::IBStream* state) override;
    Steinberg::tresult PLUGIN_API getState(Steinberg::IBStream* state) override;

    // Factory
    static Steinberg::FUnknown* createInstance(void*)
    {
        return (Steinberg::Vst::IEditController*)new MorfeyController();
    }

private:
    bool bypass = false;
};

} // namespace Vst3
} // namespace Morfey
