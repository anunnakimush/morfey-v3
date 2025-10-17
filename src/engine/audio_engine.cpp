#include "morfey/engine/audio_engine.h"

namespace Morfey {
namespace Engine {

AudioEngine::AudioEngine()
    : sampleRate_(44100.0)
    , maxBlockSize_(512)
{
}

AudioEngine::~AudioEngine()
{
}

void AudioEngine::prepare(double sampleRate, int maxBlockSize)
{
    sampleRate_ = sampleRate;
    maxBlockSize_ = maxBlockSize;
    
    // Prepare all modules in the graph
    auto order = moduleGraph_.getProcessingOrder();
    for (int nodeId : order)
    {
        auto* module = moduleGraph_.getModule(nodeId);
        if (module)
        {
            module->prepare(sampleRate, maxBlockSize);
        }
    }
}

void AudioEngine::process(Common::AudioBuffer<float>& buffer)
{
    // Get processing order from module graph
    auto order = moduleGraph_.getProcessingOrder();
    
    // Process each module in topological order
    for (int nodeId : order)
    {
        // Skip bypassed nodes
        if (moduleGraph_.isNodeBypassed(nodeId))
            continue;
        
        auto* module = moduleGraph_.getModule(nodeId);
        if (module)
        {
            module->process(buffer);
        }
    }
}

void AudioEngine::reset()
{
    // Reset all modules in the graph
    auto order = moduleGraph_.getProcessingOrder();
    for (int nodeId : order)
    {
        auto* module = moduleGraph_.getModule(nodeId);
        if (module)
        {
            module->reset();
        }
    }
}

} // namespace Engine
} // namespace Morfey
