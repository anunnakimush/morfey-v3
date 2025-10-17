#include "morfey/gui/layer_manager.h"
#include <algorithm>

namespace morfey {
namespace gui {

LayerManager::LayerManager() 
    : currentZoom_(1.0f)
    , currentLayer_(Layer::LAYER_1)
{
}

void LayerManager::setZoom(float zoom) {
    // Clamp zoom to valid range
    currentZoom_ = std::clamp(zoom, 1.0f, 1000.0f);
    updateLayer();
}

void LayerManager::updateLayer() {
    if (currentZoom_ < LAYER_1_MAX) {
        currentLayer_ = Layer::LAYER_1;
    } else if (currentZoom_ < LAYER_2_MAX) {
        currentLayer_ = Layer::LAYER_2;
    } else {
        currentLayer_ = Layer::LAYER_3;
    }
}

const char* LayerManager::getLayerName() const {
    switch (currentLayer_) {
        case Layer::LAYER_1: return "Layer 1 (Macro)";
        case Layer::LAYER_2: return "Layer 2 (Micro)";
        case Layer::LAYER_3: return "Layer 3 (Nano)";
        default: return "Unknown";
    }
}

} // namespace gui
} // namespace morfey
