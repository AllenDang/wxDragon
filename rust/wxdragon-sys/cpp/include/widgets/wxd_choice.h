#ifndef WXD_CHOICE_H
#define WXD_CHOICE_H

#include "../wxd_types.h"

// --- Choice Functions ---
WXD_EXPORTED wxd_Choice_t*
wxd_Choice_Create(wxd_Window_t* parent, wxd_Id id, wxd_Point pos, wxd_Size size, wxd_Style_t style);
WXD_EXPORTED void
wxd_Choice_Append(wxd_Choice_t* self, const char* item);
WXD_EXPORTED void
wxd_Choice_Insert(wxd_Choice_t* self, const char* item, unsigned int pos);
WXD_EXPORTED void
wxd_Choice_Clear(wxd_Choice_t* choice);
WXD_EXPORTED int
wxd_Choice_GetSelection(wxd_Choice_t* choice);

WXD_EXPORTED int
wxd_Choice_GetStringSelection(wxd_Choice_t* choice, char* buffer, size_t buffer_len);

WXD_EXPORTED void
wxd_Choice_SetSelection(wxd_Choice_t* choice, int index);

WXD_EXPORTED int
wxd_Choice_GetString(wxd_Choice_t* choice, int index, char* buffer, size_t buffer_len);

WXD_EXPORTED unsigned int
wxd_Choice_GetCount(wxd_Choice_t* choice);
WXD_EXPORTED void
wxd_Choice_Delete(wxd_Choice_t* choice, int index);
// Returns the index of the first item with this text, or -1.
WXD_EXPORTED int
wxd_Choice_FindString(wxd_Choice_t* choice, const char* text, bool case_sensitive);
WXD_EXPORTED void
wxd_Choice_SetString(wxd_Choice_t* choice, int index, const char* text);
// Returns false if no item has this text.
WXD_EXPORTED bool
wxd_Choice_SetStringSelection(wxd_Choice_t* choice, const char* text);

#endif // WXD_CHOICE_H