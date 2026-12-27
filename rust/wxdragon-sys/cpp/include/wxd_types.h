#ifndef WXD_TYPES_H
#define WXD_TYPES_H

// Define WXDRAGON_API for export/import
#define WXDRAGON_API

// Define export macro
#ifndef WXD_EXPORTED
#define WXD_EXPORTED WXDRAGON_API
#endif

// Use standard C types
#include <stdbool.h>
#include <stdint.h> // For integer types if needed
#include <stddef.h> // For size_t

// --- Basic Types ---
typedef int wxd_Id;

typedef struct {
    int x, y;
} wxd_Point;

typedef struct {
    int width, height;
} wxd_Size;

// GridBagSizer position and span types
typedef struct {
    int row, col;
} wxd_GBPosition;

typedef struct {
    int rowspan, colspan;
} wxd_GBSpan;

typedef struct wxd_Rect {
    int x;
    int y;
    int width;
    int height;
} wxd_Rect;

typedef struct {
    unsigned char r;
    unsigned char g;
    unsigned char b;
    unsigned char a;
} wxd_Colour_t;

// DateTime opaque type (pointer to wxDateTime instance)
typedef struct wxd_DateTime_t wxd_DateTime_t;

/// @brief Event types represented by stable integer values in C.
typedef enum {
    WXD_EVENT_TYPE_INVALID = -1,
    WXD_EVENT_TYPE_NULL = 0,
    WXD_EVENT_TYPE_COMMAND_BUTTON_CLICKED = 1,
    WXD_EVENT_TYPE_CLOSE_WINDOW = 2,
    WXD_EVENT_TYPE_CHECKBOX = 3,
    WXD_EVENT_TYPE_TEXT = 4,
    WXD_EVENT_TYPE_TEXT_ENTER = 5,
    WXD_EVENT_TYPE_SIZE = 6,
    WXD_EVENT_TYPE_MENU = 7,
    WXD_EVENT_TYPE_LEFT_DOWN = 8,
    WXD_EVENT_TYPE_LEFT_UP = 9,
    WXD_EVENT_TYPE_RIGHT_DOWN = 131,
    WXD_EVENT_TYPE_RIGHT_UP = 132,
    WXD_EVENT_TYPE_MIDDLE_DOWN = 133,
    WXD_EVENT_TYPE_MIDDLE_UP = 134,
    WXD_EVENT_TYPE_MOTION = 10,
    WXD_EVENT_TYPE_MOUSEWHEEL = 11,
    WXD_EVENT_TYPE_KEY_DOWN = 12,
    WXD_EVENT_TYPE_KEY_UP = 13,
    WXD_EVENT_TYPE_CHAR = 14,
    WXD_EVENT_TYPE_COMMAND_RADIOBUTTON_SELECTED = 15,
    WXD_EVENT_TYPE_COMMAND_RADIOBOX_SELECTED = 16,
    WXD_EVENT_TYPE_COMMAND_LISTBOX_SELECTED = 17,
    WXD_EVENT_TYPE_COMMAND_CHOICE_SELECTED = 18,
    WXD_EVENT_TYPE_COMMAND_COMBOBOX_SELECTED = 19,
    WXD_EVENT_TYPE_COMMAND_CHECKLISTBOX_SELECTED = 20,
    WXD_EVENT_TYPE_COMMAND_TOGGLEBUTTON_CLICKED = 21,
    WXD_EVENT_TYPE_TREE_BEGIN_LABEL_EDIT = 22,
    WXD_EVENT_TYPE_TREE_END_LABEL_EDIT = 23,
    WXD_EVENT_TYPE_TREE_SEL_CHANGED = 24,
    WXD_EVENT_TYPE_TREE_ITEM_ACTIVATED = 25,
    WXD_EVENT_TYPE_SLIDER = 26,
    WXD_EVENT_TYPE_SPINCTRL = 27,
    WXD_EVENT_TYPE_SPIN_UP = 28,
    WXD_EVENT_TYPE_SPIN_DOWN = 29,
    WXD_EVENT_TYPE_SPIN = 30,
    WXD_EVENT_TYPE_NOTEBOOK_PAGE_CHANGED = 31,
    WXD_EVENT_TYPE_SPLITTER_SASH_POS_CHANGED = 32,
    WXD_EVENT_TYPE_SPLITTER_SASH_POS_CHANGING = 33,
    WXD_EVENT_TYPE_SPLITTER_DOUBLECLICKED = 34,
    WXD_EVENT_TYPE_SPLITTER_UNSPLIT = 35,
    WXD_EVENT_TYPE_LIST_ITEM_SELECTED = 36,
    WXD_EVENT_TYPE_LIST_ITEM_ACTIVATED = 37,
    WXD_EVENT_TYPE_LIST_COL_CLICK = 38,
    WXD_EVENT_TYPE_LIST_BEGIN_LABEL_EDIT = 39,
    WXD_EVENT_TYPE_LIST_END_LABEL_EDIT = 40,
    WXD_EVENT_TYPE_COLOURPICKER_CHANGED = 41,
    WXD_EVENT_TYPE_DATE_CHANGED = 42,
    WXD_EVENT_TYPE_TREEBOOK_PAGE_CHANGED = 43,
    WXD_EVENT_TYPE_TREEBOOK_PAGE_CHANGING = 44,
    WXD_EVENT_TYPE_TREEBOOK_NODE_EXPANDED = 45,
    WXD_EVENT_TYPE_TREEBOOK_NODE_COLLAPSED = 46,
    WXD_EVENT_TYPE_COMMAND_SEARCHCTRL_SEARCH_BTN = 47,
    WXD_EVENT_TYPE_COMMAND_SEARCHCTRL_CANCEL_BTN = 48,
    WXD_EVENT_TYPE_COMMAND_HYPERLINK = 49,
    WXD_EVENT_TYPE_SPINCTRLDOUBLE = 50,
    WXD_EVENT_TYPE_CALENDAR_SEL_CHANGED = 51,
    WXD_EVENT_TYPE_CALENDAR_DOUBLECLICKED = 120,
    WXD_EVENT_TYPE_CALENDAR_MONTH_CHANGED = 121,
    WXD_EVENT_TYPE_CALENDAR_YEAR_CHANGED = 122,
    WXD_EVENT_TYPE_CALENDAR_WEEKDAY_CLICKED = 123,
    WXD_EVENT_TYPE_SCROLL_TOP = 52,
    WXD_EVENT_TYPE_SCROLL_BOTTOM = 53,
    WXD_EVENT_TYPE_SCROLL_LINEUP = 54,
    WXD_EVENT_TYPE_SCROLL_LINEDOWN = 55,
    WXD_EVENT_TYPE_SCROLL_PAGEUP = 56,
    WXD_EVENT_TYPE_SCROLL_PAGEDOWN = 57,
    WXD_EVENT_TYPE_SCROLL_THUMBTRACK = 58,
    WXD_EVENT_TYPE_SCROLL_THUMBRELEASE = 59,
    WXD_EVENT_TYPE_SCROLL_CHANGED = 60,
    WXD_EVENT_TYPE_FILEPICKER_CHANGED = 61,
    WXD_EVENT_TYPE_DIRPICKER_CHANGED = 62,
    WXD_EVENT_TYPE_FONTPICKER_CHANGED = 63,
    WXD_EVENT_TYPE_NOTIFICATION_MESSAGE_CLICK = 64,
    WXD_EVENT_TYPE_NOTIFICATION_MESSAGE_DISMISSED = 65,
    WXD_EVENT_TYPE_NOTIFICATION_MESSAGE_ACTION = 66,
    WXD_EVENT_TYPE_IDLE = 67,
    // Drag and drop events
    WXD_EVENT_TYPE_BEGIN_DRAG = 68,
    WXD_EVENT_TYPE_DROP_FILES = 69,
    WXD_EVENT_TYPE_DROP_TEXT = 70,
    WXD_EVENT_TYPE_END_DRAG = 71,
    WXD_EVENT_TYPE_PAINT = 72,
    WXD_EVENT_TYPE_TIME_CHANGED = 73,
    WXD_EVENT_TYPE_DESTROY = 74,
    // ADDED: Additional ListCtrl event types
    WXD_EVENT_TYPE_LIST_BEGIN_DRAG = 75,
    WXD_EVENT_TYPE_LIST_BEGIN_RDRAG = 76,
    WXD_EVENT_TYPE_LIST_DELETE_ITEM = 77,
    WXD_EVENT_TYPE_LIST_DELETE_ALL_ITEMS = 78,
    WXD_EVENT_TYPE_LIST_ITEM_DESELECTED = 79,
    WXD_EVENT_TYPE_LIST_ITEM_FOCUSED = 80,
    WXD_EVENT_TYPE_LIST_ITEM_MIDDLE_CLICK = 81,
    WXD_EVENT_TYPE_LIST_ITEM_RIGHT_CLICK = 82,
    WXD_EVENT_TYPE_LIST_KEY_DOWN = 83,
    WXD_EVENT_TYPE_LIST_INSERT_ITEM = 84,
    WXD_EVENT_TYPE_LIST_COL_RIGHT_CLICK = 85,
    WXD_EVENT_TYPE_LIST_COL_BEGIN_DRAG = 86,

// Media events - only available when media-ctrl feature is enabled
#if wxdUSE_MEDIACTRL
    WXD_EVENT_TYPE_MEDIA_LOADED = 87,
    WXD_EVENT_TYPE_MEDIA_STOP = 88,
    WXD_EVENT_TYPE_MEDIA_FINISHED = 89,
    WXD_EVENT_TYPE_MEDIA_STATECHANGED = 90,
    WXD_EVENT_TYPE_MEDIA_PLAY = 91,
    WXD_EVENT_TYPE_MEDIA_PAUSE = 92,
#endif

    // DataView Events
    WXD_EVENT_TYPE_DATAVIEW_SELECTION_CHANGED = 93,
    WXD_EVENT_TYPE_DATAVIEW_ITEM_ACTIVATED = 94,
    WXD_EVENT_TYPE_DATAVIEW_ITEM_EDITING_STARTED = 95,
    WXD_EVENT_TYPE_DATAVIEW_ITEM_EDITING_DONE = 96,
    WXD_EVENT_TYPE_DATAVIEW_ITEM_COLLAPSING = 97,
    WXD_EVENT_TYPE_DATAVIEW_ITEM_COLLAPSED = 98,
    WXD_EVENT_TYPE_DATAVIEW_ITEM_EXPANDING = 99,
    WXD_EVENT_TYPE_DATAVIEW_ITEM_EXPANDED = 100,
    WXD_EVENT_TYPE_DATAVIEW_COLUMN_HEADER_CLICK = 101,
    WXD_EVENT_TYPE_DATAVIEW_COLUMN_HEADER_RIGHT_CLICK = 102,
    WXD_EVENT_TYPE_DATAVIEW_COLUMN_SORTED = 103,
    WXD_EVENT_TYPE_DATAVIEW_COLUMN_REORDERED = 104,
    WXD_EVENT_TYPE_DATAVIEW_ITEM_CONTEXT_MENU = 220, // wxEVT_DATAVIEW_ITEM_CONTEXT_MENU
    WXD_EVENT_TYPE_DATAVIEW_ITEM_BEGIN_DRAG = 221,
    WXD_EVENT_TYPE_DATAVIEW_ITEM_DROP_POSSIBLE = 222,
    WXD_EVENT_TYPE_DATAVIEW_ITEM_DROP = 223,

    // New TreeCtrl Event Types
    WXD_EVENT_TYPE_TREE_SEL_CHANGING = 105,             // wxEVT_TREE_SEL_CHANGING
    WXD_EVENT_TYPE_TREE_ITEM_COLLAPSING = 106,          // wxEVT_TREE_ITEM_COLLAPSING
    WXD_EVENT_TYPE_TREE_ITEM_COLLAPSED = 107,           // wxEVT_TREE_ITEM_COLLAPSED
    WXD_EVENT_TYPE_TREE_ITEM_EXPANDING = 108,           // wxEVT_TREE_ITEM_EXPANDING
    WXD_EVENT_TYPE_TREE_ITEM_EXPANDED = 109,            // wxEVT_TREE_ITEM_EXPANDED
    WXD_EVENT_TYPE_TREE_ITEM_RIGHT_CLICK = 110,         // wxEVT_TREE_ITEM_RIGHT_CLICK
    WXD_EVENT_TYPE_TREE_ITEM_MIDDLE_CLICK = 111,        // wxEVT_TREE_ITEM_MIDDLE_CLICK
    WXD_EVENT_TYPE_TREE_KEY_DOWN = 112,                 // wxEVT_TREE_KEY_DOWN
    WXD_EVENT_TYPE_TREE_DELETE_ITEM = 113,              // wxEVT_TREE_DELETE_ITEM
    WXD_EVENT_TYPE_TREE_ITEM_MENU = 114,                // wxEVT_TREE_ITEM_MENU
    WXD_EVENT_TYPE_TREE_BEGIN_DRAG = 115,               // wxEVT_TREE_BEGIN_DRAG
    WXD_EVENT_TYPE_TREE_BEGIN_RDRAG = 116,              // wxEVT_TREE_BEGIN_RDRAG
    WXD_EVENT_TYPE_TREE_END_DRAG = 117,                 // wxEVT_TREE_END_DRAG
    WXD_EVENT_TYPE_TREE_STATE_IMAGE_CLICK = 118,        // wxEVT_TREE_STATE_IMAGE_CLICK
    WXD_EVENT_TYPE_COMMAND_LISTBOX_DOUBLECLICKED = 119, // wxEVT_LISTBOX_DCLICK

    // ADDED: Additional event types missing from enum
    WXD_EVENT_TYPE_TOOL = 123,                 // ToolBar Tool clicked event (wxEVT_TOOL)
    WXD_EVENT_TYPE_TOOL_ENTER = 124,           // ToolBar Enter event
    WXD_EVENT_TYPE_TREE_ITEM_GETTOOLTIP = 125, // TreeCtrl tooltip event
    WXD_EVENT_TYPE_ANY = 126,                  // Generic event type

    // ADDED: Window event types
    WXD_EVENT_TYPE_MOVE = 127,       // Window move event
    WXD_EVENT_TYPE_ERASE = 128,      // Window erase background event
    WXD_EVENT_TYPE_SET_FOCUS = 129,  // Window set focus event
    WXD_EVENT_TYPE_KILL_FOCUS = 130, // Window kill focus event
    WXD_EVENT_TYPE_ACTIVATE = 388,   // Window activate/deactivate event

// AUI Manager event types
#if wxdUSE_AUI
    WXD_EVENT_TYPE_AUI_PANE_BUTTON = 135,    // wxEVT_AUI_PANE_BUTTON
    WXD_EVENT_TYPE_AUI_PANE_CLOSE = 136,     // wxEVT_AUI_PANE_CLOSE
    WXD_EVENT_TYPE_AUI_PANE_MAXIMIZE = 137,  // wxEVT_AUI_PANE_MAXIMIZE
    WXD_EVENT_TYPE_AUI_PANE_RESTORE = 138,   // wxEVT_AUI_PANE_RESTORE
    WXD_EVENT_TYPE_AUI_PANE_ACTIVATED = 139, // wxEVT_AUI_PANE_ACTIVATED
    WXD_EVENT_TYPE_AUI_RENDER = 140,         // wxEVT_AUI_RENDER
#endif

    // ADDED: RearrangeList event
    WXD_EVENT_TYPE_COMMAND_REARRANGE_LIST =
        141, // Event for RearrangeList when items are rearranged

    // ADDED: CollapsiblePane event
    WXD_EVENT_TYPE_COLLAPSIBLEPANE_CHANGED =
        142, // Event for CollapsiblePane when expanded/collapsed

    // ADDED: TreeListCtrl event types
    WXD_EVENT_TYPE_TREELIST_SELECTION_CHANGED = 143, // Event for TreeListCtrl selection changed
    WXD_EVENT_TYPE_TREELIST_ITEM_CHECKED = 144, // Event for TreeListCtrl item checked/unchecked
    WXD_EVENT_TYPE_TREELIST_ITEM_ACTIVATED =
        145, // Event for TreeListCtrl item activated (double-click)
    WXD_EVENT_TYPE_TREELIST_COLUMN_SORTED = 146,  // Event for TreeListCtrl column header clicked
    WXD_EVENT_TYPE_TREELIST_ITEM_EXPANDING = 147, // Event for TreeListCtrl item expanding
    WXD_EVENT_TYPE_TREELIST_ITEM_EXPANDED = 148,  // Event for TreeListCtrl item expanded

    WXD_EVENT_TYPE_TIMER = 200, // Added wxTimer event

    // Mouse enter/leave events
    WXD_EVENT_TYPE_ENTER_WINDOW = 201, // wxEVT_ENTER_WINDOW
    WXD_EVENT_TYPE_LEAVE_WINDOW = 202, // wxEVT_LEAVE_WINDOW

// RichText events
#if wxdUSE_RICHTEXT
    WXD_EVENT_TYPE_RICHTEXT_LEFT_CLICK = 250,           // wxEVT_RICHTEXT_LEFT_CLICK
    WXD_EVENT_TYPE_RICHTEXT_RIGHT_CLICK = 251,          // wxEVT_RICHTEXT_RIGHT_CLICK
    WXD_EVENT_TYPE_RICHTEXT_MIDDLE_CLICK = 252,         // wxEVT_RICHTEXT_MIDDLE_CLICK
    WXD_EVENT_TYPE_RICHTEXT_LEFT_DCLICK = 253,          // wxEVT_RICHTEXT_LEFT_DCLICK
    WXD_EVENT_TYPE_RICHTEXT_RETURN = 254,               // wxEVT_RICHTEXT_RETURN
    WXD_EVENT_TYPE_RICHTEXT_CHARACTER = 255,            // wxEVT_RICHTEXT_CHARACTER
    WXD_EVENT_TYPE_RICHTEXT_DELETE = 256,               // wxEVT_RICHTEXT_DELETE
    WXD_EVENT_TYPE_RICHTEXT_CONTENT_INSERTED = 257,     // wxEVT_RICHTEXT_CONTENT_INSERTED
    WXD_EVENT_TYPE_RICHTEXT_CONTENT_DELETED = 258,      // wxEVT_RICHTEXT_CONTENT_DELETED
    WXD_EVENT_TYPE_RICHTEXT_STYLE_CHANGED = 259,        // wxEVT_RICHTEXT_STYLE_CHANGED
    WXD_EVENT_TYPE_RICHTEXT_SELECTION_CHANGED = 260,    // wxEVT_RICHTEXT_SELECTION_CHANGED
    WXD_EVENT_TYPE_RICHTEXT_STYLESHEET_CHANGING = 261,  // wxEVT_RICHTEXT_STYLESHEET_CHANGING
    WXD_EVENT_TYPE_RICHTEXT_STYLESHEET_CHANGED = 262,   // wxEVT_RICHTEXT_STYLESHEET_CHANGED
    WXD_EVENT_TYPE_RICHTEXT_STYLESHEET_REPLACING = 263, // wxEVT_RICHTEXT_STYLESHEET_REPLACING
    WXD_EVENT_TYPE_RICHTEXT_STYLESHEET_REPLACED = 264,  // wxEVT_RICHTEXT_STYLESHEET_REPLACED
#endif

// StyledTextCtrl events - only available when stc feature is enabled
#if wxdUSE_STC
    WXD_EVENT_TYPE_STC_CHANGE = 300,                // wxEVT_STC_CHANGE
    WXD_EVENT_TYPE_STC_STYLENEEDED = 301,           // wxEVT_STC_STYLENEEDED
    WXD_EVENT_TYPE_STC_CHARADDED = 302,             // wxEVT_STC_CHARADDED
    WXD_EVENT_TYPE_STC_SAVEPOINTREACHED = 303,      // wxEVT_STC_SAVEPOINTREACHED
    WXD_EVENT_TYPE_STC_SAVEPOINTLEFT = 304,         // wxEVT_STC_SAVEPOINTLEFT
    WXD_EVENT_TYPE_STC_ROMODIFYATTEMPT = 305,       // wxEVT_STC_ROMODIFYATTEMPT
    WXD_EVENT_TYPE_STC_DOUBLECLICK = 306,           // wxEVT_STC_DOUBLECLICK
    WXD_EVENT_TYPE_STC_UPDATEUI = 307,              // wxEVT_STC_UPDATEUI
    WXD_EVENT_TYPE_STC_MODIFIED = 308,              // wxEVT_STC_MODIFIED
    WXD_EVENT_TYPE_STC_MACRORECORD = 309,           // wxEVT_STC_MACRORECORD
    WXD_EVENT_TYPE_STC_MARGINCLICK = 310,           // wxEVT_STC_MARGINCLICK
    WXD_EVENT_TYPE_STC_NEEDSHOWN = 311,             // wxEVT_STC_NEEDSHOWN
    WXD_EVENT_TYPE_STC_PAINTED = 312,               // wxEVT_STC_PAINTED
    WXD_EVENT_TYPE_STC_USERLISTSELECTION = 313,     // wxEVT_STC_USERLISTSELECTION
    WXD_EVENT_TYPE_STC_DWELLSTART = 314,            // wxEVT_STC_DWELLSTART
    WXD_EVENT_TYPE_STC_DWELLEND = 315,              // wxEVT_STC_DWELLEND
    WXD_EVENT_TYPE_STC_START_DRAG = 316,            // wxEVT_STC_START_DRAG
    WXD_EVENT_TYPE_STC_DRAG_OVER = 317,             // wxEVT_STC_DRAG_OVER
    WXD_EVENT_TYPE_STC_DO_DROP = 318,               // wxEVT_STC_DO_DROP
    WXD_EVENT_TYPE_STC_ZOOM = 319,                  // wxEVT_STC_ZOOM
    WXD_EVENT_TYPE_STC_HOTSPOT_CLICK = 320,         // wxEVT_STC_HOTSPOT_CLICK
    WXD_EVENT_TYPE_STC_HOTSPOT_DCLICK = 321,        // wxEVT_STC_HOTSPOT_DCLICK
    WXD_EVENT_TYPE_STC_CALLTIP_CLICK = 322,         // wxEVT_STC_CALLTIP_CLICK
    WXD_EVENT_TYPE_STC_AUTOCOMP_SELECTION = 323,    // wxEVT_STC_AUTOCOMP_SELECTION
    WXD_EVENT_TYPE_STC_INDICATOR_CLICK = 324,       // wxEVT_STC_INDICATOR_CLICK
    WXD_EVENT_TYPE_STC_INDICATOR_RELEASE = 325,     // wxEVT_STC_INDICATOR_RELEASE
    WXD_EVENT_TYPE_STC_AUTOCOMP_CANCELLED = 326,    // wxEVT_STC_AUTOCOMP_CANCELLED
    WXD_EVENT_TYPE_STC_AUTOCOMP_CHAR_DELETED = 327, // wxEVT_STC_AUTOCOMP_CHAR_DELETED
#endif

    // TaskBarIcon event types
    WXD_EVENT_TYPE_TASKBAR_MOVE = 330,            // wxEVT_TASKBAR_MOVE
    WXD_EVENT_TYPE_TASKBAR_LEFT_DOWN = 331,       // wxEVT_TASKBAR_LEFT_DOWN
    WXD_EVENT_TYPE_TASKBAR_LEFT_UP = 332,         // wxEVT_TASKBAR_LEFT_UP
    WXD_EVENT_TYPE_TASKBAR_RIGHT_DOWN = 333,      // wxEVT_TASKBAR_RIGHT_DOWN
    WXD_EVENT_TYPE_TASKBAR_RIGHT_UP = 334,        // wxEVT_TASKBAR_RIGHT_UP
    WXD_EVENT_TYPE_TASKBAR_LEFT_DCLICK = 335,     // wxEVT_TASKBAR_LEFT_DCLICK
    WXD_EVENT_TYPE_TASKBAR_RIGHT_DCLICK = 336,    // wxEVT_TASKBAR_RIGHT_DCLICK
    WXD_EVENT_TYPE_TASKBAR_BALLOON_TIMEOUT = 337, // wxEVT_TASKBAR_BALLOON_TIMEOUT
    WXD_EVENT_TYPE_TASKBAR_BALLOON_CLICK = 338,   // wxEVT_TASKBAR_BALLOON_CLICK
    WXD_EVENT_TYPE_TASKBAR_CLICK = 339,               // wxEVT_TASKBAR_CLICK

// WebView event types - only available when webview feature is enabled
#if wxdUSE_WEBVIEW
    WXD_EVENT_TYPE_WEBVIEW_CREATED = 340,                // wxEVT_WEBVIEW_CREATED
    WXD_EVENT_TYPE_WEBVIEW_NAVIGATING = 341,             // wxEVT_WEBVIEW_NAVIGATING
    WXD_EVENT_TYPE_WEBVIEW_NAVIGATED = 342,              // wxEVT_WEBVIEW_NAVIGATED
    WXD_EVENT_TYPE_WEBVIEW_LOADED = 343,                 // wxEVT_WEBVIEW_LOADED
    WXD_EVENT_TYPE_WEBVIEW_ERROR = 344,                  // wxEVT_WEBVIEW_ERROR
    WXD_EVENT_TYPE_WEBVIEW_NEWWINDOW = 345,              // wxEVT_WEBVIEW_NEWWINDOW
    WXD_EVENT_TYPE_WEBVIEW_NEWWINDOW_FEATURES = 346,     // wxEVT_WEBVIEW_NEWWINDOW_FEATURES
    WXD_EVENT_TYPE_WEBVIEW_TITLE_CHANGED = 347,          // wxEVT_WEBVIEW_TITLE_CHANGED
    WXD_EVENT_TYPE_WEBVIEW_FULLSCREEN_CHANGED = 348,     // wxEVT_WEBVIEW_FULLSCREEN_CHANGED
    WXD_EVENT_TYPE_WEBVIEW_SCRIPT_MESSAGE_RECEIVED = 349,// wxEVT_WEBVIEW_SCRIPT_MESSAGE_RECEIVED
    WXD_EVENT_TYPE_WEBVIEW_SCRIPT_RESULT = 350,          // wxEVT_WEBVIEW_SCRIPT_RESULT
    WXD_EVENT_TYPE_WEBVIEW_WINDOW_CLOSE_REQUESTED = 351, // wxEVT_WEBVIEW_WINDOW_CLOSE_REQUESTED
    WXD_EVENT_TYPE_WEBVIEW_BROWSING_DATA_CLEARED = 352,  // wxEVT_WEBVIEW_BROWSING_DATA_CLEARED
    WXD_EVENT_TYPE_WEBVIEW_DOWNLOAD_REQUESTED = 353,     // wxEVT_WEBVIEW_DOWNLOAD_REQUESTED
#endif

    // NEW: Menu event types
    WXD_EVENT_TYPE_MENU_OPEN = 360,      // wxEVT_MENU_OPEN
    WXD_EVENT_TYPE_MENU_CLOSE = 361,     // wxEVT_MENU_CLOSE
    WXD_EVENT_TYPE_MENU_HIGHLIGHT = 362, // wxEVT_MENU_HIGHLIGHT
    WXD_EVENT_TYPE_CONTEXT_MENU = 363,   // wxEVT_CONTEXT_MENU

    // Grid event types
    WXD_EVENT_TYPE_GRID_CELL_LEFT_CLICK = 370,      // wxEVT_GRID_CELL_LEFT_CLICK
    WXD_EVENT_TYPE_GRID_CELL_RIGHT_CLICK = 371,     // wxEVT_GRID_CELL_RIGHT_CLICK
    WXD_EVENT_TYPE_GRID_CELL_LEFT_DCLICK = 372,     // wxEVT_GRID_CELL_LEFT_DCLICK
    WXD_EVENT_TYPE_GRID_CELL_RIGHT_DCLICK = 373,    // wxEVT_GRID_CELL_RIGHT_DCLICK
    WXD_EVENT_TYPE_GRID_LABEL_LEFT_CLICK = 374,     // wxEVT_GRID_LABEL_LEFT_CLICK
    WXD_EVENT_TYPE_GRID_LABEL_RIGHT_CLICK = 375,    // wxEVT_GRID_LABEL_RIGHT_CLICK
    WXD_EVENT_TYPE_GRID_LABEL_LEFT_DCLICK = 376,    // wxEVT_GRID_LABEL_LEFT_DCLICK
    WXD_EVENT_TYPE_GRID_LABEL_RIGHT_DCLICK = 377,   // wxEVT_GRID_LABEL_RIGHT_DCLICK
    WXD_EVENT_TYPE_GRID_CELL_CHANGED = 378,         // wxEVT_GRID_CELL_CHANGED
    WXD_EVENT_TYPE_GRID_SELECT_CELL = 379,          // wxEVT_GRID_SELECT_CELL
    WXD_EVENT_TYPE_GRID_EDITOR_SHOWN = 380,         // wxEVT_GRID_EDITOR_SHOWN
    WXD_EVENT_TYPE_GRID_EDITOR_HIDDEN = 381,        // wxEVT_GRID_EDITOR_HIDDEN
    WXD_EVENT_TYPE_GRID_EDITOR_CREATED = 382,       // wxEVT_GRID_EDITOR_CREATED
    WXD_EVENT_TYPE_GRID_CELL_BEGIN_DRAG = 383,      // wxEVT_GRID_CELL_BEGIN_DRAG
    WXD_EVENT_TYPE_GRID_ROW_SIZE = 384,             // wxEVT_GRID_ROW_SIZE
    WXD_EVENT_TYPE_GRID_COL_SIZE = 385,             // wxEVT_GRID_COL_SIZE
    WXD_EVENT_TYPE_GRID_RANGE_SELECTED = 386,       // wxEVT_GRID_RANGE_SELECTED
    WXD_EVENT_TYPE_GRID_TABBING = 387,              // wxEVT_GRID_TABBING
    WXD_EVENT_TYPE_NOTEBOOK_PAGE_CHANGING = 389,    // wxEVT_NOTEBOOK_PAGE_CHANGING

    // PropertyGrid event types
    WXD_EVENT_TYPE_PG_SELECTED = 390,          // wxEVT_PG_SELECTED
    WXD_EVENT_TYPE_PG_CHANGING = 391,          // wxEVT_PG_CHANGING
    WXD_EVENT_TYPE_PG_CHANGED = 392,           // wxEVT_PG_CHANGED
    WXD_EVENT_TYPE_PG_HIGHLIGHTED = 393,       // wxEVT_PG_HIGHLIGHTED
    WXD_EVENT_TYPE_PG_RIGHT_CLICK = 394,       // wxEVT_PG_RIGHT_CLICK
    WXD_EVENT_TYPE_PG_PAGE_CHANGED = 395,      // wxEVT_PG_PAGE_CHANGED
    WXD_EVENT_TYPE_PG_ITEM_COLLAPSED = 396,    // wxEVT_PG_ITEM_COLLAPSED
    WXD_EVENT_TYPE_PG_ITEM_EXPANDED = 397,     // wxEVT_PG_ITEM_EXPANDED
    WXD_EVENT_TYPE_PG_DOUBLE_CLICK = 398,      // wxEVT_PG_DOUBLE_CLICK
    WXD_EVENT_TYPE_PG_LABEL_EDIT_BEGIN = 399,  // wxEVT_PG_LABEL_EDIT_BEGIN
    WXD_EVENT_TYPE_PG_LABEL_EDIT_ENDING = 400, // wxEVT_PG_LABEL_EDIT_ENDING
    WXD_EVENT_TYPE_PG_COL_BEGIN_DRAG = 401,    // wxEVT_PG_COL_BEGIN_DRAG
    WXD_EVENT_TYPE_PG_COL_DRAGGING = 402,      // wxEVT_PG_COL_DRAGGING
    WXD_EVENT_TYPE_PG_COL_END_DRAG = 403,      // wxEVT_PG_COL_END_DRAG
    WXD_EVENT_TYPE_MAGNIFY = 404,              // wxEVT_MAGNIFY
    WXD_EVENT_TYPE_CHAR_HOOK = 405,            // wxEVT_CHAR_HOOK
    WXD_EVENT_TYPE_SYS_COLOUR_CHANGED = 406,   // wxEVT_SYS_COLOUR_CHANGED
    WXD_EVENT_TYPE_FSWATCHER = 407,            // wxEVT_FSWATCHER
    WXD_EVENT_TYPE_END_SESSION = 408,          // wxEVT_END_SESSION
    WXD_EVENT_TYPE_QUERY_END_SESSION = 409,     // wxEVT_QUERY_END_SESSION
    WXD_EVENT_TYPE_COMMAND_COMBOBOX_DROPDOWN = 410, // wxEVT_COMBOBOX_DROPDOWN
    WXD_EVENT_TYPE_COMMAND_COMBOBOX_CLOSEUP = 411, // wxEVT_COMBOBOX_CLOSEUP
    WXD_EVENT_TYPE_LEFT_DCLICK = 412,               // wxEVT_LEFT_DCLICK
    WXD_EVENT_TYPE_RIGHT_DCLICK = 413,              // wxEVT_RIGHT_DCLICK
    WXD_EVENT_TYPE_MIDDLE_DCLICK = 414,             // wxEVT_MIDDLE_DCLICK
    WXD_EVENT_TYPE_INIT_DIALOG = 420,               // wxEVT_INIT_DIALOG

#if wxdUSE_AUI
    WXD_EVENT_TYPE_AUI_NOTEBOOK_PAGE_CHANGING = 415,
    WXD_EVENT_TYPE_AUI_NOTEBOOK_PAGE_CHANGED = 416,
    WXD_EVENT_TYPE_AUI_NOTEBOOK_PAGE_CLOSE = 417,
    WXD_EVENT_TYPE_AUI_NOTEBOOK_PAGE_CLOSED = 418,
    WXD_EVENT_TYPE_AUI_NOTEBOOK_DRAG_DONE = 419,
#endif

    WXD_EVENT_TYPE_MAX // Keep this last for count if needed, or remove if not used for iteration
} WXDEventTypeCEnum;

