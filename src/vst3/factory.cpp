#include "morfey/vst3/processor.h"
#include "morfey/vst3/controller.h"
#include "morfey/utils/logger.h"
#include "public.sdk/source/main/pluginfactory.h"

#define stringPluginName "MORFEY v3"

using namespace Steinberg;
using namespace Steinberg::Vst;
using namespace Morfey::Vst3;

// Processor GUID: {12345678-1234-1234-1234-123456789ABC}
const Steinberg::FUID kMorfeyProcessorUID(0x12345678, 0x12345678, 0x12345678, 0x12345678);

// Controller GUID: {12345678-1234-1234-1234-123456789ABD}
const Steinberg::FUID kMorfeyControllerUID(0x12345678, 0x12345678, 0x12345678, 0x12345679);

//------------------------------------------------------------------------
BEGIN_FACTORY_DEF("Morfey Audio", 
                  "https://morfey.audio", 
                  "mailto:info@morfey.audio")

    // Initialize logger on first factory access
    static bool logger_initialized = false;
    if (!logger_initialized) {
        Morfey::Utils::InitMorfeyLogger();
        logger_initialized = true;
        MORFEY_LOG_INFO("VST3 Factory created");
    }

    //---Processor Class---
    DEF_CLASS2(INLINE_UID_FROM_FUID(kMorfeyProcessorUID),
               PClassInfo::kManyInstances,
               kVstAudioEffectClass,
               stringPluginName,
               Vst::kDistributable,
               Vst::PlugType::kFx,
               "1.0.0",
               kVstVersionString,
               MorfeyProcessor::createInstance)

    //---Controller Class---
    DEF_CLASS2(INLINE_UID_FROM_FUID(kMorfeyControllerUID),
               PClassInfo::kManyInstances,
               kVstComponentControllerClass,
               stringPluginName "Controller",
               0,
               "",
               "1.0.0",
               kVstVersionString,
               MorfeyController::createInstance)

END_FACTORY
