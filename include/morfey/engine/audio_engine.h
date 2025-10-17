#pragma once

#include "morfey/engine/module_graph.h"
#include "morfey/common/audio_buffer.h"

namespace Morfey {
namespace Common {
    template<typename T> class AudioBuffer;
}
}

namespace Morfey {
namespace Engine {

/**
 * Audio Engine coordinates all DSP processing
 * Manages ModuleGraph and provides high-level interface for VST3 processor
 */
class AudioEngine
{
public:
    AudioEngine();
    ~AudioEngine();
    
    void prepare(double sampleRate, int maxBlockSize);
    void process(Common::AudioBuffer<float>& buffer);
    void reset();
    
    ModuleGraph& getModuleGraph() { return moduleGraph_; }
    const ModuleGraph& getModuleGraph() const { return moduleGraph_; }
    
private:
    ModuleGraph moduleGraph_;
    double sampleRate_;
    int maxBlockSize_;
};

} // namespace Engine
} // namespace Morfey
