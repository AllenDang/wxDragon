#ifndef WXD_WINDOW_BASE_H
#define WXD_WINDOW_BASE_H

#include "../wxd_types.h"

// --- Common Window Functions ---
WXD_EXPORTED void
wxd_Window_SetSizer(wxd_Window_t* window, wxd_Sizer_t* sizer, bool deleteOldSizer);
WXD_EXPORTED void
wxd_Window_SetSizerAndFit(wxd_Window_t* window, wxd_Sizer_t* sizer, bool deleteOldSizer);
WXD_EXPORTED wxd_Sizer_t*
wxd_Window_GetSizer(wxd_Window_t* window);
WXD_EXPORTED int
wxd_Window_GetId(wxd_Window_t* window);
WXD_EXPORTED void
wxd_Window_Fit(wxd_Window_t* window);
WXD_EXPORTED void
wxd_Window_Layout(wxd_Window_t* window);
WXD_EXPORTED wxd_Size
wxd_Window_GetBestSize(wxd_Window_t* window);
WXD_EXPORTED void
wxd_Window_Destroy(wxd_Window_t* window); // Generic destroy
WXD_EXPORTED void
wxd_Window_SetBackgroundColor(wxd_Window_t* window, wxd_Colour_t color);
WXD_EXPORTED void
wxd_Window_SetMinSize(wxd_Window_t* window, wxd_Size size);
WXD_EXPORTED void
wxd_Window_Refresh(wxd_Window_t* window, int eraseBackground, const wxd_Rect* rect);
WXD_EXPORTED void
wxd_Window_Update(wxd_Window_t* window);
WXD_EXPORTED void
wxd_Window_SetToolTip(wxd_Window_t* window, const char* tipString);

// Size and position related functions
WXD_EXPORTED wxd_Size
wxd_Window_GetSize(wxd_Window_t* window);
WXD_EXPORTED void
wxd_Window_SetSize(wxd_Window_t* window, wxd_Size size);
WXD_EXPORTED void
wxd_Window_SetSizeWithPos(wxd_Window_t* window, int x, int y, int width, int height, int sizeFlags);
WXD_EXPORTED wxd_Size
wxd_Window_GetClientSize(wxd_Window_t* window);
WXD_EXPORTED void
wxd_Window_SetClientSize(wxd_Window_t* window, wxd_Size size);
WXD_EXPORTED wxd_Size
wxd_Window_GetMinSize(wxd_Window_t* window);
WXD_EXPORTED void
wxd_Window_Move(wxd_Window_t* window, int x, int y);
WXD_EXPORTED void
wxd_Window_Center(wxd_Window_t* window);
WXD_EXPORTED wxd_Point
wxd_Window_ClientToScreen(wxd_Window_t* window, wxd_Point pt);
WXD_EXPORTED wxd_Point
wxd_Window_ScreenToClient(wxd_Window_t* window, wxd_Point pt);

// DPI scaling: convert between device-independent pixels (what a size is written as at
// 100% scaling) and the physical pixels wx works in, using the DPI of the display the
// window is actually on. A null window leaves the value unchanged.
WXD_EXPORTED int
wxd_Window_FromDIPInt(wxd_Window_t* window, int value);
WXD_EXPORTED wxd_Size
wxd_Window_FromDIPSize(wxd_Window_t* window, wxd_Size size);
WXD_EXPORTED wxd_Point
wxd_Window_FromDIPPoint(wxd_Window_t* window, wxd_Point pt);
WXD_EXPORTED int
wxd_Window_ToDIPInt(wxd_Window_t* window, int value);
WXD_EXPORTED wxd_Size
wxd_Window_ToDIPSize(wxd_Window_t* window, wxd_Size size);
WXD_EXPORTED wxd_Point
wxd_Window_ToDIPPoint(wxd_Window_t* window, wxd_Point pt);

// Declarations for functions that were previously in wxdragon.h directly
WXD_EXPORTED void
wxd_Window_Show(wxd_Window_t* self, bool show);
WXD_EXPORTED bool
wxd_Window_Close(wxd_Window_t* self, bool force);
WXD_EXPORTED void
wxd_Window_SetId(wxd_Window_t* self, int id);
WXD_EXPORTED void
wxd_Window_SetLabel(wxd_Window_t* self, const char* label);

/**
 * @brief Get the label of the window.
 * The returned value is the length of the label (excluding null terminator).
 * If outLabel is not null and maxLen > 0, the label is copied into outLabel
 * up to maxLen - 1 characters, and null-terminated.
 */
WXD_EXPORTED int
wxd_Window_GetLabel(const wxd_Window_t* self, char* outLabel, size_t maxLen);

WXD_EXPORTED bool
wxd_Window_IsEnabled(wxd_Window_t* self);
WXD_EXPORTED void
wxd_Window_Enable(wxd_Window_t* self, bool enable);

WXD_EXPORTED wxd_Window_t*
wxd_Window_GetParent(wxd_Window_t* self);

