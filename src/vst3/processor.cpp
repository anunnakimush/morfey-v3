#include "morfey/vst3/processor.h"
#include "morfey/vst3/param_ids.h"
#include "morfey/dsp/distortion.h"
#include "morfey/dsp/tone_shaper.h"
#include "morfey/dsp/delay.h"
#include "morfey/dsp/reverb.h"
#include "morfey/utils/logger.h"
#include "pluginterfaces/vst/ivstparameterchanges.h"
#include "base/source/fstreamer.h"
#include <cstring>

namespace Morfey {
namespace Vst3 {

using namespace Steinberg;
using namespace Steinberg::Vst;

MorfeyProcessor::MorfeyProcessor()
{
    // Initialize logger (safe to call multiple times)
    Morfey::Utils::InitMorfeyLogger();
    MORFEY_LOG_INFO("MorfeyProcessor() - Constructor");
    
    setControllerClass(FUID(0x12345678, 0x12345678, 0x12345678, 0x12345679));
    
    // Создаём тестовую цепочку: Distortion → ToneShaper → Delay → Reverb
    auto& graph = audioEngine_.getModuleGraph();
    
    distortionNodeId_ = graph.addNode(std::make_unique<DSP::DistortionModule>());
    toneShaperNodeId_ = graph.addNode(std::make_unique<DSP::ToneShaperModule>());
    delayNodeId_ = graph.addNode(std::make_unique<DSP::DelayModule>());
    reverbNodeId_ = graph.addNode(std::make_unique<DSP::ReverbModule>());
    
    // Цепочка: Distortion → ToneShaper → Delay → Reverb
    graph.connect(distortionNodeId_, toneShaperNodeId_);
    graph.connect(toneShaperNodeId_, delayNodeId_);
    graph.connect(delayNodeId_, reverbNodeId_);
    
    // Настройки по умолчанию
    auto* distortion = dynamic_cast<DSP::DistortionModule*>(graph.getModule(distortionNodeId_));
    if (distortion)
    {
        distortion->setDrive(3.0f);
        distortion->setMix(0.7f);
        distortion->setType(DSP::DistortionType::TAPE);
    }
}

MorfeyProcessor::~MorfeyProcessor()
{
}

tresult PLUGIN_API MorfeyProcessor::initialize(FUnknown* context)
{
    tresult result = AudioEffect::initialize(context);
    if (result != kResultOk)
        return result;

    // Stereo in/out
    addAudioInput(STR16("Stereo In"), SpeakerArr::kStereo);
    addAudioOutput(STR16("Stereo Out"), SpeakerArr::kStereo);

    return kResultOk;
}

tresult PLUGIN_API MorfeyProcessor::terminate()
{
    return AudioEffect::terminate();
}

tresult PLUGIN_API MorfeyProcessor::setActive(TBool state)
{
    return AudioEffect::setActive(state);
}

tresult PLUGIN_API MorfeyProcessor::setupProcessing(ProcessSetup& setup)
{
    sampleRate = setup.sampleRate;
    maxSamplesPerBlock = setup.maxSamplesPerBlock;
    
    // Подготовить AudioEngine (и все модули в нём)
    audioEngine_.prepare(sampleRate, maxSamplesPerBlock);
    
    // Выделить буфер для обработки
    audioBuffer_.allocate(2, maxSamplesPerBlock); // Stereo
    
    return AudioEffect::setupProcessing(setup);
}

tresult PLUGIN_API MorfeyProcessor::process(ProcessData& data)
{
    // Проверки валидности
    if (data.numInputs == 0 || data.numOutputs == 0)
        return kResultOk;
    
    if (data.inputs[0].numChannels == 0 || data.numSamples == 0)
        return kResultOk;
    
    if (!data.inputs[0].channelBuffers32 || !data.outputs[0].channelBuffers32)
        return kResultOk;

    int32 numChannels = data.inputs[0].numChannels;
    if (numChannels > data.outputs[0].numChannels)
        numChannels = data.outputs[0].numChannels;
    
    int32 numSamples = data.numSamples;

    // Обработка parameter changes
    if (data.inputParameterChanges)
    {
        int32 numParamsChanged = data.inputParameterChanges->getParameterCount();
        for (int32 i = 0; i < numParamsChanged; ++i)
        {
            IParamValueQueue* paramQueue = data.inputParameterChanges->getParameterData(i);
            if (paramQueue)
            {
                ParamValue value;
                int32 sampleOffset;
                int32 numPoints = paramQueue->getPointCount();
                
                // Берём последнее значение
                if (numPoints > 0 && paramQueue->getPoint(numPoints - 1, sampleOffset, value) == kResultTrue)
                {
                    Steinberg::Vst::ParamID id = paramQueue->getParameterId();
                    
                    switch (id)
                    {
                        case kBypass: // Bypass всей цепочки
                            bypassState_ = (value > 0.5);
                            audioEngine_.getModuleGraph().setNodeBypassed(distortionNodeId_, bypassState_);
                            audioEngine_.getModuleGraph().setNodeBypassed(toneShaperNodeId_, bypassState_);
                            audioEngine_.getModuleGraph().setNodeBypassed(delayNodeId_, bypassState_);
                            audioEngine_.getModuleGraph().setNodeBypassed(reverbNodeId_, bypassState_);
                            break;
                            
                        // === Distortion ===
                        case kDistortionDrive:
                        {
                            auto* distortion = dynamic_cast<DSP::DistortionModule*>(
                                audioEngine_.getModuleGraph().getModule(distortionNodeId_)
                            );
                            if (distortion)
                                distortion->setDrive(1.0f + value * 9.0f); // 1-10
                            break;
                        }
                        case kDistortionMix:
                        {
                            auto* distortion = dynamic_cast<DSP::DistortionModule*>(
                                audioEngine_.getModuleGraph().getModule(distortionNodeId_)
                            );
                            if (distortion)
                                distortion->setMix(static_cast<float>(value));
                            break;
                        }
                        case kDistortionType:
                        {
                            int typeIndex = static_cast<int>(value * 2.999);
                            auto* distortion = dynamic_cast<DSP::DistortionModule*>(
                                audioEngine_.getModuleGraph().getModule(distortionNodeId_)
                            );
                            if (distortion)
                                distortion->setType(static_cast<DSP::DistortionType>(typeIndex));
                            break;
                        }
                        
                        // === ToneShaper ===
                        case kToneShaperTilt:
                        {
                            auto* toneShaper = dynamic_cast<DSP::ToneShaperModule*>(
                                audioEngine_.getModuleGraph().getModule(toneShaperNodeId_)
                            );
                            if (toneShaper)
                                toneShaper->setParameter(static_cast<int>(DSP::DSPParamID::TILT), -12.0f + value * 24.0f); // -12 to +12
                            break;
                        }
                        case kToneShaperResonance:
                        {
                            auto* toneShaper = dynamic_cast<DSP::ToneShaperModule*>(
                                audioEngine_.getModuleGraph().getModule(toneShaperNodeId_)
                            );
                            if (toneShaper)
                                toneShaper->setParameter(static_cast<int>(DSP::DSPParamID::RESONANCE), static_cast<float>(value));
                            break;
                        }
                        case kToneShaperSmoothness:
                        {
                            auto* toneShaper = dynamic_cast<DSP::ToneShaperModule*>(
                                audioEngine_.getModuleGraph().getModule(toneShaperNodeId_)
                            );
                            if (toneShaper)
                                toneShaper->setParameter(static_cast<int>(DSP::DSPParamID::SMOOTHNESS), static_cast<float>(value));
                            break;
                        }
                        case kToneShaperMix:
                        {
                            auto* toneShaper = dynamic_cast<DSP::ToneShaperModule*>(
                                audioEngine_.getModuleGraph().getModule(toneShaperNodeId_)
                            );
                            if (toneShaper)
                                toneShaper->setMix(static_cast<float>(value));
                            break;
                        }
                        
                        // === Delay ===
                        case kDelayTime:
                        {
                            auto* delay = dynamic_cast<DSP::DelayModule*>(
                                audioEngine_.getModuleGraph().getModule(delayNodeId_)
                            );
                            if (delay)
                                delay->setParameter(static_cast<int>(DSP::DSPParamID::TIME), static_cast<float>(value)); // 0-1 normalized
                            break;
                        }
                        case kDelayFeedback:
                        {
                            auto* delay = dynamic_cast<DSP::DelayModule*>(
                                audioEngine_.getModuleGraph().getModule(delayNodeId_)
                            );
                            if (delay)
                                delay->setParameter(static_cast<int>(DSP::DSPParamID::FEEDBACK), static_cast<float>(value)); // 0-1 normalized
                            break;
                        }
                        case kDelayMix:
                        {
                            auto* delay = dynamic_cast<DSP::DelayModule*>(
                                audioEngine_.getModuleGraph().getModule(delayNodeId_)
                            );
                            if (delay)
                                delay->setParameter(static_cast<int>(DSP::DSPParamID::MIX), static_cast<float>(value));
                            break;
                        }
                        
                        // === Reverb ===
                        case kReverbSize:
                        {
                            auto* reverb = dynamic_cast<DSP::ReverbModule*>(
                                audioEngine_.getModuleGraph().getModule(reverbNodeId_)
                            );
                            if (reverb)
                                reverb->setParameter(static_cast<int>(DSP::DSPParamID::SIZE), static_cast<float>(value));
                            break;
                        }
                        case kReverbDecay:
                        {
                            auto* reverb = dynamic_cast<DSP::ReverbModule*>(
                                audioEngine_.getModuleGraph().getModule(reverbNodeId_)
                            );
                            if (reverb)
                                reverb->setParameter(static_cast<int>(DSP::DSPParamID::DECAY), 0.1f + value * 9.9f); // 0.1-10s
                            break;
                        }
                        case kReverbDamping:
                        {
                            auto* reverb = dynamic_cast<DSP::ReverbModule*>(
                                audioEngine_.getModuleGraph().getModule(reverbNodeId_)
                            );
                            if (reverb)
                                reverb->setParameter(static_cast<int>(DSP::DSPParamID::DAMPING), static_cast<float>(value));
                            break;
                        }
                        case kReverbMix:
                        {
                            auto* reverb = dynamic_cast<DSP::ReverbModule*>(
                                audioEngine_.getModuleGraph().getModule(reverbNodeId_)
                            );
                            if (reverb)
                                reverb->setParameter(static_cast<int>(DSP::DSPParamID::MIX), static_cast<float>(value));
                            break;
                        }
                    }
                }
            }
        }
    }

    // ВАЖНО: Установить актуальный размер буфера перед обработкой
    audioBuffer_.setNumSamples(numSamples);

    // Копируем VST3 input -> AudioBuffer
    for (int32 channel = 0; channel < numChannels; ++channel)
    {
        float* inputChannel = data.inputs[0].channelBuffers32[channel];
        audioBuffer_.copyFrom(channel, inputChannel, numSamples);
    }

    // Обрабатываем через AudioEngine (вся DSP цепочка)
    audioEngine_.process(audioBuffer_);

    // Копируем AudioBuffer -> VST3 output
    for (int32 channel = 0; channel < numChannels; ++channel)
    {
        const float* processedChannel = audioBuffer_.getReadPointer(channel);
        float* outputChannel = data.outputs[0].channelBuffers32[channel];
        memcpy(outputChannel, processedChannel, numSamples * sizeof(float));
    }

    return kResultOk;
}tresult PLUGIN_API MorfeyProcessor::setState(IBStream* state)
{
    if (!state)
        return kResultFalse;
    
    IBStreamer streamer(state, kLittleEndian);
    int32 bypassInt = 0;
    
    if (!streamer.readInt32(bypassInt))
        return kResultFalse;
    
    bypassState_ = (bypassInt != 0);
    
    // Apply to all nodes
    auto& graph = audioEngine_.getModuleGraph();
    graph.setNodeBypassed(distortionNodeId_, bypassState_);
    graph.setNodeBypassed(toneShaperNodeId_, bypassState_);
    graph.setNodeBypassed(delayNodeId_, bypassState_);
    graph.setNodeBypassed(reverbNodeId_, bypassState_);
    
    return kResultOk;
}

tresult PLUGIN_API MorfeyProcessor::getState(IBStream* state)
{
    if (!state)
        return kResultFalse;
    
    IBStreamer streamer(state, kLittleEndian);
    int32 bypassInt = bypassState_ ? 1 : 0;
    
    if (!streamer.writeInt32(bypassInt))
        return kResultFalse;
    
    return kResultOk;
}

} // namespace Vst3
} // namespace Morfey
