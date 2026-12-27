#include <wx/wxprec.h>
#include <wx/wx.h>
#include "../include/wxdragon.h"
#include "../include/events/wxd_event_type_registry.h"
// #include "../include/events/wxd_event_api.h" // No longer needed, wxd_Event_t defined in wxd_types.h (via wxdragon.h)
#include <algorithm>  // For std::stable_partition
#include <unordered_map>
#include <vector>     // For std::vector used in closureMap
#include <memory>     // For std::unique_ptr if we want safer memory management
#include <tuple>      // For std::pair used in map key
#include <inttypes.h> // for PRIxPTR to format pointers as 0x...
#include <wx/event.h>
#include <wx/app.h>
#include <wx/window.h>     // For wxCloseEvent
#include <wx/tglbtn.h>     // ADDED for wxEVT_TOGGLEBUTTON
#include <wx/treectrl.h>   // ADDED: For wxEVT_TREE_* constants
#include <wx/treelist.h>   // ADDED: For wxEVT_TREELIST_* constants
#include <wx/slider.h>     // ADDED: For wxEVT_SCROLL_CHANGED etc.
#include <wx/spinctrl.h>   // ADDED: For wxEVT_SPINCTRL
#include <wx/spinbutt.h>   // ADDED: For wxEVT_SPIN*
#include <wx/notebook.h>   // ADDED: For wxEVT_NOTEBOOK_PAGE_CHANGED
#include <wx/splitter.h>   // ADDED: For wxEVT_SPLITTER_*
#include <wx/listctrl.h>   // ADDED: For wxEVT_LIST_*
#include <wx/clrpicker.h>  // ADDED: For wxEVT_COLOURPICKER_CHANGED
#include <wx/dateevt.h>    // ADDED: For wxEVT_DATE_CHANGED
#include <wx/treebook.h>   // ADDED: For wxEVT_TREEBOOK_*
#include <wx/srchctrl.h>   // ADDED: For wxEVT_SEARCHCTRL_SEARCH_BTN, wxEVT_SEARCHCTRL_CANCEL_BTN
#include <wx/hyperlink.h>  // ADDED: For wxHyperlinkEvent
#include <wx/calctrl.h>    // ADDED: For wxCalendarCtrl events
#include <wx/filepicker.h> // ADDED: For wxEVT_FILEPICKER_CHANGED and wxEVT_DIRPICKER_CHANGED
#include <wx/fontpicker.h> // ADDED: For wxEVT_FONTPICKER_CHANGED
#include <wx/notifmsg.h>   // For wxNotificationMessage events
#include <wx/dnd.h>  // ADDED: For drag and drop events (wxEVT_BEGIN_DRAG, wxEVT_DROP_TEXT, etc.)
#include <wx/menu.h> // NEW: For wxMenuEvent and wxEVT_MENU_* events
#include <wx/taskbar.h> // Needed for wxEVT_TASKBAR_* constants
#include <wx/timectrl.h> // ADDED: For wxTimePickerCtrl and wxEVT_TIME_CHANGED
#include <wx/fswatcher.h> // ADDED: For wxEVT_FSWATCHER
#if wxdUSE_MEDIACTRL && wxUSE_MEDIACTRL
#include <wx/mediactrl.h>
#endif
#if wxdUSE_WEBVIEW && wxUSE_WEBVIEW
#include <wx/webview.h>
#endif
#include <wx/dataview.h>
#include <wx/grid.h>
#include <wx/propgrid/propgrid.h>
#if wxdUSE_STC && wxUSE_STC
#include <wx/stc/stc.h>
#endif
#include "../src/wxd_utils.h"
#if wxdUSE_AUI && wxUSE_AUI
#include <wx/aui/framemanager.h>
#include <wx/aui/auibook.h>
#endif
#include <wx/dynarray.h>
#include <wx/log.h>
#include <wx/utils.h>
#include <wx/rearrangectrl.h>
#include <wx/collpane.h>
#if wxdUSE_RICHTEXT && wxUSE_RICHTEXT
#include <wx/richtext/richtextctrl.h>
#endif

static inline std::string
wx_cls(const wxEvtHandler* h)
{
    if (!h)
        return std::string("<null>");
    const wxChar* w = h->GetClassInfo() ? h->GetClassInfo()->GetClassName() : wxS("<null>");
    wxString ws(w);
    wxCharBuffer buf = ws.ToUTF8();
    if (!buf.data())
        return std::string("<conv-failed>");
    return std::string(buf.data());
}

// --- Internal C++ Structures/Classes (Not exposed in C API) ---

// Define a hash function for std::pair<int, int>
struct PairHash {
    template <class T1, class T2>
    std::size_t
    operator()(const std::pair<T1, T2>& p) const
    {
        auto hash1 = std::hash<T1>{}(p.first);
        auto hash2 = std::hash<T2>{}(p.second);
        // Simple combination hash - consider better alternatives if collisions become an issue
        return hash1 ^ (hash2 << 1);
    }
};

// Structure to hold the Rust closure information
struct RustClosureInfo {
    void* closure_ptr = nullptr;
    wxd_ClosureCallback rust_trampoline = nullptr; // Store the trampoline func ptr
    size_t token = 0;                              // NEW: Unique identifier for unbinding
};

// Forward declarations
class WxdEventHandler;
static wxEventType
get_wx_event_type_for_c_enum(WXDEventTypeCEnum c_enum_val);

// Check if an event type typically supports veto (derived from wxNotifyEvent or wxCloseEvent)
static bool
IsVetableEventType(wxEventType eventType)
{
    // Close events
    if (eventType == wxEVT_CLOSE_WINDOW || eventType == wxEVT_END_SESSION ||
        eventType == wxEVT_QUERY_END_SESSION) {
        return true;
    }

    // Tree control events (many are wxNotifyEvent derived)
    if (eventType == wxEVT_TREE_BEGIN_LABEL_EDIT || eventType == wxEVT_TREE_END_LABEL_EDIT ||
        eventType == wxEVT_TREE_SEL_CHANGING || eventType == wxEVT_TREE_ITEM_COLLAPSING ||
        eventType == wxEVT_TREE_ITEM_EXPANDING || eventType == wxEVT_TREE_BEGIN_DRAG ||
        eventType == wxEVT_TREE_BEGIN_RDRAG || eventType == wxEVT_TREE_END_DRAG) {
        return true;
    }

    // List control events
    if (eventType == wxEVT_LIST_BEGIN_LABEL_EDIT || eventType == wxEVT_LIST_END_LABEL_EDIT ||
        eventType == wxEVT_LIST_DELETE_ITEM || eventType == wxEVT_LIST_BEGIN_DRAG ||
        eventType == wxEVT_LIST_BEGIN_RDRAG) {
        return true;
    }

    // Notebook/book events (only *_CHANGING events are vetable)
    if (eventType == wxEVT_NOTEBOOK_PAGE_CHANGING || eventType == wxEVT_TREEBOOK_PAGE_CHANGING) {
        return true;
    }

    // DataView events
    if (eventType == wxEVT_DATAVIEW_ITEM_EDITING_STARTED ||
        eventType == wxEVT_DATAVIEW_ITEM_COLLAPSING || eventType == wxEVT_DATAVIEW_ITEM_EXPANDING) {
        return true;
    }

    // Splitter events (only *_CHANGING events are vetable)
    if (eventType == wxEVT_SPLITTER_SASH_POS_CHANGING) {
        return true;
    }

// AUI events
#if wxdUSE_AUI && wxUSE_AUI
    if (eventType == wxEVT_AUI_PANE_CLOSE || eventType == wxEVT_AUINOTEBOOK_PAGE_CHANGING ||
        eventType == wxEVT_AUINOTEBOOK_PAGE_CLOSE) {
        return true;
    }
#endif

    return false;
}

static bool
IsSessionEventType(wxEventType eventType)
{
    return eventType == wxEVT_END_SESSION || eventType == wxEVT_QUERY_END_SESSION;
}

// wxNotifyEvent is found with dynamic_cast, not wxDynamicCast, everywhere in this file.
// wxDynamicCast follows the class info that wxIMPLEMENT_DYNAMIC_CLASS records, and some
// wxWidgets events record a different base there than the one they derive from.
// wxWebViewEvent derives from wxNotifyEvent but is registered as a wxCommandEvent, so
// wxDynamicCast found no wxNotifyEvent in it and a veto of a navigation did nothing.
// General function to check if any wxWidgets event was vetoed
static bool
IsEventVetoed(wxEvent& event)
{
    // Try wxCloseEvent first (handles close events)
    wxCloseEvent* closeEvent = wxDynamicCast(&event, wxCloseEvent);
    if (closeEvent) {
        return closeEvent->GetVeto();
    }

    // Try wxNotifyEvent (handles most other vetable events)
    wxNotifyEvent* notifyEvent = dynamic_cast<wxNotifyEvent*>(&event);
    if (notifyEvent) {
        return !notifyEvent->IsAllowed(); // IsAllowed() returns false if vetoed
    }

    // For other event types that might support veto, add specific checks here
    // Note: Most vetable events derive from wxNotifyEvent or wxCloseEvent

    return false; // Event doesn't support veto or wasn't vetoed
}

// ClientData class to hold our handler pointer and ensure deletion
class WxdHandlerClientData : public wxClientData {
public:
    WxdEventHandler* handler; // Pointer to the handler associated with the window

    WxdHandlerClientData(WxdEventHandler* h) : handler(h)
    {
        WXD_LOG_TRACEF("WxdHandlerClientData created for handler %p", handler);
    }
    virtual ~WxdHandlerClientData(); // Defined after WxdEventHandler

    bool
    UnbindClosure(size_t token, bool allow_internal);
};

// Custom Event Handler class to connect wx events to Rust closures
class WxdEventHandler : public wxEvtHandler {
public:
    // Map (eventType, widgetId) pair to a vector of Rust closure info
    std::unordered_map<std::pair<wxEventType, wxd_Id>, std::vector<RustClosureInfo>, PairHash>
        closureMap;

    // NEW: Fast lookup - token -> location of closure
    // Location = (eventType, widgetId, closure_ptr, internal)
    // Note: We store closure_ptr instead of index because indices become stale after removals.
    // `internal` marks a binding wxDragon itself made to track the window's lifetime (the
    // WindowHandle registry, per-widget data cleanup). Only the final DESTROY cleanup removes
    // those: if user code could, the handle registry would keep a pointer to a deleted window.
    std::unordered_map<size_t, std::tuple<wxEventType, wxd_Id, void*, bool>> tokenMap;

    // Track whether we've already bound DispatchEvent to wxWidgets for each event key
    std::unordered_map<std::pair<wxEventType, wxd_Id>, bool, PairHash> wx_bindings_made;
    wxEvtHandler* ownerHandler = nullptr; // Store the actual wxEvtHandler*

    // Number of DispatchEvent calls currently on the stack for this handler.
    // A Rust closure is free to Bind or Unbind on the very handler that is
    // dispatching it, so drops are queued while this is non-zero (see
    // DropClosure) and released once the outermost dispatch unwinds.
    size_t dispatchDepth = 0;
    std::vector<void*> pendingDrops;

    // Set when the owner is deleted while a dispatch is on the stack, for example by a
    // nested event loop that a closure started after asking for its window's destruction.
    // The handler then outlives its owner: deleting it there would free the closure that
    // is running, and the handler that the dispatch is still using. The outermost dispatch
    // deletes it once it has unwound (see WxdDispatchGuard).
    bool ownerDeleted = false;

    WxdEventHandler(wxEvtHandler* owner) : ownerHandler(owner)
    {
        WXD_LOG_TRACEF("WxdEventHandler 0x%" PRIxPTR " created for wxEvtHandler 0x%p cls=%s",
                       (uintptr_t)this, ownerHandler, wx_cls(ownerHandler).c_str());
    }

    // Destructor - Now needs to notify Rust to drop closures via drop_rust_event_closure_box
    ~WxdEventHandler(); // Declaration moved, definition below

    void
    BindClosure(wxEventType wx_event_type, wxd_Id actual_id, void* rust_trampoline_fn,
                void* rust_closure_ptr, size_t token, bool internal = false);
    // Internal bindings are only removed when allow_internal is true.
    bool
    UnbindClosure(size_t token, bool allow_internal);
    // Returns the number of closures removed. Internal bindings are kept unless
    // include_internal is true.
    size_t
    UnbindAll(bool include_internal);

    // Hands a closure box back to Rust, or queues it if a dispatch is in flight.
    void
    DropClosure(void* closure_ptr);
    void
    FlushPendingDrops();

    // The new dispatch method that handles multiple closures per event
    void
    DispatchEvent(wxEvent& event);