// Returns true once the window's destruction has started (wxWindow::IsBeingDeleted).
WXD_EXPORTED bool
wxd_Window_IsBeingDeleted(wxd_Window_t* self);

WXD_EXPORTED void
wxd_Window_SetFont(wxd_Window_t* self, const wxd_Font_t* font);
WXD_EXPORTED wxd_Font_t*
wxd_Window_GetFont(wxd_Window_t* self);
WXD_EXPORTED wxd_Point
wxd_Window_GetPosition(wxd_Window_t* self);

// Background style functions
WXD_EXPORTED void
wxd_Window_SetBackgroundStyle(wxd_Window_t* window, int style);
WXD_EXPORTED int
wxd_Window_GetBackgroundStyle(wxd_Window_t* window);

// Extra window style functions
WXD_EXPORTED void
wxd_Window_SetExtraStyle(wxd_Window_t* window, int64_t exStyle);
WXD_EXPORTED int64_t
wxd_Window_GetExtraStyle(wxd_Window_t* window);

// Color management functions
WXD_EXPORTED void
wxd_Window_SetForegroundColor(wxd_Window_t* window, wxd_Colour_t color);
WXD_EXPORTED wxd_Colour_t
wxd_Window_GetForegroundColor(wxd_Window_t* window);
WXD_EXPORTED wxd_Colour_t
wxd_Window_GetBackgroundColor(wxd_Window_t* window);

// Focus management functions
WXD_EXPORTED void
wxd_Window_SetFocus(wxd_Window_t* window);
WXD_EXPORTED bool
wxd_Window_HasFocus(wxd_Window_t* window);
WXD_EXPORTED bool
wxd_Window_ContainsFocus(wxd_Window_t* window);
WXD_EXPORTED bool
wxd_Window_CanAcceptFocus(wxd_Window_t* window);
WXD_EXPORTED bool
wxd_Window_AcceptsFocusFromKeyboard(wxd_Window_t* window);
WXD_EXPORTED void
wxd_Window_EnableFocusFromKeyboard(wxd_Window_t* window);
WXD_EXPORTED void
wxd_Window_DisableFocusFromKeyboard(wxd_Window_t* window);
WXD_EXPORTED void
wxd_Window_SetCanFocus(wxd_Window_t* window, bool canFocus);

// Visibility functions
WXD_EXPORTED bool
wxd_Window_IsShown(wxd_Window_t* window);

// Size constraint functions
WXD_EXPORTED void
wxd_Window_SetMaxSize(wxd_Window_t* window, wxd_Size size);
WXD_EXPORTED wxd_Size
wxd_Window_GetMaxSize(wxd_Window_t* window);

// Window properties functions
WXD_EXPORTED void
wxd_Window_SetName(wxd_Window_t* window, const char* name);

/**
 * @brief Get the name of the window.
 * The returned value is the length of the name (excluding null terminator), or -1 on error.
 * If outName is not null and maxLen > 0, the name is copied into outName
 * up to maxLen - 1 characters, and null-terminated.
 */
WXD_EXPORTED int
wxd_Window_GetName(const wxd_Window_t* window, char* outName, size_t maxLen);

// Window finding functions
WXD_EXPORTED wxd_Window_t*
wxd_Window_FindWindowByName(wxd_Window_t* window, const char* name);
WXD_EXPORTED wxd_Window_t*
wxd_Window_FindWindowById(wxd_Window_t* window, int id);

// --- Cursor Management Functions ---
WXD_EXPORTED void
wxd_Window_SetCursor(wxd_Window_t* window, wxd_Cursor_t* cursor);
WXD_EXPORTED wxd_Cursor_t*
wxd_Window_GetCursor(wxd_Window_t* window);

// --- Z-Order Management Functions ---
WXD_EXPORTED void
wxd_Window_Raise(wxd_Window_t* window);
WXD_EXPORTED void
wxd_Window_Lower(wxd_Window_t* window);

// --- Dialog Data ---
WXD_EXPORTED void
wxd_Window_InitDialog(wxd_Window_t* window);

// --- Mouse Capture Functions ---
WXD_EXPORTED void
wxd_Window_CaptureMouse(wxd_Window_t* window);
WXD_EXPORTED void
wxd_Window_ReleaseMouse(wxd_Window_t* window);
WXD_EXPORTED bool
wxd_Window_HasCapture(wxd_Window_t* window);
WXD_EXPORTED wxd_Window_t*
wxd_Window_GetCapture(); // Static function

// --- Painting The Window ---
WXD_EXPORTED void
wxd_Window_Freeze(wxd_Window_t* window);
WXD_EXPORTED void
wxd_Window_Thaw(wxd_Window_t* window);
WXD_EXPORTED bool
wxd_Window_IsFrozen(wxd_Window_t* window);

