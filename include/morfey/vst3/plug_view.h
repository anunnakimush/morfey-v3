#pragma once

#include "pluginterfaces/gui/iplugview.h"
#include "base/source/fobject.h"

#ifdef _WIN32
#include <windows.h>
#endif

namespace morfey {
namespace gui {
class GUIManager;
}
}

namespace Morfey {
namespace Vst3 {

class MorfeyController;

/**
 * @brief VST3 Plugin View for MORFEY v3
 * 
 * Handles the GUI window lifecycle and embeds GLFW window
 * into the VST host's parent window.
 */
class MorfeyPlugView : public Steinberg::FObject, public Steinberg::IPlugView {
public:
    MorfeyPlugView(MorfeyController* controller);
    virtual ~MorfeyPlugView();

    // IPlugView
    Steinberg::tresult PLUGIN_API isPlatformTypeSupported(Steinberg::FIDString type) override;
    Steinberg::tresult PLUGIN_API attached(void* parent, Steinberg::FIDString type) override;
    Steinberg::tresult PLUGIN_API removed() override;
    Steinberg::tresult PLUGIN_API onSize(Steinberg::ViewRect* newSize) override;
    Steinberg::tresult PLUGIN_API getSize(Steinberg::ViewRect* size) override;
    Steinberg::tresult PLUGIN_API onFocus(Steinberg::TBool state) override;
    Steinberg::tresult PLUGIN_API setFrame(Steinberg::IPlugFrame* frame) override;
    Steinberg::tresult PLUGIN_API canResize() override;
    Steinberg::tresult PLUGIN_API checkSizeConstraint(Steinberg::ViewRect* rect) override;
    Steinberg::tresult PLUGIN_API onWheel(float distance) override;
    Steinberg::tresult PLUGIN_API onKeyDown(Steinberg::char16 key, Steinberg::int16 keyCode, Steinberg::int16 modifiers) override;
    Steinberg::tresult PLUGIN_API onKeyUp(Steinberg::char16 key, Steinberg::int16 keyCode, Steinberg::int16 modifiers) override;

    // FObject
    OBJ_METHODS(MorfeyPlugView, FObject)
    DEFINE_INTERFACES
        DEF_INTERFACE(IPlugView)
    END_DEFINE_INTERFACES(FObject)
    REFCOUNT_METHODS(FObject)

    // Public for timer callback access
    morfey::gui::GUIManager* guiManager_;

private:
    void startRenderTimer();
    void stopRenderTimer();

    MorfeyController* controller_;
    void* parentWindow_;
    
#ifdef _WIN32
    UINT_PTR timerId_;
    HWND childWindow_; // Cached for stopRenderTimer()
#endif
    
    static const int kDefaultWidth = 1024;
    static const int kDefaultHeight = 768;
};

} // namespace Vst3
} // namespace Morfey
