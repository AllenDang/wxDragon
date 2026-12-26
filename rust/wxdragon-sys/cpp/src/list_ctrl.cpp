#include <wx/wxprec.h>
#include <wx/wx.h>
#include "../include/wxdragon.h"
#include "../src/wxd_utils.h"
#include <wx/imaglist.h>
#include <wx/listctrl.h>
#include <wx/string.h> // For wxString::FromUTF8 / wxString::ToUTF8

// --- wxListCtrl ---

class WxdListCtrl : public wxListCtrl {
public:
    WxdListCtrl(wxWindow* parent, wxWindowID id, const wxPoint& pos, const wxSize& size,
                long style)
        : wxListCtrl(parent, id, pos, size, style), m_userdata(nullptr), m_textCallback(nullptr),
          m_freeString(nullptr), m_freeUserdata(nullptr)
    {
    }

    ~WxdListCtrl() override
    {
        ClearVirtualTextCallback();
        ClearVirtualImageCallback();
    }

    void SetVirtualTextCallback(void* userdata, wxd_listctrl_virtual_text_callback callback,
                                wxd_listctrl_free_string_callback freeString,
                                wxd_listctrl_free_userdata_callback freeUserdata)
    {
        ClearVirtualTextCallback();
        m_userdata = userdata;
        m_textCallback = callback;
        m_freeString = freeString;
        m_freeUserdata = freeUserdata;
    }

    void ClearVirtualTextCallback()
    {
        void* userdata = m_userdata;
        auto freeUserdata = m_freeUserdata;
        m_userdata = nullptr;
        m_textCallback = nullptr;
        m_freeString = nullptr;
        m_freeUserdata = nullptr;
        if (userdata && freeUserdata) freeUserdata(userdata);
    }

    void SetVirtualImageCallback(void* userdata, wxd_listctrl_virtual_image_callback callback,
                                 wxd_listctrl_free_userdata_callback freeUserdata)
    {
        ClearVirtualImageCallback();
        m_imageUserdata = userdata;
        m_imageCallback = callback;
        m_freeImageUserdata = freeUserdata;
    }

    void ClearVirtualImageCallback()
    {
        void* userdata = m_imageUserdata;
        auto freeUserdata = m_freeImageUserdata;
        m_imageUserdata = nullptr;
        m_imageCallback = nullptr;
        m_freeImageUserdata = nullptr;
        if (userdata && freeUserdata) freeUserdata(userdata);
    }

protected:
    int OnGetItemImage(long item) const override
    {
        // wxListCtrl's default OnGetItemColumnImage delegates column zero here.
        // Returning -1 is also safe after the callback is cleared with images attached.
        return m_imageCallback ? m_imageCallback(m_imageUserdata, static_cast<int64_t>(item)) : -1;
    }

    wxString OnGetItemText(long item, long column) const override
    {
        if (!m_textCallback) {
            return wxString();
        }

        // The callback can replace or clear its registration while it runs.
        // The returned allocation still belongs to the original string releaser.
        auto freeString = m_freeString;
        char* text = m_textCallback(m_userdata, static_cast<int64_t>(item),
                                    static_cast<int32_t>(column));
        if (!text) {
            return wxString();
        }

        wxString result = wxString::FromUTF8(text);
        if (freeString) {
            freeString(text);
        }
        return result;
    }

private:
    void* m_imageUserdata = nullptr;
    wxd_listctrl_virtual_image_callback m_imageCallback = nullptr;
    wxd_listctrl_free_userdata_callback m_freeImageUserdata = nullptr;
    void* m_userdata;
    wxd_listctrl_virtual_text_callback m_textCallback;
    wxd_listctrl_free_string_callback m_freeString;
    wxd_listctrl_free_userdata_callback m_freeUserdata;
};

static WxdListCtrl*
wxd_as_custom_list_ctrl(wxd_ListCtrl_t* self)
{
    if (!self)
        return nullptr;
    return dynamic_cast<WxdListCtrl*>(reinterpret_cast<wxListCtrl*>(self));
}