typedef int64_t wxd_Style_t;
typedef int wxd_Direction_t;
typedef int wxd_Orientation_t;
typedef int wxd_SizerFlags_t;

// --- Opaque Struct Typedefs ---
typedef struct wxd_App_t wxd_App_t;
typedef struct wxd_Window_t wxd_Window_t;
typedef struct wxd_Event_t wxd_Event_t;
typedef struct wxd_EvtHandler_t wxd_EvtHandler_t;
typedef struct wxd_Control_t wxd_Control_t;
typedef struct wxd_Frame_t wxd_Frame_t;
typedef struct wxd_Button_t wxd_Button_t;
typedef struct wxd_Sizer_t wxd_Sizer_t;
typedef struct wxd_StaticText_t wxd_StaticText_t;
typedef struct wxd_TextCtrl_t wxd_TextCtrl_t;
typedef struct wxd_CheckBox_t wxd_CheckBox_t;
typedef struct wxd_Panel_t wxd_Panel_t;
typedef struct wxd_RadioButton_t wxd_RadioButton_t;
typedef struct wxd_ListBox_t wxd_ListBox_t;
typedef struct wxd_Choice_t wxd_Choice_t;
typedef struct wxd_ComboBox_t wxd_ComboBox_t;
typedef struct wxd_CheckListBox_t wxd_CheckListBox_t;
typedef struct wxd_ToggleButton_t wxd_ToggleButton_t;
typedef struct wxd_BitmapToggleButton_t wxd_BitmapToggleButton_t;
typedef struct wxd_RadioBox_t wxd_RadioBox_t;
typedef struct wxd_BitmapComboBox_t wxd_BitmapComboBox_t;
typedef struct wxd_TreeCtrl_t wxd_TreeCtrl_t;
typedef struct wxd_TreeItemData_t wxd_TreeItemData_t;
typedef struct wxd_StaticBox_t wxd_StaticBox_t;
typedef struct wxd_Gauge_t wxd_Gauge_t;
typedef struct wxd_Slider_t wxd_Slider_t;
typedef struct wxd_SpinCtrl_t wxd_SpinCtrl_t;
typedef struct wxd_SpinButton_t wxd_SpinButton_t;
typedef struct wxd_Notebook_t wxd_Notebook_t;
typedef struct wxd_SimpleBook_t wxd_SimpleBook_t;
typedef struct wxd_SplitterWindow_t wxd_SplitterWindow_t;
typedef struct wxd_CollapsiblePane_t wxd_CollapsiblePane_t;
typedef struct wxd_FileType_t wxd_FileType_t;
typedef struct wxd_IconLocation_t wxd_IconLocation_t;
typedef struct wxd_Bitmap_t wxd_Bitmap_t;
typedef struct wxd_BitmapButton_t wxd_BitmapButton_t;
typedef struct wxd_ScrolledWindow_t wxd_ScrolledWindow_t;
typedef struct wxd_StatusBar_t wxd_StatusBar_t;
typedef struct wxd_ToolBar_t wxd_ToolBar_t;
typedef struct wxd_MenuBar_t wxd_MenuBar_t;
typedef struct wxd_Menu_t wxd_Menu_t;
typedef struct wxd_MenuItem_t wxd_MenuItem_t;
typedef struct wxd_ListCtrl_t wxd_ListCtrl_t;
typedef struct wxd_ColourPickerCtrl_t wxd_ColourPickerCtrl_t;
typedef struct wxd_DatePickerCtrl_t wxd_DatePickerCtrl_t;
typedef struct wxd_TimePickerCtrl_t wxd_TimePickerCtrl_t;
typedef struct wxd_Treebook wxd_Treebook_t;
typedef struct wxd_SearchCtrl wxd_SearchCtrl_t;
typedef struct wxd_HyperlinkCtrl wxd_HyperlinkCtrl_t;
typedef struct wxd_ActivityIndicator wxd_ActivityIndicator_t;
typedef struct wxd_GLCanvas wxd_GLCanvas_t;
typedef struct wxd_GLContext wxd_GLContext_t;
typedef struct wxd_GLAttributes wxd_GLAttributes_t;
typedef struct wxd_GLContextAttrs wxd_GLContextAttrs_t;
typedef struct wxd_SpinCtrlDouble wxd_SpinCtrlDouble_t;
typedef struct wxd_CalendarCtrl_t wxd_CalendarCtrl_t;
typedef struct wxd_FlexGridSizer_t wxd_FlexGridSizer_t;
typedef struct wxd_GridSizer_t wxd_GridSizer_t;
typedef struct wxd_GridBagSizer_t wxd_GridBagSizer_t;
typedef struct wxd_StaticBoxSizer_t wxd_StaticBoxSizer_t;
typedef struct wxd_WrapSizer_t wxd_WrapSizer_t;
typedef struct wxd_StdDialogButtonSizer_t wxd_StdDialogButtonSizer_t;
typedef struct wxd_StaticBitmap_t wxd_StaticBitmap_t;
typedef struct wxd_GenericStaticBitmap_t wxd_GenericStaticBitmap_t;
typedef struct wxd_StaticLine_t wxd_StaticLine_t;
typedef struct wxd_ScrollBar_t wxd_ScrollBar_t;
typedef struct wxd_CommandLinkButton_t wxd_CommandLinkButton_t;
typedef struct wxd_Dialog wxd_Dialog_t;
typedef struct wxd_MessageDialog wxd_MessageDialog_t;
typedef struct wxd_RichMessageDialog_t wxd_RichMessageDialog_t;
typedef struct wxd_ArrayString_t wxd_ArrayString_t;
typedef struct wxd_FileDialog wxd_FileDialog_t;
typedef struct wxd_ColourData wxd_ColourData_t;
typedef struct wxd_ColourDialog wxd_ColourDialog_t;
typedef struct wxd_FontData wxd_FontData_t;
typedef struct wxd_Font_t wxd_Font_t;
typedef struct wxd_TextAttr_t wxd_TextAttr_t;
typedef struct wxd_FontDialog wxd_FontDialog_t;
typedef struct wxd_TextEntryDialog wxd_TextEntryDialog_t;
typedef struct wxd_ProgressDialog wxd_ProgressDialog_t;
typedef struct wxd_SingleChoiceDialog wxd_SingleChoiceDialog_t;
typedef struct wxd_MultiChoiceDialog wxd_MultiChoiceDialog_t;
typedef struct wxd_DirDialog wxd_DirDialog_t;
typedef struct wxd_AnimationCtrl wxd_AnimationCtrl_t;
typedef struct wxd_FilePickerCtrl_t wxd_FilePickerCtrl_t;
typedef struct wxd_DirPickerCtrl_t wxd_DirPickerCtrl_t;
typedef struct wxd_FontPickerCtrl_t wxd_FontPickerCtrl_t;
typedef struct wxd_NotificationMessage_t wxd_NotificationMessage_t;
typedef struct wxd_InfoBar_t wxd_InfoBar_t;
typedef struct wxd_RichToolTip_t wxd_RichToolTip_t;
typedef struct wxd_FileCtrl_t wxd_FileCtrl_t;
typedef struct wxd_MediaCtrl_t wxd_MediaCtrl_t;
typedef struct wxd_RearrangeList_t wxd_RearrangeList_t;
typedef struct wxd_EditableListBox_t wxd_EditableListBox_t;
typedef struct wxd_Clipboard_t wxd_Clipboard_t;
typedef struct wxd_Accessible_t wxd_Accessible_t;

