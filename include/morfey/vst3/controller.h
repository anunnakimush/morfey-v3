#pragma once

#include "public.sdk/source/vst/vsteditcontroller.h"
#include <nlohmann/json.hpp>

namespace morfey {
namespace gui {
class GUIManager;
}
}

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

    // GUI Manager (set by PlugView)
    morfey::gui::GUIManager* guiManager = nullptr;

    // GUI State (preserved when window closes)
    struct GUIState {
        // Version for future compatibility
        int version = 1;
        
        // Camera state
        float zoom = 1.0f;
        float positionX = 0.0f;
        float positionY = 0.0f;
        
        // Rotation as Euler angles (in radians)
        float rotationX = 0.0f; // pitch
        float rotationY = 0.0f; // yaw
        float rotationZ = 0.0f; // roll
        
        // Visual settings
        bool wireframeMode = false;
        
        /**
         * @brief Serialize state to JSON
         * Makes it easy to add new parameters without breaking backward compatibility
         */
        nlohmann::json toJson() const {
            return {
                {"version", version},
                {"camera", {
                    {"zoom", zoom},
                    {"position", {positionX, positionY}},
                    {"rotation", {rotationX, rotationY, rotationZ}}
                }},
                {"visual", {
                    {"wireframe", wireframeMode}
                }}
            };
        }
        
        /**
         * @brief Deserialize state from JSON
         * Uses default values for missing fields (backward compatibility)
         */
        void fromJson(const nlohmann::json& j) {
            try {
                version = j.value("version", 1);
                
                // Camera state
                if (j.contains("camera")) {
                    const auto& cam = j["camera"];
                    zoom = cam.value("zoom", 1.0f);
                    
                    if (cam.contains("position")) {
                        const auto& pos = cam["position"];
                        positionX = pos[0].get<float>();
                        positionY = pos[1].get<float>();
                    }
                    
                    if (cam.contains("rotation")) {
                        const auto& rot = cam["rotation"];
                        rotationX = rot[0].get<float>();
                        rotationY = rot[1].get<float>();
                        rotationZ = rot[2].get<float>();
                    }
                }
                
                // Visual settings
                if (j.contains("visual")) {
                    const auto& vis = j["visual"];
                    wireframeMode = vis.value("wireframe", false);
                }
            } catch (const std::exception& e) {
                // If parsing fails, keep default values
                // Log error but don't crash
            }
        }
    } guiState;

private:
    bool bypass = false;
};

} // namespace Vst3
} // namespace Morfey