    // Special dispatch method for close events with correct signature
    void
    DispatchCloseEvent(wxCloseEvent& event);

private:
    // Runs one pre-copied list of closures. Returns true if any of them consumed
    // the event. Skips entries that an earlier closure in the same dispatch
    // unbound.
    bool
    RunClosures(const std::vector<RustClosureInfo>& snapshot, wxEvent& event,
                bool keep_dispatching_after_consume);

    // Whether the closure bound with `token` is one of wxDragon's own lifetime bindings.
    bool
    IsInternal(size_t token) const
    {
        auto it = tokenMap.find(token);
        return it != tokenMap.end() && std::get<3>(it->second);
    }
};

// RAII guard that keeps closure-box drops deferred for the duration of a
// dispatch, so a handler that unbinds itself does not free the closure that is
// still running.
class WxdDispatchGuard {
public:
    WxdDispatchGuard(WxdEventHandler* handler, wxEvent& event) : m_handler(handler), m_event(event)
    {
        ++m_handler->dispatchDepth;
    }

    ~WxdDispatchGuard()
    {
        if (m_handler->dispatchDepth > 1) {
            --m_handler->dispatchDepth;
            return;
        }
        // The outermost dispatch. The handler still counts as dispatching while the queued
        // closures drop: a Drop impl may delete the owner, and the handler has to outlive
        // this destructor. Whatever such a Drop unbinds is queued again, hence the loop.
        while (!m_handler->pendingDrops.empty()) {
            m_handler->FlushPendingDrops();
        }
        m_handler->dispatchDepth = 0;
        if (m_handler->ownerDeleted) {
            // Whatever the closures left the event as, wxWidgets must see it as handled
            // (see RunClosures).
            m_event.Skip(false);
            delete m_handler;
        }
    }

    WxdDispatchGuard(const WxdDispatchGuard&) = delete;
    WxdDispatchGuard&
    operator=(const WxdDispatchGuard&) = delete;

private:
    WxdEventHandler* m_handler;
    wxEvent& m_event;
};

// Define WxdHandlerClientData destructor
WxdHandlerClientData::~WxdHandlerClientData()
{
    WXD_LOG_TRACEF("WxdHandlerClientData destroying for handler %p", handler);
    if (handler && handler->dispatchDepth > 0) {
        // One of the handler's closures is running. Leave the handler and its closures to
        // the dispatch that is on the stack (see WxdEventHandler::ownerDeleted).
        handler->ownerDeleted = true;
        handler->ownerHandler = nullptr;
        return;
    }
    delete handler;
}

bool
WxdHandlerClientData::UnbindClosure(size_t token, bool allow_internal)
{
    if (handler) {
        return handler->UnbindClosure(token, allow_internal);
    }
    return false;
}

// WxdEventHandler Destructor Implementation
WxdEventHandler::~WxdEventHandler()
{
    WXD_LOG_TRACEF("WxdEventHandler 0x%" PRIxPTR " destroying. cls=%s", (uintptr_t)this,
                   wx_cls(ownerHandler).c_str());
    // Anything unbound during a dispatch that never reached a flush.
    this->FlushPendingDrops();
    for (auto const& [key, closure_vector] : closureMap) {
        for (auto const& info : closure_vector) {
            if (info.closure_ptr) {
                // Tell Rust to drop the Box corresponding to this pointer
                drop_rust_event_closure_box(info.closure_ptr);
            }
        }
    }
    // Clear the maps (optional, as the handler is being destroyed)
    closureMap.clear();
    wx_bindings_made.clear();
}

void
WxdEventHandler::DropClosure(void* closure_ptr)
{
    if (!closure_ptr) {
        return;
    }
    if (this->dispatchDepth > 0) {
        // The box may be the closure we are running right now, or one a later
        // iteration of the dispatch loop still has a pointer to.
        this->pendingDrops.push_back(closure_ptr);
        return;
    }
    drop_rust_event_closure_box(closure_ptr);
}

void
WxdEventHandler::FlushPendingDrops()
{
    // Swap the queue out first: a Rust Drop impl may unbind further handlers,
    // and those land in a fresh queue rather than reallocating under us.
    std::vector<void*> batch;
    batch.swap(this->pendingDrops);
    for (void* closure_ptr : batch) {
        if (closure_ptr) {
            drop_rust_event_closure_box(closure_ptr);
        }
    }
}

bool
WxdEventHandler::UnbindClosure(size_t token, bool allow_internal)
{
    // Look up token in map
    auto token_it = this->tokenMap.find(token);
    if (token_it == this->tokenMap.end()) {
        return false; // Token doesn't exist or already unbound
    }
    if (std::get<3>(token_it->second) && !allow_internal) {
        return false; // wxDragon's own lifetime binding, kept until DESTROY
    }

    // Extract location info (C++11 compatible)
    wxEventType event_type = std::get<0>(token_it->second);
    wxd_Id widget_id = std::get<1>(token_it->second);
    void* closure_ptr = std::get<2>(token_it->second);
    std::pair<wxEventType, wxd_Id> map_key = { event_type, widget_id };

    // Find the closure vector
    auto closure_it = this->closureMap.find(map_key);
    if (closure_it == this->closureMap.end()) {
        this->tokenMap.erase(token_it); // Remove stale token mapping (closure vector not found)
        return false;
    }

    auto& closure_vec = closure_it->second;

    // Search for the closure by token (tokens are unique)
    bool found = false;
    for (auto vec_it = closure_vec.begin(); vec_it != closure_vec.end(); ++vec_it) {
        if (vec_it->token == token) {
            // Found it! Hand the Rust closure back (deferred if we are dispatching)
            this->DropClosure(vec_it->closure_ptr);

            // Remove from vector
            closure_vec.erase(vec_it);
            found = true;
            break;
        }
    }

    // Remove token from map only if closure was found
    if (!found) {
        return false;
    }
    this->tokenMap.erase(token_it);

    // If no more closures for this event, unbind from wxWidgets
    if (closure_vec.empty()) {
        this->closureMap.erase(closure_it);
        this->wx_bindings_made.erase(map_key);

        // Disconnect from wxWidgets event system
        if (IsVetableEventType(event_type)) {
            if (IsSessionEventType(event_type)) {
                this->ownerHandler->Unbind(event_type, &WxdEventHandler::DispatchEvent, this,
                                           widget_id, widget_id);
            }
            else {
                wxEventFunction event_func;
                if (event_type == wxEVT_CLOSE_WINDOW) {
                    event_func = wxCloseEventHandler(WxdEventHandler::DispatchCloseEvent);
                }
                else {
                    event_func = wxEventHandler(WxdEventHandler::DispatchEvent);
                }
                this->ownerHandler->Disconnect(event_type, event_func, nullptr, this);
            }
        }
        else {
            // For Bind-based events, provide ID range for Unbind
            this->ownerHandler->Unbind(event_type, &WxdEventHandler::DispatchEvent, this, widget_id,
                                       widget_id);
        }
    }

    return true;
}

size_t
WxdEventHandler::UnbindAll(bool include_internal)
{
    // Copy tokens to avoid iterator invalidation
    std::vector<size_t> tokens;
    tokens.reserve(this->tokenMap.size());
    for (const auto& kv : this->tokenMap) {
        tokens.push_back(kv.first);
    }
    size_t removed = 0;
    for (size_t t : tokens) {
        if (this->UnbindClosure(t, include_internal)) {
            ++removed;
        }
    }
    return removed;
}

bool
WxdEventHandler::RunClosures(const std::vector<RustClosureInfo>& snapshot, wxEvent& event,
                             bool keep_dispatching_after_consume)
{
    bool event_consumed = false;

    for (auto const& info : snapshot) {
        if (!info.closure_ptr || !info.rust_trampoline) {
            continue;
        }

        // An earlier closure in this same dispatch may have unbound this one.
        // A handler that is no longer bound must not run, and its box is
        // already queued to drop. Checking closure_ptr as well as the token
        // keeps this correct even if a token were ever reused.
        auto token_it = this->tokenMap.find(info.token);
        if (token_it == this->tokenMap.end() || std::get<2>(token_it->second) != info.closure_ptr) {
            continue;
        }

        // Reset skip to true before each handler call
        event.Skip(true);

        // Call the Rust trampoline function
        info.rust_trampoline(info.closure_ptr, reinterpret_cast<wxd_Event_t*>(&event));

        // If the closure got the owner deleted, the event has to count as handled:
        // wxWidgets only stops using the handler it was calling when the event wasn't
        // skipped.
        if (this->ownerDeleted) {
            event.Skip(false);
        }

        // Check if this handler consumed the event
        if (!event.GetSkipped()) {
            event_consumed = true;
            if (!keep_dispatching_after_consume) {
                break; // Stop processing further handlers
            }
        }
    }

    return event_consumed;
}

// New DispatchEvent method that handles multiple closures per event
void
WxdEventHandler::DispatchEvent(wxEvent& event)
{
    wxEventType eventType = event.GetEventType();
    wxd_Id id = event.GetId(); // Get the widget ID from the event

#ifdef __WXGTK__
    const bool keep_dispatching_after_consume = eventType == wxEVT_TASKBAR_LEFT_DOWN;
#else
    const bool keep_dispatching_after_consume = false;
#endif

    // Create keys for specific ID and wxID_ANY
    std::pair<wxEventType, wxd_Id> key_specific_id = { eventType, id };
    std::pair<wxEventType, wxd_Id> key_any_id = { eventType, wxID_ANY };
    const bool specific_key_is_any = key_specific_id == key_any_id;

    // Copy the closure lists before calling into Rust. A closure may Bind or
    // Unbind on this same handler, and either one invalidates iterators into
    // the vectors held by closureMap - Unbind erases an element (and can erase
    // the whole vector when it empties), Bind push_backs and can reallocate.
    std::vector<RustClosureInfo> specific_closures;
    std::vector<RustClosureInfo> any_closures;

    auto it_specific = closureMap.find(key_specific_id);
    if (it_specific != closureMap.end()) {
        specific_closures = it_specific->second;
    }
    if (!specific_key_is_any) {
        auto it_any = closureMap.find(key_any_id);
        if (it_any != closureMap.end()) {
            any_closures = it_any->second;
        }
    }

    // On the owning window's own DESTROY, wxDragon's internal bindings (the one that
    // invalidates the window's WindowHandle among them) run after the application's, so
    // an application handler still sees its window as valid and can compare the event
    // object with it. They run even if an application handler consumed the event, or the
    // handle registry would keep a pointer to the deleted window.
    const bool owner_destroy = eventType == wxEVT_DESTROY && event.GetEventObject() == ownerHandler;
    std::vector<RustClosureInfo> internal_closures;
    if (owner_destroy) {
        auto is_application = [this](const RustClosureInfo& info) {
            return !this->IsInternal(info.token);
        };
        auto set_aside_internal = [&](std::vector<RustClosureInfo>& closures) {
            auto first_internal =
                std::stable_partition(closures.begin(), closures.end(), is_application);
            internal_closures.insert(internal_closures.end(), first_internal, closures.end());
            closures.erase(first_internal, closures.end());
        };
        set_aside_internal(specific_closures);
        set_aside_internal(any_closures);
    }

    // Keep closure-box drops queued until this dispatch (and any nested one)
    // has unwound, so a self-unbinding handler is not freed mid-call. The
    // guard outlives the DESTROY cleanup at the bottom of this function.
    WxdDispatchGuard dispatch_guard(this, event);

    // Process Specific ID Handlers first
    bool event_consumed =
        this->RunClosures(specific_closures, event, keep_dispatching_after_consume);

    // Process wxID_ANY handlers only when they are distinct from the specific-ID lookup.
    if (!event_consumed && !specific_key_is_any) {
        event_consumed = this->RunClosures(any_closures, event, keep_dispatching_after_consume);
    }

    if (owner_destroy) {
        (void)this->RunClosures(internal_closures, event, true);
    }

    // Set final event state
    if (event_consumed) {
        event.Skip(false);
    }
    else {
        // DESTROY events should NEVER propagate to parent windows.
        // When a child window is destroyed, only that window (and its children)
        // should receive the DESTROY event. If we Skip() here, the event would
        // propagate up the window hierarchy, incorrectly triggering DESTROY
        // handlers on parent windows that are still alive.
        if (eventType == wxEVT_DESTROY) {
            event.Skip(false);
        }
        // General handling for all vetable events
        else if (IsEventVetoed(event)) {
            // Event was vetoed, don't allow it to continue to default handlers
            event.Skip(false);
        }
        else {
            event.Skip(true);
        }
    }

    // Release closures only when this handler's owning window is being destroyed.
    // wxAUI destroys temporary floating windows while re-docking panes; their
    // DESTROY events can reach the managed frame's handler, but must not release
    // the frame's callbacks.
    if (owner_destroy && !this->ownerDeleted) {
        // Intentionally ignore the return value of UnbindAll() as we do not need to know
        // how many handlers were unbound; this is a final cleanup step, so it removes
        // wxDragon's internal bindings as well.
        (void)this->UnbindAll(true);
    }

    // With the owner gone there is nothing left to unbind from, and the closures are dropped
    // with this handler when the outermost dispatch unwinds. An inner dispatch still has to
    // leave the event as handled (see RunClosures); the outermost one does so in its guard.
    if (this->ownerDeleted) {
        event.Skip(false);
    }
}