// Translations opaque types
typedef struct wxd_Translations_t wxd_Translations_t;
typedef struct wxd_LanguageInfo_t wxd_LanguageInfo_t;
typedef struct wxd_UILocale_t wxd_UILocale_t;

// SingleInstanceChecker opaque type
typedef struct wxd_SingleInstanceChecker_t wxd_SingleInstanceChecker_t;

// UIActionSimulator opaque type
typedef struct wxd_UIActionSimulator_t wxd_UIActionSimulator_t;

// --- Mouse Button Constants (for UIActionSimulator) ---
typedef enum {
    WXD_MOUSE_BTN_ANY = -1,
    WXD_MOUSE_BTN_NONE = 0,
    WXD_MOUSE_BTN_LEFT = 1,
    WXD_MOUSE_BTN_MIDDLE = 2,
    WXD_MOUSE_BTN_RIGHT = 3,
    WXD_MOUSE_BTN_AUX1 = 4,
    WXD_MOUSE_BTN_AUX2 = 5
} wxd_MouseButton;

// --- Key Modifier Constants (for UIActionSimulator) ---
typedef enum {
    WXD_MOD_NONE = 0x0000,
    WXD_MOD_ALT = 0x0001,
    WXD_MOD_CONTROL = 0x0002,
    WXD_MOD_ALTGR = 0x0003,
    WXD_MOD_SHIFT = 0x0004,
    WXD_MOD_META = 0x0008,
    WXD_MOD_WIN = 0x0008,  // Same as WXD_MOD_META
    WXD_MOD_ALL = 0x000f
} wxd_KeyModifier;

