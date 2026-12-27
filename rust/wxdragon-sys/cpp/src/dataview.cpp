#include <wx/wxprec.h>
#include <wx/wx.h>
#include "../include/wxdragon.h"
#include "../src/wxd_utils.h"
#include <wx/dataview.h>
#include <wx/string.h>   // For wxString methods
#include <wx/tokenzr.h>  // For wxStringTokenizer
#include <wx/bitmap.h>   // For wxBitmap
#include <wx/datetime.h> // For wxDateTime
#include <wx/variant.h>
#include <climits>
#include <cstdlib>
#include <cstring>
#include <memory>
#include "../include/events/wxd_event_type_registry.h"

namespace
{

#ifdef WXD_TEST_DATAVIEW_REFCOUNT_MAX
constexpr int DataViewRefCountMax = WXD_TEST_DATAVIEW_REFCOUNT_MAX;
static_assert(DataViewRefCountMax >= 2 && DataViewRefCountMax <= INT_MAX);
#else
constexpr int DataViewRefCountMax = INT_MAX;
#endif

// Map the DataView event types here and not in event.cpp to avoid
// pulling in wxDataViewCtrl when linking statically with an application not
// using it.
wxEventType
DataViewEventTypeMapper(WXDEventTypeCEnum c_enum_val)
{
    switch (c_enum_val) {
    case WXD_EVENT_TYPE_DATAVIEW_SELECTION_CHANGED:
        return wxEVT_DATAVIEW_SELECTION_CHANGED;
    case WXD_EVENT_TYPE_DATAVIEW_ITEM_ACTIVATED:
        return wxEVT_DATAVIEW_ITEM_ACTIVATED;
    case WXD_EVENT_TYPE_DATAVIEW_ITEM_EDITING_STARTED:
        return wxEVT_DATAVIEW_ITEM_EDITING_STARTED;
    case WXD_EVENT_TYPE_DATAVIEW_ITEM_EDITING_DONE:
        return wxEVT_DATAVIEW_ITEM_EDITING_DONE;
    case WXD_EVENT_TYPE_DATAVIEW_ITEM_COLLAPSING:
        return wxEVT_DATAVIEW_ITEM_COLLAPSING;
    case WXD_EVENT_TYPE_DATAVIEW_ITEM_COLLAPSED:
        return wxEVT_DATAVIEW_ITEM_COLLAPSED;
    case WXD_EVENT_TYPE_DATAVIEW_ITEM_EXPANDING:
        return wxEVT_DATAVIEW_ITEM_EXPANDING;
    case WXD_EVENT_TYPE_DATAVIEW_ITEM_EXPANDED:
        return wxEVT_DATAVIEW_ITEM_EXPANDED;
    case WXD_EVENT_TYPE_DATAVIEW_COLUMN_HEADER_CLICK:
        return wxEVT_DATAVIEW_COLUMN_HEADER_CLICK;
    case WXD_EVENT_TYPE_DATAVIEW_COLUMN_HEADER_RIGHT_CLICK:
        return wxEVT_DATAVIEW_COLUMN_HEADER_RIGHT_CLICK;
    case WXD_EVENT_TYPE_DATAVIEW_COLUMN_SORTED:
        return wxEVT_DATAVIEW_COLUMN_SORTED;
    case WXD_EVENT_TYPE_DATAVIEW_COLUMN_REORDERED:
        return wxEVT_DATAVIEW_COLUMN_REORDERED;
    case WXD_EVENT_TYPE_DATAVIEW_ITEM_CONTEXT_MENU:
        return wxEVT_DATAVIEW_ITEM_CONTEXT_MENU;
    case WXD_EVENT_TYPE_DATAVIEW_ITEM_BEGIN_DRAG:
        return wxEVT_DATAVIEW_ITEM_BEGIN_DRAG;
    case WXD_EVENT_TYPE_DATAVIEW_ITEM_DROP_POSSIBLE:
        return wxEVT_DATAVIEW_ITEM_DROP_POSSIBLE;
    case WXD_EVENT_TYPE_DATAVIEW_ITEM_DROP:
        return wxEVT_DATAVIEW_ITEM_DROP;
    default:
        return wxEVT_NULL;
    }
}

const WxdEventTypeMapperRegistrar gs_dataviewEventTypes(DataViewEventTypeMapper);

#if wxUSE_DRAG_AND_DROP
wxDataFormat
ToDataViewFormat(int format, const char* customFormat)
{
    if (customFormat && *customFormat)
        return wxDataFormat(wxString::FromUTF8(customFormat));
    // DataFormat::FILENAME uses the same legacy ID as the clipboard C API.
    if (!customFormat && format == 4)
        return wxDataFormat(wxDF_FILENAME);
    if (customFormat || format <= wxDF_INVALID || format >= wxDF_MAX || format == wxDF_PRIVATE)
        return wxFormatInvalid;
    return wxDataFormat(static_cast<wxDataFormatId>(format));
}

const wxDataViewEvent*
AsDropEvent(const wxd_Event_t* event)
{
    const auto* e = dynamic_cast<const wxDataViewEvent*>(reinterpret_cast<const wxEvent*>(event));
    if (e && (e->GetEventType() == wxEVT_DATAVIEW_ITEM_DROP ||
              e->GetEventType() == wxEVT_DATAVIEW_ITEM_DROP_POSSIBLE))
        return e;
    return nullptr;
}
#endif

} // anonymous namespace


// Forward declarations, this function is implemented in rust side.
extern "C" void
drop_rust_custom_renderer_callbacks(void* ptr);

// Global storage for custom renderer callbacks keyed by unique renderer ID
struct CustomRendererCallbacks {
    void* closure_ptr = nullptr;
    void* get_size_trampoline = nullptr;
    void* render_trampoline = nullptr;
    void* set_value_trampoline = nullptr;
    void* get_value_trampoline = nullptr;
    void* has_editor_trampoline = nullptr;
    void* create_editor_trampoline = nullptr;
    void* get_value_from_editor_trampoline = nullptr;
    void* activate_cell_trampoline = nullptr;
};

// Use renderer_id as the primary key instead of (dataview_id, column_index)
typedef int RendererKey;

// Hash function for RendererKey (now just int)
struct RendererKeyHash {
    std::size_t
    operator()(const RendererKey& key) const
    {
        return std::hash<int>{}(key);
    }
};

// Global map to store custom renderer callbacks by renderer ID
static std::unordered_map<RendererKey, CustomRendererCallbacks, RendererKeyHash>
    g_custom_renderer_callbacks;