// Special dispatch method for close events
void
WxdEventHandler::DispatchCloseEvent(wxCloseEvent& event)
{
    // Call the general DispatchEvent method
    DispatchEvent(event);

    // After processing, if the event was vetoed, we're done
    if (event.GetVeto()) {
        return;
    }
}

// --- C API Implementation ---

// Gets the handler associated with the wxEvtHandler via client data,
// creating it if it doesn't exist.
WxdEventHandler*
GetOrCreateEventHandler(wxEvtHandler* handler)
{
    if (!handler)
        return nullptr;

    // Use ClientObject so wxWidgets owns the lifetime and will delete it
    WxdHandlerClientData* clientData =
        static_cast<WxdHandlerClientData*>(handler->GetClientObject());
    WxdEventHandler* customHandler = nullptr;

    if (!clientData) {
        // Create the handler
        customHandler = new WxdEventHandler(handler);
        // Create the client data wrapper to manage the handler's lifetime
        clientData = new WxdHandlerClientData(customHandler);
        // Associate client object with the wxEvtHandler (ownership transferred to wxWidgets)
        handler->SetClientObject(clientData);
        WXD_LOG_TRACEF(
            "GetOrCreateEventHandler: created clientData %p with handler %p for wxEvtHandler %p",
            clientData, customHandler, handler);
    }
    else {
        customHandler = clientData->handler;
        if (customHandler) {
            customHandler->ownerHandler = handler; // Update owner pointer
        }
        WXD_LOG_TRACEF(
            "GetOrCreateEventHandler: reused existing clientData %p with handler %p for wxEvtHandler %p",
            clientData, customHandler, handler);
    }

    return customHandler;
}

// --- C++ Closure Wrapper (Functor) ---

// A simple functor class to wrap the Rust callback and data pointer.
// Its lifetime is managed by wxWidgets when bound using `wxEvtHandler::Bind`.
// Based on wxRust2 CxxClosureVoid.
class CxxClosureVoid {
public:
    // Type alias for the Rust trampoline function signature
    // It takes the Rust closure data (as void*) and the event pointer (as void*)
    // Note: Argument order might differ from previous attempts, match Rust definition.
    typedef void (*RustTrampolineFn)(void* closure_data, void* event_ptr);

    RustTrampolineFn fn_ptr; // Pointer to the Rust trampoline function
    void* param_ptr;         // Pointer to the Rust closure Box
    bool owned_by_wx;        // NEW: Flag to track ownership transfer

    // Constructor: Store the Rust pointers, initially not owned by wx
    CxxClosureVoid(void* fn, void* param)
        : fn_ptr(reinterpret_cast<RustTrampolineFn>(fn)), param_ptr(param),
          owned_by_wx(false) // Initialize flag
    {
        // WXD_LOG_TRACEF("CxxClosureVoid %p created fn=%p, param=%p, owned=%d", this, fn, param, owned_by_wx);
    }

    // Copy Constructor: Also copies the ownership flag state.
    CxxClosureVoid(const CxxClosureVoid& other)
        : fn_ptr(other.fn_ptr), param_ptr(other.param_ptr),
          owned_by_wx(
              other.owned_by_wx) // CORRECT: Copy should inherit ownership state (initially false)
    {
        // WXD_LOG_TRACEF("CxxClosureVoid %p copy constructed from %p (owned=%d)", this, &other, owned_by_wx);
    }

    // Destructor: Only the wxWidgets-managed copy should drop the Rust Box.
    ~CxxClosureVoid()
    {
        // WXD_LOG_TRACEF("CxxClosureVoid %p destroyed. Checking ownership (owned=%d) for param=%p", this, owned_by_wx, param_ptr);

        // If owned_by_wx is TRUE, this is the *original* stack-allocated functor
        // whose ownership was transferred to the wxWidgets copy. DO NOT DROP here.
        if (owned_by_wx) {
            // WXD_LOG_TRACEF("CxxClosureVoid %p: Original functor (%p) destroyed, NOT dropping param=%p as owned by wx", this, param_ptr);
            return; // Don't drop if ownership was transferred
        }

        // If owned_by_wx is FALSE, this is either:
        // 1. The wxWidgets-managed copy being destroyed (param_ptr should be valid).
        // 2. The original functor being destroyed *because binding failed* (param_ptr should be valid).
        // In both cases where owned_by_wx is false, we *should* drop the box if the pointer is valid.
        if (param_ptr) {
            // WXD_LOG_TRACEF("CxxClosureVoid %p: Dropping Rust box param=%p as NOT owned by wx", this, param_ptr);
            drop_rust_event_closure_box(param_ptr);
            param_ptr = nullptr; // Avoid potential double drop if destructor called again somehow
        }
        // else: Warning if param_ptr is null when not owned? Might indicate logic error elsewhere.
    }

    // operator(): This is called by wxWidgets when the event fires.
    // It must accept the specific wxEvent subclass corresponding to the event type
    // it was bound with (e.g., wxCommandEvent&, wxCloseEvent&).
    // We define multiple operator() overloads or use templates if needed,
    // but the trampoline simplifies this: we just need one that takes wxEvent&.
    void
    operator()(wxEvent& event)
    {
        if (fn_ptr && param_ptr) {
            fn_ptr(param_ptr, reinterpret_cast<void*>(&event));
        }
        else {
            WXD_LOG_WARN("CxxClosureVoid operator() called but fn_ptr or param_ptr is null!");
            event.Skip();
        }
    }
};

void
WxdEventHandler::BindClosure(wxEventType wx_event_type, wxd_Id actual_id, void* rust_trampoline_fn,
                             void* rust_closure_ptr, size_t token, bool internal)
{
    std::pair<wxEventType, wxd_Id> map_key = { wx_event_type, actual_id };

    // Create closure info with token
    RustClosureInfo new_info = { rust_closure_ptr,
                                 reinterpret_cast<wxd_ClosureCallback>(rust_trampoline_fn), token };

    // First binding for this event? Connect to wxWidgets
    if (!this->wx_bindings_made[map_key]) {
        if (IsVetableEventType(wx_event_type)) {
            if (IsSessionEventType(wx_event_type)) {
                // Bind session events before wxApp's default session handler.
                this->ownerHandler->Bind(wx_event_type, &WxdEventHandler::DispatchEvent, this,
                                         actual_id, actual_id);
            }
            else {
                wxEventFunction event_func;
                if (wx_event_type == wxEVT_CLOSE_WINDOW) {
                    event_func = wxCloseEventHandler(WxdEventHandler::DispatchCloseEvent);
                }
                else {
                    event_func = wxEventHandler(WxdEventHandler::DispatchEvent);
                }
                this->ownerHandler->Connect(wx_event_type, event_func, nullptr, this);
            }
        }
        else {
            this->ownerHandler->Bind(wx_event_type, &WxdEventHandler::DispatchEvent, this,
                                     actual_id, actual_id);
        }
        this->wx_bindings_made[map_key] = true;
    }

    // Add closure to vector
    this->closureMap[map_key].push_back(new_info);

    // Store token mapping for fast lookup
    this->tokenMap[token] = std::make_tuple(wx_event_type, actual_id, rust_closure_ptr, internal);
}

// --- C API Implementation ---

// Shared by wxd_EvtHandler_Bind and wxd_EvtHandler_BindInternal.
static void
BindTokenClosure(wxd_EvtHandler_t* handler, WXDEventTypeCEnum eventTypeC, void* rust_trampoline_fn,
                 void* rust_closure_ptr, size_t token, bool internal)
{
    wxEvtHandler* wx_handler = reinterpret_cast<wxEvtHandler*>(handler);
    if (!wx_handler) {
        WXD_LOG_WARN("wxd_EvtHandler_Bind: null handler");
        if (rust_closure_ptr) {
            drop_rust_event_closure_box(rust_closure_ptr);
        }
        return;
    }

    if (!rust_trampoline_fn || !rust_closure_ptr) {
        WXD_LOG_WARNF("wxd_EvtHandler_Bind: null trampoline (%p) or closure (%p)",
                      rust_trampoline_fn, rust_closure_ptr);
        if (rust_closure_ptr) {
            drop_rust_event_closure_box(rust_closure_ptr);
        }
        return;
    }

    // Get or create the custom event handler
    WxdEventHandler* customHandler = GetOrCreateEventHandler(wx_handler);
    if (!customHandler) {
        WXD_LOG_WARN("wxd_EvtHandler_Bind: Failed to create custom handler");
        if (rust_closure_ptr) {
            drop_rust_event_closure_box(rust_closure_ptr);
        }
        return;
    }

    wxEventType wx_event_type = get_wx_event_type_for_c_enum(eventTypeC);
    if (wx_event_type == wxEVT_NULL) {
        WXD_LOG_WARNF("wxd_EvtHandler_Bind: unsupported event type %d", (int)eventTypeC);
        if (rust_closure_ptr) {
            drop_rust_event_closure_box(rust_closure_ptr);
        }
        return;
    }

    customHandler->BindClosure(wx_event_type, wxID_ANY, rust_trampoline_fn, rust_closure_ptr,
                               token, internal);
}

// NEW: Token-based event binding implementation
extern "C" void
wxd_EvtHandler_Bind(wxd_EvtHandler_t* handler, WXDEventTypeCEnum eventTypeC,
                    void* rust_trampoline_fn, void* rust_closure_ptr, size_t token)
{
    BindTokenClosure(handler, eventTypeC, rust_trampoline_fn, rust_closure_ptr, token, false);
}

extern "C" void
wxd_EvtHandler_BindInternal(wxd_EvtHandler_t* handler, WXDEventTypeCEnum eventTypeC,
                            void* rust_trampoline_fn, void* rust_closure_ptr, size_t token)
{
    BindTokenClosure(handler, eventTypeC, rust_trampoline_fn, rust_closure_ptr, token, true);
}

// NEW: ID-specific event binding with token
extern "C" void
wxd_EvtHandler_BindWithId(wxd_EvtHandler_t* handler, WXDEventTypeCEnum eventTypeC, int id,
                          void* rust_trampoline_fn, void* rust_closure_ptr, size_t token)
{
    wxEvtHandler* wx_handler = reinterpret_cast<wxEvtHandler*>(handler);
    if (!wx_handler) {
        WXD_LOG_WARN("wxd_EvtHandler_BindWithId: null handler");
        if (rust_closure_ptr) {
            drop_rust_event_closure_box(rust_closure_ptr);
        }
        return;
    }

    if (!rust_trampoline_fn || !rust_closure_ptr) {
        WXD_LOG_WARNF("wxd_EvtHandler_BindWithId: null trampoline (%p) or closure (%p)",
                      rust_trampoline_fn, rust_closure_ptr);
        if (rust_closure_ptr) {
            drop_rust_event_closure_box(rust_closure_ptr);
        }
        return;
    }

    // Get or create the custom event handler
    WxdEventHandler* customHandler = GetOrCreateEventHandler(wx_handler);
    if (!customHandler) {
        WXD_LOG_WARN("wxd_EvtHandler_BindWithId: Failed to create custom handler");
        if (rust_closure_ptr) {
            drop_rust_event_closure_box(rust_closure_ptr);
        }
        return;
    }

    wxEventType wx_event_type = get_wx_event_type_for_c_enum(eventTypeC);
    if (wx_event_type == wxEVT_NULL) {
        WXD_LOG_WARNF("wxd_EvtHandler_BindWithId: unsupported event type %d", (int)eventTypeC);
        if (rust_closure_ptr) {
            drop_rust_event_closure_box(rust_closure_ptr);
        }
        return;
    }

    customHandler->BindClosure(wx_event_type, id, rust_trampoline_fn, rust_closure_ptr, token);
}

/**
 * Unbinds (removes) an event handler associated with the given token from the specified wxEvtHandler.
 *
 * Cleanup behavior:
 * - If a handler matching the token is found, the associated Rust closure is dropped (freed).
 * - If this was the last handler for a given event type and ID, the corresponding wxWidgets event connection is disconnected.
 *
 * Return value:
 * - Returns true if a handler was found and removed (and cleanup performed).
 * - Returns false if no handler was found for the given token (no cleanup performed).
 */