// ConfigBase opaque type
typedef struct wxd_ConfigBase_t wxd_ConfigBase_t;

// Config style flags
typedef enum {
    WXD_CONFIG_USE_LOCAL_FILE = 1,
    WXD_CONFIG_USE_GLOBAL_FILE = 2,
    WXD_CONFIG_USE_RELATIVE_PATH = 4,
    WXD_CONFIG_USE_NO_ESCAPE_CHARACTERS = 8,
    WXD_CONFIG_USE_SUBDIR = 16
} wxd_ConfigStyle;

// Config entry type
typedef enum {
    WXD_CONFIG_TYPE_UNKNOWN = 0,
    WXD_CONFIG_TYPE_STRING = 1,
    WXD_CONFIG_TYPE_BOOLEAN = 2,
    WXD_CONFIG_TYPE_INTEGER = 3,
    WXD_CONFIG_TYPE_FLOAT = 4
} wxd_ConfigEntryType;

// XRC-related opaque types
typedef struct wxd_XmlResource_t wxd_XmlResource_t;

typedef struct wxd_AuiMDIParentFrame_t wxd_AuiMDIParentFrame_t;
typedef struct wxd_AuiMDIChildFrame_t wxd_AuiMDIChildFrame_t;
typedef struct wxd_AuiManager_t wxd_AuiManager_t;
typedef struct wxd_AuiManagerEvent_t wxd_AuiManagerEvent_t;
typedef struct wxd_AuiNotebook_t wxd_AuiNotebook_t;
typedef struct wxd_AuiNotebookEvent_t wxd_AuiNotebookEvent_t;
typedef struct wxd_AuiPaneInfo_t wxd_AuiPaneInfo_t;

