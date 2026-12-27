#include <wx/wxprec.h>
#include <wx/wx.h>
#include "wx/listbox.h"
#include "wx/window.h"
#include "wx/string.h"
#include "wx/arrstr.h"
#include "wx/defs.h" // For wxNOT_FOUND
#include "../include/wxdragon.h"
#include "wxd_utils.h"

extern "C" {

WXD_EXPORTED wxd_ListBox_t*
wxd_ListBox_Create(wxd_Window_t* parent, wxd_Id id, wxd_Point pos, wxd_Size size, wxd_Style_t style)
{
    wxWindow* parentWin = (wxWindow*)parent;
    if (!parentWin)
        return nullptr;

    wxListBox* listbox = new wxListBox(parentWin, id, wxd_cpp_utils::to_wx(pos),
                                       wxd_cpp_utils::to_wx(size), 0, nullptr, style);
    return (wxd_ListBox_t*)listbox;
}

WXD_EXPORTED void
wxd_ListBox_Append(wxd_ListBox_t* listbox, const char* item)
{
    wxListBox* lb = (wxListBox*)listbox;
    if (lb && item) {
        lb->Append(wxString::FromUTF8(item));
    }
}

WXD_EXPORTED void
wxd_ListBox_Insert(wxd_ListBox_t* listbox, const char* item, unsigned int pos)
{
    wxListBox* lb = (wxListBox*)listbox;
    if (lb && item) {
        lb->Insert(wxString::FromUTF8(item), pos);
    }
}

WXD_EXPORTED void
wxd_ListBox_AppendItems(wxd_ListBox_t* listbox, const wxd_ArrayString_t* items)
{
    wxListBox* lb = (wxListBox*)listbox;
    const wxArrayString* arr = reinterpret_cast<const wxArrayString*>(items);
    if (lb && arr) {
        lb->Append(*arr);
    }
}

WXD_EXPORTED void
wxd_ListBox_InsertItems(wxd_ListBox_t* listbox, const wxd_ArrayString_t* items, unsigned int pos)
{
    wxListBox* lb = (wxListBox*)listbox;
    const wxArrayString* arr = reinterpret_cast<const wxArrayString*>(items);
    if (lb && arr && pos <= lb->GetCount()) {
        lb->Insert(*arr, pos);
    }
}

WXD_EXPORTED void
wxd_ListBox_SetItems(wxd_ListBox_t* listbox, const wxd_ArrayString_t* items)
{
    wxListBox* lb = (wxListBox*)listbox;
    const wxArrayString* arr = reinterpret_cast<const wxArrayString*>(items);
    if (lb && arr) {
        lb->Set(*arr);
    }
}

WXD_EXPORTED void
wxd_ListBox_Clear(wxd_ListBox_t* listbox)
{
    wxListBox* lb = (wxListBox*)listbox;
    if (lb) {
        lb->Clear();
    }
}

// GetSelection asserts on a multiple-selection listbox on Windows and GTK, so take the
// first of its selections there.
static int
first_selection(const wxListBox* lb)
{
    if (!lb->HasMultipleSelection())
        return lb->GetSelection();
    wxArrayInt selections;
    lb->GetSelections(selections);
    return selections.IsEmpty() ? wxNOT_FOUND : selections[0];
}

WXD_EXPORTED int
wxd_ListBox_GetSelection(wxd_ListBox_t* listbox)
{
    wxListBox* lb = (wxListBox*)listbox;
    if (!lb)
        return wxNOT_FOUND;
    return first_selection(lb);
}

WXD_EXPORTED int
wxd_ListBox_GetStringSelection(wxd_ListBox_t* listbox, char* buffer, size_t buffer_len)
{
    if (!listbox)
        return -1;
    wxListBox* lb = (wxListBox*)listbox;
    int selection = first_selection(lb);
    if (selection == wxNOT_FOUND)
        return -1;
    return (int)wxd_cpp_utils::copy_wxstring_to_buffer(lb->GetString(selection), buffer, buffer_len);
}

WXD_EXPORTED int
wxd_ListBox_GetSelections(wxd_ListBox_t* listbox, int* buffer, int buffer_len)
{
    wxListBox* lb = (wxListBox*)listbox;
    if (!lb)
        return 0;
    wxArrayInt selections;
    lb->GetSelections(selections);
    int count = static_cast<int>(selections.GetCount());
    if (buffer && buffer_len > 0) {
        int copy_count = (count < buffer_len) ? count : buffer_len;
        for (int i = 0; i < copy_count; i++) {
            buffer[i] = selections[i];
        }
    }
    return count;
}

WXD_EXPORTED bool
wxd_ListBox_IsSelected(wxd_ListBox_t* listbox, int index)
{
    wxListBox* lb = (wxListBox*)listbox;
    if (!lb)
        return false;
    return lb->IsSelected(index);
}

WXD_EXPORTED void
wxd_ListBox_DeselectAll(wxd_ListBox_t* listbox)
{
    wxListBox* lb = (wxListBox*)listbox;
    if (lb) {
        lb->DeselectAll();
    }
}

WXD_EXPORTED void
wxd_ListBox_SetSelection(wxd_ListBox_t* listbox, int index, bool select)
{
    wxListBox* lb = (wxListBox*)listbox;
    if (lb) {
        lb->SetSelection(index, select);
    }
}

WXD_EXPORTED void
wxd_ListBox_SetStringSelection(wxd_ListBox_t* listbox, const char* item, bool select)
{
    wxListBox* lb = (wxListBox*)listbox;
    if (lb && item) {
        lb->SetStringSelection(wxString::FromUTF8(item), select);
    }
}

WXD_EXPORTED int
wxd_ListBox_GetString(wxd_ListBox_t* listbox, int index, char* buffer, size_t buffer_len)
{
    if (!listbox)
        return -1;
    wxListBox* lb = (wxListBox*)listbox;
    if (index < 0 || (unsigned int)index >= lb->GetCount())
        return -1;

    wxString item = lb->GetString((unsigned int)index);
    return (int)wxd_cpp_utils::copy_wxstring_to_buffer(item, buffer, buffer_len);
}

WXD_EXPORTED unsigned int
wxd_ListBox_GetCount(wxd_ListBox_t* listbox)
{
    wxListBox* lb = (wxListBox*)listbox;
    if (!lb)
        return 0;
    return lb->GetCount();
}

WXD_EXPORTED void
wxd_ListBox_Delete(wxd_ListBox_t* listbox, int index)
{
    wxListBox* lb = (wxListBox*)listbox;
    if (lb)
    {
        lb->Delete(index);
    }
}

WXD_EXPORTED void
wxd_ListBox_SetString(wxd_ListBox_t* listbox, unsigned int n, const char* text)
{
    wxListBox* lb = (wxListBox*)listbox;
    if (lb && text)
    {
        if (n < lb->GetCount())
        {
            lb->SetString(n, wxString::FromUTF8(text));
        }
    }
}

WXD_EXPORTED void
wxd_ListBox_EnsureVisible(wxd_ListBox_t* listbox, int index)
{
    wxListBox* lb = (wxListBox*)listbox;
    if (lb)
    {
        lb->EnsureVisible(index);
    }
}

WXD_EXPORTED bool
wxd_ListBox_PopupMenu(wxd_ListBox_t* listbox, wxd_Menu_t* menu, wxd_Point pos)
{
    wxListBox* lb = (wxListBox*)listbox;
    if (!lb || !menu)
        return 0;
    wxMenu* wx_menu = reinterpret_cast<wxMenu*>(menu);
    return lb->PopupMenu(wx_menu, wxd_cpp_utils::to_wx(pos));
}

} // extern "C"