extern "C" {

WXD_EXPORTED bool
wxd_ListCtrl_SetVirtualImageCallback(wxd_ListCtrl_t* self, void* userdata,
                                     wxd_listctrl_virtual_image_callback callback,
                                     wxd_listctrl_free_userdata_callback freeUserdata)
{
    auto* listCtrl = wxd_as_custom_list_ctrl(self);
    if (!listCtrl || !listCtrl->IsVirtual() || !userdata || !callback) return false;
    listCtrl->SetVirtualImageCallback(userdata, callback, freeUserdata);
    return true;
}

WXD_EXPORTED void
wxd_ListCtrl_ClearVirtualImageCallback(wxd_ListCtrl_t* self)
{
    if (auto* listCtrl = wxd_as_custom_list_ctrl(self)) listCtrl->ClearVirtualImageCallback();
}

WXD_EXPORTED int32_t
wxd_ListCtrl_GetItemImage(wxd_ListCtrl_t* self, int64_t item)
{
    auto* listCtrl = reinterpret_cast<wxListCtrl*>(self);
    if (!listCtrl || item < 0 || item >= listCtrl->GetItemCount()) return -1;
    wxListItem info;
    info.SetId(static_cast<long>(item));
    info.SetMask(wxLIST_MASK_IMAGE);
    return listCtrl->GetItem(info) ? info.GetImage() : -1;
}

WXD_EXPORTED int64_t
wxd_ListCtrl_GetTopItem(wxd_ListCtrl_t* self)
{
    auto* listCtrl = reinterpret_cast<wxListCtrl*>(self);
    return listCtrl && listCtrl->GetItemCount() ? listCtrl->GetTopItem() : -1;
}

// --- ListCtrl Functions ---

WXD_EXPORTED wxd_ListCtrl_t*
wxd_ListCtrl_Create(wxd_Window_t* parent, wxd_Id id, wxd_Point pos, wxd_Size size,
                    wxd_Style_t style)
{
    wxWindow* p = (wxWindow*)parent;
    wxListCtrl* lc =
        new WxdListCtrl(p, id, wxPoint(pos.x, pos.y), wxSize(size.width, size.height), style);
    return (wxd_ListCtrl_t*)lc;
}

WXD_EXPORTED int32_t
wxd_ListCtrl_InsertColumn(wxd_ListCtrl_t* self, int64_t col, const char* heading, int format,
                          int width)
{
    if (!self)
        return -1;
    return static_cast<int32_t>(reinterpret_cast<wxListCtrl*>(self)->InsertColumn(
        col, wxString::FromUTF8(heading), format, width));
}

WXD_EXPORTED bool
wxd_ListCtrl_SetColumnWidth(wxd_ListCtrl_t* self, int64_t col, int width)
{
    if (!self)
        return false;
    return reinterpret_cast<wxListCtrl*>(self)->SetColumnWidth(col, width);
}

WXD_EXPORTED int
wxd_ListCtrl_GetColumnWidth(wxd_ListCtrl_t* self, int64_t col)
{
    if (!self)
        return -1; // wxLIST_AUTOSIZE_USEHEADER or actual width
    return reinterpret_cast<wxListCtrl*>(self)->GetColumnWidth(col);
}

WXD_EXPORTED int
wxd_ListCtrl_GetColumnCount(wxd_ListCtrl_t* self)
{
    if (!self)
        return 0;
    return reinterpret_cast<wxListCtrl*>(self)->GetColumnCount();
}

WXD_EXPORTED void
wxd_ListCtrl_SetItemText(wxd_ListCtrl_t* self, int64_t index, const char* text)
{
    if (!self)
        return;
    // Use the 2-argument SetItemText (likely for the main item label)
    reinterpret_cast<wxListCtrl*>(self)->SetItemText(index, wxString::FromUTF8(text ? text : ""));
}

WXD_EXPORTED int
wxd_ListCtrl_GetItemText(wxd_ListCtrl_t* self, int64_t index, int col, char* buffer, int buffer_len)
{
    if (!self)
        return -1;
    wxString text = reinterpret_cast<wxListCtrl*>(self)->GetItemText(index, col);
    // Use the utility function
    size_t source_len_no_null =
        wxd_cpp_utils::copy_wxstring_to_buffer(text, buffer, static_cast<size_t>(buffer_len));
    return static_cast<int>(
        source_len_no_null); // Return original length, caller can check against buffer_len
}

WXD_EXPORTED int
wxd_ListCtrl_GetItemCount(wxd_ListCtrl_t* self)
{
    if (!self)
        return 0;
    return reinterpret_cast<wxListCtrl*>(self)->GetItemCount();
}

WXD_EXPORTED bool
wxd_ListCtrl_SetItemState(wxd_ListCtrl_t* self, int64_t item, int64_t state, int64_t stateMask)
{
    if (!self)
        return false;
    return reinterpret_cast<wxListCtrl*>(self)->SetItemState(item, state, stateMask);
}

WXD_EXPORTED int32_t
wxd_ListCtrl_GetItemState(wxd_ListCtrl_t* self, int64_t item, int64_t stateMask)
{
    if (!self)
        return 0; // Or some error indicator
    return static_cast<int32_t>(reinterpret_cast<wxListCtrl*>(self)->GetItemState(item, stateMask));
}

WXD_EXPORTED int32_t
wxd_ListCtrl_GetNextItem(wxd_ListCtrl_t* self, int64_t item, int geometry, int state)
{
    if (!self)
        return -1; // wxNOT_FOUND
    return static_cast<int32_t>(
        reinterpret_cast<wxListCtrl*>(self)->GetNextItem(item, geometry, state));
}

WXD_EXPORTED bool
wxd_ListCtrl_DeleteItem(wxd_ListCtrl_t* self, int64_t item)
{
    if (!self)
        return false;
    return reinterpret_cast<wxListCtrl*>(self)->DeleteItem(item);
}

WXD_EXPORTED bool
wxd_ListCtrl_DeleteAllItems(wxd_ListCtrl_t* self)
{
    if (!self)
        return false;
    return reinterpret_cast<wxListCtrl*>(self)->DeleteAllItems();
}

WXD_EXPORTED bool
wxd_ListCtrl_ClearAll(wxd_ListCtrl_t* self)
{
    if (!self)
        return false;
    reinterpret_cast<wxListCtrl*>(self)
        ->ClearAll(); // wxListCtrl::ClearAll is void, but DeleteAllColumns is bool
    return reinterpret_cast<wxListCtrl*>(self)->DeleteAllColumns();
}

WXD_EXPORTED int
wxd_ListCtrl_GetSelectedItemCount(wxd_ListCtrl_t* self)
{
    if (!self)
        return 0;
    return reinterpret_cast<wxListCtrl*>(self)->GetSelectedItemCount();
}

WXD_EXPORTED bool
wxd_ListCtrl_EnsureVisible(wxd_ListCtrl_t* self, int64_t item)
{
    if (!self)
        return false;
    return reinterpret_cast<wxListCtrl*>(self)->EnsureVisible(item);
}

WXD_EXPORTED int32_t
wxd_ListCtrl_HitTest(wxd_ListCtrl_t* self, wxd_Point point, int* flags_ptr, int64_t* subitem_ptr)
{
    if (!self || !flags_ptr || !subitem_ptr)
        return -1; // wxNOT_FOUND
    wxPoint pt(point.x, point.y);
    int flags;
    long subitem; // Changed from int64_t to long to match wxWidgets API
    int64_t item = reinterpret_cast<wxListCtrl*>(self)->HitTest(pt, flags, &subitem);
    *flags_ptr = flags;
    *subitem_ptr = subitem; // Cast from long to int64_t when storing back
    return static_cast<int32_t>(item);
}

WXD_EXPORTED wxd_TextCtrl_t*
wxd_ListCtrl_EditLabel(wxd_ListCtrl_t* self, int64_t item)
{
    if (!self)
        return nullptr;
    wxListCtrl* list_ctrl = reinterpret_cast<wxListCtrl*>(self);
    wxTextCtrl* text_ctrl = list_ctrl->EditLabel(item);
    return reinterpret_cast<wxd_TextCtrl_t*>(text_ctrl);
}

// --- ListCtrl Event Data Accessors ---

// The event as a wxListEvent, or null if it is some other kind of event. A handler can be
// given any event, such as a list box's command event that reached an editable list box's
// list handlers, so the accessors must not read it as a wxListEvent unchecked.
static const wxListEvent*
GetListEvent(const wxd_Event_t* event)
{
    if (!event)
        return nullptr;
    return dynamic_cast<const wxListEvent*>(reinterpret_cast<const wxEvent*>(event));
}

WXD_EXPORTED int32_t
wxd_ListEvent_GetItemIndex(wxd_Event_t* event)
{
    const wxListEvent* evt = GetListEvent(event);
    if (!evt)
        return -1;
    return static_cast<int32_t>(evt->GetIndex());
}

WXD_EXPORTED int
wxd_ListEvent_GetColumn(wxd_Event_t* event)
{
    const wxListEvent* evt = GetListEvent(event);
    if (!evt)
        return -1; // Or some other error value
    return evt->GetColumn(); // For column click events
}

WXD_EXPORTED int
wxd_ListEvent_GetLabel(const wxd_Event_t* event, char* buffer, size_t buffer_len)
{
    if (!event)
        return -1;
    const wxListEvent* evt = GetListEvent(event);
    if (!evt)
        return 0; // An event of another kind has no label
    wxString label = evt->GetLabel();
    return (int)wxd_cpp_utils::copy_wxstring_to_buffer(label, buffer, buffer_len);
}

WXD_EXPORTED bool
wxd_ListEvent_IsEditCancelled(wxd_Event_t* event)
{
    const wxListEvent* evt = GetListEvent(event);
    if (!evt)
        return true; // Default to cancelled if there is no list event
    return evt->IsEditCancelled();
}

// --- Advanced ListCtrl Functions ---

// Item Data Functions
WXD_EXPORTED bool
wxd_ListCtrl_SetItemData(wxd_ListCtrl_t* self, int64_t item, int64_t data)
{
    if (!self)
        return false;
    return reinterpret_cast<wxListCtrl*>(self)->SetItemData(item, data);
}

WXD_EXPORTED int64_t
wxd_ListCtrl_GetItemData(wxd_ListCtrl_t* self, int64_t item)
{
    if (!self)
        return 0;
    return reinterpret_cast<wxListCtrl*>(self)->GetItemData(item);
}

// Item Appearance
WXD_EXPORTED void
wxd_ListCtrl_SetItemBackgroundColour(wxd_ListCtrl_t* self, int64_t item, wxd_Colour_t colour)
{
    if (!self)
        return;
    wxColour wxColor(colour.r, colour.g, colour.b, colour.a);
    reinterpret_cast<wxListCtrl*>(self)->SetItemBackgroundColour(item, wxColor);
}

WXD_EXPORTED void
wxd_ListCtrl_SetItemTextColour(wxd_ListCtrl_t* self, int64_t item, wxd_Colour_t colour)
{
    if (!self)
        return;
    wxColour wxColor(colour.r, colour.g, colour.b, colour.a);
    reinterpret_cast<wxListCtrl*>(self)->SetItemTextColour(item, wxColor);
}

WXD_EXPORTED wxd_Colour_t
wxd_ListCtrl_GetItemBackgroundColour(wxd_ListCtrl_t* self, int64_t item)
{
    wxd_Colour_t colour = { 0, 0, 0, 255 }; // Default black, fully opaque
    if (!self)
        return colour;

    wxColour wxColor = reinterpret_cast<wxListCtrl*>(self)->GetItemBackgroundColour(item);
    colour.r = wxColor.Red();
    colour.g = wxColor.Green();
    colour.b = wxColor.Blue();
    colour.a = wxColor.Alpha();
    return colour;
}

WXD_EXPORTED wxd_Colour_t
wxd_ListCtrl_GetItemTextColour(wxd_ListCtrl_t* self, int64_t item)
{
    wxd_Colour_t colour = { 0, 0, 0, 255 }; // Default black, fully opaque
    if (!self)
        return colour;

    wxColour wxColor = reinterpret_cast<wxListCtrl*>(self)->GetItemTextColour(item);
    colour.r = wxColor.Red();
    colour.g = wxColor.Green();
    colour.b = wxColor.Blue();
    colour.a = wxColor.Alpha();
    return colour;
}

// Column Management
WXD_EXPORTED bool
wxd_ListCtrl_SetColumnsOrder(wxd_ListCtrl_t* self, int count, int* orders)
{
    if (!self || !orders)
        return false;

    wxArrayInt orderArray;
    for (int i = 0; i < count; i++) {
        orderArray.Add(orders[i]);
    }

    return reinterpret_cast<wxListCtrl*>(self)->SetColumnsOrder(orderArray);
}

WXD_EXPORTED int*
wxd_ListCtrl_GetColumnsOrder(wxd_ListCtrl_t* self, int* count)
{
    if (!self || !count)
        return nullptr;

    wxArrayInt orderArray = reinterpret_cast<wxListCtrl*>(self)->GetColumnsOrder();
    *count = orderArray.GetCount();

    if (*count == 0)
        return nullptr;

    int* result = (int*)malloc(*count * sizeof(int));
    if (!result)
        return nullptr;

    for (int i = 0; i < *count; i++) {
        result[i] = orderArray[i];
    }

    return result;
}

WXD_EXPORTED int
wxd_ListCtrl_GetColumnOrder(wxd_ListCtrl_t* self, int col)
{
    if (!self)
        return -1;
    return reinterpret_cast<wxListCtrl*>(self)->GetColumnOrder(col);
}

WXD_EXPORTED int
wxd_ListCtrl_GetColumnIndexFromOrder(wxd_ListCtrl_t* self, int pos)
{
    if (!self)
        return -1;
    return reinterpret_cast<wxListCtrl*>(self)->GetColumnIndexFromOrder(pos);
}

// Virtual List Support
WXD_EXPORTED void
wxd_ListCtrl_SetItemCount(wxd_ListCtrl_t* self, int64_t count)
{
    if (!self)
        return;
    reinterpret_cast<wxListCtrl*>(self)->SetItemCount(count);
}

WXD_EXPORTED void
wxd_ListCtrl_RefreshItem(wxd_ListCtrl_t* self, int64_t item)
{
    if (!self)
        return;
    reinterpret_cast<wxListCtrl*>(self)->RefreshItem(item);
}

WXD_EXPORTED void
wxd_ListCtrl_RefreshItems(wxd_ListCtrl_t* self, int64_t itemFrom, int64_t itemTo)
{
    if (!self)
        return;
    reinterpret_cast<wxListCtrl*>(self)->RefreshItems(itemFrom, itemTo);
}

WXD_EXPORTED bool
wxd_ListCtrl_SetVirtualTextCallback(wxd_ListCtrl_t* self, void* userdata,
                                    wxd_listctrl_virtual_text_callback callback,
                                    wxd_listctrl_free_string_callback freeString,
                                    wxd_listctrl_free_userdata_callback freeUserdata)
{
    WxdListCtrl* listCtrl = wxd_as_custom_list_ctrl(self);
    if (!listCtrl || !userdata || !callback)
        return false;

    listCtrl->SetVirtualTextCallback(userdata, callback, freeString, freeUserdata);
    return true;
}

WXD_EXPORTED void
wxd_ListCtrl_ClearVirtualTextCallback(wxd_ListCtrl_t* self)
{
    WxdListCtrl* listCtrl = wxd_as_custom_list_ctrl(self);
    if (!listCtrl)
        return;

    listCtrl->ClearVirtualTextCallback();
}

// Sorting - This is a bit tricky because of the callback
// We'll need a mapping system or to adapt this for Rust usage
struct SortCallbackData {
    int (*cmpFunc)(void*, void*, void*);
    void* userData;
};

int wxCALLBACK
wxListCompareFunction(wxIntPtr item1, wxIntPtr item2, wxIntPtr sortData)
{
    SortCallbackData* cbData = (SortCallbackData*)sortData;
    if (!cbData || !cbData->cmpFunc)
        return 0;

    return cbData->cmpFunc((void*)item1, (void*)item2, cbData->userData);
}

WXD_EXPORTED bool
wxd_ListCtrl_SortItems(wxd_ListCtrl_t* self, int (*cmpFunc)(void*, void*, void*), void* data)
{
    if (!self || !cmpFunc)
        return false;

    // Create a persistent callback data structure
    SortCallbackData* cbData = new SortCallbackData();
    cbData->cmpFunc = cmpFunc;
    cbData->userData = data;

    bool result =
        reinterpret_cast<wxListCtrl*>(self)->SortItems(wxListCompareFunction, (wxIntPtr)cbData);

    // Clean up after sorting is done
    delete cbData;

    return result;
}

WXD_EXPORTED void
wxd_ListCtrl_ShowSortIndicator(wxd_ListCtrl_t* self, int col, bool ascending)
{
    if (!self)
        return;
    reinterpret_cast<wxListCtrl*>(self)->ShowSortIndicator(col, ascending);
}

WXD_EXPORTED void
wxd_ListCtrl_AssignImageList(wxd_ListCtrl_t* self, wxd_ImageList_t* imageList, int which)
{
    if (!self)
        return;
    reinterpret_cast<wxListCtrl*>(self)->AssignImageList(reinterpret_cast<wxImageList*>(imageList),
                                                         which);
}

WXD_EXPORTED wxd_ImageList_t*
wxd_ListCtrl_GetImageList(wxd_ListCtrl_t* self, int which)
{
    if (!self)
        return nullptr;
    return reinterpret_cast<wxd_ImageList_t*>(
        reinterpret_cast<wxListCtrl*>(self)->GetImageList(which));
}

// New function to insert an item with a label and an image index
WXD_EXPORTED int32_t
wxd_ListCtrl_InsertItemWithImage(wxd_ListCtrl_t* self, int64_t index, const char* label,
                                 int imageIndex)
{
    if (!self)
        return -1;
    wxListCtrl* ctrl = reinterpret_cast<wxListCtrl*>(self);
    wxString wxLabel = label ? wxString::FromUTF8(label) : wxString();
    // wxListCtrl::InsertItem directly takes the image index
    return static_cast<int32_t>(ctrl->InsertItem(index, wxLabel, imageIndex));
}

// Renamed function
WXD_EXPORTED bool
wxd_ListCtrl_SetItemImageIndex(wxd_ListCtrl_t* self, int64_t itemIndex, int imageIndex)
{
    if (!self)
        return false;
    wxListCtrl* ctrl = reinterpret_cast<wxListCtrl*>(self);
    // Use wxListCtrl::SetItemImage. It takes item index and image list index.
    // SetItemImage is a convenience function that creates a wxListItem, sets its image,
    // and calls SetItem with wxLIST_MASK_IMAGE.
    return ctrl->SetItemImage(itemIndex, imageIndex);
}

// More comprehensive SetItem, already present and seems fine.
WXD_EXPORTED bool
wxd_ListCtrl_SetItem(wxd_ListCtrl_t* self, int64_t item, int col, const char* text, int image,
                     int format, int64_t state, int64_t stateMask, int64_t data, int64_t mask)
{
    if (!self)
        return false;

    wxListItem listItem;
    listItem.SetId(item);
    listItem.SetColumn(col);

    if (mask & wxLIST_MASK_TEXT) {
        listItem.SetText(wxString::FromUTF8(text ? text : ""));
    }

    if (mask & wxLIST_MASK_IMAGE) {
        listItem.SetImage(image);
    }

    if (mask & wxLIST_MASK_FORMAT) {
        listItem.SetAlign(static_cast<wxListColumnFormat>(format));
    }

    if (mask & wxLIST_MASK_STATE) {
        listItem.SetState(state);
        listItem.SetStateMask(stateMask);
    }

    if (mask & wxLIST_MASK_DATA) {
        listItem.SetData(data);
    }

    listItem.SetMask(mask);

    return reinterpret_cast<wxListCtrl*>(self)->SetItem(listItem);
}

} // extern "C"