extern "C" bool
wxd_EvtHandler_Unbind(wxd_EvtHandler_t* handler, size_t token)
{
    wxEvtHandler* wx_handler = reinterpret_cast<wxEvtHandler*>(handler);
    if (!wx_handler) {
        return false;
    }

    // Get existing handler (don't create new one)
    // Retrieve our client object (owned by wxWidgets)
    WxdHandlerClientData* clientData =
        static_cast<WxdHandlerClientData*>(wx_handler->GetClientObject());
    if (!clientData || !clientData->handler) {
        return false; // No handlers bound yet
    }

    return clientData->UnbindClosure(token, false);
}

// NEW: Unbind all closures for the given handler. Returns count removed.
extern "C" size_t
wxd_EvtHandler_UnbindAll(wxd_EvtHandler_t* handler)
{
    wxEvtHandler* wx_handler = reinterpret_cast<wxEvtHandler*>(handler);
    if (!wx_handler) {
        return 0;
    }

    WxdHandlerClientData* clientData =
        static_cast<WxdHandlerClientData*>(wx_handler->GetClientObject());
    if (!clientData || !clientData->handler) {
        return 0; // Nothing to unbind
    }

    return clientData->handler->UnbindAll(false);
}

// --- Event Accessors (Unchanged) ---

// Implementation for wxd_Event_GetId
wxd_Id
wxd_Event_GetId(wxd_Event_t* event)
{
    if (!event)
        return wxID_ANY;
    return ((wxEvent*)event)->GetId();
}

// Implementation for wxd_Event_GetEventObject
wxd_Window_t*
wxd_Event_GetEventObject(wxd_Event_t* event)
{
    if (!event)
        return nullptr;
    // GetEventObject returns wxObject*. We need to check if it's a window.
    wxObject* obj = ((wxEvent*)event)->GetEventObject();
    wxWindow* win = wxDynamicCast(obj, wxWindow);
    return reinterpret_cast<wxd_Window_t*>(win);
}

// ADDED: Correct signature for Skip
extern "C" void
wxd_Event_Skip(wxd_Event_t* event, bool skip)
{
    if (!event)
        return;
    ((wxEvent*)event)->Skip(skip);
}

// --- NEW: Event Data Accessors Implementation ---

// Accessors for specific event types
WXD_EXPORTED int
wxd_CommandEvent_GetString(const wxd_Event_t* event, char* buffer, size_t buffer_len)
{
    if (!event)
        return -1;
    wxCommandEvent* cmdEvent = wxDynamicCast((wxEvent*)event, wxCommandEvent);
    if (!cmdEvent)
        return -1; // Return -1 if not a command event
    wxString str = cmdEvent->GetString();
    return (int)wxd_cpp_utils::copy_wxstring_to_buffer(str, buffer, buffer_len);
}

WXD_EXPORTED bool
wxd_CommandEvent_IsChecked(wxd_Event_t* event)
{
    if (!event)
        return false;
    wxEvent* baseEvent = static_cast<wxEvent*>(static_cast<void*>(event)); // Cast via void*
    wxCommandEvent* cmdEvent = dynamic_cast<wxCommandEvent*>(baseEvent);
    if (!cmdEvent)
        return false; // Not a command event or derived

    return cmdEvent->IsChecked();
}

WXD_EXPORTED wxd_Point
wxd_MouseEvent_GetPosition(wxd_Event_t* event)
{
    wxd_Point defaultPos = { -1, -1 };
    if (!event)
        return defaultPos;
    wxEvent* baseEvent = static_cast<wxEvent*>(static_cast<void*>(event)); // Cast via void*
    wxMouseEvent* mouseEvent = dynamic_cast<wxMouseEvent*>(baseEvent);
    if (!mouseEvent)
        return defaultPos; // Not a mouse event or derived

    wxPoint wxPos = mouseEvent->GetPosition();
    wxd_Point pos = { wxPos.x, wxPos.y };
    return pos;
}

WXD_EXPORTED int
wxd_KeyEvent_GetKeyCode(wxd_Event_t* event)
{
    if (!event)
        return 0;
    wxEvent* baseEvent = static_cast<wxEvent*>(static_cast<void*>(event)); // Cast via void*
    wxKeyEvent* keyEvent = dynamic_cast<wxKeyEvent*>(baseEvent);
    if (!keyEvent)
        return 0; // Not a key event or derived

    return keyEvent->GetKeyCode();
}

WXD_EXPORTED int
wxd_KeyEvent_GetUnicodeKey(wxd_Event_t* event)
{
    if (!event)
        return 0;
    wxEvent* baseEvent = static_cast<wxEvent*>(static_cast<void*>(event)); // Cast via void*
    wxKeyEvent* keyEvent = dynamic_cast<wxKeyEvent*>(baseEvent);
    if (!keyEvent)
        return 0; // Not a key event or derived

    return keyEvent->GetUnicodeKey();
}

WXD_EXPORTED uint32_t
wxd_KeyEvent_GetRawKeyCode(wxd_Event_t* event)
{
    if (!event)
        return 0;
    wxEvent* baseEvent = static_cast<wxEvent*>(static_cast<void*>(event)); // Cast via void*
    wxKeyEvent* keyEvent = dynamic_cast<wxKeyEvent*>(baseEvent);
    if (!keyEvent)
        return 0; // Not a key event or derived

    return keyEvent->GetRawKeyCode();
}

WXD_EXPORTED uint32_t
wxd_KeyEvent_GetRawKeyFlags(wxd_Event_t* event)
{
    if (!event)
        return 0;
    wxEvent* baseEvent = static_cast<wxEvent*>(static_cast<void*>(event)); // Cast via void*
    wxKeyEvent* keyEvent = dynamic_cast<wxKeyEvent*>(baseEvent);
    if (!keyEvent)
        return 0; // Not a key event or derived

    return keyEvent->GetRawKeyFlags();
}

// ADDED: Implementation for wxd_CommandEvent_GetInt
WXD_EXPORTED int
wxd_CommandEvent_GetInt(wxd_Event_t* event)
{
    if (!event)
        return 0;
    wxEvent* wx_event = reinterpret_cast<wxEvent*>(event);
    wxCommandEvent* command_event = wxDynamicCast(wx_event, wxCommandEvent);
    if (!command_event)
        return 0;

    return command_event->GetInt();
}

// ADDED: Scroll Event Data Accessors
WXD_EXPORTED int
wxd_ScrollEvent_GetPosition(wxd_Event_t* event)
{
    if (!event)
        return -1;
    wxScrollEvent* scrollEvent = wxDynamicCast((wxEvent*)event, wxScrollEvent);
    if (!scrollEvent) {
        wxScrollWinEvent* scrollWinEvent = wxDynamicCast((wxEvent*)event, wxScrollWinEvent);
        if (!scrollWinEvent)
            return -1;
        return scrollWinEvent->GetPosition();
    }
    return scrollEvent->GetPosition();
}

WXD_EXPORTED int
wxd_ScrollEvent_GetOrientation(wxd_Event_t* event)
{
    if (!event)
        return -1;
    wxScrollEvent* scrollEvent = wxDynamicCast((wxEvent*)event, wxScrollEvent);
    if (!scrollEvent) {
        wxScrollWinEvent* scrollWinEvent = wxDynamicCast((wxEvent*)event, wxScrollWinEvent);
        if (!scrollWinEvent)
            return -1;
        return scrollWinEvent->GetOrientation();
    }
    return scrollEvent->GetOrientation();
}

// Forward declaration
static wxEventType
get_wx_event_type_for_c_enum(WXDEventTypeCEnum c_enum_val);

static WXDEventTypeCEnum
get_c_enum_for_wx_event_type(wxEventType wx_event_type)
{
    // Direct comparison with wxWidgets constants (more reliable than loop)
    if (wx_event_type == wxEVT_CONTEXT_MENU) {
        return WXD_EVENT_TYPE_CONTEXT_MENU;
    }
    if (wx_event_type == wxEVT_MENU_OPEN) {
        return WXD_EVENT_TYPE_MENU_OPEN;
    }
    if (wx_event_type == wxEVT_MENU_CLOSE) {
        return WXD_EVENT_TYPE_MENU_CLOSE;
    }
    if (wx_event_type == wxEVT_MENU_HIGHLIGHT) {
        return WXD_EVENT_TYPE_MENU_HIGHLIGHT;
    }
    if (wx_event_type == wxEVT_MENU) {
        return WXD_EVENT_TYPE_MENU;
    }

    // Fallback to the original loop for other event types
    for (int i = WXD_EVENT_TYPE_NULL; i < WXD_EVENT_TYPE_MAX; i++) {
        WXDEventTypeCEnum c_enum = static_cast<WXDEventTypeCEnum>(i);
        wxEventType wx_type = get_wx_event_type_for_c_enum(c_enum);
        if (wx_type == wx_event_type) {
            return c_enum;
        }
    }

    // If we can't find a matching C enum, return NULL
    return WXD_EVENT_TYPE_NULL;
}

// Add the implementation of wxd_Event_GetEventType
WXDEventTypeCEnum
wxd_Event_GetEventType(wxd_Event_t* event)
{
    if (!event) {
        return WXD_EVENT_TYPE_NULL;
    }
    wxEvent* wx_event = (wxEvent*)event;
    wxEventType eventType = wx_event->GetEventType();

    // PRIORITY: Use dynamic casting for menu events (more reliable than integer comparison)
    // Try wxContextMenuEvent first
    wxContextMenuEvent* ctx_event = wxDynamicCast(wx_event, wxContextMenuEvent);
    if (ctx_event) {
        return WXD_EVENT_TYPE_CONTEXT_MENU;
    }

    // Try wxMenuEvent
    wxMenuEvent* menu_event = wxDynamicCast(wx_event, wxMenuEvent);
    if (menu_event) {
        // Use direct wxEventType comparison with the actual dynamic constants
        if (eventType == wxEVT_MENU_OPEN)
            return WXD_EVENT_TYPE_MENU_OPEN;
        if (eventType == wxEVT_MENU_CLOSE)
            return WXD_EVENT_TYPE_MENU_CLOSE;
        if (eventType == wxEVT_MENU_HIGHLIGHT)
            return WXD_EVENT_TYPE_MENU_HIGHLIGHT;
        // Fallback for regular menu events
        if (eventType == wxEVT_MENU)
            return WXD_EVENT_TYPE_MENU;
    }

    // Standard conversion for all other event types
    WXDEventTypeCEnum c_enum_val = get_c_enum_for_wx_event_type(eventType);
    return c_enum_val;
}