// --- Text Measurement Functions ---
WXD_EXPORTED wxd_Size
wxd_Window_GetTextExtent(wxd_Window_t* window, const char* text);
WXD_EXPORTED void
wxd_Window_GetFullTextExtent(wxd_Window_t* window, const char* text, wxd_Size* size, int* descent,
                             int* external_leading, wxd_Font_t* font);
WXD_EXPORTED int
wxd_Window_GetCharHeight(wxd_Window_t* window);
WXD_EXPORTED int
wxd_Window_GetCharWidth(wxd_Window_t* window);

// --- Window Style Functions ---
WXD_EXPORTED void
wxd_Window_SetWindowStyle(wxd_Window_t* window, int64_t style);
WXD_EXPORTED int64_t
wxd_Window_GetWindowStyle(wxd_Window_t* window);

// --- Scrolling Functions ---
WXD_EXPORTED void
wxd_Window_ShowPosition(wxd_Window_t* window, int64_t position);
WXD_EXPORTED void
wxd_Window_ScrollIntoView(wxd_Window_t* window, int64_t position, int keyCode);
WXD_EXPORTED bool
wxd_Window_IsPositionVisible(wxd_Window_t* window, int64_t position);
WXD_EXPORTED int64_t
wxd_Window_GetLastPosition(wxd_Window_t* window);

/**
 * @brief Get the wxWidgets class name of the window.
 * The returned value is the length of the class name (excluding null terminator), or -1 on error.
 * If outName is not null and maxLen > 0, the class name is copied into outName
 * up to maxLen - 1 characters, and null-terminated.
 */
WXD_EXPORTED int
wxd_Window_GetClassName(const wxd_Window_t* window, char* outName, size_t maxLen);

// --- Tab Order Functions ---
WXD_EXPORTED void
wxd_Window_MoveAfterInTabOrder(wxd_Window_t* window, wxd_Window_t* win);
WXD_EXPORTED void
wxd_Window_MoveBeforeInTabOrder(wxd_Window_t* window, wxd_Window_t* win);
WXD_EXPORTED wxd_Window_t*
wxd_Window_GetNextSibling(wxd_Window_t* window);
WXD_EXPORTED wxd_Window_t*
wxd_Window_GetPrevSibling(wxd_Window_t* window);
WXD_EXPORTED bool
wxd_Window_Navigate(wxd_Window_t* window, int flags);

// --- Platform-specific Functions ---
/// Gets the native handle of the window (platform-specific)
WXD_EXPORTED void*
wxd_Window_GetHandle(wxd_Window_t* window);

#ifdef __WXMSW__
/// Disables compositing for the window (Windows only).
/// This can be useful for avoiding flickering or other issues with some controls.
WXD_EXPORTED void
wxd_Window_MSWDisableComposited(wxd_Window_t* window);
#endif

#ifdef __WXOSX__
/// Compatibility alias for wxd_Window_SetAccessibleName (macOS only).
/// Passing NULL or an empty string restores the default accessible name.
WXD_EXPORTED void
wxd_Window_SetAccessibilityLabel(wxd_Window_t* window, const char* label);

/// Sets the VoiceOver accessibility help (supplementary description) for the window (macOS only).
WXD_EXPORTED void
wxd_Window_SetAccessibilityHelp(wxd_Window_t* window, const char* help);

/// Sets the VoiceOver accessibility value for the window (macOS only).
WXD_EXPORTED void
wxd_Window_SetAccessibilityValue(wxd_Window_t* window, const char* value);

/// Activates the application, bringing it in front of all other apps (macOS only).
/// Equivalent to [NSRunningApplication activateWithOptions:NSApplicationActivateIgnoringOtherApps].
WXD_EXPORTED void
wxd_App_ActivateMac(void);

/// Sets the top level window's title bar proxy icon to represent the given file
/// path (macOS only). Lets the user Cmd-click the title to reveal the file's
/// path in Finder, or drag the proxy icon to move/copy the file. Pass an empty
/// string to clear it. No-op if window is not a top level window.
WXD_EXPORTED void
wxd_Window_SetRepresentedFilename(wxd_Window_t* window, const char* path);
#endif

// --- Popup Menu Functions ---
/// Shows a popup menu at the specified position (or current mouse position if
/// NULL) Returns true if a menu item was selected, false otherwise
WXD_EXPORTED bool
wxd_Window_PopupMenu(wxd_Window_t* window, wxd_Menu_t* menu, const wxd_Point* pos);

// --- Command/Menu Event Dispatch Helpers ---
/// Synchronously dispatch a wxEVT_MENU command with the given ID to this window's event handler.
/// Returns true if the event was handled by any bound handler.
WXD_EXPORTED bool
wxd_Window_ProcessMenuCommand(wxd_Window_t* window, int id);

/// Asynchronously post a wxEVT_MENU command with the given ID to this window.
/// The event will be queued and delivered later by the main loop.
WXD_EXPORTED void
wxd_Window_PostMenuCommand(wxd_Window_t* window, int id);

#endif // WXD_WINDOW_BASE_H