// wxAuiToolBar
typedef struct wxd_AuiToolBar_t wxd_AuiToolBar_t;

// Drag and drop related typedefs (opaque pointers)
typedef struct wxd_DataObject_t wxd_DataObject_t;
typedef struct wxd_TextDataObject_t wxd_TextDataObject_t;
typedef struct wxd_FileDataObject_t wxd_FileDataObject_t;
typedef struct wxd_BitmapDataObject_t wxd_BitmapDataObject_t;
typedef struct wxd_DropSource_t wxd_DropSource_t;
typedef struct wxd_DropTarget_t wxd_DropTarget_t;
typedef struct wxd_TextDropTarget_t wxd_TextDropTarget_t;
typedef struct wxd_FileDropTarget_t wxd_FileDropTarget_t;

// DC related typedefs (opaque pointers)
typedef struct wxd_DC_t wxd_DC_t;
typedef struct wxd_WindowDC_t wxd_WindowDC_t;
typedef struct wxd_ClientDC_t wxd_ClientDC_t;
typedef struct wxd_PaintDC_t wxd_PaintDC_t;
typedef struct wxd_MemoryDC_t wxd_MemoryDC_t;
typedef struct wxd_ScreenDC_t wxd_ScreenDC_t;
typedef struct wxd_AutoBufferedPaintDC_t wxd_AutoBufferedPaintDC_t;