extern "C" {

// Function to clean up all callbacks for a specific dataview ID
// This should be called when the DataView control is destroyed
void
cleanup_all_custom_renderer_callbacks_for_dataview(int dataview_id)
{
    // With the new renderer_id approach, we don't automatically clean up by dataview_id
    // Individual renderers are now cleaned up when they're dropped in Rust
    // This function is kept for compatibility but does nothing
}

// Enhanced DataView control that automatically cleans up custom renderer callbacks
class WxdDataViewCtrlWithCleanup : public wxDataViewCtrl {
public:
    WxdDataViewCtrlWithCleanup(wxWindow* parent, wxWindowID id, const wxPoint& pos,
                               const wxSize& size, long style)
        : wxDataViewCtrl(parent, id, pos, size, style)
    {
        WXD_LOG_TRACEF("WxdDataViewCtrlWithCleanup created with pointer %p", this);
    }

    virtual ~WxdDataViewCtrlWithCleanup()
    {
        // No special cleanup needed - each renderer manages its own callbacks
        WXD_LOG_TRACEF("WxdDataViewCtrlWithCleanup destroyed with pointer %p", this);
    }
};

// Base DataViewCtrl functions
WXD_EXPORTED wxd_Window_t*
wxd_DataViewCtrl_Create(wxd_Window_t* parent, int64_t id, const wxd_Point* pos,
                        const wxd_Size* size, int64_t style)
{
    if (!parent)
        return nullptr;

    wxWindow* p = reinterpret_cast<wxWindow*>(parent);
    wxPoint wxPos = pos ? wxPoint(pos->x, pos->y) : wxDefaultPosition;
    wxSize wxSizeObj = size ? wxSize(size->width, size->height) : wxDefaultSize;

    // Use the enhanced DataView control that automatically cleans up custom renderer callbacks
    WxdDataViewCtrlWithCleanup* ctrl =
        new WxdDataViewCtrlWithCleanup(p, id, wxPos, wxSizeObj, style);
    return reinterpret_cast<wxd_Window_t*>(ctrl);
}

WXD_EXPORTED wxd_Window_t*
wxd_DataViewListCtrl_Create(wxd_Window_t* parent, int64_t id, const wxd_Point* pos,
                            const wxd_Size* size, int64_t style)
{
    if (!parent)
        return nullptr;

    wxWindow* p = reinterpret_cast<wxWindow*>(parent);
    wxPoint wxPos = pos ? wxPoint(pos->x, pos->y) : wxDefaultPosition;
    wxSize wxSizeObj = size ? wxSize(size->width, size->height) : wxDefaultSize;

    wxDataViewListCtrl* ctrl = new wxDataViewListCtrl(p, id, wxPos, wxSizeObj, style);
    WXD_LOG_TRACEF("wxDataViewListCtrl created with pointer %p", ctrl);
    return reinterpret_cast<wxd_Window_t*>(ctrl);
}

WXD_EXPORTED bool
wxd_DataViewCtrl_EnableDragSource(wxd_Window_t* self, int format, const char* custom_format)
{
#if wxUSE_DRAG_AND_DROP
    auto* ctrl = reinterpret_cast<wxDataViewCtrl*>(self);
    if (!ctrl || !ctrl->GetModel())
        return false;
    const auto dataFormat = ToDataViewFormat(format, custom_format);
    return dataFormat != wxDF_INVALID && ctrl->EnableDragSource(dataFormat);
#else
    return false;
#endif
}

WXD_EXPORTED bool
wxd_DataViewCtrl_EnableDropTarget(wxd_Window_t* self, int format, const char* custom_format)
{
#if wxUSE_DRAG_AND_DROP
    auto* ctrl = reinterpret_cast<wxDataViewCtrl*>(self);
    if (!ctrl || !ctrl->GetModel())
        return false;
    const auto dataFormat = ToDataViewFormat(format, custom_format);
    if (dataFormat == wxDF_INVALID && (format != wxDF_INVALID || custom_format))
        return false;
    return ctrl->EnableDropTarget(dataFormat);
#else
    return false;
#endif
}

WXD_EXPORTED bool
wxd_DataViewEvent_SetDragDataObject(wxd_Event_t* event, wxd_DataObject_t* data)
{
#if wxUSE_DRAG_AND_DROP
    auto* e = dynamic_cast<wxDataViewEvent*>(reinterpret_cast<wxEvent*>(event));
    if (!data || !e || e->GetEventType() != wxEVT_DATAVIEW_ITEM_BEGIN_DRAG || !e->IsAllowed() ||
        e->GetSkipped() || e->GetDataObject())
        return false;

    auto* object = reinterpret_cast<wxDataObject*>(data);
#if defined(__WXOSX_COCOA__) && !defined(wxHAS_GENERIC_DATAVIEWCTRL)
    // Cocoa writes to the pasteboard synchronously after dispatch but never
    // deletes the object. Release it on the next turn of the event loop.
    if (!wxTheApp)
        return false;
    wxTheApp->CallAfter([keepAlive = std::shared_ptr<wxDataObject>(object)] {});
#endif
    e->SetDataObject(object);
    return true;
#else
    return false;
#endif
}

WXD_EXPORTED bool
wxd_DataViewEvent_SetCustomDragData(wxd_Event_t* event, const char* format, const uint8_t* data,
                                    size_t size)
{
#if wxUSE_DRAG_AND_DROP
    if (!format || !*format || !data || !size)
        return false;
    auto object = std::make_unique<wxCustomDataObject>(ToDataViewFormat(wxDF_PRIVATE, format));
    if (!object->SetData(size, data) ||
        !wxd_DataViewEvent_SetDragDataObject(event,
                                             reinterpret_cast<wxd_DataObject_t*>(object.get())))
        return false;
    object.release();
    return true;
#else
    return false;
#endif
}

WXD_EXPORTED bool
wxd_DataViewEvent_HasDropFormat(const wxd_Event_t* event, int format, const char* custom_format)
{
#if wxUSE_DRAG_AND_DROP
    const auto* e = AsDropEvent(event);
    const auto dataFormat = ToDataViewFormat(format, custom_format);
    return e && dataFormat != wxDF_INVALID && e->GetDataFormat() == dataFormat;
#else
    return false;
#endif
}

WXD_EXPORTED const uint8_t*
wxd_DataViewEvent_GetDropData(const wxd_Event_t* event, size_t* size)
{
    if (size)
        *size = 0;
#if wxUSE_DRAG_AND_DROP
    const auto* e = AsDropEvent(event);
    if (e && e->GetEventType() == wxEVT_DATAVIEW_ITEM_DROP && e->GetDataBuffer()) {
        if (size)
            *size = e->GetDataSize();
        return static_cast<const uint8_t*>(e->GetDataBuffer());
    }
#endif
    return nullptr;
}

WXD_EXPORTED int
wxd_DataViewEvent_GetProposedDropIndex(const wxd_Event_t* event)
{
#if wxUSE_DRAG_AND_DROP
    if (const auto* e = AsDropEvent(event))
        return e->GetProposedDropIndex();
#endif
    return wxNOT_FOUND;
}

WXD_EXPORTED void
wxd_DataViewEvent_SetDragAllowMove(wxd_Event_t* event, bool allow_move)
{
#if wxUSE_DRAG_AND_DROP
    auto* e = dynamic_cast<wxDataViewEvent*>(reinterpret_cast<wxEvent*>(event));
    if (e && e->GetEventType() == wxEVT_DATAVIEW_ITEM_BEGIN_DRAG)
        e->SetDragFlags(allow_move ? wxDrag_AllowMove : wxDrag_CopyOnly);
#endif
}

WXD_EXPORTED wxd_DragResult
wxd_DataViewEvent_GetDropEffect(const wxd_Event_t* event)
{
#if wxUSE_DRAG_AND_DROP
    if (const auto* e = AsDropEvent(event)) {
        switch (e->GetDropEffect()) {
        case wxDragCopy:
            return WXD_DRAG_COPY;
        case wxDragMove:
            return WXD_DRAG_MOVE;
        case wxDragLink:
            return WXD_DRAG_LINK;
        case wxDragCancel:
            return WXD_DRAG_CANCEL;
        case wxDragError:
            return WXD_DRAG_ERROR;
        case wxDragNone:
            break;
        }
    }
#endif
    return WXD_DRAG_NONE;
}

WXD_EXPORTED void
wxd_DataViewEvent_SetDropEffect(wxd_Event_t* event, wxd_DragResult effect)
{
#if wxUSE_DRAG_AND_DROP
    if (auto* e = const_cast<wxDataViewEvent*>(AsDropEvent(event))) {
        switch (effect) {
        case WXD_DRAG_COPY:
            e->SetDropEffect(wxDragCopy);
            break;
        case WXD_DRAG_MOVE:
            e->SetDropEffect(wxDragMove);
            break;
        case WXD_DRAG_LINK:
            e->SetDropEffect(wxDragLink);
            break;
        case WXD_DRAG_CANCEL:
            e->SetDropEffect(wxDragCancel);
            break;
        case WXD_DRAG_ERROR:
            e->SetDropEffect(wxDragError);
            break;
        default:
            e->SetDropEffect(wxDragNone);
            break;
        }
    }
#endif
}

// Column management
WXD_EXPORTED wxd_DataViewColumn_t*
wxd_DataViewColumn_Create(const char* title, wxd_DataViewRenderer_t* renderer, int model_column,
                          int width, int align, int flags)
{
    if (!renderer)
        return nullptr;

    wxString wxTitle = wxString::FromUTF8(title ? title : "");
    wxDataViewRenderer* r = reinterpret_cast<wxDataViewRenderer*>(renderer);

    wxDataViewColumn* column = new wxDataViewColumn(wxTitle, r,
                                                    static_cast<unsigned int>(model_column), width,
                                                    static_cast<wxAlignment>(align), flags);
    WXD_LOG_TRACEF("wxDataViewColumn created with pointer %p", column);
    return reinterpret_cast<wxd_DataViewColumn_t*>(column);
}

WXD_EXPORTED bool
wxd_DataViewCtrl_AppendColumn(wxd_Window_t* self, wxd_DataViewColumn_t* column)
{
    if (!self || !column)
        return false;

    wxDataViewCtrl* ctrl = reinterpret_cast<wxDataViewCtrl*>(self);
    wxDataViewColumn* col = reinterpret_cast<wxDataViewColumn*>(column);

    return ctrl->AppendColumn(col);
}

WXD_EXPORTED bool
wxd_DataViewCtrl_PrependColumn(wxd_Window_t* self, wxd_DataViewColumn_t* column)
{
    if (!self || !column)
        return false;

    wxDataViewCtrl* ctrl = reinterpret_cast<wxDataViewCtrl*>(self);
    wxDataViewColumn* col = reinterpret_cast<wxDataViewColumn*>(column);

    return ctrl->PrependColumn(col);
}

WXD_EXPORTED bool
wxd_DataViewCtrl_InsertColumn(wxd_Window_t* self, int64_t pos, wxd_DataViewColumn_t* column)
{
    if (!self || !column)
        return false;

    wxDataViewCtrl* ctrl = reinterpret_cast<wxDataViewCtrl*>(self);
    wxDataViewColumn* col = reinterpret_cast<wxDataViewColumn*>(column);

    return ctrl->InsertColumn(static_cast<unsigned int>(pos), col);
}

// Tree-style helpers on DataViewCtrl
WXD_EXPORTED const wxd_DataViewItem_t*
wxd_DataViewCtrl_GetNthChild(wxd_Window_t* self, const wxd_DataViewItem_t* parent_wrapper,
                             unsigned int pos)
{
    wxDataViewCtrl* ctrl = reinterpret_cast<wxDataViewCtrl*>(self);
    const wxDataViewItem* parent_item = reinterpret_cast<const wxDataViewItem*>(parent_wrapper);
    if (!ctrl || !parent_item)
        return nullptr; // Invalid parent
    wxDataViewModel* model = ctrl->GetModel();
    if (!model)
        return nullptr;
    wxDataViewItemArray arr;
    unsigned int count = model->GetChildren(*parent_item, arr);
    if (pos >= count)
        return nullptr;
    return wxd_DataViewItem_Clone(reinterpret_cast<const wxd_DataViewItem_t*>(&arr[pos]));
}

WXD_EXPORTED void
wxd_DataViewCtrl_Expand(wxd_Window_t* self, const wxd_DataViewItem_t* item_wrapper)
{
    wxDataViewCtrl* ctrl = reinterpret_cast<wxDataViewCtrl*>(self);
    const wxDataViewItem* item = reinterpret_cast<const wxDataViewItem*>(item_wrapper);
    if (ctrl && item)
        ctrl->Expand(*item);
}

WXD_EXPORTED void
wxd_DataViewCtrl_EnsureVisible(wxd_Window_t* self, const wxd_DataViewItem_t* item_wrapper)
{
    wxDataViewCtrl* ctrl = reinterpret_cast<wxDataViewCtrl*>(self);
    const wxDataViewItem* item = reinterpret_cast<const wxDataViewItem*>(item_wrapper);
    if (ctrl && item)
        ctrl->EnsureVisible(*item);
}

// Renderer creation functions
WXD_EXPORTED wxd_DataViewRenderer_t*
wxd_DataViewTextRenderer_Create(const char* varianttype, int64_t mode, int64_t align)
{
    wxString wxVarType = wxString::FromUTF8(varianttype ? varianttype : "string");
    wxDataViewTextRenderer* renderer =
        new wxDataViewTextRenderer(wxVarType, static_cast<wxDataViewCellMode>(mode),
                                   static_cast<wxAlignment>(align));
    return reinterpret_cast<wxd_DataViewRenderer_t*>(renderer);
}

WXD_EXPORTED wxd_DataViewRenderer_t*
wxd_DataViewIconTextRenderer_Create(const char* varianttype, int64_t mode, int64_t align)
{
    wxString wxVarType = wxString::FromUTF8(varianttype ? varianttype : "wxDataViewIconText");
    wxDataViewIconTextRenderer* renderer =
        new wxDataViewIconTextRenderer(wxVarType, static_cast<wxDataViewCellMode>(mode),
                                       static_cast<wxAlignment>(align));
    return reinterpret_cast<wxd_DataViewRenderer_t*>(renderer);
}

WXD_EXPORTED wxd_DataViewRenderer_t*
wxd_DataViewToggleRenderer_Create(const char* varianttype, int64_t mode, int64_t align)
{
    wxString wxVarType = wxString::FromUTF8(varianttype ? varianttype : "bool");
    wxDataViewToggleRenderer* renderer =
        new wxDataViewToggleRenderer(wxVarType, static_cast<wxDataViewCellMode>(mode),
                                     static_cast<wxAlignment>(align));
    return reinterpret_cast<wxd_DataViewRenderer_t*>(renderer);
}

WXD_EXPORTED wxd_DataViewRenderer_t*
wxd_DataViewProgressRenderer_Create(const char* varianttype, int64_t mode, int64_t align)
{
    wxString wxVarType = wxString::FromUTF8(varianttype ? varianttype : "long");
    // The constructor signature is different from other renderers
    wxDataViewProgressRenderer* renderer =
        new wxDataViewProgressRenderer(wxEmptyString,                          // label
                                       wxVarType,                              // varianttype
                                       static_cast<wxDataViewCellMode>(mode)); // mode

    return reinterpret_cast<wxd_DataViewRenderer_t*>(renderer);
}

// Additional renderer implementations
WXD_EXPORTED wxd_DataViewRenderer_t*
wxd_DataViewBitmapRenderer_Create(const char* varianttype, int64_t mode, int64_t align)
{
    wxString wxVarType = wxString::FromUTF8(varianttype ? varianttype : "wxBitmap");
    wxDataViewBitmapRenderer* renderer =
        new wxDataViewBitmapRenderer(wxVarType, static_cast<wxDataViewCellMode>(mode),
                                     static_cast<wxAlignment>(align));

    return reinterpret_cast<wxd_DataViewRenderer_t*>(renderer);
}

WXD_EXPORTED wxd_DataViewRenderer_t*
wxd_DataViewDateRenderer_Create(const char* varianttype, int64_t mode, int64_t align)
{
    wxString wxVarType = wxString::FromUTF8(varianttype ? varianttype : "datetime");
    wxDataViewDateRenderer* renderer =
        new wxDataViewDateRenderer(wxVarType, static_cast<wxDataViewCellMode>(mode),
                                   static_cast<wxAlignment>(align));

    return reinterpret_cast<wxd_DataViewRenderer_t*>(renderer);
}

WXD_EXPORTED wxd_DataViewRenderer_t*
wxd_DataViewSpinRenderer_Create(const char* varianttype, int64_t mode, int64_t align, int32_t min,
                                int32_t max, int32_t inc)
{
    // The constructor order is different: min and max come first, then mode and align
    wxDataViewSpinRenderer* renderer =
        new wxDataViewSpinRenderer(min, max, static_cast<wxDataViewCellMode>(mode),
                                   static_cast<int>(align));

    return reinterpret_cast<wxd_DataViewRenderer_t*>(renderer);
}

WXD_EXPORTED wxd_DataViewRenderer_t*
wxd_DataViewChoiceRenderer_Create(const char* varianttype, const char* choices_str, int64_t mode,
                                  int64_t align)
{
    wxString wxChoices = wxString::FromUTF8(choices_str ? choices_str : "");

    // Parse choices and create wxArrayString
    wxArrayString choices;
    wxStringTokenizer tokenizer(wxChoices, ",");
    while (tokenizer.HasMoreTokens()) {
        choices.Add(tokenizer.GetNextToken().Trim());
    }

    wxDataViewChoiceRenderer* renderer =
        new wxDataViewChoiceRenderer(choices, static_cast<wxDataViewCellMode>(mode),
                                     static_cast<int>(align));

    return reinterpret_cast<wxd_DataViewRenderer_t*>(renderer);
}

WXD_EXPORTED wxd_DataViewRenderer_t*
wxd_DataViewCheckIconTextRenderer_Create(const char* varianttype, int64_t mode, int64_t align)
{
    // This renderer doesn't accept a varianttype parameter
    wxDataViewCheckIconTextRenderer* renderer =
        new wxDataViewCheckIconTextRenderer(static_cast<wxDataViewCellMode>(mode),
                                            static_cast<int>(align));

    return reinterpret_cast<wxd_DataViewRenderer_t*>(renderer);
}

// Custom Renderer Implementation - stores callbacks directly in the instance
class WxdDataViewCustomRenderer : public wxDataViewCustomRenderer {
public:
    typedef wxd_Size_t (*GetSizeCallback)(void* user_data);
    typedef bool (*RenderCallback)(void* user_data, wxd_Rect_t cell, void* dc, int state);
    typedef bool (*SetValueCallback)(void* user_data, const wxd_Variant_t* value);
    typedef wxd_Variant_t* (*GetValueCallback)(void* user_data);
    typedef bool (*HasEditorCtrlCallback)(void* user_data);
    typedef void* (*CreateEditorCtrlCallback)(void* user_data, void* parent, wxd_Rect_t label_rect,
                                              const wxd_Variant_t* value);
    typedef wxd_Variant_t* (*GetValueFromEditorCtrlCallback)(void* user_data, void* editor);
    typedef bool (*ActivateCellCallback)(void* user_data, wxd_Rect_t cell, void* model, void* item,
                                         unsigned int col, void* mouse_event);

    WxdDataViewCustomRenderer(const wxString& varianttype, wxDataViewCellMode mode, int align,
                              void* user_data, GetSizeCallback get_size_callback,
                              RenderCallback render_callback, SetValueCallback set_value_callback,
                              GetValueCallback get_value_callback,
                              HasEditorCtrlCallback has_editor_callback,
                              CreateEditorCtrlCallback create_editor_callback,
                              GetValueFromEditorCtrlCallback get_value_from_editor_callback,
                              ActivateCellCallback activate_cell_callback)
        : wxDataViewCustomRenderer(varianttype, mode, align), m_user_data(user_data),
          m_get_size_callback(get_size_callback), m_render_callback(render_callback),
          m_set_value_callback(set_value_callback), m_get_value_callback(get_value_callback),
          m_has_editor_callback(has_editor_callback),
          m_create_editor_callback(create_editor_callback),
          m_get_value_from_editor_callback(get_value_from_editor_callback),
          m_activate_cell_callback(activate_cell_callback)
    {
        // Constructor implementation without debug logs
        WXD_LOG_TRACEF("WxdDataViewCustomRenderer created with pointer %p", this);
    }

    virtual ~WxdDataViewCustomRenderer()
    {
        // Destructor implementation without debug logs
        WXD_LOG_TRACEF("WxdDataViewCustomRenderer destroyed with pointer %p", this);
        if (m_user_data) {
            drop_rust_custom_renderer_callbacks(m_user_data);
        }
    }

    // Size calculation for custom rendering
    virtual wxSize
    GetSize() const override
    {
        if (m_get_size_callback && m_user_data) {
            wxd_Size_t size = m_get_size_callback(m_user_data);
            return wxSize(size.width, size.height);
        }
        return wxSize(80, 20); // Default size
    }

    virtual bool
    Render(wxRect cell, wxDC* dc, int state) override
    {
        if (m_render_callback && m_user_data) {
            wxd_Rect_t cell_rect = { cell.x, cell.y, cell.width, cell.height };
            bool result = m_render_callback(m_user_data, cell_rect, dc, state);
            return result;
        }
        return false;
    }

    virtual bool
    SetValue(const wxVariant& value) override
    {
        if (m_set_value_callback && m_user_data) {
            const wxd_Variant_t* var_data = reinterpret_cast<const wxd_Variant_t*>(&value);
            return m_set_value_callback(m_user_data, var_data);
        }
        return true;
    }

    virtual bool
    GetValue(wxVariant& value) const override
    {
        if (m_get_value_callback && m_user_data) {
            wxd_Variant_t* var_data = m_get_value_callback(m_user_data);
            if (!var_data)
                return false;

            value = *reinterpret_cast<wxVariant*>(var_data);
            delete reinterpret_cast<wxVariant*>(var_data);
            return true;
        }
        // No callback available, return an empty string variant
        value = wxString();
        return true;
    }

    // Optional editing support
    virtual bool
    HasEditorCtrl() const override
    {
        if (m_has_editor_callback && m_user_data) {
            return m_has_editor_callback(m_user_data);
        }
        return false;
    }

    virtual wxWindow*
    CreateEditorCtrl(wxWindow* parent, wxRect labelRect, const wxVariant& value) override
    {
        if (m_create_editor_callback && m_user_data) {
            // Convert value to wxd_Variant_t
            const wxd_Variant_t* var_data = reinterpret_cast<const wxd_Variant_t*>(&value);

            wxd_Rect_t rect = { labelRect.x, labelRect.y, labelRect.width, labelRect.height };
            void* editor = m_create_editor_callback(m_user_data, parent, rect, var_data);

            return reinterpret_cast<wxWindow*>(editor);
        }
        return nullptr;
    }

    virtual bool
    GetValueFromEditorCtrl(wxWindow* editor, wxVariant& value) override
    {
        if (m_get_value_from_editor_callback && m_user_data && editor) {
            wxd_Variant_t* var_data = m_get_value_from_editor_callback(m_user_data, editor);
            if (var_data) {
                value = *reinterpret_cast<wxVariant*>(var_data);
                delete reinterpret_cast<wxVariant*>(var_data);
                return true;
            }
        }
        return false;
    }

    // Optional cell activation support
    virtual bool
    ActivateCell(const wxRect& cell, wxDataViewModel* model, const wxDataViewItem& item,
                 unsigned int col, const wxMouseEvent* mouseEvent) override
    {
        if (m_activate_cell_callback && m_user_data) {
            wxd_Rect_t cell_rect = { cell.x, cell.y, cell.width, cell.height };
            return m_activate_cell_callback(m_user_data, cell_rect, model, (void*)item.GetID(), col,
                                            (void*)mouseEvent);
        }
        return false;
    }

private:
    void* m_user_data;
    GetSizeCallback m_get_size_callback;
    RenderCallback m_render_callback;
    SetValueCallback m_set_value_callback;
    GetValueCallback m_get_value_callback;
    HasEditorCtrlCallback m_has_editor_callback;
    CreateEditorCtrlCallback m_create_editor_callback;
    GetValueFromEditorCtrlCallback m_get_value_from_editor_callback;
    ActivateCellCallback m_activate_cell_callback;
};

// Custom renderer creation
WXD_EXPORTED wxd_DataViewRenderer_t*
wxd_DataViewCustomRenderer_Create(
    const char* varianttype, int64_t mode, int64_t align, void* user_data,
    wxd_CustomRenderer_GetSizeCallback get_size_callback,
    wxd_CustomRenderer_RenderCallback render_callback,
    wxd_CustomRenderer_SetValueCallback set_value_callback,
    wxd_CustomRenderer_GetValueCallback get_value_callback,
    wxd_CustomRenderer_HasEditorCtrlCallback has_editor_callback,
    wxd_CustomRenderer_CreateEditorCtrlCallback create_editor_callback,
    wxd_CustomRenderer_GetValueFromEditorCtrlCallback get_value_from_editor_callback,
    wxd_CustomRenderer_ActivateCellCallback activate_cell_callback)
{
    try {
        wxString variant_type(varianttype, wxConvUTF8);
        WxdDataViewCustomRenderer* renderer =
            new WxdDataViewCustomRenderer(variant_type, static_cast<wxDataViewCellMode>(mode),
                                          static_cast<int>(align), user_data, get_size_callback,
                                          render_callback, set_value_callback, get_value_callback,
                                          has_editor_callback, create_editor_callback,
                                          get_value_from_editor_callback, activate_cell_callback);

        return reinterpret_cast<wxd_DataViewRenderer_t*>(renderer);
    }
    catch (const std::exception& e) {
        return nullptr;
    }
    catch (...) {
        return nullptr;
    }
}

extern "C" void
wxd_DataViewModel_AddRef(wxd_DataViewModel_t* model)
{
    wxDataViewModel* m = reinterpret_cast<wxDataViewModel*>(model);
    if (m) {
        // Clone cannot return an unretained handle or signal failure.
        if (m->GetRefCount() >= DataViewRefCountMax)
            std::abort();
        m->IncRef();
    }
}

extern "C" void
wxd_DataViewModel_Release(wxd_DataViewModel_t* model)
{
    wxDataViewModel* m = reinterpret_cast<wxDataViewModel*>(model);
    if (m) {
        m->DecRef();
    }
}

extern "C" int
wxd_DataViewModel_GetRefCount(const wxd_DataViewModel_t* model)
{
    const wxDataViewModel* m = reinterpret_cast<const wxDataViewModel*>(model);
    if (m) {
        return m->GetRefCount();
    }
    return 0;
}

WXD_EXPORTED bool
wxd_DataViewCtrl_AssociateModel(wxd_Window_t* self, wxd_DataViewModel_t* model)
{
    if (!self || !model)
        return false;

    wxDataViewCtrl* ctrl = reinterpret_cast<wxDataViewCtrl*>(self);
    wxDataViewModel* m = reinterpret_cast<wxDataViewModel*>(model);

    // wxWidgets takes a reference internally, bypassing the AddRef shim.
    if (m->GetRefCount() >= DataViewRefCountMax)
        return false;

    // wxWidgets releases the old model before retaining the new one. Defer
    // destruction of the old model: Rust userdata can reenter and retain the
    // new model, consuming the slot we just checked.
    auto release = [](wxDataViewModel* p) { p->DecRef(); };
    std::unique_ptr<wxDataViewModel, decltype(release)> oldModel(nullptr, release);
    if (auto* old = ctrl->GetModel(); old && old->GetRefCount() == 1) {
        old->IncRef();
        oldModel.reset(old);
    }

    return ctrl->AssociateModel(m);
}

// Selection management
WXD_EXPORTED bool
wxd_DataViewCtrl_SelectRow(wxd_Window_t* self, int64_t row)
{
    if (!self)
        return false;

    wxDataViewCtrl* ctrl = reinterpret_cast<wxDataViewCtrl*>(self);
    wxDataViewItem item(reinterpret_cast<void*>(static_cast<uintptr_t>(row + 1)));

    ctrl->Select(item);
    return true;
}

WXD_EXPORTED int64_t
wxd_DataViewCtrl_GetSelectedRow(wxd_Window_t* self)
{
    if (!self)
        return -1;

    wxDataViewCtrl* ctrl = reinterpret_cast<wxDataViewCtrl*>(self);
    wxDataViewItem item = ctrl->GetSelection();

    if (!item.IsOk())
        return -1;

    return reinterpret_cast<uintptr_t>(item.GetID()) - 1;
}

WXD_EXPORTED void
wxd_DataViewCtrl_UnselectAll(wxd_Window_t* self)
{
    if (!self)
        return;

    wxDataViewCtrl* ctrl = reinterpret_cast<wxDataViewCtrl*>(self);
    ctrl->UnselectAll();
}

// wxDataViewListStore reads and writes its rows, and the values in a row, without checking
// the row or the column it is given. These say whether an index is one the store has.
static bool
StoreHasRow(const wxDataViewListStore* store, size_t row)
{
    return store && row < store->m_data.size() && store->m_data[row];
}

// A row has as many values as it was given when it was added, which is fewer than the
// columns if a column was appended since.
static bool
StoreHasValue(const wxDataViewListStore* store, size_t row, size_t col)
{
    return StoreHasRow(store, row) && col < store->m_data[row]->m_values.size();
}

// The row `item` is in, or -1 if the store has no such item. wxDataViewListStore uses the
// row it finds for an item as an index without checking that it found one.
static long
StoreRowOfItem(const wxDataViewListStore* store, const wxDataViewItem& item)
{
    if (!store || !item.IsOk())
        return -1;
    const unsigned int row = store->GetRow(item);
    return StoreHasRow(store, row) ? static_cast<long>(row) : -1;
}

// Standard DataViewListModel implementation
class WxDDataViewListModel : public wxDataViewListStore {
private:
    // Keep track of our columns
    struct ColumnInfo {
        wxString name;
        wxString type;
    };
    wxVector<ColumnInfo> m_columns;

public:
    WxDDataViewListModel()
    {
        WXD_LOG_TRACEF("WxDDataViewListModel created with pointer %p", this);
    }

    ~WxDDataViewListModel()
    {
        WXD_LOG_TRACEF("WxDDataViewListModel destroyed with pointer %p", this);
    }
    // Add a column to our model
    bool
    AppendColumnInfo(const wxString& name, const wxString& type = "string")
    {
        ColumnInfo info;
        info.name = name;
        info.type = type;
        m_columns.push_back(info);
        // Give the rows there already are an empty value for the new column. A row is
        // read by column index, and wxDataViewListStore refuses to add a row that has a
        // different number of values from the first one.
        for (wxDataViewListStoreLine* line : m_data) {
            if (line && line->m_values.size() < m_columns.size())
                line->m_values.resize(m_columns.size());
        }
        return true;
    }

    // wxDataViewListStore indexes its rows and their values unchecked, and a control asks
    // for whatever model column its own columns name, which may be one the model lacks.
    void
    GetValueByRow(wxVariant& value, unsigned int row, unsigned int col) const override
    {
        if (StoreHasValue(this, row, col))
            wxDataViewListStore::GetValueByRow(value, row, col);
    }

    bool
    SetValueByRow(const wxVariant& value, unsigned int row, unsigned int col) override
    {
        return StoreHasValue(this, row, col) &&
               wxDataViewListStore::SetValueByRow(value, row, col);
    }

    // Get number of columns we've defined
    unsigned int
    GetColumnCount() const
    {
        return static_cast<unsigned int>(m_columns.size());
    }
};

// Standard models
WXD_EXPORTED wxd_DataViewModel_t*
wxd_DataViewListModel_Create()
{
    WxDDataViewListModel* model = new WxDDataViewListModel();
    return reinterpret_cast<wxd_DataViewModel_t*>(model);
}

WXD_EXPORTED bool
wxd_DataViewListModel_AppendColumn(wxd_DataViewModel_t* self, const char* name)
{
    if (!self)
        return false;

    WxDDataViewListModel* model = reinterpret_cast<WxDDataViewListModel*>(self);
    wxString wxName = wxString::FromUTF8(name ? name : "");

    // Actually add the column to our model
    return model->AppendColumnInfo(wxName);
}

WXD_EXPORTED bool
wxd_DataViewListModel_AppendRow(wxd_DataViewModel_t* self)
{
    if (!self)
        return false;

    WxDDataViewListModel* model = reinterpret_cast<WxDDataViewListModel*>(self);

    // Get the number of columns from our model
    size_t colCount = model->GetColumnCount();
    if (colCount == 0) {
        // No columns defined yet, can't add rows
        return false;
    }

    // Create proper-sized vector of variants for the new row
    wxVector<wxVariant> values;
    values.resize(colCount); // Initialize with empty values for each column

    model->AppendItem(values);
    return true;
}

WXD_EXPORTED bool
wxd_DataViewListModel_SetValue(wxd_DataViewModel_t* self, size_t row, size_t col,
                               const wxd_Variant_t* variant)
{
    if (!self || !variant)
        return false;

    WxDDataViewListModel* model = reinterpret_cast<WxDDataViewListModel*>(self);

    // Make sure we have enough columns defined, and that the row exists and has the column
    if (col >= model->GetColumnCount() || !StoreHasValue(model, row, col)) {
        return false; // Index out of bounds
    }

    // Create a wxVariant from our wxd_Variant_t
    wxVariant wxVariantValue = *reinterpret_cast<const wxVariant*>(variant);

    // Set the value by its row. An item made up from the row number only names that row
    // until a row is inserted or deleted.
    return model->SetValueByRow(wxVariantValue, static_cast<unsigned int>(row),
                                static_cast<unsigned int>(col));
}

// Column management
WXD_EXPORTED int
wxd_DataViewCtrl_GetColumnCount(wxd_Window_t* self)
{
    wxDataViewCtrl* ctrl = reinterpret_cast<wxDataViewCtrl*>(self);
    if (!ctrl)
        return 0;
    return ctrl->GetColumnCount();
}

WXD_EXPORTED wxd_DataViewColumn_t*
wxd_DataViewCtrl_GetColumn(wxd_Window_t* self, uint32_t pos)
{
    wxDataViewCtrl* ctrl = reinterpret_cast<wxDataViewCtrl*>(self);
    if (!ctrl)
        return nullptr;
    // The generic wxDataViewCtrl::GetColumn indexes its column vector without
    // checking, so an out-of-range position would read past it.
    if (pos >= ctrl->GetColumnCount())
        return nullptr;
    return reinterpret_cast<wxd_DataViewColumn_t*>(ctrl->GetColumn(pos));
}

WXD_EXPORTED int
wxd_DataViewCtrl_GetColumnPosition(wxd_Window_t* self, wxd_DataViewColumn_t* column)
{
    wxDataViewCtrl* ctrl = reinterpret_cast<wxDataViewCtrl*>(self);
    wxDataViewColumn* col = reinterpret_cast<wxDataViewColumn*>(column);
    if (!ctrl || !col)
        return -1;
    return ctrl->GetColumnPosition(col);
}

WXD_EXPORTED bool
wxd_DataViewCtrl_ClearColumns(wxd_Window_t* self)
{
    wxDataViewCtrl* ctrl = reinterpret_cast<wxDataViewCtrl*>(self);
    if (!ctrl)
        return false;
    return ctrl->ClearColumns();
}

// Item management
WXD_EXPORTED void
wxd_DataViewCtrl_Select(wxd_Window_t* self, const wxd_DataViewItem_t* item)
{
    wxDataViewCtrl* ctrl = reinterpret_cast<wxDataViewCtrl*>(self);
    if (!ctrl)
        return;
    const wxDataViewItem* inner = reinterpret_cast<const wxDataViewItem*>(item);
    if (!inner)
        return;
    ctrl->Select(*inner);
}

WXD_EXPORTED void
wxd_DataViewCtrl_Unselect(wxd_Window_t* self, const wxd_DataViewItem_t* item)
{
    wxDataViewCtrl* ctrl = reinterpret_cast<wxDataViewCtrl*>(self);
    if (!ctrl)
        return;
    const wxDataViewItem* inner = reinterpret_cast<const wxDataViewItem*>(item);
    if (!inner)
        return;
    ctrl->Unselect(*inner);
}

WXD_EXPORTED void
wxd_DataViewCtrl_SelectAll(wxd_Window_t* self)
{
    wxDataViewCtrl* ctrl = reinterpret_cast<wxDataViewCtrl*>(self);
    if (!ctrl)
        return;
    ctrl->SelectAll();
}

WXD_EXPORTED bool
wxd_DataViewCtrl_IsSelected(wxd_Window_t* self, const wxd_DataViewItem_t* item)
{
    wxDataViewCtrl* ctrl = reinterpret_cast<wxDataViewCtrl*>(self);
    if (!ctrl)
        return false;
    const wxDataViewItem* inner = reinterpret_cast<const wxDataViewItem*>(item);
    if (!inner)
        return false;
    return ctrl->IsSelected(*inner);
}

WXD_EXPORTED uint32_t
wxd_DataViewCtrl_GetSelectedItemsCount(wxd_Window_t* self)
{
    wxDataViewCtrl* ctrl = reinterpret_cast<wxDataViewCtrl*>(self);
    if (!ctrl)
        return 0;
    return ctrl->GetSelectedItemsCount();
}

WXD_EXPORTED const wxd_DataViewItem_t*
wxd_DataViewCtrl_GetSelection(wxd_Window_t* self)
{
    wxDataViewCtrl* ctrl = reinterpret_cast<wxDataViewCtrl*>(self);
    if (!ctrl)
        return nullptr;

    wxDataViewItem item = ctrl->GetSelection();
    if (!item.IsOk())
        return nullptr;
    return wxd_DataViewItem_Clone(reinterpret_cast<const wxd_DataViewItem_t*>(&item));
}

WXD_EXPORTED void
wxd_DataViewCtrl_GetSelections(wxd_Window_t* self, const wxd_DataViewItem_t** items,
                               uint32_t max_count)
{
    wxDataViewCtrl* ctrl = reinterpret_cast<wxDataViewCtrl*>(self);
    if (!ctrl || !items || max_count == 0)
        return;

    wxDataViewItemArray selections;
    ctrl->GetSelections(selections);

    // Only include valid selections (IsOk) in the results. Skip invalid
    // entries and stop when we've filled up to max_count.
    uint32_t written = 0;
    uint32_t total = static_cast<uint32_t>(selections.GetCount());
    for (uint32_t i = 0; i < total && written < max_count; ++i) {
        if (!selections[i].IsOk())
            continue; // skip invalid items
        items[written++] =
            wxd_DataViewItem_Clone(reinterpret_cast<const wxd_DataViewItem_t*>(&selections[i]));
    }
}

WXD_EXPORTED void
wxd_DataViewCtrl_SetSelections(wxd_Window_t* self, const wxd_DataViewItem_t* const* items,
                               uint32_t count)
{
    wxDataViewCtrl* ctrl = reinterpret_cast<wxDataViewCtrl*>(self);
    if (!ctrl || !items || count == 0)
        return;

    wxDataViewItemArray selections;
    selections.Alloc(count);

    for (uint32_t i = 0; i < count; i++) {
        const wxDataViewItem* inner = reinterpret_cast<const wxDataViewItem*>(items[i]);
        selections.Add(*inner);
    }

    ctrl->SetSelections(selections);
}

WXD_EXPORTED const wxd_DataViewItem_t*
wxd_DataViewCtrl_GetCurrentItem(wxd_Window_t* self)
{
    wxDataViewCtrl* ctrl = reinterpret_cast<wxDataViewCtrl*>(self);
    if (!ctrl)
        return nullptr;

    wxDataViewItem item = ctrl->GetCurrentItem();
    if (!item.IsOk())
        return nullptr;
    return wxd_DataViewItem_Clone(reinterpret_cast<const wxd_DataViewItem_t*>(&item));
}

WXD_EXPORTED void
wxd_DataViewCtrl_SetCurrentItem(wxd_Window_t* self, const wxd_DataViewItem_t* item)
{
    wxDataViewCtrl* ctrl = reinterpret_cast<wxDataViewCtrl*>(self);
    if (!ctrl || !item)
        return;
    const wxDataViewItem* inner = reinterpret_cast<const wxDataViewItem*>(item);
    ctrl->SetCurrentItem(*inner);
}

// Visual appearance
WXD_EXPORTED int
wxd_DataViewCtrl_GetIndent(wxd_Window_t* self)
{
    wxDataViewCtrl* ctrl = reinterpret_cast<wxDataViewCtrl*>(self);
    if (!ctrl)
        return 0;
    return ctrl->GetIndent();
}

WXD_EXPORTED void
wxd_DataViewCtrl_SetIndent(wxd_Window_t* self, int indent)
{
    wxDataViewCtrl* ctrl = reinterpret_cast<wxDataViewCtrl*>(self);
    if (!ctrl)
        return;
    ctrl->SetIndent(indent);
}

WXD_EXPORTED wxd_DataViewColumn_t*
wxd_DataViewCtrl_GetExpanderColumn(wxd_Window_t* self)
{
    wxDataViewCtrl* ctrl = reinterpret_cast<wxDataViewCtrl*>(self);
    if (!ctrl)
        return nullptr;
    return reinterpret_cast<wxd_DataViewColumn_t*>(ctrl->GetExpanderColumn());
}

WXD_EXPORTED void
wxd_DataViewCtrl_SetExpanderColumn(wxd_Window_t* self, wxd_DataViewColumn_t* column)
{
    wxDataViewCtrl* ctrl = reinterpret_cast<wxDataViewCtrl*>(self);
    wxDataViewColumn* col = reinterpret_cast<wxDataViewColumn*>(column);
    if (!ctrl || !col)
        return;
    ctrl->SetExpanderColumn(col);
}

WXD_EXPORTED bool
wxd_DataViewCtrl_SetRowHeight(wxd_Window_t* self, int height)
{
    wxDataViewCtrl* ctrl = reinterpret_cast<wxDataViewCtrl*>(self);
    if (!ctrl)
        return false;
    return ctrl->SetRowHeight(height);
}

WXD_EXPORTED bool
wxd_DataViewCtrl_SetAlternateRowColour(wxd_Window_t* self, const wxd_Colour_t* colour)
{
    wxDataViewCtrl* ctrl = reinterpret_cast<wxDataViewCtrl*>(self);
    if (!ctrl || !colour)
        return false;

    wxColour wxColour(colour->r, colour->g, colour->b, colour->a);
    return ctrl->SetAlternateRowColour(wxColour);
}

// Sorting controls
WXD_EXPORTED void
wxd_DataViewCtrl_ClearSorting(wxd_Window_t* self)
{
    wxDataViewCtrl* ctrl = reinterpret_cast<wxDataViewCtrl*>(self);
    if (!ctrl)
        return;
    WXD_LOG_TRACEF("ClearSorting called on ctrl %p", ctrl);
    const int count = ctrl->GetColumnCount();
    for (int i = 0; i < count; ++i) {
        wxDataViewColumn* col = ctrl->GetColumn(static_cast<unsigned int>(i));
        if (col && col->IsSortKey()) {
            WXD_LOG_TRACEF(" - UnsetAsSortKey for column %d", i);
            col->UnsetAsSortKey();
        }
    }
}

WXD_EXPORTED bool
wxd_DataViewCtrl_SetSortingColumn(wxd_Window_t* self, int32_t column_index, bool ascending)
{
    wxDataViewCtrl* ctrl = reinterpret_cast<wxDataViewCtrl*>(self);
    if (!ctrl)
        return false;
    const int count = ctrl->GetColumnCount();
    if (count <= 0)
        return false;

    // Map model column index to view/display position
    int view_pos = -1;
    wxDataViewColumn* col = nullptr;
    for (int i = 0; i < count; ++i) {
        wxDataViewColumn* c = ctrl->GetColumn(static_cast<unsigned int>(i));
        if (c && static_cast<int>(c->GetModelColumn()) == column_index) {
            view_pos = i;
            col = c;
            break;
        }
    }
    if (view_pos < 0 || !col)
        return false;

    const bool is_key = col->IsSortKey();
    const bool is_asc = col->IsSortOrderAscending();
    WXD_LOG_TRACEF("SetSortingColumn called on ctrl %p, col=%d asc=%d", ctrl, (int)column_index,
                   (int)ascending);
    WXD_LOG_TRACEF(" - before: is_key=%d is_asc=%d", (int)is_key, (int)is_asc);

    if (!is_key) {
        // Programmatically set desired order; this also marks it as sort key
        col->SetSortOrder(ascending);
    }
    else if (is_asc != ascending) {
        // Already the sort key; just change direction
        col->SetSortOrder(ascending);
    }

    // Ask the model/control to resort based on the new sort key/order
    if (wxDataViewModel* m = ctrl->GetModel()) {
        m->Resort();
    }

    // Ensure UI updates promptly
    ctrl->Refresh();
    ctrl->Update();

    // Log after-state
    const bool after_key = col->IsSortKey();
    const bool after_asc = col->IsSortOrderAscending();
    WXD_LOG_TRACEF(" - after: is_key=%d is_asc=%d", (int)after_key, (int)after_asc);

    return true;
}

WXD_EXPORTED bool
wxd_DataViewCtrl_GetSortingState(const wxd_Window_t* self, int32_t* model_column, bool* ascending)
{
    const wxDataViewCtrl* ctrl = reinterpret_cast<const wxDataViewCtrl*>(self);
    if (!ctrl)
        return false;

    if (model_column)
        *model_column = -1;
    if (ascending)
        *ascending = true;

    // Prefer API if available
    wxDataViewColumn* col = ctrl->GetSortingColumn();
    if (!col) {
        // Fallback: scan columns for sort key
        const int count = ctrl->GetColumnCount();
        for (int i = 0; i < count; ++i) {
            wxDataViewColumn* c = ctrl->GetColumn(static_cast<unsigned int>(i));
            if (c && c->IsSortKey()) {
                col = c;
                break;
            }
        }
    }

    if (!col)
        return false;

    if (model_column)
        *model_column = static_cast<int32_t>(col->GetModelColumn());
    if (ascending)
        *ascending = col->IsSortOrderAscending();
    return true;
}

// DataViewColumn property implementations
WXD_EXPORTED void
wxd_DataViewColumn_SetTitle(wxd_DataViewColumn_t* self, const char* title)
{
    wxDataViewColumn* col = reinterpret_cast<wxDataViewColumn*>(self);
    if (col) {
        col->SetTitle(WXD_STR_TO_WX_STRING_UTF8_NULL_OK(title));
    }
}

WXD_EXPORTED void
wxd_DataViewColumn_SetResizeable(wxd_DataViewColumn_t* self, bool resizeable)
{
    wxDataViewColumn* col = reinterpret_cast<wxDataViewColumn*>(self);
    if (col) {
        col->SetResizeable(resizeable);
    }
}

WXD_EXPORTED bool
wxd_DataViewColumn_IsResizeable(wxd_DataViewColumn_t* self)
{
    wxDataViewColumn* col = reinterpret_cast<wxDataViewColumn*>(self);
    if (col) {
        return col->IsResizeable();
    }
    return false; // Default if col is null
}

WXD_EXPORTED void
wxd_DataViewColumn_SetSortable(wxd_DataViewColumn_t* self, bool sortable)
{
    wxDataViewColumn* col = reinterpret_cast<wxDataViewColumn*>(self);
    if (col) {
        col->SetSortable(sortable);
    }
}

WXD_EXPORTED bool
wxd_DataViewColumn_IsSortable(wxd_DataViewColumn_t* self)
{
    wxDataViewColumn* col = reinterpret_cast<wxDataViewColumn*>(self);
    if (col) {
        return col->IsSortable();
    }
    return false; // Default if col is null
}

// =============================================================================
// DataViewListModel (DataViewListStore) - CRUD Operations
// =============================================================================

WXD_EXPORTED uint32_t
wxd_DataViewListModel_GetItemCount(wxd_DataViewModel_t* self)
{
    if (!self)
        return 0;
    WxDDataViewListModel* model = reinterpret_cast<WxDDataViewListModel*>(self);
    return static_cast<uint32_t>(model->GetCount());
}

WXD_EXPORTED bool
wxd_DataViewListModel_PrependRow(wxd_DataViewModel_t* self)
{
    if (!self)
        return false;
    WxDDataViewListModel* model = reinterpret_cast<WxDDataViewListModel*>(self);

    size_t colCount = model->GetColumnCount();
    if (colCount == 0)
        return false;

    wxVector<wxVariant> values;
    values.resize(colCount);
    model->PrependItem(values);
    return true;
}

WXD_EXPORTED bool
wxd_DataViewListModel_InsertRow(wxd_DataViewModel_t* self, uint32_t pos)
{
    if (!self)
        return false;
    WxDDataViewListModel* model = reinterpret_cast<WxDDataViewListModel*>(self);

    size_t colCount = model->GetColumnCount();
    if (colCount == 0)
        return false;

    if (pos > model->GetItemCount())
        return false;

    wxVector<wxVariant> values;
    values.resize(colCount);
    model->InsertItem(pos, values);
    return true;
}

WXD_EXPORTED bool
wxd_DataViewListModel_DeleteItem(wxd_DataViewModel_t* self, uint32_t row)
{
    if (!self)
        return false;
    WxDDataViewListModel* model = reinterpret_cast<WxDDataViewListModel*>(self);
    if (!StoreHasRow(model, row))
        return false;
    model->DeleteItem(row);
    return true;
}

WXD_EXPORTED bool
wxd_DataViewListModel_DeleteAllItems(wxd_DataViewModel_t* self)
{
    if (!self)
        return false;
    WxDDataViewListModel* model = reinterpret_cast<WxDDataViewListModel*>(self);
    model->DeleteAllItems();
    return true;
}

WXD_EXPORTED wxd_Variant_t*
wxd_DataViewListModel_GetValue(wxd_DataViewModel_t* self, size_t row, size_t col)
{
    if (!self)
        return nullptr;
    WxDDataViewListModel* model = reinterpret_cast<WxDDataViewListModel*>(self);
    if (!StoreHasValue(model, row, col))
        return nullptr;

    wxVariant value;
    model->GetValueByRow(value, static_cast<unsigned int>(row), static_cast<unsigned int>(col));

    // Allocate a new wxVariant on the heap and return it
    wxVariant* result = new wxVariant(value);
    return reinterpret_cast<wxd_Variant_t*>(result);
}

// =============================================================================
// DataViewListCtrl - CRUD Operations
// =============================================================================

WXD_EXPORTED bool
wxd_DataViewListCtrl_AppendItem(wxd_Window_t* self, const wxd_Variant_t* const* values,
                                uint32_t count, uintptr_t data)
{
    if (!self)
        return false;
    wxDataViewListCtrl* ctrl = reinterpret_cast<wxDataViewListCtrl*>(self);

    wxVector<wxVariant> wxValues;
    wxValues.reserve(count);
    for (uint32_t i = 0; i < count; ++i) {
        if (values[i]) {
            const wxVariant* v = reinterpret_cast<const wxVariant*>(values[i]);
            wxValues.push_back(*v);
        }
        else {
            wxValues.push_back(wxVariant());
        }
    }

    ctrl->AppendItem(wxValues, static_cast<wxUIntPtr>(data));
    return true;
}

WXD_EXPORTED bool
wxd_DataViewListCtrl_PrependItem(wxd_Window_t* self, const wxd_Variant_t* const* values,
                                 uint32_t count, uintptr_t data)
{
    if (!self)
        return false;
    wxDataViewListCtrl* ctrl = reinterpret_cast<wxDataViewListCtrl*>(self);

    wxVector<wxVariant> wxValues;
    wxValues.reserve(count);
    for (uint32_t i = 0; i < count; ++i) {
        if (values[i]) {
            const wxVariant* v = reinterpret_cast<const wxVariant*>(values[i]);
            wxValues.push_back(*v);
        }
        else {
            wxValues.push_back(wxVariant());
        }
    }

    ctrl->PrependItem(wxValues, static_cast<wxUIntPtr>(data));
    return true;
}

WXD_EXPORTED bool
wxd_DataViewListCtrl_InsertItem(wxd_Window_t* self, uint32_t row,
                                const wxd_Variant_t* const* values, uint32_t count, uintptr_t data)
{
    if (!self)
        return false;
    wxDataViewListCtrl* ctrl = reinterpret_cast<wxDataViewListCtrl*>(self);
    if (row > ctrl->GetItemCount())
        return false;

    wxVector<wxVariant> wxValues;
    wxValues.reserve(count);
    for (uint32_t i = 0; i < count; ++i) {
        if (values[i]) {
            const wxVariant* v = reinterpret_cast<const wxVariant*>(values[i]);
            wxValues.push_back(*v);
        }
        else {
            wxValues.push_back(wxVariant());
        }
    }

    ctrl->InsertItem(row, wxValues, static_cast<wxUIntPtr>(data));
    return true;
}

WXD_EXPORTED bool
wxd_DataViewListCtrl_DeleteItem(wxd_Window_t* self, uint32_t row)
{
    if (!self)
        return false;
    wxDataViewListCtrl* ctrl = reinterpret_cast<wxDataViewListCtrl*>(self);
    if (!StoreHasRow(ctrl->GetStore(), row))
        return false;
    ctrl->DeleteItem(row);
    return true;
}

WXD_EXPORTED void
wxd_DataViewListCtrl_DeleteAllItems(wxd_Window_t* self)
{
    if (!self)
        return;
    wxDataViewListCtrl* ctrl = reinterpret_cast<wxDataViewListCtrl*>(self);
    ctrl->DeleteAllItems();
}

WXD_EXPORTED uint32_t
wxd_DataViewListCtrl_GetItemCount(wxd_Window_t* self)
{
    if (!self)
        return 0;
    wxDataViewListCtrl* ctrl = reinterpret_cast<wxDataViewListCtrl*>(self);
    return static_cast<uint32_t>(ctrl->GetItemCount());
}

WXD_EXPORTED void
wxd_DataViewListCtrl_SetValue(wxd_Window_t* self, uint32_t row, uint32_t col,
                              const wxd_Variant_t* value)
{
    if (!self || !value)
        return;
    wxDataViewListCtrl* ctrl = reinterpret_cast<wxDataViewListCtrl*>(self);
    if (!StoreHasValue(ctrl->GetStore(), row, col))
        return;
    const wxVariant* v = reinterpret_cast<const wxVariant*>(value);
    ctrl->SetValue(*v, row, col);
}

WXD_EXPORTED wxd_Variant_t*
wxd_DataViewListCtrl_GetValue(wxd_Window_t* self, uint32_t row, uint32_t col)
{
    if (!self)
        return nullptr;
    wxDataViewListCtrl* ctrl = reinterpret_cast<wxDataViewListCtrl*>(self);
    if (!StoreHasValue(ctrl->GetStore(), row, col))
        return nullptr;

    wxVariant value;
    ctrl->GetValue(value, row, col);

    wxVariant* result = new wxVariant(value);
    return reinterpret_cast<wxd_Variant_t*>(result);
}

WXD_EXPORTED void
wxd_DataViewListCtrl_SetTextValue(wxd_Window_t* self, uint32_t row, uint32_t col, const char* value)
{
    if (!self)
        return;
    wxDataViewListCtrl* ctrl = reinterpret_cast<wxDataViewListCtrl*>(self);
    if (!StoreHasValue(ctrl->GetStore(), row, col))
        return;
    wxString wxValue = wxString::FromUTF8(value ? value : "");
    ctrl->SetTextValue(wxValue, row, col);
}

WXD_EXPORTED int
wxd_DataViewListCtrl_GetTextValue(wxd_Window_t* self, uint32_t row, uint32_t col, char* buffer,
                                  size_t buffer_len)
{
    if (!self)
        return -1;
    wxDataViewListCtrl* ctrl = reinterpret_cast<wxDataViewListCtrl*>(self);
    if (!StoreHasValue(ctrl->GetStore(), row, col))
        return (int)wxd_cpp_utils::copy_wxstring_to_buffer(wxString(), buffer, buffer_len);
    return (int)wxd_cpp_utils::copy_wxstring_to_buffer(ctrl->GetTextValue(row, col), buffer,
                                                       buffer_len);
}

WXD_EXPORTED void
wxd_DataViewListCtrl_SetToggleValue(wxd_Window_t* self, uint32_t row, uint32_t col, bool value)
{
    if (!self)
        return;
    wxDataViewListCtrl* ctrl = reinterpret_cast<wxDataViewListCtrl*>(self);
    if (!StoreHasValue(ctrl->GetStore(), row, col))
        return;
    ctrl->SetToggleValue(value, row, col);
}

WXD_EXPORTED bool
wxd_DataViewListCtrl_GetToggleValue(wxd_Window_t* self, uint32_t row, uint32_t col)
{
    if (!self)
        return false;
    wxDataViewListCtrl* ctrl = reinterpret_cast<wxDataViewListCtrl*>(self);
    if (!StoreHasValue(ctrl->GetStore(), row, col))
        return false;
    return ctrl->GetToggleValue(row, col);
}

WXD_EXPORTED int32_t
wxd_DataViewListCtrl_ItemToRow(wxd_Window_t* self, const wxd_DataViewItem_t* item)
{
    if (!self || !item)
        return -1;
    wxDataViewListCtrl* ctrl = reinterpret_cast<wxDataViewListCtrl*>(self);
    const wxDataViewItem* wxItem = reinterpret_cast<const wxDataViewItem*>(item);
    return ctrl->ItemToRow(*wxItem);
}

WXD_EXPORTED wxd_DataViewItem_t*
wxd_DataViewListCtrl_RowToItem(wxd_Window_t* self, int32_t row)
{
    if (!self || row < 0)
        return nullptr;
    wxDataViewListCtrl* ctrl = reinterpret_cast<wxDataViewListCtrl*>(self);
    if (!StoreHasRow(ctrl->GetStore(), static_cast<size_t>(row)))
        return nullptr;
    wxDataViewItem item = ctrl->RowToItem(row);
    if (!item.IsOk())
        return nullptr;
    // wxd_DataViewItem_Clone returns const pointer, but we own this new item
    return const_cast<wxd_DataViewItem_t*>(
        wxd_DataViewItem_Clone(reinterpret_cast<const wxd_DataViewItem_t*>(&item)));
}

WXD_EXPORTED void
wxd_DataViewListCtrl_UnselectRow(wxd_Window_t* self, uint32_t row)
{
    if (!self)
        return;
    wxDataViewListCtrl* ctrl = reinterpret_cast<wxDataViewListCtrl*>(self);
    if (!StoreHasRow(ctrl->GetStore(), row))
        return;
    ctrl->UnselectRow(row);
}

WXD_EXPORTED bool
wxd_DataViewListCtrl_IsRowSelected(wxd_Window_t* self, uint32_t row)
{
    if (!self)
        return false;
    wxDataViewListCtrl* ctrl = reinterpret_cast<wxDataViewListCtrl*>(self);
    if (!StoreHasRow(ctrl->GetStore(), row))
        return false;
    return ctrl->IsRowSelected(row);
}

WXD_EXPORTED void
wxd_DataViewListCtrl_SetItemData(wxd_Window_t* self, const wxd_DataViewItem_t* item, uintptr_t data)
{
    if (!self || !item)
        return;
    wxDataViewListCtrl* ctrl = reinterpret_cast<wxDataViewListCtrl*>(self);
    const wxDataViewItem* wxItem = reinterpret_cast<const wxDataViewItem*>(item);
    if (StoreRowOfItem(ctrl->GetStore(), *wxItem) < 0)
        return;
    ctrl->SetItemData(*wxItem, static_cast<wxUIntPtr>(data));
}

WXD_EXPORTED uintptr_t
wxd_DataViewListCtrl_GetItemData(wxd_Window_t* self, const wxd_DataViewItem_t* item)
{
    if (!self || !item)
        return 0;
    wxDataViewListCtrl* ctrl = reinterpret_cast<wxDataViewListCtrl*>(self);
    const wxDataViewItem* wxItem = reinterpret_cast<const wxDataViewItem*>(item);
    if (StoreRowOfItem(ctrl->GetStore(), *wxItem) < 0)
        return 0;
    return static_cast<uintptr_t>(ctrl->GetItemData(*wxItem));
}

} // extern "C"