#pragma once

namespace morfey {
namespace gui {

/**
 * @brief Manages zoom levels and layer transitions
 * 
 * Three layers in Morfey:
 * - Layer 1: Macro view (1.0 - 100.0)
 * - Layer 2: Micro view (100.0 - 500.0)
 * - Layer 3: Nano view (500.0+)
 */
class LayerManager {
public:
    enum class Layer {
        LAYER_1 = 1,  // Macro
        LAYER_2 = 2,  // Micro
        LAYER_3 = 3   // Nano
    };

    LayerManager();

    /**
     * @brief Set zoom level and update current layer
     * @param zoom Zoom factor (1.0 - 1000.0)
     */
    void setZoom(float zoom);

    /**
     * @brief Get current zoom level
     */
    float getZoom() const { return currentZoom_; }

    /**
     * @brief Get current layer based on zoom
     */
    Layer getCurrentLayer() const { return currentLayer_; }

    /**
     * @brief Get layer name as string
     */
    const char* getLayerName() const;

private:
    void updateLayer();

    float currentZoom_;
    Layer currentLayer_;

    // Zoom thresholds
    static constexpr float LAYER_1_MAX = 100.0f;
    static constexpr float LAYER_2_MAX = 500.0f;
};

} // namespace gui
} // namespace morfey