// wxItemKind C Enum (for wxAuiToolBar, wxMenu, etc.)
typedef enum {
    WXD_ITEM_NORMAL = 0,    // wxITEM_NORMAL
    WXD_ITEM_CHECK = 1,     // wxITEM_CHECK
    WXD_ITEM_RADIO = 2,     // wxITEM_RADIO
    WXD_ITEM_SEPARATOR = 3, // wxITEM_SEPARATOR
    // wxITEM_DROPDOWN (specific to wxToolBar and wxRibbonBar, might add later if needed)
    // wxITEM_MAX is not typically used directly as a kind
} WXDItemKindCEnum;

// --- Function Pointer Typedefs ---
typedef bool (*wxd_OnInitCallback)(void* userData);
typedef void (*wxd_ClosureCallback)(void* closure_ptr, wxd_Event_t* event);

// macOS-specific event callbacks
typedef void (*wxd_MacOpenFilesCallback)(void* userData, const char** files, int count);
typedef void (*wxd_MacOpenURLCallback)(void* userData, const char* url);
typedef void (*wxd_MacNewFileCallback)(void* userData);
typedef void (*wxd_MacReopenAppCallback)(void* userData);
typedef void (*wxd_MacPrintFilesCallback)(void* userData, const char** files, int count);
// Return false to veto termination (e.g. Cmd-Q, dock menu Quit).
typedef bool (*wxd_MacShouldTerminateCallback)(void* userData);
typedef void (*wxd_MacWillTerminateCallback)(void* userData);
// Called when a macOS handler is discarded so Rust can drop the boxed closure.
typedef void (*wxd_MacHandlerDropCallback)(void* userData);

// wxDragResult C Enum (for drag and drop operations)
typedef enum {
    WXD_DRAG_NONE = 0,   // wxDragNone - No drag operation
    WXD_DRAG_COPY = 1,   // wxDragCopy - Copy the data
    WXD_DRAG_MOVE = 2,   // wxDragMove - Move the data
    WXD_DRAG_LINK = 3,   // wxDragLink - Link to the data
    WXD_DRAG_CANCEL = 4, // wxDragCancel - Cancel the drag
    WXD_DRAG_ERROR = 5   // wxDragError - Error in drag operation
} wxd_DragResult;

