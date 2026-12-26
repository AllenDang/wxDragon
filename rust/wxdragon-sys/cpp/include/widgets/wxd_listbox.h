#ifndef WXD_LISTBOX_H
#define WXD_LISTBOX_H

#include "../wxd_types.h"

// --- ListBox Functions ---
WXD_EXPORTED wxd_ListBox_t*
wxd_ListBox_Create(wxd_Window_t* parent, wxd_Id id, wxd_Point pos, wxd_Size size,
                   wxd_Style_t style);
WXD_EXPORTED void
wxd_ListBox_Append(wxd_ListBox_t* self, const char* item);
WXD_EXPORTED void
wxd_ListBox_Insert(wxd_ListBox_t* self, const char* item, unsigned int pos);
WXD_EXPORTED void
wxd_ListBox_AppendItems(wxd_ListBox_t* self, const wxd_ArrayString_t* items);
WXD_EXPORTED void
wxd_ListBox_InsertItems(wxd_ListBox_t* self, const wxd_ArrayString_t* items, unsigned int pos);
WXD_EXPORTED void
wxd_ListBox_SetItems(wxd_ListBox_t* self, const wxd_ArrayString_t* items);
WXD_EXPORTED void
wxd_ListBox_Clear(wxd_ListBox_t* listbox);
WXD_EXPORTED int
wxd_ListBox_GetSelection(wxd_ListBox_t* listbox);

WXD_EXPORTED int
wxd_ListBox_GetStringSelection(wxd_ListBox_t* listbox, char* buffer, size_t buffer_len);

// Returns the number of selected items, writing up to buffer_len of their indices to buffer.
WXD_EXPORTED int
wxd_ListBox_GetSelections(wxd_ListBox_t* listbox, int* buffer, int buffer_len);
WXD_EXPORTED bool
wxd_ListBox_IsSelected(wxd_ListBox_t* listbox, int index);
WXD_EXPORTED void
wxd_ListBox_DeselectAll(wxd_ListBox_t* listbox);

WXD_EXPORTED void
wxd_ListBox_SetSelection(wxd_ListBox_t* listbox, int index, bool select);
WXD_EXPORTED void
wxd_ListBox_SetStringSelection(wxd_ListBox_t* listbox, const char* item, bool select);

WXD_EXPORTED int
wxd_ListBox_GetString(wxd_ListBox_t* listbox, int index, char* buffer, size_t buffer_len);

WXD_EXPORTED unsigned int
wxd_ListBox_GetCount(wxd_ListBox_t* listbox);
WXD_EXPORTED void
wxd_ListBox_Delete(wxd_ListBox_t* listbox, int index);
WXD_EXPORTED void
wxd_ListBox_SetString(wxd_ListBox_t* listbox, unsigned int n, const char* text);
WXD_EXPORTED void
wxd_ListBox_EnsureVisible(wxd_ListBox_t* listbox, int index);
WXD_EXPORTED bool
wxd_ListBox_PopupMenu(wxd_ListBox_t* listbox, wxd_Menu_t* menu, wxd_Point pos);

#endif // WXD_LISTBOX_H