// Implement get_wx_event_type_for_c_enum to handle the mapping
static wxEventType
get_wx_event_type_for_c_enum(WXDEventTypeCEnum c_enum_val)
{
    switch (c_enum_val) {
    case WXD_EVENT_TYPE_COMMAND_BUTTON_CLICKED:
        return wxEVT_BUTTON;
    case WXD_EVENT_TYPE_CLOSE_WINDOW:
        return wxEVT_CLOSE_WINDOW;
    case WXD_EVENT_TYPE_END_SESSION:
        return wxEVT_END_SESSION;
    case WXD_EVENT_TYPE_QUERY_END_SESSION:
        return wxEVT_QUERY_END_SESSION;
    case WXD_EVENT_TYPE_CHECKBOX:
        return wxEVT_CHECKBOX;
    case WXD_EVENT_TYPE_TEXT:
        return wxEVT_TEXT;
    case WXD_EVENT_TYPE_TEXT_ENTER:
        return wxEVT_TEXT_ENTER;
    case WXD_EVENT_TYPE_SIZE:
        return wxEVT_SIZE;
    case WXD_EVENT_TYPE_MENU:
        return wxEVT_MENU;
    case WXD_EVENT_TYPE_LEFT_DOWN:
        return wxEVT_LEFT_DOWN;
    case WXD_EVENT_TYPE_LEFT_UP:
        return wxEVT_LEFT_UP;
    case WXD_EVENT_TYPE_RIGHT_DOWN:
        return wxEVT_RIGHT_DOWN;
    case WXD_EVENT_TYPE_RIGHT_UP:
        return wxEVT_RIGHT_UP;
    case WXD_EVENT_TYPE_MIDDLE_DOWN:
        return wxEVT_MIDDLE_DOWN;
    case WXD_EVENT_TYPE_MIDDLE_UP:
        return wxEVT_MIDDLE_UP;
    case WXD_EVENT_TYPE_LEFT_DCLICK:
        return wxEVT_LEFT_DCLICK;
    case WXD_EVENT_TYPE_RIGHT_DCLICK:
        return wxEVT_RIGHT_DCLICK;
    case WXD_EVENT_TYPE_MIDDLE_DCLICK:
        return wxEVT_MIDDLE_DCLICK;
    case WXD_EVENT_TYPE_MOTION:
        return wxEVT_MOTION;
    case WXD_EVENT_TYPE_MOUSEWHEEL:
        return wxEVT_MOUSEWHEEL;
    case WXD_EVENT_TYPE_MAGNIFY:
        return wxEVT_MAGNIFY;
    case WXD_EVENT_TYPE_SYS_COLOUR_CHANGED:
        return wxEVT_SYS_COLOUR_CHANGED;
    case WXD_EVENT_TYPE_FSWATCHER:
        return wxEVT_FSWATCHER;

    // TaskBarIcon events are handled later in this function (platform-specific support).
    case WXD_EVENT_TYPE_TASKBAR_CLICK:
#ifdef wxEVT_TASKBAR_CLICK
        return wxEVT_TASKBAR_CLICK;
#else
        return wxEVT_NULL;
#endif
    case WXD_EVENT_TYPE_ENTER_WINDOW:
        return wxEVT_ENTER_WINDOW;
    case WXD_EVENT_TYPE_LEAVE_WINDOW:
        return wxEVT_LEAVE_WINDOW;
    case WXD_EVENT_TYPE_KEY_DOWN:
        return wxEVT_KEY_DOWN;
    case WXD_EVENT_TYPE_KEY_UP:
        return wxEVT_KEY_UP;
    case WXD_EVENT_TYPE_CHAR:
        return wxEVT_CHAR;
    case WXD_EVENT_TYPE_CHAR_HOOK:
        return wxEVT_CHAR_HOOK;
    case WXD_EVENT_TYPE_INIT_DIALOG:
        return wxEVT_INIT_DIALOG;
    case WXD_EVENT_TYPE_COMMAND_RADIOBUTTON_SELECTED:
        return wxEVT_RADIOBUTTON;
    case WXD_EVENT_TYPE_COMMAND_RADIOBOX_SELECTED:
        return wxEVT_RADIOBOX;
    case WXD_EVENT_TYPE_COMMAND_LISTBOX_SELECTED:
        return wxEVT_LISTBOX;
    case WXD_EVENT_TYPE_COMMAND_CHOICE_SELECTED:
        return wxEVT_CHOICE;
    case WXD_EVENT_TYPE_COMMAND_COMBOBOX_SELECTED:
        return wxEVT_COMBOBOX;
    case WXD_EVENT_TYPE_COMMAND_COMBOBOX_DROPDOWN:
        return wxEVT_COMBOBOX_DROPDOWN;
    case WXD_EVENT_TYPE_COMMAND_COMBOBOX_CLOSEUP:
        return wxEVT_COMBOBOX_CLOSEUP;
    case WXD_EVENT_TYPE_COMMAND_CHECKLISTBOX_SELECTED:
        return wxEVT_CHECKLISTBOX;
    case WXD_EVENT_TYPE_COMMAND_TOGGLEBUTTON_CLICKED:
        return wxEVT_TOGGLEBUTTON;

    // Tree control events
    case WXD_EVENT_TYPE_TREE_BEGIN_LABEL_EDIT:
        return wxEVT_TREE_BEGIN_LABEL_EDIT;
    case WXD_EVENT_TYPE_TREE_END_LABEL_EDIT:
        return wxEVT_TREE_END_LABEL_EDIT;
    case WXD_EVENT_TYPE_TREE_SEL_CHANGED:
        return wxEVT_TREE_SEL_CHANGED;
    case WXD_EVENT_TYPE_TREE_ITEM_ACTIVATED:
        return wxEVT_TREE_ITEM_ACTIVATED;

    // TreeListCtrl events

    // Slider and spin control events
    case WXD_EVENT_TYPE_SLIDER:
        return wxEVT_SLIDER;
    case WXD_EVENT_TYPE_SPINCTRL:
        return wxEVT_SPINCTRL;
    case WXD_EVENT_TYPE_SPIN_UP:
        return wxEVT_SPIN_UP;
    case WXD_EVENT_TYPE_SPIN_DOWN:
        return wxEVT_SPIN_DOWN;
    case WXD_EVENT_TYPE_SPIN:
        return wxEVT_SPIN;
    case WXD_EVENT_TYPE_SPINCTRLDOUBLE:
        return wxEVT_SPINCTRLDOUBLE;

    // AUI notebook events
#if wxdUSE_AUI && wxUSE_AUI
    case WXD_EVENT_TYPE_AUI_NOTEBOOK_PAGE_CHANGING:
        return wxEVT_AUINOTEBOOK_PAGE_CHANGING;
    case WXD_EVENT_TYPE_AUI_NOTEBOOK_PAGE_CHANGED:
        return wxEVT_AUINOTEBOOK_PAGE_CHANGED;
    case WXD_EVENT_TYPE_AUI_NOTEBOOK_PAGE_CLOSE:
        return wxEVT_AUINOTEBOOK_PAGE_CLOSE;
    case WXD_EVENT_TYPE_AUI_NOTEBOOK_PAGE_CLOSED:
        return wxEVT_AUINOTEBOOK_PAGE_CLOSED;
    case WXD_EVENT_TYPE_AUI_NOTEBOOK_DRAG_DONE:
        return wxEVT_AUINOTEBOOK_DRAG_DONE;
#endif

    // Notebook events
    case WXD_EVENT_TYPE_NOTEBOOK_PAGE_CHANGED:
        return wxEVT_NOTEBOOK_PAGE_CHANGED;
    case WXD_EVENT_TYPE_NOTEBOOK_PAGE_CHANGING:
        return wxEVT_NOTEBOOK_PAGE_CHANGING;

    // Splitter events
    case WXD_EVENT_TYPE_SPLITTER_SASH_POS_CHANGED:
        return wxEVT_SPLITTER_SASH_POS_CHANGED;
    case WXD_EVENT_TYPE_SPLITTER_SASH_POS_CHANGING:
        return wxEVT_SPLITTER_SASH_POS_CHANGING;
    case WXD_EVENT_TYPE_SPLITTER_DOUBLECLICKED:
        return wxEVT_SPLITTER_DOUBLECLICKED;
    case WXD_EVENT_TYPE_SPLITTER_UNSPLIT:
        return wxEVT_SPLITTER_UNSPLIT;

    // List control events
    case WXD_EVENT_TYPE_LIST_ITEM_SELECTED:
        return wxEVT_LIST_ITEM_SELECTED;
    case WXD_EVENT_TYPE_LIST_ITEM_ACTIVATED:
        return wxEVT_LIST_ITEM_ACTIVATED;
    case WXD_EVENT_TYPE_LIST_COL_CLICK:
        return wxEVT_LIST_COL_CLICK;
    case WXD_EVENT_TYPE_LIST_BEGIN_LABEL_EDIT:
        return wxEVT_LIST_BEGIN_LABEL_EDIT;
    case WXD_EVENT_TYPE_LIST_END_LABEL_EDIT:
        return wxEVT_LIST_END_LABEL_EDIT;
    case WXD_EVENT_TYPE_COMMAND_LISTBOX_DOUBLECLICKED:
        return wxEVT_LISTBOX_DCLICK;

    // Picker control events
    case WXD_EVENT_TYPE_COLOURPICKER_CHANGED:
        return wxEVT_COLOURPICKER_CHANGED;
    case WXD_EVENT_TYPE_DATE_CHANGED:
        return wxEVT_DATE_CHANGED;
    case WXD_EVENT_TYPE_TIME_CHANGED:
        return wxEVT_TIME_CHANGED;
    case WXD_EVENT_TYPE_FILEPICKER_CHANGED:
        return wxEVT_FILEPICKER_CHANGED;
    case WXD_EVENT_TYPE_DIRPICKER_CHANGED:
        return wxEVT_DIRPICKER_CHANGED;
    case WXD_EVENT_TYPE_FONTPICKER_CHANGED:
        return wxEVT_FONTPICKER_CHANGED;

    // Treebook events
    case WXD_EVENT_TYPE_TREEBOOK_PAGE_CHANGED:
        return wxEVT_TREEBOOK_PAGE_CHANGED;
    case WXD_EVENT_TYPE_TREEBOOK_PAGE_CHANGING:
        return wxEVT_TREEBOOK_PAGE_CHANGING;
    case WXD_EVENT_TYPE_TREEBOOK_NODE_EXPANDED:
        return wxEVT_TREEBOOK_NODE_EXPANDED;
    case WXD_EVENT_TYPE_TREEBOOK_NODE_COLLAPSED:
        return wxEVT_TREEBOOK_NODE_COLLAPSED;

    // Search control events
    case WXD_EVENT_TYPE_COMMAND_SEARCHCTRL_SEARCH_BTN:
        return wxEVT_SEARCHCTRL_SEARCH_BTN;
    case WXD_EVENT_TYPE_COMMAND_SEARCHCTRL_CANCEL_BTN:
        return wxEVT_SEARCHCTRL_CANCEL_BTN;

    // Hyperlink events
    case WXD_EVENT_TYPE_COMMAND_HYPERLINK:
        return wxEVT_HYPERLINK;

    // Calendar events
    case WXD_EVENT_TYPE_CALENDAR_SEL_CHANGED:
        return wxEVT_CALENDAR_SEL_CHANGED;
    case WXD_EVENT_TYPE_CALENDAR_DOUBLECLICKED:
        return wxEVT_CALENDAR_DOUBLECLICKED;
    case WXD_EVENT_TYPE_CALENDAR_MONTH_CHANGED:
        return wxEVT_CALENDAR_MONTH_CHANGED;
    case WXD_EVENT_TYPE_CALENDAR_YEAR_CHANGED:
        return wxEVT_CALENDAR_YEAR_CHANGED;
    case WXD_EVENT_TYPE_CALENDAR_WEEKDAY_CLICKED:
        return wxEVT_CALENDAR_WEEKDAY_CLICKED;

    // Scroll events
    case WXD_EVENT_TYPE_SCROLL_TOP:
        return wxEVT_SCROLL_TOP;
    case WXD_EVENT_TYPE_SCROLL_BOTTOM:
        return wxEVT_SCROLL_BOTTOM;
    case WXD_EVENT_TYPE_SCROLL_LINEUP:
        return wxEVT_SCROLL_LINEUP;
    case WXD_EVENT_TYPE_SCROLL_LINEDOWN:
        return wxEVT_SCROLL_LINEDOWN;
    case WXD_EVENT_TYPE_SCROLL_PAGEUP:
        return wxEVT_SCROLL_PAGEUP;
    case WXD_EVENT_TYPE_SCROLL_PAGEDOWN:
        return wxEVT_SCROLL_PAGEDOWN;
    case WXD_EVENT_TYPE_SCROLL_THUMBTRACK:
        return wxEVT_SCROLL_THUMBTRACK;
    case WXD_EVENT_TYPE_SCROLL_THUMBRELEASE:
        return wxEVT_SCROLL_THUMBRELEASE;
    case WXD_EVENT_TYPE_SCROLL_CHANGED:
        return wxEVT_SCROLL_CHANGED;

    // Window events
    case WXD_EVENT_TYPE_DESTROY:
        return wxEVT_DESTROY;
    case WXD_EVENT_TYPE_MOVE:
        return wxEVT_MOVE;
    case WXD_EVENT_TYPE_ERASE:
        return wxEVT_ERASE_BACKGROUND;
    case WXD_EVENT_TYPE_SET_FOCUS:
        return wxEVT_SET_FOCUS;
    case WXD_EVENT_TYPE_KILL_FOCUS:
        return wxEVT_KILL_FOCUS;
    case WXD_EVENT_TYPE_ACTIVATE:
        return wxEVT_ACTIVATE;
    case WXD_EVENT_TYPE_PAINT:
        return wxEVT_PAINT;

    // Notification message events
    case WXD_EVENT_TYPE_NOTIFICATION_MESSAGE_CLICK:
        return wxEVT_NOTIFICATION_MESSAGE_CLICK;
    case WXD_EVENT_TYPE_NOTIFICATION_MESSAGE_DISMISSED:
        return wxEVT_NOTIFICATION_MESSAGE_DISMISSED;
    case WXD_EVENT_TYPE_NOTIFICATION_MESSAGE_ACTION:
        return wxEVT_NOTIFICATION_MESSAGE_ACTION;

    // Idle event
    case WXD_EVENT_TYPE_IDLE:
        return wxEVT_IDLE;

    // Drag and drop events (some may not exist in all wxWidgets versions)
    // case WXD_EVENT_TYPE_BEGIN_DRAG: return wxEVT_BEGIN_DRAG;  // Not a standard wxWidgets event
    case WXD_EVENT_TYPE_DROP_FILES:
        return wxEVT_DROP_FILES;
    // case WXD_EVENT_TYPE_DROP_TEXT: return wxEVT_DROP_TEXT;    // Not a standard wxWidgets event
    // case WXD_EVENT_TYPE_END_DRAG: return wxEVT_END_DRAG;      // Not a standard wxWidgets event

    // Additional ListCtrl events
    case WXD_EVENT_TYPE_LIST_BEGIN_DRAG:
        return wxEVT_LIST_BEGIN_DRAG;
    case WXD_EVENT_TYPE_LIST_BEGIN_RDRAG:
        return wxEVT_LIST_BEGIN_RDRAG;
    case WXD_EVENT_TYPE_LIST_DELETE_ITEM:
        return wxEVT_LIST_DELETE_ITEM;
    case WXD_EVENT_TYPE_LIST_DELETE_ALL_ITEMS:
        return wxEVT_LIST_DELETE_ALL_ITEMS;
    case WXD_EVENT_TYPE_LIST_ITEM_DESELECTED:
        return wxEVT_LIST_ITEM_DESELECTED;
    case WXD_EVENT_TYPE_LIST_ITEM_FOCUSED:
        return wxEVT_LIST_ITEM_FOCUSED;
    case WXD_EVENT_TYPE_LIST_ITEM_MIDDLE_CLICK:
        return wxEVT_LIST_ITEM_MIDDLE_CLICK;
    case WXD_EVENT_TYPE_LIST_ITEM_RIGHT_CLICK:
        return wxEVT_LIST_ITEM_RIGHT_CLICK;
    case WXD_EVENT_TYPE_LIST_KEY_DOWN:
        return wxEVT_LIST_KEY_DOWN;
    case WXD_EVENT_TYPE_LIST_INSERT_ITEM:
        return wxEVT_LIST_INSERT_ITEM;
    case WXD_EVENT_TYPE_LIST_COL_RIGHT_CLICK:
        return wxEVT_LIST_COL_RIGHT_CLICK;
    case WXD_EVENT_TYPE_LIST_COL_BEGIN_DRAG:
        return wxEVT_LIST_COL_BEGIN_DRAG;

// Media events
#if wxdUSE_MEDIACTRL && wxUSE_MEDIACTRL
    case WXD_EVENT_TYPE_MEDIA_LOADED:
        return wxEVT_MEDIA_LOADED;
    case WXD_EVENT_TYPE_MEDIA_STOP:
        return wxEVT_MEDIA_STOP;
    case WXD_EVENT_TYPE_MEDIA_FINISHED:
        return wxEVT_MEDIA_FINISHED;
    case WXD_EVENT_TYPE_MEDIA_STATECHANGED:
        return wxEVT_MEDIA_STATECHANGED;
    case WXD_EVENT_TYPE_MEDIA_PLAY:
        return wxEVT_MEDIA_PLAY;
    case WXD_EVENT_TYPE_MEDIA_PAUSE:
        return wxEVT_MEDIA_PAUSE;
#endif

    // DataView events

    // Additional TreeCtrl events
    case WXD_EVENT_TYPE_TREE_SEL_CHANGING:
        return wxEVT_TREE_SEL_CHANGING;
    case WXD_EVENT_TYPE_TREE_ITEM_COLLAPSING:
        return wxEVT_TREE_ITEM_COLLAPSING;
    case WXD_EVENT_TYPE_TREE_ITEM_COLLAPSED:
        return wxEVT_TREE_ITEM_COLLAPSED;
    case WXD_EVENT_TYPE_TREE_ITEM_EXPANDING:
        return wxEVT_TREE_ITEM_EXPANDING;
    case WXD_EVENT_TYPE_TREE_ITEM_EXPANDED:
        return wxEVT_TREE_ITEM_EXPANDED;
    case WXD_EVENT_TYPE_TREE_ITEM_RIGHT_CLICK:
        return wxEVT_TREE_ITEM_RIGHT_CLICK;
    case WXD_EVENT_TYPE_TREE_ITEM_MIDDLE_CLICK:
        return wxEVT_TREE_ITEM_MIDDLE_CLICK;
    case WXD_EVENT_TYPE_TREE_KEY_DOWN:
        return wxEVT_TREE_KEY_DOWN;
    case WXD_EVENT_TYPE_TREE_DELETE_ITEM:
        return wxEVT_TREE_DELETE_ITEM;
    case WXD_EVENT_TYPE_TREE_ITEM_MENU:
        return wxEVT_TREE_ITEM_MENU;
    case WXD_EVENT_TYPE_TREE_BEGIN_DRAG:
        return wxEVT_TREE_BEGIN_DRAG;
    case WXD_EVENT_TYPE_TREE_BEGIN_RDRAG:
        return wxEVT_TREE_BEGIN_RDRAG;
    case WXD_EVENT_TYPE_TREE_END_DRAG:
        return wxEVT_TREE_END_DRAG;
    case WXD_EVENT_TYPE_TREE_STATE_IMAGE_CLICK:
        return wxEVT_TREE_STATE_IMAGE_CLICK;
    case WXD_EVENT_TYPE_TREE_ITEM_GETTOOLTIP:
        return wxEVT_TREE_ITEM_GETTOOLTIP;

    // Tool events
    // case WXD_EVENT_TYPE_TOOL: return wxEVT_TOOL;  // Conflicts with WXD_EVENT_TYPE_CALENDAR_WEEKDAY_CLICKED (both = 123)
    case WXD_EVENT_TYPE_TOOL_ENTER:
        return wxEVT_TOOL_ENTER;

    // Timer event
    case WXD_EVENT_TYPE_TIMER:
        return wxEVT_TIMER;

    // Special events
    case WXD_EVENT_TYPE_ANY:
        return wxEVT_ANY;

// AUI Manager event types
#if wxdUSE_AUI && wxUSE_AUI
    case WXD_EVENT_TYPE_AUI_PANE_BUTTON:
        return wxEVT_AUI_PANE_BUTTON;
    case WXD_EVENT_TYPE_AUI_PANE_CLOSE:
        return wxEVT_AUI_PANE_CLOSE;
    case WXD_EVENT_TYPE_AUI_PANE_MAXIMIZE:
        return wxEVT_AUI_PANE_MAXIMIZE;
    case WXD_EVENT_TYPE_AUI_PANE_RESTORE:
        return wxEVT_AUI_PANE_RESTORE;
    case WXD_EVENT_TYPE_AUI_PANE_ACTIVATED:
        return wxEVT_AUI_PANE_ACTIVATED;
    case WXD_EVENT_TYPE_AUI_RENDER:
        return wxEVT_AUI_RENDER;
#endif

    // RearrangeList event
    case WXD_EVENT_TYPE_COMMAND_REARRANGE_LIST:
        return wxEVT_COMMAND_LISTBOX_SELECTED;

    // CollapsiblePane event
    case WXD_EVENT_TYPE_COLLAPSIBLEPANE_CHANGED:
        return wxEVT_COLLAPSIBLEPANE_CHANGED;

// StyledTextCtrl events - only available when stc feature is enabled
#if wxdUSE_STC && wxUSE_STC
    case WXD_EVENT_TYPE_STC_CHANGE:
        return wxEVT_STC_CHANGE;
    case WXD_EVENT_TYPE_STC_STYLENEEDED:
        return wxEVT_STC_STYLENEEDED;
    case WXD_EVENT_TYPE_STC_CHARADDED:
        return wxEVT_STC_CHARADDED;
    case WXD_EVENT_TYPE_STC_SAVEPOINTREACHED:
        return wxEVT_STC_SAVEPOINTREACHED;
    case WXD_EVENT_TYPE_STC_SAVEPOINTLEFT:
        return wxEVT_STC_SAVEPOINTLEFT;
    case WXD_EVENT_TYPE_STC_ROMODIFYATTEMPT:
        return wxEVT_STC_ROMODIFYATTEMPT;
    case WXD_EVENT_TYPE_STC_DOUBLECLICK:
        return wxEVT_STC_DOUBLECLICK;
    case WXD_EVENT_TYPE_STC_UPDATEUI:
        return wxEVT_STC_UPDATEUI;
    case WXD_EVENT_TYPE_STC_MODIFIED:
        return wxEVT_STC_MODIFIED;
    case WXD_EVENT_TYPE_STC_MACRORECORD:
        return wxEVT_STC_MACRORECORD;
    case WXD_EVENT_TYPE_STC_MARGINCLICK:
        return wxEVT_STC_MARGINCLICK;
    case WXD_EVENT_TYPE_STC_NEEDSHOWN:
        return wxEVT_STC_NEEDSHOWN;
    case WXD_EVENT_TYPE_STC_PAINTED:
        return wxEVT_STC_PAINTED;
    case WXD_EVENT_TYPE_STC_USERLISTSELECTION:
        return wxEVT_STC_USERLISTSELECTION;
    case WXD_EVENT_TYPE_STC_DWELLSTART:
        return wxEVT_STC_DWELLSTART;
    case WXD_EVENT_TYPE_STC_DWELLEND:
        return wxEVT_STC_DWELLEND;
    case WXD_EVENT_TYPE_STC_START_DRAG:
        return wxEVT_STC_START_DRAG;
    case WXD_EVENT_TYPE_STC_DRAG_OVER:
        return wxEVT_STC_DRAG_OVER;
    case WXD_EVENT_TYPE_STC_DO_DROP:
        return wxEVT_STC_DO_DROP;
    case WXD_EVENT_TYPE_STC_ZOOM:
        return wxEVT_STC_ZOOM;
    case WXD_EVENT_TYPE_STC_HOTSPOT_CLICK:
        return wxEVT_STC_HOTSPOT_CLICK;
    case WXD_EVENT_TYPE_STC_HOTSPOT_DCLICK:
        return wxEVT_STC_HOTSPOT_DCLICK;
    case WXD_EVENT_TYPE_STC_CALLTIP_CLICK:
        return wxEVT_STC_CALLTIP_CLICK;
    case WXD_EVENT_TYPE_STC_AUTOCOMP_SELECTION:
        return wxEVT_STC_AUTOCOMP_SELECTION;
    case WXD_EVENT_TYPE_STC_INDICATOR_CLICK:
        return wxEVT_STC_INDICATOR_CLICK;
    case WXD_EVENT_TYPE_STC_INDICATOR_RELEASE:
        return wxEVT_STC_INDICATOR_RELEASE;
    case WXD_EVENT_TYPE_STC_AUTOCOMP_CANCELLED:
        return wxEVT_STC_AUTOCOMP_CANCELLED;
    case WXD_EVENT_TYPE_STC_AUTOCOMP_CHAR_DELETED:
        return wxEVT_STC_AUTOCOMP_CHAR_DELETED;
#endif

// RichText events - only available when richtext feature is enabled
#if wxdUSE_RICHTEXT && wxUSE_RICHTEXT
    case WXD_EVENT_TYPE_RICHTEXT_LEFT_CLICK:
        return wxEVT_RICHTEXT_LEFT_CLICK;
    case WXD_EVENT_TYPE_RICHTEXT_RIGHT_CLICK:
        return wxEVT_RICHTEXT_RIGHT_CLICK;
    case WXD_EVENT_TYPE_RICHTEXT_MIDDLE_CLICK:
        return wxEVT_RICHTEXT_MIDDLE_CLICK;
    case WXD_EVENT_TYPE_RICHTEXT_LEFT_DCLICK:
        return wxEVT_RICHTEXT_LEFT_DCLICK;
    case WXD_EVENT_TYPE_RICHTEXT_RETURN:
        return wxEVT_RICHTEXT_RETURN;
    case WXD_EVENT_TYPE_RICHTEXT_CHARACTER:
        return wxEVT_RICHTEXT_CHARACTER;
    case WXD_EVENT_TYPE_RICHTEXT_DELETE:
        return wxEVT_RICHTEXT_DELETE;
    case WXD_EVENT_TYPE_RICHTEXT_CONTENT_INSERTED:
        return wxEVT_RICHTEXT_CONTENT_INSERTED;
    case WXD_EVENT_TYPE_RICHTEXT_CONTENT_DELETED:
        return wxEVT_RICHTEXT_CONTENT_DELETED;
    case WXD_EVENT_TYPE_RICHTEXT_STYLE_CHANGED:
        return wxEVT_RICHTEXT_STYLE_CHANGED;
    case WXD_EVENT_TYPE_RICHTEXT_SELECTION_CHANGED:
        return wxEVT_RICHTEXT_SELECTION_CHANGED;
    case WXD_EVENT_TYPE_RICHTEXT_STYLESHEET_CHANGING:
        return wxEVT_RICHTEXT_STYLESHEET_CHANGING;
    case WXD_EVENT_TYPE_RICHTEXT_STYLESHEET_CHANGED:
        return wxEVT_RICHTEXT_STYLESHEET_CHANGED;
    case WXD_EVENT_TYPE_RICHTEXT_STYLESHEET_REPLACING:
        return wxEVT_RICHTEXT_STYLESHEET_REPLACING;
    case WXD_EVENT_TYPE_RICHTEXT_STYLESHEET_REPLACED:
        return wxEVT_RICHTEXT_STYLESHEET_REPLACED;
#endif

// TaskBarIcon events - platform-specific support
#if wxUSE_TASKBARICON
    // Basic mouse events supported by the current wxWidgets backend.

    // Windows-only events - check each constant individually
#endif

// WebView event types - only available when webview feature is enabled
#if wxdUSE_WEBVIEW && wxUSE_WEBVIEW
    case WXD_EVENT_TYPE_WEBVIEW_CREATED:
        return wxEVT_WEBVIEW_CREATED;
    case WXD_EVENT_TYPE_WEBVIEW_NAVIGATING:
        return wxEVT_WEBVIEW_NAVIGATING;
    case WXD_EVENT_TYPE_WEBVIEW_NAVIGATED:
        return wxEVT_WEBVIEW_NAVIGATED;
    case WXD_EVENT_TYPE_WEBVIEW_LOADED:
        return wxEVT_WEBVIEW_LOADED;
    case WXD_EVENT_TYPE_WEBVIEW_ERROR:
        return wxEVT_WEBVIEW_ERROR;
    case WXD_EVENT_TYPE_WEBVIEW_NEWWINDOW:
        return wxEVT_WEBVIEW_NEWWINDOW;
    case WXD_EVENT_TYPE_WEBVIEW_NEWWINDOW_FEATURES:
        return wxEVT_WEBVIEW_NEWWINDOW_FEATURES;
    case WXD_EVENT_TYPE_WEBVIEW_TITLE_CHANGED:
        return wxEVT_WEBVIEW_TITLE_CHANGED;
    case WXD_EVENT_TYPE_WEBVIEW_FULLSCREEN_CHANGED:
        return wxEVT_WEBVIEW_FULLSCREEN_CHANGED;
    case WXD_EVENT_TYPE_WEBVIEW_SCRIPT_MESSAGE_RECEIVED:
        return wxEVT_WEBVIEW_SCRIPT_MESSAGE_RECEIVED;
    case WXD_EVENT_TYPE_WEBVIEW_SCRIPT_RESULT:
        return wxEVT_WEBVIEW_SCRIPT_RESULT;
    case WXD_EVENT_TYPE_WEBVIEW_WINDOW_CLOSE_REQUESTED:
        return wxEVT_WEBVIEW_WINDOW_CLOSE_REQUESTED;
    case WXD_EVENT_TYPE_WEBVIEW_BROWSING_DATA_CLEARED:
        return wxEVT_WEBVIEW_BROWSING_DATA_CLEARED;
    case WXD_EVENT_TYPE_WEBVIEW_DOWNLOAD_REQUESTED:
        return wxEVT_WEBVIEW_DOWNLOAD_REQUESTED;
#endif

    // NEW: Menu event types - use actual dynamic wxWidgets constants
    case WXD_EVENT_TYPE_MENU_OPEN:
        return wxEVT_MENU_OPEN;
    case WXD_EVENT_TYPE_MENU_CLOSE:
        return wxEVT_MENU_CLOSE;
    case WXD_EVENT_TYPE_MENU_HIGHLIGHT:
        return wxEVT_MENU_HIGHLIGHT;
    case WXD_EVENT_TYPE_CONTEXT_MENU:
        return wxEVT_CONTEXT_MENU;


    default:
        // Widget-specific event types are registered by the files
        // implementing the widgets themselves, see the registry header.
        return wxd_LookupRegisteredEventType(c_enum_val);
    }
}