// Define a long integer type for positions, lengths, etc.
typedef long long wxd_Long_t;

// ListCtrl constants
#define WXD_LIST_MASK_STATE  0x0001
#define WXD_LIST_MASK_TEXT   0x0002
#define WXD_LIST_MASK_IMAGE  0x0004
#define WXD_LIST_MASK_DATA   0x0008
#define WXD_LIST_MASK_WIDTH  0x0010
#define WXD_LIST_MASK_FORMAT 0x0020

// DataView item type
typedef struct {
    void* id; // Internally, wxDataViewItem wraps a void* as an id
} wxd_DataViewItemWithID_t;

// DataView types
typedef struct wxd_DataViewModel_t wxd_DataViewModel_t;
typedef void wxd_DataViewColumn_t;

// DataViewCell mode enum (for cell renderers)
typedef enum {
    WXD_DATAVIEW_CELL_INERT,
    WXD_DATAVIEW_CELL_ACTIVATABLE,
    WXD_DATAVIEW_CELL_EDITABLE
} wxd_DataViewCellModeCEnum;

// Image related opaque types
typedef void wxd_Image_t;             // Added if not present
typedef void wxd_ImageList_t;         // Added
typedef struct wxd_Icon_t wxd_Icon_t; // Assuming this pattern from Bitmap_t

// --- Cursor type ---
typedef struct wxd_Cursor_t wxd_Cursor_t;

// --- Validator type ---
typedef struct wxd_TextValidator_t wxd_TextValidator_t;

// --- Cursor Stock Types ---
typedef enum {
    WXD_CURSOR_NONE = 0,
    WXD_CURSOR_ARROW = 1,           // Standard arrow cursor
    WXD_CURSOR_RIGHT_ARROW = 2,     // Standard arrow pointing right
    WXD_CURSOR_BULLSEYE = 3,        // Bullseye cursor
    WXD_CURSOR_CHAR = 4,            // Rectangular character cursor
    WXD_CURSOR_CROSS = 5,           // Cross cursor
    WXD_CURSOR_HAND = 6,            // Hand cursor
    WXD_CURSOR_IBEAM = 7,           // I-beam cursor for text
    WXD_CURSOR_LEFT_BUTTON = 8,     // Represents a left mouse button
    WXD_CURSOR_MAGNIFIER = 9,       // Magnifying glass cursor
    WXD_CURSOR_MIDDLE_BUTTON = 10,  // Represents a middle mouse button
    WXD_CURSOR_NO_ENTRY = 11,       // No entry sign cursor
    WXD_CURSOR_PAINT_BRUSH = 12,    // Paint brush cursor
    WXD_CURSOR_PENCIL = 13,         // Pencil cursor
    WXD_CURSOR_POINT_LEFT = 14,     // Cursor pointing left
    WXD_CURSOR_POINT_RIGHT = 15,    // Cursor pointing right
    WXD_CURSOR_QUESTION_ARROW = 16, // Question mark cursor
    WXD_CURSOR_RIGHT_BUTTON = 17,   // Represents a right mouse button
    WXD_CURSOR_SIZENESW = 18,       // Resize cursor NE-SW
    WXD_CURSOR_SIZENS = 19,         // Resize cursor N-S
    WXD_CURSOR_SIZENWSE = 20,       // Resize cursor NW-SE
    WXD_CURSOR_SIZEWE = 21,         // Resize cursor W-E
    WXD_CURSOR_SIZING = 22,         // General sizing cursor
    WXD_CURSOR_SPRAYCAN = 23,       // Spray can cursor
    WXD_CURSOR_WAIT = 24,           // Hourglass/spinning wheel cursor
    WXD_CURSOR_WATCH = 25,          // Watch cursor
    WXD_CURSOR_BLANK = 26,          // Invisible cursor
    WXD_CURSOR_DEFAULT = 27,        // Default cursor for the platform
    WXD_CURSOR_ARROWWAIT = 28,      // Arrow with small hourglass
    WXD_CURSOR_MAX                  // Number of stock cursors
} wxd_StockCursor;

// --- Bitmap Types for Cursor Creation ---
typedef enum {
    WXD_BITMAP_TYPE_INVALID = 0,
    WXD_BITMAP_TYPE_BMP = 1,
    WXD_BITMAP_TYPE_ICO = 2,
    WXD_BITMAP_TYPE_CUR = 3,
    WXD_BITMAP_TYPE_XBM = 4,
    WXD_BITMAP_TYPE_XPM = 5,
    WXD_BITMAP_TYPE_PNG = 6,
    WXD_BITMAP_TYPE_JPEG = 7,
    WXD_BITMAP_TYPE_GIF = 8,
    WXD_BITMAP_TYPE_ANI = 9,
    WXD_BITMAP_TYPE_ANY = 50
} wxd_BitmapType;

// For wxd_TreeItemId_t, wxTreeItemId internally holds a void* m_pItem.
typedef struct wxd_TreeItemId_t wxd_TreeItemId_t; // Define as opaque struct for bindgen

// Define wxd_DropResult enum (ensure this is defined if used)
// ... existing code ...

typedef struct wxd_App_t wxd_App_t;
typedef struct wxd_Window_t wxd_Window_t;
typedef struct wxd_EvtHandler_t wxd_EvtHandler_t;
typedef struct wxd_Control_t wxd_Control_t;
// ... existing code ...

typedef struct wxd_BitmapBundle_t wxd_BitmapBundle_t;

/// Opaque pointer to wxFont
typedef struct wxd_Font_t wxd_Font_t;

/// Opaque pointer to wxWindow
typedef struct wxd_Window_t wxd_Window_t;

/// Opaque pointer to wxTimer
typedef struct wxd_Timer_t wxd_Timer_t;

/// Window ID type (must match wxWidgets window ID type)
typedef int wxd_Id;

// StyledTextCtrl type
typedef struct wxd_StyledTextCtrl_t wxd_StyledTextCtrl_t;

// AppProgressIndicator type
typedef struct wxd_AppProgressIndicator_t wxd_AppProgressIndicator_t;
typedef struct wxd_Sound_t wxd_Sound_t;

/// Opaque pointer to wxFileSystemWatcher
typedef struct wxd_FileSystemWatcher_t wxd_FileSystemWatcher_t;

/// Kinds of change a wxd_FileSystemWatcher can report, matching wxFSW_EVENT_*.
/// Combine with bitwise OR when calling wxd_FileSystemWatcher_Add/AddTree.
typedef enum {
    WXD_FSW_EVENT_CREATE = 0x01,
    WXD_FSW_EVENT_DELETE = 0x02,
    WXD_FSW_EVENT_RENAME = 0x04,
    WXD_FSW_EVENT_MODIFY = 0x08,
    WXD_FSW_EVENT_ACCESS = 0x10,
    WXD_FSW_EVENT_ATTRIB = 0x20, // GTK only
    WXD_FSW_EVENT_WARNING = 0x40,
    WXD_FSW_EVENT_ERROR = 0x80,
    WXD_FSW_EVENT_ALL = WXD_FSW_EVENT_CREATE | WXD_FSW_EVENT_DELETE | WXD_FSW_EVENT_RENAME |
                        WXD_FSW_EVENT_MODIFY | WXD_FSW_EVENT_ACCESS | WXD_FSW_EVENT_ATTRIB |
                        WXD_FSW_EVENT_WARNING | WXD_FSW_EVENT_ERROR
} WXDFSWEventCEnum;

// --- Appearance Support (wxWidgets 3.3.0+) ---

// Appearance modes for dark mode support
typedef enum {
    WXD_APPEARANCE_LIGHT = 0, // Force light mode
    WXD_APPEARANCE_DARK = 1,  // Force dark mode
    WXD_APPEARANCE_SYSTEM = 2 // Follow system appearance
} wxd_Appearance;

// AppearanceResult for SetAppearance method
typedef enum {
    WXD_APPEARANCE_RESULT_OK = 0,           // Success
    WXD_APPEARANCE_RESULT_FAILURE = 1,      // Failed to set appearance
    WXD_APPEARANCE_RESULT_CANNOT_CHANGE = 2 // Cannot change (e.g., windows already exist)
} wxd_AppearanceResult;

