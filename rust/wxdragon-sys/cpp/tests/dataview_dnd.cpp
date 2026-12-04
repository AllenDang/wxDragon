// Synthetic events exercise the native bridge without requiring a real drag gesture.
#include <wx/wx.h>
#include <wx/dataview.h>
#include <array>
#include <cstring>
#include <iostream>
#include <memory>
#include <stdexcept>
#include "events/wxd_event_type_registry.h"
#include "wxdragon.h"

class DataViewDnDTestApp : public wxApp {};
wxIMPLEMENT_APP_NO_MAIN(DataViewDnDTestApp);

extern "C" void
wxd_rust_log(int, const char*)
{
}

extern "C" void
drop_rust_custom_renderer_callbacks(void*)
{
}

static void
Check(bool condition, const char* message)
{
    if (!condition)
        throw std::runtime_error(message);
}

#if wxUSE_DRAG_AND_DROP
static void
TestDragAndDrop(wxFrame* frame)
{
    wxDataViewCtrl view(frame, wxID_ANY);
    auto* ctrl = reinterpret_cast<wxd_Window_t*>(&view);
    constexpr char format[] = "com.example.wxdragon-row";
    Check(!wxd_DataViewCtrl_EnableDragSource(ctrl, 0, format), "source has no model");
    Check(!wxd_DataViewCtrl_EnableDropTarget(ctrl, 0, format), "target has no model");
    auto* model = new wxDataViewListStore();
    const bool associated = view.AssociateModel(model);
    model->DecRef();
    Check(associated, "could not associate model");

#if defined(wxHAS_GENERIC_DATAVIEWCTRL) || defined(__WXGTK__)
    Check(wxd_DataViewCtrl_EnableDragSource(ctrl, 0, format), "could not register drag source");
#endif
#if defined(wxHAS_GENERIC_DATAVIEWCTRL) || defined(__WXGTK__) || defined(__WXOSX_COCOA__)
    Check(wxd_DataViewCtrl_EnableDropTarget(ctrl, 0, format), "could not register drop target");
    Check(wxd_DataViewCtrl_EnableDropTarget(ctrl, 0, nullptr), "could not disable drop target");
#endif
    Check(!wxd_DataViewCtrl_EnableDropTarget(ctrl, 0, ""), "accepted an empty format ID");
    Check(wxd_LookupRegisteredEventType(WXD_EVENT_TYPE_DATAVIEW_ITEM_BEGIN_DRAG) ==
              wxEVT_DATAVIEW_ITEM_BEGIN_DRAG,
          "begin-drag mapping missing");
    Check(wxd_LookupRegisteredEventType(WXD_EVENT_TYPE_DATAVIEW_ITEM_DROP_POSSIBLE) ==
              wxEVT_DATAVIEW_ITEM_DROP_POSSIBLE,
          "drop-possible mapping missing");
    Check(wxd_LookupRegisteredEventType(WXD_EVENT_TYPE_DATAVIEW_ITEM_DROP) ==
              wxEVT_DATAVIEW_ITEM_DROP,
          "drop mapping missing");

    std::array<uint8_t, 4> bytes{ 0, 42, 255, 13 };
    wxDataViewEvent begin(wxEVT_DATAVIEW_ITEM_BEGIN_DRAG, &view, wxDataViewItem());
    auto* beginEvent = reinterpret_cast<wxd_Event_t*>(&begin);
    begin.Veto();
    Check(!wxd_DataViewEvent_SetCustomDragData(beginEvent, format, bytes.data(), bytes.size()),
          "installed data on a vetoed event");
    begin.Allow();
    wxd_DataViewEvent_SetDragAllowMove(beginEvent, true);
    Check(begin.GetDragFlags() == wxDrag_AllowMove, "move flag not set");
    Check(wxd_DataViewEvent_SetCustomDragData(beginEvent, format, bytes.data(), bytes.size()),
          "could not install custom payload");
#if !defined(__WXOSX_COCOA__) || defined(wxHAS_GENERIC_DATAVIEWCTRL)
    std::unique_ptr<wxDataObject> sourceOwner(begin.GetDataObject());
#endif
    auto* source = begin.GetDataObject();
    const wxDataFormat nativeFormat(wxString::FromUTF8(format));
    Check(source && source->GetPreferredFormat() == nativeFormat, "wrong source data format");
    const auto original = bytes;
    bytes.fill(0);
    Check(source->GetDataHere(nativeFormat, bytes.data()) && bytes == original,
          "drag payload was not copied");

    wxDataViewEvent possible(wxEVT_DATAVIEW_ITEM_DROP_POSSIBLE, &view, wxDataViewItem());
    auto* possibleEvent = reinterpret_cast<wxd_Event_t*>(&possible);
    possible.SetDataFormat(nativeFormat);
    possible.SetDataSize(bytes.size());
    size_t size = 99;
    Check(wxd_DataViewEvent_HasDropFormat(possibleEvent, 0, format), "format not reported");
    Check(!wxd_DataViewEvent_HasDropFormat(possibleEvent, 13, nullptr), "wrong format matched");
    Check(!wxd_DataViewEvent_GetDropData(possibleEvent, &size) && size == 0,
          "drop-possible must not return a payload");
    Check(wxd_DataViewEvent_GetProposedDropIndex(possibleEvent) == wxNOT_FOUND,
          "unexpected proposed drop index");
    wxd_DataViewEvent_SetDropEffect(possibleEvent, WXD_DRAG_LINK);
    Check(possible.GetDropEffect() == wxDragLink, "wrong native drop effect");
    possible.SetDropEffect(wxDragMove);
    Check(wxd_DataViewEvent_GetDropEffect(possibleEvent) == WXD_DRAG_MOVE, "wrong C drop effect");

    wxDataViewEvent drop(wxEVT_DATAVIEW_ITEM_DROP, &view, wxDataViewItem());
    auto* dropEvent = reinterpret_cast<wxd_Event_t*>(&drop);
    drop.SetDataFormat(nativeFormat);
    drop.SetDataSize(bytes.size());
    drop.SetDataBuffer(bytes.data());
    drop.SetProposedDropIndex(3);
    const auto* data = wxd_DataViewEvent_GetDropData(dropEvent, &size);
    Check(data && size == bytes.size() && std::memcmp(data, original.data(), size) == 0,
          "wrong bytes returned on drop");
    Check(wxd_DataViewEvent_GetProposedDropIndex(dropEvent) == 3, "wrong proposed index");
    Check(!wxd_DataViewEvent_SetCustomDragData(dropEvent, format, bytes.data(), bytes.size()),
          "attached source data to a drop event");
}
#endif

int
main(int argc, char** argv)
{
    if (!wxEntryStart(argc, argv))
        return 1;
    int result = 1;
    if (wxTheApp->CallOnInit()) {
        try {
#if wxUSE_DRAG_AND_DROP
            wxFrame frame(nullptr, wxID_ANY, "DataView drag-and-drop regression");
            TestDragAndDrop(&frame);
            wxTheApp->ProcessPendingEvents();
#endif
            result = 0;
        }
        catch (const std::exception& error) {
            std::cerr << error.what() << '\n';
        }
        wxTheApp->OnExit();
    }
    wxEntryCleanup();
    return result;
}