// Type checking helper for casting
template <typename T>
T*
wxEvent_SafeDynamicCast(wxd_Event_t* event)
{
    if (!event)
        return nullptr;
    wxEvent* wx_event = reinterpret_cast<wxEvent*>(event);
    return dynamic_cast<T*>(wx_event);
}

// --- Event Type Checking Functions ---

extern "C" int
wxd_IsMouseButtonEvent(wxd_Event_t* event)
{
    if (!event)
        return 0;
    wxEvent* wx_event = reinterpret_cast<wxEvent*>(event);
    wxEventType type = wx_event->GetEventType();

    // Check if it's any of the mouse button event types
    return (type == wxEVT_LEFT_DOWN || type == wxEVT_LEFT_UP || type == wxEVT_RIGHT_DOWN ||
            type == wxEVT_RIGHT_UP || type == wxEVT_MIDDLE_DOWN || type == wxEVT_MIDDLE_UP ||
            type == wxEVT_LEFT_DCLICK || type == wxEVT_RIGHT_DCLICK ||
            type == wxEVT_MIDDLE_DCLICK || type == wxEVT_MOUSEWHEEL) ?
               1 :
               0;
}

extern "C" int
wxd_IsMouseMotionEvent(wxd_Event_t* event)
{
    if (!event)
        return 0;
    wxEvent* wx_event = reinterpret_cast<wxEvent*>(event);
    wxEventType type = wx_event->GetEventType();

    // Check if it's a mouse motion event
    return (type == wxEVT_MOTION) ? 1 : 0;
}