// Forward declarations for appearance classes
typedef struct wxd_SystemAppearance_t wxd_SystemAppearance_t;

// --- End of Appearance Support ---

// RichText types
typedef struct wxd_RichTextCtrl_t wxd_RichTextCtrl_t;
typedef struct wxd_TreeListCtrl_t wxd_TreeListCtrl_t;

// Grid types
typedef struct wxd_Grid_t wxd_Grid_t;
typedef struct wxd_PropertyGrid_t wxd_PropertyGrid_t;

// AboutDialogInfo type
typedef struct wxd_AboutDialogInfo_t wxd_AboutDialogInfo_t;

// PreferencesEditor type
typedef struct wxd_PreferencesEditor_t wxd_PreferencesEditor_t;

// IPC (Inter-Process Communication) types
typedef struct wxd_IPCConnection_t wxd_IPCConnection_t;
typedef struct wxd_IPCServer_t wxd_IPCServer_t;
typedef struct wxd_IPCClient_t wxd_IPCClient_t;

// Printing opaque types
typedef struct wxd_Printer_t wxd_Printer_t;
typedef struct wxd_Printout_t wxd_Printout_t;
typedef struct wxd_PrintData_t wxd_PrintData_t;
typedef struct wxd_PrintDialogData_t wxd_PrintDialogData_t;
typedef struct wxd_PrintDialog_t wxd_PrintDialog_t;
typedef struct wxd_PageSetupDialogData_t wxd_PageSetupDialogData_t;
typedef struct wxd_PageSetupDialog_t wxd_PageSetupDialog_t;

// Printing callback typedefs
typedef void (*wxd_Printout_OnPreparePrinting_Callback)(void* userData);
typedef void (*wxd_Printout_OnBeginPrinting_Callback)(void* userData);
typedef void (*wxd_Printout_OnEndPrinting_Callback)(void* userData);
typedef bool (*wxd_Printout_OnBeginDocument_Callback)(void* userData, int startPage, int endPage);
typedef void (*wxd_Printout_OnEndDocument_Callback)(void* userData);
typedef bool (*wxd_Printout_OnPrintPage_Callback)(void* userData, int pageNum);
typedef bool (*wxd_Printout_HasPage_Callback)(void* userData, int pageNum);
typedef void (*wxd_Printout_GetPageInfo_Callback)(void* userData, int* minPage, int* maxPage, int* pageFrom, int* pageTo);

// --- System Settings (wxSystemSettings) ---

// Mirrors wxSystemColour. Values are wxd-internal and mapped explicitly to
// the corresponding wxSystemColour enumerator in syssettings.cpp, so they do
// not need to track wxWidgets' own (platform-sensitive) numbering.
typedef enum {
    WXD_SYS_COLOUR_SCROLLBAR = 0,
    WXD_SYS_COLOUR_DESKTOP,
    WXD_SYS_COLOUR_ACTIVECAPTION,
    WXD_SYS_COLOUR_INACTIVECAPTION,
    WXD_SYS_COLOUR_MENU,
    WXD_SYS_COLOUR_WINDOW,
    WXD_SYS_COLOUR_WINDOWFRAME,
    WXD_SYS_COLOUR_MENUTEXT,
    WXD_SYS_COLOUR_WINDOWTEXT,
    WXD_SYS_COLOUR_CAPTIONTEXT,
    WXD_SYS_COLOUR_ACTIVEBORDER,
    WXD_SYS_COLOUR_INACTIVEBORDER,
    WXD_SYS_COLOUR_APPWORKSPACE,
    WXD_SYS_COLOUR_HIGHLIGHT,
    WXD_SYS_COLOUR_HIGHLIGHTTEXT,
    WXD_SYS_COLOUR_BTNFACE,
    WXD_SYS_COLOUR_BTNSHADOW,
    WXD_SYS_COLOUR_GRAYTEXT,
    WXD_SYS_COLOUR_BTNTEXT,
    WXD_SYS_COLOUR_INACTIVECAPTIONTEXT,
    WXD_SYS_COLOUR_BTNHIGHLIGHT,
    WXD_SYS_COLOUR_3DDKSHADOW,
    WXD_SYS_COLOUR_3DLIGHT,
    WXD_SYS_COLOUR_INFOTEXT,
    WXD_SYS_COLOUR_INFOBK,
    WXD_SYS_COLOUR_LISTBOX,
    WXD_SYS_COLOUR_HOTLIGHT,
    WXD_SYS_COLOUR_GRADIENTACTIVECAPTION,
    WXD_SYS_COLOUR_GRADIENTINACTIVECAPTION,
    WXD_SYS_COLOUR_MENUHILIGHT,
    WXD_SYS_COLOUR_MENUBAR,
    WXD_SYS_COLOUR_LISTBOXTEXT,
    WXD_SYS_COLOUR_LISTBOXHIGHLIGHTTEXT,
    WXD_SYS_COLOUR_GRIDLINES,
    WXD_SYS_COLOUR_LISTBOXHIGHLIGHT
} wxd_SystemColour;

// Mirrors the subset of wxSystemFont that identifies an actual usable font
// (skips wxSYS_DEFAULT_PALETTE, which isn't a font, and wxSYS_ICONTITLE_FONT,
// which is a pure synonym of wxSYS_DEFAULT_GUI_FONT).
typedef enum {
    WXD_SYS_OEM_FIXED_FONT = 0,
    WXD_SYS_ANSI_FIXED_FONT,
    WXD_SYS_ANSI_VAR_FONT,
    WXD_SYS_SYSTEM_FONT,
    WXD_SYS_DEVICE_DEFAULT_FONT,
    WXD_SYS_SYSTEM_FIXED_FONT,
    WXD_SYS_DEFAULT_GUI_FONT
} wxd_SystemFont;

// Mirrors wxSystemMetric (wxSYS_CURSOR_X / wxSYS_CURSOR_Y are omitted in
// favour of wxSYS_CURSOR_SIZE, which wxWidgets documents as their replacement
// since cursors are always square).
typedef enum {
    WXD_SYS_MOUSE_BUTTONS = 0,
    WXD_SYS_BORDER_X,
    WXD_SYS_BORDER_Y,
    WXD_SYS_CURSOR_SIZE,
    WXD_SYS_DCLICK_X,
    WXD_SYS_DCLICK_Y,
    WXD_SYS_DRAG_X,
    WXD_SYS_DRAG_Y,
    WXD_SYS_EDGE_X,
    WXD_SYS_EDGE_Y,
    WXD_SYS_HSCROLL_ARROW_X,
    WXD_SYS_HSCROLL_ARROW_Y,
    WXD_SYS_HTHUMB_X,
    WXD_SYS_ICON_X,
    WXD_SYS_ICON_Y,
    WXD_SYS_ICONSPACING_X,
    WXD_SYS_ICONSPACING_Y,
    WXD_SYS_WINDOWMIN_X,
    WXD_SYS_WINDOWMIN_Y,
    WXD_SYS_SCREEN_X,
    WXD_SYS_SCREEN_Y,
    WXD_SYS_FRAMESIZE_X,
    WXD_SYS_FRAMESIZE_Y,
    WXD_SYS_SMALLICON_X,
    WXD_SYS_SMALLICON_Y,
    WXD_SYS_HSCROLL_Y,
    WXD_SYS_VSCROLL_X,
    WXD_SYS_VSCROLL_ARROW_X,
    WXD_SYS_VSCROLL_ARROW_Y,
    WXD_SYS_VTHUMB_Y,
    WXD_SYS_CAPTION_Y,
    WXD_SYS_MENU_Y,
    WXD_SYS_NETWORK_PRESENT,
    WXD_SYS_PENWINDOWS_PRESENT,
    WXD_SYS_SHOW_SOUNDS,
    WXD_SYS_SWAP_BUTTONS,
    WXD_SYS_DCLICK_MSEC,
    WXD_SYS_CARET_ON_MSEC,
    WXD_SYS_CARET_OFF_MSEC,
    WXD_SYS_CARET_TIMEOUT_MSEC
} wxd_SystemMetric;

// --- End of System Settings ---

#endif // WXD_TYPES_H
