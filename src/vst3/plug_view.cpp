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
    // CRITICAL: Force logger initialization in constructor!
    // Ableton may not call factory code before creating view
    Morfey::Utils::InitMorfeyLogger();
    
    MORFEY_LOG_INFO("====================================");
    MORFEY_LOG_INFO("MorfeyPlugView() - Constructor called (Thread ID: {})", GetCurrentThreadId());
    MORFEY_LOG_INFO("====================================");
    
    // Force flush to ensure log is written even if crash happens immediately
    if (auto logger = Morfey::Utils::GetMorfeyLogger()) {
        logger->flush();
    }
}

MorfeyPlugView::~MorfeyPlugView() {
    // CRITICAL: Force logger initialization even in destructor!
    Morfey::Utils::InitMorfeyLogger();
    
    MORFEY_LOG_INFO("~MorfeyPlugView() - Destructor START (Thread ID: {})", GetCurrentThreadId());
    
    // Force flush
    if (auto logger = Morfey::Utils::GetMorfeyLogger()) {
        logger->flush();
    }
    
    removed();
    
    MORFEY_LOG_INFO("~MorfeyPlugView() - Destructor COMPLETE");
    
    // Final flush
    if (auto logger = Morfey::Utils::GetMorfeyLogger()) {
        logger->flush();
    }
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
    // CRITICAL: Force logger initialization FIRST!
    Morfey::Utils::InitMorfeyLogger();
    
    MORFEY_LOG_INFO("====================================");
    MORFEY_LOG_INFO("MorfeyPlugView::attached() - START (Thread ID: {})", GetCurrentThreadId());
    MORFEY_LOG_INFO("Parent window: {}, Type: {}", parent, type);
    
    // Force flush immediately
    if (auto logger = Morfey::Utils::GetMorfeyLogger()) {
        logger->flush();
    }
    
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
    // CRITICAL: Force logger initialization FIRST!
    Morfey::Utils::InitMorfeyLogger();
    
    MORFEY_LOG_INFO("====================================");
    MORFEY_LOG_INFO("MorfeyPlugView::removed() - START (Thread ID: {})", GetCurrentThreadId());
    
    // Force flush immediately to ensure we see this even if crash happens
    if (auto logger = Morfey::Utils::GetMorfeyLogger()) {
        logger->flush();
    }
    
    if (!guiManager_) {
        MORFEY_LOG_WARN("MorfeyPlugView::removed() - guiManager_ already null, early return");
        return kResultOk;
    }

    // CRITICAL: Stop timer FIRST while guiManager_ is still valid
    MORFEY_LOG_INFO("MorfeyPlugView::removed() - Stopping render timer...");
    stopRenderTimer();
    MORFEY_LOG_INFO("MorfeyPlugView::removed() - Render timer stopped successfully");
    
    // Save GUI state to controller BEFORE shutdown
    if (controller_) {
        MORFEY_LOG_INFO("MorfeyPlugView::removed() - Saving GUI state to controller...");
        guiManager_->saveState(
            controller_->guiState.zoom,
            controller_->guiState.positionX,
            controller_->guiState.positionY,
            controller_->guiState.rotationX,
            controller_->guiState.rotationY,
            controller_->guiState.rotationZ,
            controller_->guiState.wireframeMode
        );
        MORFEY_LOG_INFO("MorfeyPlugView::removed() - GUI state saved");
    }
    
    // Now safe to nullify and delete
    MORFEY_LOG_INFO("MorfeyPlugView::removed() - Nullifying guiManager_ pointer...");
    morfey::gui::GUIManager* toDelete = guiManager_;
    guiManager_ = nullptr;  // Atomic write on x64
    
    if (controller_) {
        MORFEY_LOG_INFO("MorfeyPlugView::removed() - Nullifying controller->guiManager...");
        controller_->guiManager = nullptr;
    }

    // Safe to cleanup now
    if (toDelete) {
        MORFEY_LOG_INFO("MorfeyPlugView::removed() - Calling GUIManager::shutdown()...");
        toDelete->shutdown();
        MORFEY_LOG_INFO("MorfeyPlugView::removed() - GUIManager::shutdown() complete, deleting...");
        delete toDelete;
        MORFEY_LOG_INFO("MorfeyPlugView::removed() - GUIManager deleted successfully");
    }

    parentWindow_ = nullptr;

    MORFEY_LOG_INFO("MorfeyPlugView::removed() - COMPLETE");
    MORFEY_LOG_INFO("====================================");
    
    // CRITICAL: Force flush logs to disk BEFORE returning!
    // If crash happens after this, we'll see logs up to here
    if (auto logger = Morfey::Utils::GetMorfeyLogger()) {
        logger->flush();
    }
    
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
        // Stop timer
        KillTimer(childWindow_, timerId_);
        
        // FIX #2: CRITICAL! Flush pending WM_TIMER messages from message queue!
        // KillTimer() doesn't remove messages already in queue, so we must
        // manually remove them to prevent use-after-free when guiManager_ is deleted.
        // Without this, the scenario is:
        //   1. User clicks X → removed() called
        //   2. KillTimer() called
        //   3. WM_TIMER already in queue!
        //   4. delete guiManager_
        //   5. TimerProc fires → guiManager_->render() → USE-AFTER-FREE → CRASH!
        MSG msg;
        int flushedCount = 0;
        while (PeekMessage(&msg, childWindow_, WM_TIMER, WM_TIMER, PM_REMOVE)) {
            // Discard all pending WM_TIMER messages for this window
            flushedCount++;
        }
        
        if (flushedCount > 0) {
            MORFEY_LOG_INFO("stopRenderTimer() - Flushed {} pending WM_TIMER message(s)", flushedCount);
        }
        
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