extern "C" int
wxd_IsKeyboardEvent(wxd_Event_t* event)
{
    if (!event)
        return 0;
    wxEvent* wx_event = reinterpret_cast<wxEvent*>(event);
    wxEventType type = wx_event->GetEventType();

    // Check if it's any of the keyboard event types
    return (type == wxEVT_KEY_DOWN || type == wxEVT_KEY_UP || type == wxEVT_CHAR || type == wxEVT_CHAR_HOOK) ? 1 : 0;
}

// --- Notebook specific ---
// This is already implemented in notebook.cpp
/*
WXD_EXPORTED int32_t wxd_NotebookEvent_GetSelection(wxd_Event_t* self) {
    if (!self) return -1;
    wxNotebookEvent* notebookEvent = static_cast<wxNotebookEvent*>(self);
    return notebookEvent->GetSelection();
}
*/

// --- DataView Event Accessors ---

// Header: WXD_EXPORTED bool wxd_DataViewEvent_GetColumn(wxd_Event_t* event, int32_t* column);
WXD_EXPORTED bool
wxd_DataViewEvent_GetColumn(wxd_Event_t* event, int32_t* column)
{
    if (!event || !column)
        return false;
    wxEvent* wx_event = reinterpret_cast<wxEvent*>(event);
    wxDataViewEvent* dve = dynamic_cast<wxDataViewEvent*>(wx_event);
    if (!dve)
        return false;

    *column = dve->GetColumn();
    return true;
}

// Header: WXD_EXPORTED bool wxd_DataViewEvent_GetRow(wxd_Event_t* event, int64_t* row);
WXD_EXPORTED bool
wxd_DataViewEvent_GetRow(wxd_Event_t* event, int64_t* row)
{
    if (!event || !row)
        return false;
    wxEvent* wx_event = reinterpret_cast<wxEvent*>(event);
    wxDataViewEvent* dve = dynamic_cast<wxDataViewEvent*>(wx_event);
    if (!dve)
        return false;

    wxDataViewItem item = dve->GetItem();
    if (!item.IsOk())
        return false;

    // Get the model from the event - this is the correct API in wxWidgets 3.2.8
    wxDataViewModel* model = dve->GetModel();
    if (model) {
        // Try casting to virtual list model first
        wxDataViewVirtualListModel* vmodel = dynamic_cast<wxDataViewVirtualListModel*>(model);
        if (vmodel) {
            // For virtual list models, use the model's GetRow method
            *row = static_cast<int64_t>(vmodel->GetRow(item));
            return true;
        }

        // Try casting to regular list model
        wxDataViewIndexListModel* listModel = dynamic_cast<wxDataViewIndexListModel*>(model);
        if (listModel) {
            // For regular list models, use the model's GetRow method
            *row = static_cast<int64_t>(listModel->GetRow(item));
            return true;
        }
    }

    // Fall back to manual decoding for other model types
    // Regular models encode row index as (row + 1) in the item ID
    if (item.GetID()) {
        *row = static_cast<int64_t>(reinterpret_cast<uintptr_t>(item.GetID()) - 1);
        return true;
    }

    // If we can't determine the row, return false instead of 0
    return false;
}

// Get a variant value from the DataViewEvent
// Returns a cloned variant; caller is responsible for freeing it
WXD_EXPORTED wxd_Variant_t*
wxd_DataViewEvent_GetValue(wxd_Event_t* event)
{
    if (!event)
        return nullptr;
    wxEvent* wx_event = reinterpret_cast<wxEvent*>(event);
    wxDataViewEvent* dve = dynamic_cast<wxDataViewEvent*>(wx_event);
    if (!dve)
        return nullptr;

    wxVariant var = dve->GetValue();

    return reinterpret_cast<wxd_Variant_t*>(new (std::nothrow) wxVariant(var));
}

// Header: WXD_EXPORTED bool wxd_DataViewEvent_SetValue(wxd_Event_t* event, const wxd_Variant_t* value);
WXD_EXPORTED bool
wxd_DataViewEvent_SetValue(wxd_Event_t* event, const wxd_Variant_t* value)
{
    if (!event || !value)
        return false;
    wxEvent* wx_event = reinterpret_cast<wxEvent*>(event);
    wxDataViewEvent* dve = dynamic_cast<wxDataViewEvent*>(wx_event);
    if (!dve)
        return false;

    // Convert wxd_Variant_t to wxVariant - needs proper implementation
    // For now, just return success
    return true;
}

// Header: WXD_EXPORTED bool wxd_DataViewEvent_IsEditCancelled(wxd_Event_t* event);
WXD_EXPORTED bool
wxd_DataViewEvent_IsEditCancelled(wxd_Event_t* event)
{
    if (!event)
        return true;
    wxEvent* wx_event = reinterpret_cast<wxEvent*>(event);
    wxDataViewEvent* dve = dynamic_cast<wxDataViewEvent*>(wx_event);
    if (!dve)
        return true;

    return dve->IsEditCancelled();
}

// Return the mouse position associated with a DataView event, if provided by wxWidgets.
// If the event has no position (most do), returns {-1, -1}.
WXD_EXPORTED wxd_Point
wxd_DataViewEvent_GetPosition(const wxd_Event_t* event)
{
    wxd_Point defaultPos = { -1, -1 };
    if (!event)
        return defaultPos;

    const wxEvent* wx_event = reinterpret_cast<const wxEvent*>(event);
    const wxDataViewEvent* dve = dynamic_cast<const wxDataViewEvent*>(wx_event);
    if (!dve)
        return defaultPos;

    // Not all DataView events populate position. GetPosition() returns whatever wxWidgets provides;
    // for events without position data, this is typically wxDefaultPosition (-1,-1).
    wxPoint p = dve->GetPosition();
    wxd_Point out = { p.x, p.y };
    return out;
}

WXD_EXPORTED const wxd_DataViewItem_t*
wxd_DataViewEvent_GetItem(wxd_Event_t* event)
{
    if (!event)
        return nullptr;

    wxEvent* wx_event = reinterpret_cast<wxEvent*>(event);
    wxDataViewEvent* dve = dynamic_cast<wxDataViewEvent*>(wx_event);
    if (!dve)
        return nullptr;

    wxDataViewItem item = dve->GetItem();

    if (!item.IsOk())
        return nullptr;

    return wxd_DataViewItem_Clone(reinterpret_cast<const wxd_DataViewItem_t*>(&item));
}

// --- Idle Event Implementation ---

WXD_EXPORTED void
wxd_IdleEvent_RequestMore(wxd_Event_t* event, bool needMore)
{
    if (!event)
        return;
    wxEvent* wx_event = reinterpret_cast<wxEvent*>(event);
    wxIdleEvent* idle_event = dynamic_cast<wxIdleEvent*>(wx_event);
    if (!idle_event)
        return;

    idle_event->RequestMore(needMore);
}

WXD_EXPORTED bool
wxd_IdleEvent_MoreRequested(wxd_Event_t* event)
{
    if (!event)
        return false;
    wxEvent* wx_event = reinterpret_cast<wxEvent*>(event);
    wxIdleEvent* idle_event = dynamic_cast<wxIdleEvent*>(wx_event);
    if (!idle_event)
        return false;

    return idle_event->MoreRequested();
}

WXD_EXPORTED void
wxd_IdleEvent_SetMode(int mode)
{
    wxIdleEvent::SetMode(static_cast<wxIdleMode>(mode));
}

