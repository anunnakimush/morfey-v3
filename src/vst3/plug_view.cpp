#include "morfey/vst3/plug_view.h"
#include "morfey/vst3/controller.h"
#include "morfey/gui/gui_manager.h"
#include "morfey/utils/logger.h"

#ifdef _WIN32
#include <windows.h>
#include <timeapi.h> // For timeBeginPeriod/timeEndPeriod
#endif

#include <unordered_map>

namespace Morfey {
namespace Vst3 {

using namespace Steinberg;

// Windows timer callback
#ifdef _WIN32
static std::unordered_map<UINT_PTR, MorfeyPlugView*> gTimerViews;

VOID CALLBACK TimerProc(HWND hwnd, UINT uMsg, UINT_PTR idEvent, DWORD dwTime) {
    auto it = gTimerViews.find(idEvent);
    if (it != gTimerViews.end()) {
        MorfeyPlugView* view = it->second;
        
        if (view && view->guiManager_) {
            if (view->guiManager_->isInitialized()) {
                view->guiManager_->render();
            } else {
                MORFEY_LOG_WARN("TimerProc() - GUIManager not initialized for timer {}", idEvent);
            }
        } else {
            MORFEY_LOG_WARN("TimerProc() - View or GUIManager is nullptr for timer {}", idEvent);
        }
    } else {
        MORFEY_LOG_WARN("TimerProc() - No view found for timer ID {}", idEvent);
    }
}
#endif

MorfeyPlugView::MorfeyPlugView(MorfeyController* controller)
    : controller_(controller)
    , guiManager_(nullptr)
    , parentWindow_(nullptr)
#ifdef _WIN32
    , timerId_(0)
    , childWindow_(nullptr)
#endif
{
    MORFEY_LOG_INFO("MorfeyPlugView() - Constructor called");
}

MorfeyPlugView::~MorfeyPlugView() {
    removed();
    MORFEY_LOG_INFO("~MorfeyPlugView() - Destructor called");
}

tresult PLUGIN_API MorfeyPlugView::isPlatformTypeSupported(FIDString type) {
#ifdef _WIN32
    if (strcmp(type, kPlatformTypeHWND) == 0) {
        return kResultTrue;
    }
#elif __APPLE__
    if (strcmp(type, kPlatformTypeNSView) == 0) {
        return kResultTrue;
    }
#endif
    return kResultFalse;
}

tresult PLUGIN_API MorfeyPlugView::attached(void* parent, FIDString type) {
    MORFEY_LOG_INFO("====================================");
    MORFEY_LOG_INFO("MorfeyPlugView::attached() - START (Thread ID: {})", GetCurrentThreadId());
    MORFEY_LOG_INFO("Parent window: {}, Type: {}", parent, type);
    
    if (guiManager_) {
        MORFEY_LOG_WARN("MorfeyPlugView::attached() - Already attached!");
        return kResultFalse;
    }

#ifdef _WIN32
    if (strcmp(type, kPlatformTypeHWND) != 0) {
        MORFEY_LOG_ERROR("MorfeyPlugView::attached() - Invalid platform type: {}", type);
        return kResultFalse;
    }
#endif

    parentWindow_ = parent;

    // Create GUI Manager
    MORFEY_LOG_INFO("MorfeyPlugView::attached() - Creating GUIManager");
    guiManager_ = new morfey::gui::GUIManager();
    if (!guiManager_->initialize(parentWindow_, kDefaultWidth, kDefaultHeight)) {
        MORFEY_LOG_ERROR("MorfeyPlugView::attached() - GUIManager initialization failed!");
        delete guiManager_;
        guiManager_ = nullptr;
        return kResultFalse;
    }

    // Restore GUI state from controller (if this is reopening)
    if (controller_) {
        guiManager_->restoreState(
            controller_->guiState.zoom,
            controller_->guiState.positionX,
            controller_->guiState.positionY,
            controller_->guiState.rotationX,
            controller_->guiState.rotationY,
            controller_->guiState.rotationZ,
            controller_->guiState.wireframeMode
        );
    }

    // Save reference in controller
    if (controller_) {
        controller_->guiManager = guiManager_;
    }

    // Start render timer
    MORFEY_LOG_INFO("MorfeyPlugView::attached() - Starting render timer");
    startRenderTimer();

    MORFEY_LOG_INFO("MorfeyPlugView::attached() - SUCCESS!");
    MORFEY_LOG_INFO("====================================");
    return kResultOk;
}

tresult PLUGIN_API MorfeyPlugView::removed() {
    if (!guiManager_) {
        return kResultOk;
    }

    // CRITICAL: Stop timer FIRST while guiManager_ is still valid
    stopRenderTimer();
    
    // Save GUI state to controller BEFORE shutdown
    if (controller_) {
        guiManager_->saveState(
            controller_->guiState.zoom,
            controller_->guiState.positionX,
            controller_->guiState.positionY,
            controller_->guiState.rotationX,
            controller_->guiState.rotationY,
            controller_->guiState.rotationZ,
            controller_->guiState.wireframeMode
        );
    }
    
    // Now safe to nullify and delete
    morfey::gui::GUIManager* toDelete = guiManager_;
    guiManager_ = nullptr;  // Atomic write on x64
    
    if (controller_) {
        controller_->guiManager = nullptr;
    }

    // Safe to cleanup now
    if (toDelete) {
        toDelete->shutdown();
        delete toDelete;
    }

    parentWindow_ = nullptr;

    MORFEY_LOG_INFO("MorfeyPlugView::removed() - Complete");
    return kResultOk;
}

tresult PLUGIN_API MorfeyPlugView::onSize(ViewRect* newSize) {
    // TODO: Handle resize
    return kResultOk;
}

tresult PLUGIN_API MorfeyPlugView::getSize(ViewRect* size) {
    if (size) {
        size->left = 0;
        size->top = 0;
        size->right = kDefaultWidth;
        size->bottom = kDefaultHeight;
        return kResultOk;
    }
    return kResultFalse;
}

tresult PLUGIN_API MorfeyPlugView::onFocus(TBool state) {
    return kResultOk;
}

tresult PLUGIN_API MorfeyPlugView::setFrame(IPlugFrame* frame) {
    return kResultOk;
}

tresult PLUGIN_API MorfeyPlugView::canResize() {
    return kResultFalse; // For now, fixed size
}

tresult PLUGIN_API MorfeyPlugView::checkSizeConstraint(ViewRect* rect) {
    return kResultOk;
}

tresult PLUGIN_API MorfeyPlugView::onWheel(float distance) {
    if (guiManager_) {
        guiManager_->handleWheel(distance);
    }
    return kResultOk;
}

tresult PLUGIN_API MorfeyPlugView::onKeyDown(char16 key, int16 keyCode, int16 modifiers) {
    if (guiManager_) {
        guiManager_->handleKeyDown(static_cast<int>(key));
    }
    return kResultOk;
}

tresult PLUGIN_API MorfeyPlugView::onKeyUp(char16 key, int16 keyCode, int16 modifiers) {
    return kResultOk;
}

void MorfeyPlugView::startRenderTimer() {
#ifdef _WIN32
    if (timerId_ == 0 && guiManager_) {
        // Get child window HWND (not parent!)
        HWND childWindow = (HWND)guiManager_->getWindowHandle();
        if (!childWindow) {
            MORFEY_LOG_ERROR("MorfeyPlugView::startRenderTimer() - Failed to get child window handle!");
            return;
        }
        
        // Cache for stopRenderTimer()
        childWindow_ = childWindow;
        
        MORFEY_LOG_INFO("MorfeyPlugView::startRenderTimer() - Child window HWND: {}", (void*)childWindow);
        
        // Set 1ms timer resolution for high-precision timing
        timeBeginPeriod(1);
        
        // Create timer - 200 FPS max (5ms interval)
        // CRITICAL: Use child window, not parent, so timer callback runs in correct thread!
        timerId_ = SetTimer(childWindow, (UINT_PTR)this, 5, TimerProc);
        if (timerId_) {
            gTimerViews[timerId_] = this;
            MORFEY_LOG_INFO("MorfeyPlugView::startRenderTimer() - Timer started (ID: {}, 200 FPS max, Thread ID: {})", 
                          timerId_, GetCurrentThreadId());
        } else {
            DWORD error = GetLastError();
            MORFEY_LOG_ERROR("MorfeyPlugView::startRenderTimer() - SetTimer failed! Error: {}", error);
            timeEndPeriod(1); // Clean up if timer creation failed
            childWindow_ = nullptr;
        }
    }
#endif
}

void MorfeyPlugView::stopRenderTimer() {
#ifdef _WIN32
    if (timerId_ != 0 && childWindow_) {
        KillTimer(childWindow_, timerId_);
        gTimerViews.erase(timerId_);
        
        // Restore default timer resolution
        timeEndPeriod(1);
        
        MORFEY_LOG_INFO("MorfeyPlugView::stopRenderTimer() - Timer stopped (ID: {})", timerId_);
        timerId_ = 0;
        childWindow_ = nullptr;
    }
#endif
}

} // namespace Vst3
} // namespace Morfey