WXD_EXPORTED int
wxd_IdleEvent_GetMode()
{
    return static_cast<int>(wxIdleEvent::GetMode());
}

// Mouse wheel event functions
WXD_EXPORTED int
wxd_MouseEvent_GetWheelRotation(wxd_Event_t* event)
{
    if (!event)
        return 0;
    wxEvent* wx_event = reinterpret_cast<wxEvent*>(event);
    wxMouseEvent* mouse_event = wxDynamicCast(wx_event, wxMouseEvent);
    if (!mouse_event)
        return 0;

    return mouse_event->GetWheelRotation();
}

WXD_EXPORTED int
wxd_MouseEvent_GetWheelDelta(wxd_Event_t* event)
{
    if (!event)
        return 120; // Default wheel delta
    wxEvent* wx_event = reinterpret_cast<wxEvent*>(event);
    wxMouseEvent* mouse_event = wxDynamicCast(wx_event, wxMouseEvent);
    if (!mouse_event)
        return 120;

    return mouse_event->GetWheelDelta();
}

WXD_EXPORTED int
wxd_MouseEvent_GetWheelAxis(wxd_Event_t* event)
{
    if (!event)
        return 0;
    wxEvent* wx_event = reinterpret_cast<wxEvent*>(event);
    wxMouseEvent* mouse_event = wxDynamicCast(wx_event, wxMouseEvent);
    if (!mouse_event)
        return 0;

    return static_cast<int>(mouse_event->GetWheelAxis());
}

WXD_EXPORTED float
wxd_MouseEvent_GetMagnification(wxd_Event_t* event)
{
    if (!event)
        return 0.0f;
    wxEvent* wx_event = reinterpret_cast<wxEvent*>(event);
    wxMouseEvent* mouse_event = wxDynamicCast(wx_event, wxMouseEvent);
    if (!mouse_event)
        return 0.0f;

    return mouse_event->GetMagnification();
}

// Modifier key functions for keyboard events
WXD_EXPORTED bool
wxd_KeyEvent_ControlDown(wxd_Event_t* event)
{
    if (!event)
        return false;
    wxEvent* baseEvent = static_cast<wxEvent*>(static_cast<void*>(event));
    wxKeyEvent* keyEvent = dynamic_cast<wxKeyEvent*>(baseEvent);
    if (!keyEvent)
        return false;
    return keyEvent->ControlDown();
}

WXD_EXPORTED bool
wxd_KeyEvent_ShiftDown(wxd_Event_t* event)
{
    if (!event)
        return false;
    wxEvent* baseEvent = static_cast<wxEvent*>(static_cast<void*>(event));
    wxKeyEvent* keyEvent = dynamic_cast<wxKeyEvent*>(baseEvent);
    if (!keyEvent)
        return false;
    return keyEvent->ShiftDown();
}

WXD_EXPORTED bool
wxd_KeyEvent_AltDown(wxd_Event_t* event)
{
    if (!event)
        return false;
    wxEvent* baseEvent = static_cast<wxEvent*>(static_cast<void*>(event));
    wxKeyEvent* keyEvent = dynamic_cast<wxKeyEvent*>(baseEvent);
    if (!keyEvent)
        return false;
    return keyEvent->AltDown();
}

WXD_EXPORTED bool
wxd_KeyEvent_MetaDown(wxd_Event_t* event)
{
    if (!event)
        return false;
    wxEvent* baseEvent = static_cast<wxEvent*>(static_cast<void*>(event));
    wxKeyEvent* keyEvent = dynamic_cast<wxKeyEvent*>(baseEvent);
    if (!keyEvent)
        return false;
    return keyEvent->MetaDown();
}

WXD_EXPORTED bool
wxd_KeyEvent_CmdDown(wxd_Event_t* event)
{
    if (!event)
        return false;
    wxEvent* baseEvent = static_cast<wxEvent*>(static_cast<void*>(event));
    wxKeyEvent* keyEvent = dynamic_cast<wxKeyEvent*>(baseEvent);
    if (!keyEvent)
        return false;
    return keyEvent->CmdDown();
}

// General veto support for all event types (replaces old close event specific functions)
WXD_EXPORTED bool
wxd_Event_CanVeto(wxd_Event_t* event)
{
    if (!event)
        return false;
    wxEvent* wx_event = reinterpret_cast<wxEvent*>(event);

    // Try wxCloseEvent first
    wxCloseEvent* close_event = wxDynamicCast(wx_event, wxCloseEvent);
    if (close_event) {
        return close_event->CanVeto();
    }

    // Try wxNotifyEvent (most other vetable events derive from this)
    wxNotifyEvent* notify_event = dynamic_cast<wxNotifyEvent*>(wx_event);
    if (notify_event) {
        return true; // wxNotifyEvent always supports veto
    }

    return false; // Event doesn't support veto
}

WXD_EXPORTED void
wxd_Event_Veto(wxd_Event_t* event)
{
    if (!event)
        return;
    wxEvent* wx_event = reinterpret_cast<wxEvent*>(event);

    // Try wxCloseEvent first
    wxCloseEvent* close_event = wxDynamicCast(wx_event, wxCloseEvent);
    if (close_event) {
        close_event->Veto();
        return;
    }

    // Try wxNotifyEvent
    wxNotifyEvent* notify_event = dynamic_cast<wxNotifyEvent*>(wx_event);
    if (notify_event) {
        notify_event->Veto();
        return;
    }
}

WXD_EXPORTED bool
wxd_Event_IsVetoed(wxd_Event_t* event)
{
    if (!event)
        return false;
    wxEvent* wx_event = reinterpret_cast<wxEvent*>(event);

    return IsEventVetoed(*wx_event);
}

WXD_EXPORTED void
wxd_Event_SetCanVeto(wxd_Event_t* event, bool can_veto)
{
    if (!event)
        return;
    wxEvent* wx_event = reinterpret_cast<wxEvent*>(event);

    // Try wxCloseEvent first
    wxCloseEvent* close_event = wxDynamicCast(wx_event, wxCloseEvent);
    if (close_event) {
        close_event->SetCanVeto(can_veto);
        return;
    }

    // Try wxNotifyEvent - note that wxNotifyEvent doesn't have SetCanVeto
    // but it's always vetable, so we don't need to do anything for it
    wxNotifyEvent* notify_event = dynamic_cast<wxNotifyEvent*>(wx_event);
    if (notify_event) {
        // wxNotifyEvent doesn't have SetCanVeto method, it's always vetable
        // No action needed for wxNotifyEvent-derived events
        return;
    }
}

// --- TreeListCtrl Event Accessors ---

WXD_EXPORTED wxd_Long_t
wxd_TreeListEvent_GetItem(wxd_Event_t* event)
{
    if (!event)
        return 0;
    wxEvent* wx_event = reinterpret_cast<wxEvent*>(event);
    wxTreeListEvent* tl_event = dynamic_cast<wxTreeListEvent*>(wx_event);
    if (!tl_event)
        return 0;

    wxTreeListItem item = tl_event->GetItem();
    return (wxd_Long_t)item.GetID();
}

WXD_EXPORTED int
wxd_TreeListEvent_GetColumn(wxd_Event_t* event)
{
    if (!event)
        return -1;
    wxEvent* wx_event = reinterpret_cast<wxEvent*>(event);
    wxTreeListEvent* tl_event = dynamic_cast<wxTreeListEvent*>(wx_event);
    if (!tl_event)
        return -1;

    return tl_event->GetColumn();
}

WXD_EXPORTED int
wxd_TreeListEvent_GetOldCheckedState(wxd_Event_t* event)
{
    if (!event)
        return -1;
    wxEvent* wx_event = reinterpret_cast<wxEvent*>(event);
    wxTreeListEvent* tl_event = dynamic_cast<wxTreeListEvent*>(wx_event);
    if (!tl_event)
        return -1;

    wxCheckBoxState state = tl_event->GetOldCheckedState();
    switch (state) {
    case wxCHK_CHECKED:
        return 1;
    case wxCHK_UNDETERMINED:
        return 2;
    default:
        return 0; // wxCHK_UNCHECKED
    }
}

// --- NEW: Menu Event Accessors ---

WXD_EXPORTED int
wxd_MenuEvent_GetMenuId(wxd_Event_t* event)
{
    if (!event) {
        return -1;
    }

    wxEvent* wx_event = (wxEvent*)event;

    // Check event type first
    wxEventType eventType = wx_event->GetEventType();
    if (eventType != wxEVT_MENU_OPEN && eventType != wxEVT_MENU_CLOSE &&
        eventType != wxEVT_MENU_HIGHLIGHT) {
        return -1;
    }

    wxMenuEvent* menu_event = wxDynamicCast(wx_event, wxMenuEvent);
    if (menu_event) {
        return menu_event->GetMenuId();
    }

    return -1;
}

WXD_EXPORTED bool
wxd_MenuEvent_IsPopup(wxd_Event_t* event)
{
    if (!event) {
        return false;
    }

    wxEvent* wx_event = (wxEvent*)event;

    // Check event type first
    wxEventType eventType = wx_event->GetEventType();
    if (eventType != wxEVT_MENU_OPEN && eventType != wxEVT_MENU_CLOSE &&
        eventType != wxEVT_MENU_HIGHLIGHT) {
        return false;
    }

    wxMenuEvent* menu_event = wxDynamicCast(wx_event, wxMenuEvent);
    if (menu_event) {
        return menu_event->IsPopup();
    }

    return false;
}

WXD_EXPORTED wxd_Point
wxd_ContextMenuEvent_GetPosition(wxd_Event_t* event)
{
    wxd_Point result = { -1, -1 };
    if (!event) {
        return result;
    }

    wxEvent* wx_event = (wxEvent*)event;

    // Check event type first
    wxEventType eventType = wx_event->GetEventType();
    if (eventType != wxEVT_CONTEXT_MENU) {
        return result;
    }

    wxContextMenuEvent* ctx_event = wxDynamicCast(wx_event, wxContextMenuEvent);
    if (ctx_event) {
        wxPoint pos = ctx_event->GetPosition();
        result.x = pos.x;
        result.y = pos.y;
    }

    return result;
}

// --- DataView: sort order accessor ---

WXD_EXPORTED bool
wxd_DataViewEvent_GetSortOrder(const wxd_Event_t* event, bool* ascending)
{
    if (!event || !ascending) {
        return false;
    }

    const wxEvent* wx_event = reinterpret_cast<const wxEvent*>(event);
    // Only meaningful for wxEVT_DATAVIEW_COLUMN_SORTED
    if (wx_event->GetEventType() != wxEVT_DATAVIEW_COLUMN_SORTED) {
        return false;
    }

    const wxDataViewEvent* dv_event = wxDynamicCast(wx_event, wxDataViewEvent);
    if (!dv_event) {
        return false;
    }

    // Try to read the column sort order from the control's column
    wxObject* obj = wx_event->GetEventObject();
    wxDataViewCtrl* ctrl = wxDynamicCast(obj, wxDataViewCtrl);
    if (!ctrl) {
        return false;
    }

    int colIdx = dv_event->GetColumn();
    if (colIdx < 0 || colIdx >= (int)ctrl->GetColumnCount()) {
        return false;
    }
    wxDataViewColumn* col = ctrl->GetColumn((unsigned)colIdx);
    if (!col) {
        return false;
    }
    *ascending = col->IsSortOrderAscending();
    return true;
}

// --- SizeEvent specific ---

extern "C" wxd_Size
wxd_SizeEvent_GetSize(wxd_Event_t* event)
{
    wxd_Size result = { -1, -1 };
    if (!event)
        return result;
    wxEvent* wx_event = reinterpret_cast<wxEvent*>(event);
    wxSizeEvent* size_event = dynamic_cast<wxSizeEvent*>(wx_event);
    if (!size_event)
        return result;

    wxSize size = size_event->GetSize();
    result.width = size.GetWidth();
    result.height = size.GetHeight();
    return result;
}

// --- CollapsiblePaneEvent specific ---

extern "C" bool
wxd_CollapsiblePaneEvent_GetCollapsed(wxd_Event_t* event)
{
    if (!event)
        return false;
    wxEvent* wx_event = reinterpret_cast<wxEvent*>(event);
    wxCollapsiblePaneEvent* cp_event = dynamic_cast<wxCollapsiblePaneEvent*>(wx_event);
    if (!cp_event)
        return false;

    return cp_event->GetCollapsed();
}

// --- ActivateEvent specific ---

extern "C" bool
wxd_ActivateEvent_IsActive(wxd_Event_t* event)
{
    if (!event)
        return false;
    wxActivateEvent* activate_event = dynamic_cast<wxActivateEvent*>(reinterpret_cast<wxEvent*>(event));
    if (!activate_event)
        return false;
    return activate_event->GetActive();
}
