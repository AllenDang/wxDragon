//! Safe wrappers for wxWidgets events.

use crate::geometry::Point;
use crate::utils::ReentrantCallback;
use crate::window::Window;
use std::boxed::Box;
use std::ffi::CStr;
use std::ffi::c_void;
use std::marker::PhantomData;
use wxdragon_sys as ffi;
pub mod app_events;
#[cfg(feature = "aui")]
pub mod aui_notebook_events;
#[cfg(feature = "aui")]
pub use aui_notebook_events::{AuiNotebookEvent, AuiNotebookEventData, AuiNotebookEvents};
pub mod button_events;
pub mod event_data;
pub mod fswatcher_events;
pub mod macros;
pub mod menu_events;
pub mod scroll_events;
pub mod taskbar_events;
pub mod text_events;
pub mod tree_events;
#[cfg(feature = "webview")]
pub mod webview_events;
pub mod window_events;

// Re-export window events for easier access
pub use window_events::{
    IdleEventData, KeyboardEvent, MagnifyEvent, MouseButtonEvent, MouseEnterEvent, MouseLeaveEvent, MouseMotionEvent,
    SessionEventData, WindowEvent, WindowEventData, WindowEvents, WindowSizeEvent,
};

// Re-export button events for easier access
pub use button_events::{ButtonEvent, ButtonEventData, ButtonEvents};

// Re-export text events for easier access
pub use text_events::{TextEvent, TextEventData, TextEvents};

// Re-export tree events for easier access
pub use tree_events::{TreeEvent, TreeEventData, TreeEvents};

// Re-export file system watcher events for easier access
pub use fswatcher_events::{FSWatcherEvent, FSWatcherEventData, FSWatcherEventKind, FSWatcherEvents};

// Re-export scroll events for easier access
pub use scroll_events::{ScrollEvent, ScrollEventType, ScrollEvents};

// Re-export webview events for easier access
#[cfg(feature = "webview")]
pub use webview_events::{WebViewEvent, WebViewEventData, WebViewEvents};

// Re-export menu events for easier access
pub use menu_events::{MenuEvent, MenuEventData, MenuEvents};

// Re-export taskbar events for easier access
#[cfg(any(target_os = "windows", target_os = "linux"))]
pub use taskbar_events::{TaskBarIconEvent, TaskBarIconEventData};

// Re-export app events for easier access
pub use app_events::AppEvents;

// Re-export the stable C enum for use in the safe wrapper
pub use ffi::WXDEventTypeCEnum;

// --- EventToken ---

/// Unique identifier for an event binding.
///
/// An `EventToken` is returned when binding an event handler and can be used to
/// later unbind that specific handler. Tokens are opaque, unique, and thread-safe.
///
/// # Example
///
/// ```ignore
/// let token = button.on_click(|_| println!("clicked"));
/// // ... later ...
/// button.unbind(token);  // Unbind this specific handler
/// ```
#[derive(Debug, Clone, Copy, PartialEq, Eq, Hash)]
pub struct EventToken(usize);

impl From<usize> for EventToken {
    fn from(value: usize) -> Self {
        EventToken(value)
    }
}

impl From<EventToken> for usize {
    fn from(token: EventToken) -> Self {
        token.0
    }
}

impl EventToken {
    /// Check if this token is valid (non-zero)
    pub fn is_valid(&self) -> bool {
        *self != Self::INVALID_TOKEN
    }

    /// Constant representing an invalid/null token
    pub const INVALID_TOKEN: EventToken = EventToken(0);
}

// --- EventType Enum ---

bitflags::bitflags! {
/// Represents a wxDragon event type using stable C enum values.
#[derive(Debug, Clone, Copy, PartialEq, Eq, Hash)]
#[repr(transparent)] // Ensures memory layout matches the underlying C enum integer type
pub struct EventType: ffi::WXDEventTypeCEnum { // Use the generated C enum type
    // Constants map directly to the stable C enum values
    const COMMAND_BUTTON_CLICKED = ffi::WXDEventTypeCEnum_WXD_EVENT_TYPE_COMMAND_BUTTON_CLICKED;
    const CLOSE_WINDOW = ffi::WXDEventTypeCEnum_WXD_EVENT_TYPE_CLOSE_WINDOW;
    const END_SESSION = ffi::WXDEventTypeCEnum_WXD_EVENT_TYPE_END_SESSION;
    const QUERY_END_SESSION = ffi::WXDEventTypeCEnum_WXD_EVENT_TYPE_QUERY_END_SESSION;
    const CHECKBOX = ffi::WXDEventTypeCEnum_WXD_EVENT_TYPE_CHECKBOX;
    const TEXT = ffi::WXDEventTypeCEnum_WXD_EVENT_TYPE_TEXT;
    const TEXT_ENTER = ffi::WXDEventTypeCEnum_WXD_EVENT_TYPE_TEXT_ENTER;
    const SIZE = ffi::WXDEventTypeCEnum_WXD_EVENT_TYPE_SIZE;
    const MENU = ffi::WXDEventTypeCEnum_WXD_EVENT_TYPE_MENU;
    // NEW: Menu event types
    const MENU_OPEN = ffi::WXDEventTypeCEnum_WXD_EVENT_TYPE_MENU_OPEN;
    const MENU_CLOSE = ffi::WXDEventTypeCEnum_WXD_EVENT_TYPE_MENU_CLOSE;
    const MENU_HIGHLIGHT = ffi::WXDEventTypeCEnum_WXD_EVENT_TYPE_MENU_HIGHLIGHT;
    const CONTEXT_MENU = ffi::WXDEventTypeCEnum_WXD_EVENT_TYPE_CONTEXT_MENU;
    const LEFT_DOWN = ffi::WXDEventTypeCEnum_WXD_EVENT_TYPE_LEFT_DOWN;
    const LEFT_UP = ffi::WXDEventTypeCEnum_WXD_EVENT_TYPE_LEFT_UP;
    const RIGHT_DOWN = ffi::WXDEventTypeCEnum_WXD_EVENT_TYPE_RIGHT_DOWN;
    const RIGHT_UP = ffi::WXDEventTypeCEnum_WXD_EVENT_TYPE_RIGHT_UP;
    const MIDDLE_DOWN = ffi::WXDEventTypeCEnum_WXD_EVENT_TYPE_MIDDLE_DOWN;
    const MIDDLE_UP = ffi::WXDEventTypeCEnum_WXD_EVENT_TYPE_MIDDLE_UP;
    const LEFT_DCLICK = ffi::WXDEventTypeCEnum_WXD_EVENT_TYPE_LEFT_DCLICK;
    const RIGHT_DCLICK = ffi::WXDEventTypeCEnum_WXD_EVENT_TYPE_RIGHT_DCLICK;
    const MIDDLE_DCLICK = ffi::WXDEventTypeCEnum_WXD_EVENT_TYPE_MIDDLE_DCLICK;
    const MOTION = ffi::WXDEventTypeCEnum_WXD_EVENT_TYPE_MOTION;
    const MOUSEWHEEL = ffi::WXDEventTypeCEnum_WXD_EVENT_TYPE_MOUSEWHEEL;
    const MAGNIFY = ffi::WXDEventTypeCEnum_WXD_EVENT_TYPE_MAGNIFY;
    /// Fired when the OS-level system colours/appearance change, e.g. switching
    /// between light and dark mode.
    const SYS_COLOUR_CHANGED = ffi::WXDEventTypeCEnum_WXD_EVENT_TYPE_SYS_COLOUR_CHANGED;
    /// Fired by a `FileSystemWatcher` for changes to a watched path.
    const FSWATCHER = ffi::WXDEventTypeCEnum_WXD_EVENT_TYPE_FSWATCHER;
    const ENTER_WINDOW = ffi::WXDEventTypeCEnum_WXD_EVENT_TYPE_ENTER_WINDOW;
    const LEAVE_WINDOW = ffi::WXDEventTypeCEnum_WXD_EVENT_TYPE_LEAVE_WINDOW;
    const KEY_DOWN = ffi::WXDEventTypeCEnum_WXD_EVENT_TYPE_KEY_DOWN;
    const KEY_UP = ffi::WXDEventTypeCEnum_WXD_EVENT_TYPE_KEY_UP;
    const CHAR = ffi::WXDEventTypeCEnum_WXD_EVENT_TYPE_CHAR;
    const CHAR_HOOK = ffi::WXDEventTypeCEnum_WXD_EVENT_TYPE_CHAR_HOOK;
    const INIT_DIALOG = ffi::WXDEventTypeCEnum_WXD_EVENT_TYPE_INIT_DIALOG;
    const COMMAND_RADIOBUTTON_SELECTED = ffi::WXDEventTypeCEnum_WXD_EVENT_TYPE_COMMAND_RADIOBUTTON_SELECTED;
    const COMMAND_RADIOBOX_SELECTED = ffi::WXDEventTypeCEnum_WXD_EVENT_TYPE_COMMAND_RADIOBOX_SELECTED;
    const COMMAND_LISTBOX_SELECTED = ffi::WXDEventTypeCEnum_WXD_EVENT_TYPE_COMMAND_LISTBOX_SELECTED;
    const COMMAND_CHOICE_SELECTED = ffi::WXDEventTypeCEnum_WXD_EVENT_TYPE_COMMAND_CHOICE_SELECTED;
    const COMMAND_COMBOBOX_SELECTED = ffi::WXDEventTypeCEnum_WXD_EVENT_TYPE_COMMAND_COMBOBOX_SELECTED;
    const COMMAND_COMBOBOX_DROPDOWN = ffi::WXDEventTypeCEnum_WXD_EVENT_TYPE_COMMAND_COMBOBOX_DROPDOWN;
    const COMMAND_COMBOBOX_CLOSEUP = ffi::WXDEventTypeCEnum_WXD_EVENT_TYPE_COMMAND_COMBOBOX_CLOSEUP;
    const COMMAND_CHECKLISTBOX_SELECTED = ffi::WXDEventTypeCEnum_WXD_EVENT_TYPE_COMMAND_CHECKLISTBOX_SELECTED;
    const COMMAND_LISTBOX_DOUBLECLICKED = ffi::WXDEventTypeCEnum_WXD_EVENT_TYPE_COMMAND_LISTBOX_DOUBLECLICKED;
    const COMMAND_TOGGLEBUTTON_CLICKED = ffi::WXDEventTypeCEnum_WXD_EVENT_TYPE_COMMAND_TOGGLEBUTTON_CLICKED;
    // ADDED: RearrangeList event type
    const COMMAND_REARRANGE_LIST = ffi::WXDEventTypeCEnum_WXD_EVENT_TYPE_COMMAND_REARRANGE_LIST;
    // ADDED: CollapsiblePane event type
    const COLLAPSIBLEPANE_CHANGED = ffi::WXDEventTypeCEnum_WXD_EVENT_TYPE_COLLAPSIBLEPANE_CHANGED;
    // ADDED: TreeCtrl event types
    const TREE_BEGIN_LABEL_EDIT = ffi::WXDEventTypeCEnum_WXD_EVENT_TYPE_TREE_BEGIN_LABEL_EDIT;
    const TREE_END_LABEL_EDIT = ffi::WXDEventTypeCEnum_WXD_EVENT_TYPE_TREE_END_LABEL_EDIT;
    const TREE_SEL_CHANGED = ffi::WXDEventTypeCEnum_WXD_EVENT_TYPE_TREE_SEL_CHANGED;
    const TREE_ITEM_ACTIVATED = ffi::WXDEventTypeCEnum_WXD_EVENT_TYPE_TREE_ITEM_ACTIVATED;
    // ADDED: TreeListCtrl event types
    const TREELIST_SELECTION_CHANGED = ffi::WXDEventTypeCEnum_WXD_EVENT_TYPE_TREELIST_SELECTION_CHANGED;
    const TREELIST_ITEM_CHECKED = ffi::WXDEventTypeCEnum_WXD_EVENT_TYPE_TREELIST_ITEM_CHECKED;
    const TREELIST_ITEM_ACTIVATED = ffi::WXDEventTypeCEnum_WXD_EVENT_TYPE_TREELIST_ITEM_ACTIVATED;
    const TREELIST_COLUMN_SORTED = ffi::WXDEventTypeCEnum_WXD_EVENT_TYPE_TREELIST_COLUMN_SORTED;
    const TREELIST_ITEM_EXPANDING = ffi::WXDEventTypeCEnum_WXD_EVENT_TYPE_TREELIST_ITEM_EXPANDING;
    const TREELIST_ITEM_EXPANDED = ffi::WXDEventTypeCEnum_WXD_EVENT_TYPE_TREELIST_ITEM_EXPANDED;
    // ADDED: Slider event type
    const SLIDER = ffi::WXDEventTypeCEnum_WXD_EVENT_TYPE_SLIDER;
    // ADDED: SpinCtrl event type
    const SPINCTRL = ffi::WXDEventTypeCEnum_WXD_EVENT_TYPE_SPINCTRL;
    // ADDED: SpinButton event types
    const SPIN_UP = ffi::WXDEventTypeCEnum_WXD_EVENT_TYPE_SPIN_UP;
    const SPIN_DOWN = ffi::WXDEventTypeCEnum_WXD_EVENT_TYPE_SPIN_DOWN;
    const SPIN = ffi::WXDEventTypeCEnum_WXD_EVENT_TYPE_SPIN;
    // ADDED: Notebook event types
    const NOTEBOOK_PAGE_CHANGED = ffi::WXDEventTypeCEnum_WXD_EVENT_TYPE_NOTEBOOK_PAGE_CHANGED;
    const NOTEBOOK_PAGE_CHANGING = ffi::WXDEventTypeCEnum_WXD_EVENT_TYPE_NOTEBOOK_PAGE_CHANGING;
    // ADDED: Splitter event types
    const SPLITTER_SASH_POS_CHANGED = ffi::WXDEventTypeCEnum_WXD_EVENT_TYPE_SPLITTER_SASH_POS_CHANGED;
    const SPLITTER_SASH_POS_CHANGING = ffi::WXDEventTypeCEnum_WXD_EVENT_TYPE_SPLITTER_SASH_POS_CHANGING;
    const SPLITTER_DOUBLECLICKED = ffi::WXDEventTypeCEnum_WXD_EVENT_TYPE_SPLITTER_DOUBLECLICKED;
    const SPLITTER_UNSPLIT = ffi::WXDEventTypeCEnum_WXD_EVENT_TYPE_SPLITTER_UNSPLIT;
    // ADDED: ListCtrl event types
    const LIST_ITEM_SELECTED = ffi::WXDEventTypeCEnum_WXD_EVENT_TYPE_LIST_ITEM_SELECTED;
    const LIST_ITEM_ACTIVATED = ffi::WXDEventTypeCEnum_WXD_EVENT_TYPE_LIST_ITEM_ACTIVATED;
    const LIST_COL_CLICK = ffi::WXDEventTypeCEnum_WXD_EVENT_TYPE_LIST_COL_CLICK;
    const LIST_BEGIN_LABEL_EDIT = ffi::WXDEventTypeCEnum_WXD_EVENT_TYPE_LIST_BEGIN_LABEL_EDIT;
    const LIST_END_LABEL_EDIT = ffi::WXDEventTypeCEnum_WXD_EVENT_TYPE_LIST_END_LABEL_EDIT;
    // ADDED: Additional ListCtrl event types
    const LIST_BEGIN_DRAG = ffi::WXDEventTypeCEnum_WXD_EVENT_TYPE_LIST_BEGIN_DRAG;
    const LIST_BEGIN_RDRAG = ffi::WXDEventTypeCEnum_WXD_EVENT_TYPE_LIST_BEGIN_RDRAG;
    const LIST_DELETE_ITEM = ffi::WXDEventTypeCEnum_WXD_EVENT_TYPE_LIST_DELETE_ITEM;
    const LIST_DELETE_ALL_ITEMS = ffi::WXDEventTypeCEnum_WXD_EVENT_TYPE_LIST_DELETE_ALL_ITEMS;
    const LIST_ITEM_DESELECTED = ffi::WXDEventTypeCEnum_WXD_EVENT_TYPE_LIST_ITEM_DESELECTED;
    const LIST_ITEM_FOCUSED = ffi::WXDEventTypeCEnum_WXD_EVENT_TYPE_LIST_ITEM_FOCUSED;
    const LIST_ITEM_MIDDLE_CLICK = ffi::WXDEventTypeCEnum_WXD_EVENT_TYPE_LIST_ITEM_MIDDLE_CLICK;
    const LIST_ITEM_RIGHT_CLICK = ffi::WXDEventTypeCEnum_WXD_EVENT_TYPE_LIST_ITEM_RIGHT_CLICK;
    const LIST_KEY_DOWN = ffi::WXDEventTypeCEnum_WXD_EVENT_TYPE_LIST_KEY_DOWN;
    const LIST_INSERT_ITEM = ffi::WXDEventTypeCEnum_WXD_EVENT_TYPE_LIST_INSERT_ITEM;
    const LIST_COL_RIGHT_CLICK = ffi::WXDEventTypeCEnum_WXD_EVENT_TYPE_LIST_COL_RIGHT_CLICK;
    const LIST_COL_BEGIN_DRAG = ffi::WXDEventTypeCEnum_WXD_EVENT_TYPE_LIST_COL_BEGIN_DRAG;
    // ADDED: ColourPickerCtrl event type
    const COLOURPICKER_CHANGED = ffi::WXDEventTypeCEnum_WXD_EVENT_TYPE_COLOURPICKER_CHANGED;
    // DatePicker Event
    const DATE_CHANGED = ffi::WXDEventTypeCEnum_WXD_EVENT_TYPE_DATE_CHANGED;
    // TimePicker Event
    const TIME_CHANGED = ffi::WXDEventTypeCEnum_WXD_EVENT_TYPE_TIME_CHANGED;
    // Treebook Events (match WXDEventTypeCEnum values)
    const TREEBOOK_PAGE_CHANGED = ffi::WXDEventTypeCEnum_WXD_EVENT_TYPE_TREEBOOK_PAGE_CHANGED;
    const TREEBOOK_PAGE_CHANGING = ffi::WXDEventTypeCEnum_WXD_EVENT_TYPE_TREEBOOK_PAGE_CHANGING;
    const TREEBOOK_NODE_EXPANDED = ffi::WXDEventTypeCEnum_WXD_EVENT_TYPE_TREEBOOK_NODE_EXPANDED;
    const TREEBOOK_NODE_COLLAPSED = ffi::WXDEventTypeCEnum_WXD_EVENT_TYPE_TREEBOOK_NODE_COLLAPSED;
    // ADDED: SearchCtrl Event Types
    const COMMAND_SEARCHCTRL_SEARCH_BTN = ffi::WXDEventTypeCEnum_WXD_EVENT_TYPE_COMMAND_SEARCHCTRL_SEARCH_BTN;
    const COMMAND_SEARCHCTRL_CANCEL_BTN = ffi::WXDEventTypeCEnum_WXD_EVENT_TYPE_COMMAND_SEARCHCTRL_CANCEL_BTN;
    const COMMAND_HYPERLINK = ffi::WXDEventTypeCEnum_WXD_EVENT_TYPE_COMMAND_HYPERLINK;
    const SPINCTRLDOUBLE = ffi::WXDEventTypeCEnum_WXD_EVENT_TYPE_SPINCTRLDOUBLE;
    // ADDED: Calendar Control Event Type
    const CALENDAR_SEL_CHANGED = ffi::WXDEventTypeCEnum_WXD_EVENT_TYPE_CALENDAR_SEL_CHANGED;
    // ADDED: Missing Calendar Control Event Types
    const CALENDAR_DOUBLECLICKED = ffi::WXDEventTypeCEnum_WXD_EVENT_TYPE_CALENDAR_DOUBLECLICKED;
    const CALENDAR_MONTH_CHANGED = ffi::WXDEventTypeCEnum_WXD_EVENT_TYPE_CALENDAR_MONTH_CHANGED;
    const CALENDAR_YEAR_CHANGED = ffi::WXDEventTypeCEnum_WXD_EVENT_TYPE_CALENDAR_YEAR_CHANGED;
    const CALENDAR_WEEKDAY_CLICKED = ffi::WXDEventTypeCEnum_WXD_EVENT_TYPE_CALENDAR_WEEKDAY_CLICKED;
    // ADDED: ScrollBar Events
    const SCROLL_TOP = ffi::WXDEventTypeCEnum_WXD_EVENT_TYPE_SCROLL_TOP;
    const SCROLL_BOTTOM = ffi::WXDEventTypeCEnum_WXD_EVENT_TYPE_SCROLL_BOTTOM;
    const SCROLL_LINEUP = ffi::WXDEventTypeCEnum_WXD_EVENT_TYPE_SCROLL_LINEUP;
    const SCROLL_LINEDOWN = ffi::WXDEventTypeCEnum_WXD_EVENT_TYPE_SCROLL_LINEDOWN;
    const SCROLL_PAGEUP = ffi::WXDEventTypeCEnum_WXD_EVENT_TYPE_SCROLL_PAGEUP;
    const SCROLL_PAGEDOWN = ffi::WXDEventTypeCEnum_WXD_EVENT_TYPE_SCROLL_PAGEDOWN;
    const SCROLL_THUMBTRACK = ffi::WXDEventTypeCEnum_WXD_EVENT_TYPE_SCROLL_THUMBTRACK;
    const SCROLL_THUMBRELEASE = ffi::WXDEventTypeCEnum_WXD_EVENT_TYPE_SCROLL_THUMBRELEASE;
    const SCROLL_CHANGED = ffi::WXDEventTypeCEnum_WXD_EVENT_TYPE_SCROLL_CHANGED;
    const FILE_PICKER_CHANGED = ffi::WXDEventTypeCEnum_WXD_EVENT_TYPE_FILEPICKER_CHANGED;
    const DIR_PICKER_CHANGED = ffi::WXDEventTypeCEnum_WXD_EVENT_TYPE_DIRPICKER_CHANGED;
    const FONT_PICKER_CHANGED = ffi::WXDEventTypeCEnum_WXD_EVENT_TYPE_FONTPICKER_CHANGED;

    const NOTIFICATION_MESSAGE_CLICK = ffi::WXDEventTypeCEnum_WXD_EVENT_TYPE_NOTIFICATION_MESSAGE_CLICK;
    const NOTIFICATION_MESSAGE_DISMISSED = ffi::WXDEventTypeCEnum_WXD_EVENT_TYPE_NOTIFICATION_MESSAGE_DISMISSED;
    const NOTIFICATION_MESSAGE_ACTION = ffi::WXDEventTypeCEnum_WXD_EVENT_TYPE_NOTIFICATION_MESSAGE_ACTION;

    // Media events - only available when media-ctrl feature is enabled
    #[cfg(feature = "media-ctrl")]
    const MEDIA_LOADED = ffi::WXDEventTypeCEnum_WXD_EVENT_TYPE_MEDIA_LOADED;
    #[cfg(feature = "media-ctrl")]
    const MEDIA_STOP = ffi::WXDEventTypeCEnum_WXD_EVENT_TYPE_MEDIA_STOP;
    #[cfg(feature = "media-ctrl")]
    const MEDIA_FINISHED = ffi::WXDEventTypeCEnum_WXD_EVENT_TYPE_MEDIA_FINISHED;
    #[cfg(feature = "media-ctrl")]
    const MEDIA_STATECHANGED = ffi::WXDEventTypeCEnum_WXD_EVENT_TYPE_MEDIA_STATECHANGED;
    #[cfg(feature = "media-ctrl")]
    const MEDIA_PLAY = ffi::WXDEventTypeCEnum_WXD_EVENT_TYPE_MEDIA_PLAY;
    #[cfg(feature = "media-ctrl")]
    const MEDIA_PAUSE = ffi::WXDEventTypeCEnum_WXD_EVENT_TYPE_MEDIA_PAUSE;

    const EVT_DATE_CHANGED = ffi::WXDEventTypeCEnum_WXD_EVENT_TYPE_DATE_CHANGED;

    const IDLE = ffi::WXDEventTypeCEnum_WXD_EVENT_TYPE_IDLE;

    // Drag and drop events
    const DROP_FILES = ffi::WXDEventTypeCEnum_WXD_EVENT_TYPE_DROP_FILES;

    const PAINT = ffi::WXDEventTypeCEnum_WXD_EVENT_TYPE_PAINT;

    const DESTROY = ffi::WXDEventTypeCEnum_WXD_EVENT_TYPE_DESTROY;

    // Additional window events
    const MOVE = ffi::WXDEventTypeCEnum_WXD_EVENT_TYPE_MOVE;
    const ERASE = ffi::WXDEventTypeCEnum_WXD_EVENT_TYPE_ERASE;
    const SET_FOCUS = ffi::WXDEventTypeCEnum_WXD_EVENT_TYPE_SET_FOCUS;
    const KILL_FOCUS = ffi::WXDEventTypeCEnum_WXD_EVENT_TYPE_KILL_FOCUS;
    const ACTIVATE = ffi::WXDEventTypeCEnum_WXD_EVENT_TYPE_ACTIVATE;

    // DataView events
    const DATAVIEW_SELECTION_CHANGED = ffi::WXDEventTypeCEnum_WXD_EVENT_TYPE_DATAVIEW_SELECTION_CHANGED;
    const DATAVIEW_ITEM_ACTIVATED = ffi::WXDEventTypeCEnum_WXD_EVENT_TYPE_DATAVIEW_ITEM_ACTIVATED;
    const DATAVIEW_ITEM_EDITING_STARTED = ffi::WXDEventTypeCEnum_WXD_EVENT_TYPE_DATAVIEW_ITEM_EDITING_STARTED;
    const DATAVIEW_ITEM_EDITING_DONE = ffi::WXDEventTypeCEnum_WXD_EVENT_TYPE_DATAVIEW_ITEM_EDITING_DONE;
    const DATAVIEW_ITEM_COLLAPSING = ffi::WXDEventTypeCEnum_WXD_EVENT_TYPE_DATAVIEW_ITEM_COLLAPSING;
    const DATAVIEW_ITEM_COLLAPSED = ffi::WXDEventTypeCEnum_WXD_EVENT_TYPE_DATAVIEW_ITEM_COLLAPSED;
    const DATAVIEW_ITEM_EXPANDING = ffi::WXDEventTypeCEnum_WXD_EVENT_TYPE_DATAVIEW_ITEM_EXPANDING;
    const DATAVIEW_ITEM_EXPANDED = ffi::WXDEventTypeCEnum_WXD_EVENT_TYPE_DATAVIEW_ITEM_EXPANDED;
    const DATAVIEW_COLUMN_HEADER_CLICK = ffi::WXDEventTypeCEnum_WXD_EVENT_TYPE_DATAVIEW_COLUMN_HEADER_CLICK;
    const DATAVIEW_COLUMN_HEADER_RIGHT_CLICK = ffi::WXDEventTypeCEnum_WXD_EVENT_TYPE_DATAVIEW_COLUMN_HEADER_RIGHT_CLICK;
    const DATAVIEW_COLUMN_SORTED = ffi::WXDEventTypeCEnum_WXD_EVENT_TYPE_DATAVIEW_COLUMN_SORTED;
    const DATAVIEW_COLUMN_REORDERED = ffi::WXDEventTypeCEnum_WXD_EVENT_TYPE_DATAVIEW_COLUMN_REORDERED;
    const DATAVIEW_ITEM_CONTEXT_MENU = ffi::WXDEventTypeCEnum_WXD_EVENT_TYPE_DATAVIEW_ITEM_CONTEXT_MENU;
    const DATAVIEW_ITEM_BEGIN_DRAG = ffi::WXDEventTypeCEnum_WXD_EVENT_TYPE_DATAVIEW_ITEM_BEGIN_DRAG;
    const DATAVIEW_ITEM_DROP_POSSIBLE = ffi::WXDEventTypeCEnum_WXD_EVENT_TYPE_DATAVIEW_ITEM_DROP_POSSIBLE;
    const DATAVIEW_ITEM_DROP = ffi::WXDEventTypeCEnum_WXD_EVENT_TYPE_DATAVIEW_ITEM_DROP;

    // ADDED: New TreeCtrl Event Types (complementing 22-25)
    const TREE_SEL_CHANGING = ffi::WXDEventTypeCEnum_WXD_EVENT_TYPE_TREE_SEL_CHANGING;
    const TREE_ITEM_COLLAPSING = ffi::WXDEventTypeCEnum_WXD_EVENT_TYPE_TREE_ITEM_COLLAPSING;
    const TREE_ITEM_COLLAPSED = ffi::WXDEventTypeCEnum_WXD_EVENT_TYPE_TREE_ITEM_COLLAPSED;
    const TREE_ITEM_EXPANDING = ffi::WXDEventTypeCEnum_WXD_EVENT_TYPE_TREE_ITEM_EXPANDING;
    const TREE_ITEM_EXPANDED = ffi::WXDEventTypeCEnum_WXD_EVENT_TYPE_TREE_ITEM_EXPANDED;
    const TREE_ITEM_RIGHT_CLICK = ffi::WXDEventTypeCEnum_WXD_EVENT_TYPE_TREE_ITEM_RIGHT_CLICK;
    const TREE_ITEM_MIDDLE_CLICK = ffi::WXDEventTypeCEnum_WXD_EVENT_TYPE_TREE_ITEM_MIDDLE_CLICK;
    const TREE_KEY_DOWN = ffi::WXDEventTypeCEnum_WXD_EVENT_TYPE_TREE_KEY_DOWN;
    const TREE_DELETE_ITEM = ffi::WXDEventTypeCEnum_WXD_EVENT_TYPE_TREE_DELETE_ITEM;
    const TREE_ITEM_MENU = ffi::WXDEventTypeCEnum_WXD_EVENT_TYPE_TREE_ITEM_MENU;
    const TREE_BEGIN_DRAG = ffi::WXDEventTypeCEnum_WXD_EVENT_TYPE_TREE_BEGIN_DRAG;
    const TREE_BEGIN_RDRAG = ffi::WXDEventTypeCEnum_WXD_EVENT_TYPE_TREE_BEGIN_RDRAG;
    const TREE_END_DRAG = ffi::WXDEventTypeCEnum_WXD_EVENT_TYPE_TREE_END_DRAG;
    const TREE_STATE_IMAGE_CLICK = ffi::WXDEventTypeCEnum_WXD_EVENT_TYPE_TREE_STATE_IMAGE_CLICK;

    // ToolBar Events
    const TOOL = ffi::WXDEventTypeCEnum_WXD_EVENT_TYPE_TOOL;
    const TOOL_ENTER = ffi::WXDEventTypeCEnum_WXD_EVENT_TYPE_TOOL_ENTER;

    // TreeCtrl Events
    const TREE_ITEM_GETTOOLTIP = ffi::WXDEventTypeCEnum_WXD_EVENT_TYPE_TREE_ITEM_GETTOOLTIP;

    // Generic events that might not fit a specific category or are widely used
    const ANY = ffi::WXDEventTypeCEnum_WXD_EVENT_TYPE_ANY;

    // Just a placeholder for bindgen to ensure the enum is c_int type, not c_uint instead.
    const INVALID = ffi::WXDEventTypeCEnum_WXD_EVENT_TYPE_INVALID;

    // Special event type for null/None, not a real wxWidgets event type
    const NONE = ffi::WXDEventTypeCEnum_WXD_EVENT_TYPE_NULL; // Assuming NULL is 0

    #[cfg(feature = "aui")]
    const AUI_NOTEBOOK_PAGE_CHANGING = ffi::WXDEventTypeCEnum_WXD_EVENT_TYPE_AUI_NOTEBOOK_PAGE_CHANGING;
    #[cfg(feature = "aui")]
    const AUI_NOTEBOOK_PAGE_CHANGED = ffi::WXDEventTypeCEnum_WXD_EVENT_TYPE_AUI_NOTEBOOK_PAGE_CHANGED;
    #[cfg(feature = "aui")]
    const AUI_NOTEBOOK_PAGE_CLOSE = ffi::WXDEventTypeCEnum_WXD_EVENT_TYPE_AUI_NOTEBOOK_PAGE_CLOSE;
    #[cfg(feature = "aui")]
    const AUI_NOTEBOOK_PAGE_CLOSED = ffi::WXDEventTypeCEnum_WXD_EVENT_TYPE_AUI_NOTEBOOK_PAGE_CLOSED;
    #[cfg(feature = "aui")]
    const AUI_NOTEBOOK_DRAG_DONE = ffi::WXDEventTypeCEnum_WXD_EVENT_TYPE_AUI_NOTEBOOK_DRAG_DONE;

    // AuiManager events
    #[cfg(feature = "aui")]
    const AUI_PANE_BUTTON = ffi::WXDEventTypeCEnum_WXD_EVENT_TYPE_AUI_PANE_BUTTON;
    #[cfg(feature = "aui")]
    const AUI_PANE_CLOSE = ffi::WXDEventTypeCEnum_WXD_EVENT_TYPE_AUI_PANE_CLOSE;
    #[cfg(feature = "aui")]
    const AUI_PANE_MAXIMIZE = ffi::WXDEventTypeCEnum_WXD_EVENT_TYPE_AUI_PANE_MAXIMIZE;
    #[cfg(feature = "aui")]
    const AUI_PANE_RESTORE = ffi::WXDEventTypeCEnum_WXD_EVENT_TYPE_AUI_PANE_RESTORE;
    #[cfg(feature = "aui")]
    const AUI_PANE_ACTIVATED = ffi::WXDEventTypeCEnum_WXD_EVENT_TYPE_AUI_PANE_ACTIVATED;
    #[cfg(feature = "aui")]
    const AUI_RENDER = ffi::WXDEventTypeCEnum_WXD_EVENT_TYPE_AUI_RENDER;

    // Timer event
    const TIMER = ffi::WXDEventTypeCEnum_WXD_EVENT_TYPE_TIMER;

    // StyledTextCtrl events - only available when stc feature is enabled
    #[cfg(feature = "stc")]
    const STC_CHANGE = ffi::WXDEventTypeCEnum_WXD_EVENT_TYPE_STC_CHANGE;
    #[cfg(feature = "stc")]
    const STC_STYLENEEDED = ffi::WXDEventTypeCEnum_WXD_EVENT_TYPE_STC_STYLENEEDED;
    #[cfg(feature = "stc")]
    const STC_CHARADDED = ffi::WXDEventTypeCEnum_WXD_EVENT_TYPE_STC_CHARADDED;
    #[cfg(feature = "stc")]
    const STC_SAVEPOINTREACHED = ffi::WXDEventTypeCEnum_WXD_EVENT_TYPE_STC_SAVEPOINTREACHED;
    #[cfg(feature = "stc")]
    const STC_SAVEPOINTLEFT = ffi::WXDEventTypeCEnum_WXD_EVENT_TYPE_STC_SAVEPOINTLEFT;
    #[cfg(feature = "stc")]
    const STC_ROMODIFYATTEMPT = ffi::WXDEventTypeCEnum_WXD_EVENT_TYPE_STC_ROMODIFYATTEMPT;
    #[cfg(feature = "stc")]
    const STC_DOUBLECLICK = ffi::WXDEventTypeCEnum_WXD_EVENT_TYPE_STC_DOUBLECLICK;
    #[cfg(feature = "stc")]
    const STC_UPDATEUI = ffi::WXDEventTypeCEnum_WXD_EVENT_TYPE_STC_UPDATEUI;
    #[cfg(feature = "stc")]
    const STC_MODIFIED = ffi::WXDEventTypeCEnum_WXD_EVENT_TYPE_STC_MODIFIED;
    #[cfg(feature = "stc")]
    const STC_MACRORECORD = ffi::WXDEventTypeCEnum_WXD_EVENT_TYPE_STC_MACRORECORD;
    #[cfg(feature = "stc")]
    const STC_MARGINCLICK = ffi::WXDEventTypeCEnum_WXD_EVENT_TYPE_STC_MARGINCLICK;
    #[cfg(feature = "stc")]
    const STC_NEEDSHOWN = ffi::WXDEventTypeCEnum_WXD_EVENT_TYPE_STC_NEEDSHOWN;
    #[cfg(feature = "stc")]
    const STC_PAINTED = ffi::WXDEventTypeCEnum_WXD_EVENT_TYPE_STC_PAINTED;
    #[cfg(feature = "stc")]
    const STC_USERLISTSELECTION = ffi::WXDEventTypeCEnum_WXD_EVENT_TYPE_STC_USERLISTSELECTION;
    #[cfg(feature = "stc")]
    const STC_DWELLSTART = ffi::WXDEventTypeCEnum_WXD_EVENT_TYPE_STC_DWELLSTART;
    #[cfg(feature = "stc")]
    const STC_DWELLEND = ffi::WXDEventTypeCEnum_WXD_EVENT_TYPE_STC_DWELLEND;
    #[cfg(feature = "stc")]
    const STC_START_DRAG = ffi::WXDEventTypeCEnum_WXD_EVENT_TYPE_STC_START_DRAG;
    #[cfg(feature = "stc")]
    const STC_DRAG_OVER = ffi::WXDEventTypeCEnum_WXD_EVENT_TYPE_STC_DRAG_OVER;
    #[cfg(feature = "stc")]
    const STC_DO_DROP = ffi::WXDEventTypeCEnum_WXD_EVENT_TYPE_STC_DO_DROP;
    #[cfg(feature = "stc")]
    const STC_ZOOM = ffi::WXDEventTypeCEnum_WXD_EVENT_TYPE_STC_ZOOM;
    #[cfg(feature = "stc")]
    const STC_HOTSPOT_CLICK = ffi::WXDEventTypeCEnum_WXD_EVENT_TYPE_STC_HOTSPOT_CLICK;
    #[cfg(feature = "stc")]
    const STC_HOTSPOT_DCLICK = ffi::WXDEventTypeCEnum_WXD_EVENT_TYPE_STC_HOTSPOT_DCLICK;
    #[cfg(feature = "stc")]
    const STC_CALLTIP_CLICK = ffi::WXDEventTypeCEnum_WXD_EVENT_TYPE_STC_CALLTIP_CLICK;
    #[cfg(feature = "stc")]
    const STC_AUTOCOMP_SELECTION = ffi::WXDEventTypeCEnum_WXD_EVENT_TYPE_STC_AUTOCOMP_SELECTION;
    #[cfg(feature = "stc")]
    const STC_INDICATOR_CLICK = ffi::WXDEventTypeCEnum_WXD_EVENT_TYPE_STC_INDICATOR_CLICK;
    #[cfg(feature = "stc")]
    const STC_INDICATOR_RELEASE = ffi::WXDEventTypeCEnum_WXD_EVENT_TYPE_STC_INDICATOR_RELEASE;
    #[cfg(feature = "stc")]
    const STC_AUTOCOMP_CANCELLED = ffi::WXDEventTypeCEnum_WXD_EVENT_TYPE_STC_AUTOCOMP_CANCELLED;
    #[cfg(feature = "stc")]
    const STC_AUTOCOMP_CHAR_DELETED = ffi::WXDEventTypeCEnum_WXD_EVENT_TYPE_STC_AUTOCOMP_CHAR_DELETED;

    // RichText events
    #[cfg(feature = "richtext")]
    const RICHTEXT_LEFT_CLICK = ffi::WXDEventTypeCEnum_WXD_EVENT_TYPE_RICHTEXT_LEFT_CLICK;
    #[cfg(feature = "richtext")]
    const RICHTEXT_RIGHT_CLICK = ffi::WXDEventTypeCEnum_WXD_EVENT_TYPE_RICHTEXT_RIGHT_CLICK;
    #[cfg(feature = "richtext")]
    const RICHTEXT_MIDDLE_CLICK = ffi::WXDEventTypeCEnum_WXD_EVENT_TYPE_RICHTEXT_MIDDLE_CLICK;
    #[cfg(feature = "richtext")]
    const RICHTEXT_LEFT_DCLICK = ffi::WXDEventTypeCEnum_WXD_EVENT_TYPE_RICHTEXT_LEFT_DCLICK;
    #[cfg(feature = "richtext")]
    const RICHTEXT_RETURN = ffi::WXDEventTypeCEnum_WXD_EVENT_TYPE_RICHTEXT_RETURN;
    #[cfg(feature = "richtext")]
    const RICHTEXT_CHARACTER = ffi::WXDEventTypeCEnum_WXD_EVENT_TYPE_RICHTEXT_CHARACTER;
    #[cfg(feature = "richtext")]
    const RICHTEXT_DELETE = ffi::WXDEventTypeCEnum_WXD_EVENT_TYPE_RICHTEXT_DELETE;
    #[cfg(feature = "richtext")]
    const RICHTEXT_CONTENT_INSERTED = ffi::WXDEventTypeCEnum_WXD_EVENT_TYPE_RICHTEXT_CONTENT_INSERTED;
    #[cfg(feature = "richtext")]
    const RICHTEXT_CONTENT_DELETED = ffi::WXDEventTypeCEnum_WXD_EVENT_TYPE_RICHTEXT_CONTENT_DELETED;
    #[cfg(feature = "richtext")]
    const RICHTEXT_STYLE_CHANGED = ffi::WXDEventTypeCEnum_WXD_EVENT_TYPE_RICHTEXT_STYLE_CHANGED;
    #[cfg(feature = "richtext")]
    const RICHTEXT_SELECTION_CHANGED = ffi::WXDEventTypeCEnum_WXD_EVENT_TYPE_RICHTEXT_SELECTION_CHANGED;
    #[cfg(feature = "richtext")]
    const RICHTEXT_STYLESHEET_CHANGING = ffi::WXDEventTypeCEnum_WXD_EVENT_TYPE_RICHTEXT_STYLESHEET_CHANGING;
    #[cfg(feature = "richtext")]
    const RICHTEXT_STYLESHEET_CHANGED = ffi::WXDEventTypeCEnum_WXD_EVENT_TYPE_RICHTEXT_STYLESHEET_CHANGED;
    #[cfg(feature = "richtext")]
    const RICHTEXT_STYLESHEET_REPLACING = ffi::WXDEventTypeCEnum_WXD_EVENT_TYPE_RICHTEXT_STYLESHEET_REPLACING;
    #[cfg(feature = "richtext")]
    const RICHTEXT_STYLESHEET_REPLACED = ffi::WXDEventTypeCEnum_WXD_EVENT_TYPE_RICHTEXT_STYLESHEET_REPLACED;

    // WebView event types - only available when webview feature is enabled
    #[cfg(feature = "webview")]
    const WEBVIEW_CREATED = ffi::WXDEventTypeCEnum_WXD_EVENT_TYPE_WEBVIEW_CREATED;
    #[cfg(feature = "webview")]
    const WEBVIEW_NAVIGATING = ffi::WXDEventTypeCEnum_WXD_EVENT_TYPE_WEBVIEW_NAVIGATING;
    #[cfg(feature = "webview")]
    const WEBVIEW_NAVIGATED = ffi::WXDEventTypeCEnum_WXD_EVENT_TYPE_WEBVIEW_NAVIGATED;
    #[cfg(feature = "webview")]
    const WEBVIEW_LOADED = ffi::WXDEventTypeCEnum_WXD_EVENT_TYPE_WEBVIEW_LOADED;
    #[cfg(feature = "webview")]
    const WEBVIEW_ERROR = ffi::WXDEventTypeCEnum_WXD_EVENT_TYPE_WEBVIEW_ERROR;
    #[cfg(feature = "webview")]
    const WEBVIEW_NEWWINDOW = ffi::WXDEventTypeCEnum_WXD_EVENT_TYPE_WEBVIEW_NEWWINDOW;
    #[cfg(feature = "webview")]
    const WEBVIEW_NEWWINDOW_FEATURES = ffi::WXDEventTypeCEnum_WXD_EVENT_TYPE_WEBVIEW_NEWWINDOW_FEATURES;
    #[cfg(feature = "webview")]
    const WEBVIEW_TITLE_CHANGED = ffi::WXDEventTypeCEnum_WXD_EVENT_TYPE_WEBVIEW_TITLE_CHANGED;
    #[cfg(feature = "webview")]
    const WEBVIEW_FULLSCREEN_CHANGED = ffi::WXDEventTypeCEnum_WXD_EVENT_TYPE_WEBVIEW_FULLSCREEN_CHANGED;
    #[cfg(feature = "webview")]
    const WEBVIEW_SCRIPT_MESSAGE_RECEIVED = ffi::WXDEventTypeCEnum_WXD_EVENT_TYPE_WEBVIEW_SCRIPT_MESSAGE_RECEIVED;
    #[cfg(feature = "webview")]
    const WEBVIEW_SCRIPT_RESULT = ffi::WXDEventTypeCEnum_WXD_EVENT_TYPE_WEBVIEW_SCRIPT_RESULT;
    #[cfg(feature = "webview")]
    const WEBVIEW_WINDOW_CLOSE_REQUESTED = ffi::WXDEventTypeCEnum_WXD_EVENT_TYPE_WEBVIEW_WINDOW_CLOSE_REQUESTED;
    #[cfg(feature = "webview")]
    const WEBVIEW_BROWSING_DATA_CLEARED = ffi::WXDEventTypeCEnum_WXD_EVENT_TYPE_WEBVIEW_BROWSING_DATA_CLEARED;
    #[cfg(feature = "webview")]
    const WEBVIEW_DOWNLOAD_REQUESTED = ffi::WXDEventTypeCEnum_WXD_EVENT_TYPE_WEBVIEW_DOWNLOAD_REQUESTED;

    // TaskBarIcon Event Types - platform-specific support

    // Taskbar event identifiers exposed by the generated bindings.
    // Runtime support is still platform-specific; Linux only exposes a subset
    // of these as native tray events.
    const TASKBAR_CLICK = ffi::WXDEventTypeCEnum_WXD_EVENT_TYPE_TASKBAR_CLICK;
    const TASKBAR_LEFT_DOWN = ffi::WXDEventTypeCEnum_WXD_EVENT_TYPE_TASKBAR_LEFT_DOWN;
    const TASKBAR_LEFT_UP = ffi::WXDEventTypeCEnum_WXD_EVENT_TYPE_TASKBAR_LEFT_UP;
    const TASKBAR_RIGHT_DOWN = ffi::WXDEventTypeCEnum_WXD_EVENT_TYPE_TASKBAR_RIGHT_DOWN;
    const TASKBAR_RIGHT_UP = ffi::WXDEventTypeCEnum_WXD_EVENT_TYPE_TASKBAR_RIGHT_UP;
    const TASKBAR_LEFT_DCLICK = ffi::WXDEventTypeCEnum_WXD_EVENT_TYPE_TASKBAR_LEFT_DCLICK;
    const TASKBAR_RIGHT_DCLICK = ffi::WXDEventTypeCEnum_WXD_EVENT_TYPE_TASKBAR_RIGHT_DCLICK;

    // Windows-only events
    #[cfg(target_os = "windows")]
    const TASKBAR_MOVE = ffi::WXDEventTypeCEnum_WXD_EVENT_TYPE_TASKBAR_MOVE;
    #[cfg(target_os = "windows")]
    const TASKBAR_BALLOON_TIMEOUT = ffi::WXDEventTypeCEnum_WXD_EVENT_TYPE_TASKBAR_BALLOON_TIMEOUT;
    #[cfg(target_os = "windows")]
    const TASKBAR_BALLOON_CLICK = ffi::WXDEventTypeCEnum_WXD_EVENT_TYPE_TASKBAR_BALLOON_CLICK;

    // Grid event types
    const GRID_CELL_LEFT_CLICK = ffi::WXDEventTypeCEnum_WXD_EVENT_TYPE_GRID_CELL_LEFT_CLICK;
    const GRID_CELL_RIGHT_CLICK = ffi::WXDEventTypeCEnum_WXD_EVENT_TYPE_GRID_CELL_RIGHT_CLICK;
    const GRID_CELL_LEFT_DCLICK = ffi::WXDEventTypeCEnum_WXD_EVENT_TYPE_GRID_CELL_LEFT_DCLICK;
    const GRID_CELL_RIGHT_DCLICK = ffi::WXDEventTypeCEnum_WXD_EVENT_TYPE_GRID_CELL_RIGHT_DCLICK;
    const GRID_LABEL_LEFT_CLICK = ffi::WXDEventTypeCEnum_WXD_EVENT_TYPE_GRID_LABEL_LEFT_CLICK;
    const GRID_LABEL_RIGHT_CLICK = ffi::WXDEventTypeCEnum_WXD_EVENT_TYPE_GRID_LABEL_RIGHT_CLICK;
    const GRID_LABEL_LEFT_DCLICK = ffi::WXDEventTypeCEnum_WXD_EVENT_TYPE_GRID_LABEL_LEFT_DCLICK;
    const GRID_LABEL_RIGHT_DCLICK = ffi::WXDEventTypeCEnum_WXD_EVENT_TYPE_GRID_LABEL_RIGHT_DCLICK;
    const GRID_CELL_CHANGED = ffi::WXDEventTypeCEnum_WXD_EVENT_TYPE_GRID_CELL_CHANGED;
    const GRID_SELECT_CELL = ffi::WXDEventTypeCEnum_WXD_EVENT_TYPE_GRID_SELECT_CELL;
    const GRID_EDITOR_SHOWN = ffi::WXDEventTypeCEnum_WXD_EVENT_TYPE_GRID_EDITOR_SHOWN;
    const GRID_EDITOR_HIDDEN = ffi::WXDEventTypeCEnum_WXD_EVENT_TYPE_GRID_EDITOR_HIDDEN;
    const GRID_EDITOR_CREATED = ffi::WXDEventTypeCEnum_WXD_EVENT_TYPE_GRID_EDITOR_CREATED;
    const GRID_CELL_BEGIN_DRAG = ffi::WXDEventTypeCEnum_WXD_EVENT_TYPE_GRID_CELL_BEGIN_DRAG;
    const GRID_ROW_SIZE = ffi::WXDEventTypeCEnum_WXD_EVENT_TYPE_GRID_ROW_SIZE;
    const GRID_COL_SIZE = ffi::WXDEventTypeCEnum_WXD_EVENT_TYPE_GRID_COL_SIZE;
    const GRID_RANGE_SELECTED = ffi::WXDEventTypeCEnum_WXD_EVENT_TYPE_GRID_RANGE_SELECTED;
    const GRID_TABBING = ffi::WXDEventTypeCEnum_WXD_EVENT_TYPE_GRID_TABBING;

    // PropertyGrid event types
    const PG_SELECTED = ffi::WXDEventTypeCEnum_WXD_EVENT_TYPE_PG_SELECTED;
    const PG_CHANGING = ffi::WXDEventTypeCEnum_WXD_EVENT_TYPE_PG_CHANGING;
    const PG_CHANGED = ffi::WXDEventTypeCEnum_WXD_EVENT_TYPE_PG_CHANGED;
    const PG_HIGHLIGHTED = ffi::WXDEventTypeCEnum_WXD_EVENT_TYPE_PG_HIGHLIGHTED;
    const PG_RIGHT_CLICK = ffi::WXDEventTypeCEnum_WXD_EVENT_TYPE_PG_RIGHT_CLICK;
    const PG_PAGE_CHANGED = ffi::WXDEventTypeCEnum_WXD_EVENT_TYPE_PG_PAGE_CHANGED;
    const PG_ITEM_COLLAPSED = ffi::WXDEventTypeCEnum_WXD_EVENT_TYPE_PG_ITEM_COLLAPSED;
    const PG_ITEM_EXPANDED = ffi::WXDEventTypeCEnum_WXD_EVENT_TYPE_PG_ITEM_EXPANDED;
    const PG_DOUBLE_CLICK = ffi::WXDEventTypeCEnum_WXD_EVENT_TYPE_PG_DOUBLE_CLICK;
    const PG_LABEL_EDIT_BEGIN = ffi::WXDEventTypeCEnum_WXD_EVENT_TYPE_PG_LABEL_EDIT_BEGIN;
    const PG_LABEL_EDIT_ENDING = ffi::WXDEventTypeCEnum_WXD_EVENT_TYPE_PG_LABEL_EDIT_ENDING;
    const PG_COL_BEGIN_DRAG = ffi::WXDEventTypeCEnum_WXD_EVENT_TYPE_PG_COL_BEGIN_DRAG;
    const PG_COL_DRAGGING = ffi::WXDEventTypeCEnum_WXD_EVENT_TYPE_PG_COL_DRAGGING;
    const PG_COL_END_DRAG = ffi::WXDEventTypeCEnum_WXD_EVENT_TYPE_PG_COL_END_DRAG;
}
}

impl EventType {
    fn is_recognized(self) -> bool {
        use bitflags::Flags;
        self.iter_equal_names().next().is_some() && self != EventType::NONE && self != EventType::INVALID
    }
}

/// Idle event processing modes
#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub enum IdleMode {
    /// Send idle events to all windows
    ProcessAll = 0,
    /// Send idle events only to windows that explicitly request them
    ProcessSpecified = 1,
}

/// Static methods for controlling idle event behavior
pub struct IdleEvent;

impl IdleEvent {
    /// Sets how wxWidgets will send idle events.
    ///
    /// # Arguments
    /// * `mode` - The idle processing mode
    ///
    /// # Example
    /// ```ignore
    /// use wxdragon::event::{IdleEvent, IdleMode};
    ///
    /// // Only send idle events to windows that request them
    /// IdleEvent::set_mode(IdleMode::ProcessSpecified);
    /// ```
    pub fn set_mode(mode: IdleMode) {
        unsafe {
            ffi::wxd_IdleEvent_SetMode(mode as i32);
        }
    }

    /// Gets the current idle event processing mode.
    pub fn get_mode() -> IdleMode {
        let mode = unsafe { ffi::wxd_IdleEvent_GetMode() };
        match mode {
            1 => IdleMode::ProcessSpecified,
            _ => IdleMode::ProcessAll,
        }
    }
}

/// Which axis a mouse wheel event occurred on.
#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub enum MouseWheelAxis {
    /// Regular up/down scroll wheel. The common case.
    Vertical,
    /// Horizontal scroll wheel, or a two-finger horizontal swipe on a trackpad.
    Horizontal,
}

impl MouseWheelAxis {
    fn from_raw(raw: i32) -> Self {
        match raw {
            1 => MouseWheelAxis::Horizontal,
            _ => MouseWheelAxis::Vertical,
        }
    }
}

// --- Simple Event Struct ---

/// Represents a wxWidgets event.
/// This struct is a lightweight wrapper around the raw `wxd_Event_t*` pointer.
/// It provides safe methods to access event details.
///
/// wxWidgets destroys the event once the handler returns, so an `Event` and the event
/// data that holds it only live for the call to the handler: the lifetime `'a` ends
/// with it. To keep something from the event, keep an owned value, such as an ID, a
/// position or a string, instead of the event itself.
///
/// ```compile_fail
/// use std::cell::Cell;
/// use std::rc::Rc;
/// use wxdragon::prelude::*;
///
/// fn keep_the_event(button: &Button) {
///     let saved: Rc<Cell<Option<Event>>> = Rc::new(Cell::new(None));
///     let s = saved.clone();
///     // Error: the event can't outlive the call to the handler.
///     button.on_click(move |e| s.set(Some(e.event.event)));
/// }
/// ```
#[derive(Debug, Clone, Copy)] // Raw pointers are Copy
pub struct Event<'a>(pub(crate) *mut ffi::wxd_Event_t, PhantomData<&'a ()>);

impl Event<'_> {
    /// Creates a new Event wrapper from a raw pointer.
    /// # Safety
    /// The pointer must be valid, or null for an empty event, for the whole of the
    /// lifetime the caller picks for the result.
    pub(crate) unsafe fn from_ptr(ptr: *mut ffi::wxd_Event_t) -> Self {
        Event(ptr, PhantomData)
    }

    /// Gets the raw pointer to the underlying wxWidgets event object.
    pub(crate) fn _as_ptr(&self) -> *mut ffi::wxd_Event_t {
        self.0
    }

    /// Checks if the underlying pointer is null.
    pub fn is_null(&self) -> bool {
        self.0.is_null()
    }

    /// Gets the ID of the event.
    pub fn get_id(&self) -> i32 {
        if self.0.is_null() {
            return ffi::WXD_ID_ANY as i32;
        }
        unsafe { ffi::wxd_Event_GetId(self.0) }
    }

    /// Gets the object (usually a window) that generated the event.
    pub fn get_event_object(&self) -> Option<Window> {
        let ptr = self.event_object_ptr();
        if ptr.is_null() {
            None
        } else {
            Some(unsafe { Window::from_ptr(ptr) })
        }
    }

    /// Raw pointer to the window that generated the event, or null.
    ///
    /// Only for identity comparisons (e.g. filtering `wxEVT_DESTROY` by source); unlike
    /// [`Self::get_event_object`] this neither looks up nor registers a `WindowHandle`.
    #[doc(hidden)]
    pub fn event_object_ptr(&self) -> *mut ffi::wxd_Window_t {
        if self.0.is_null() {
            return std::ptr::null_mut();
        }
        unsafe { ffi::wxd_Event_GetEventObject(self.0) }
    }

    /// Gets the event type.
    pub fn get_event_type(&self) -> Option<EventType> {
        if self.0.is_null() {
            return None;
        }
        #[allow(clippy::useless_conversion)]
        let event_type_c = unsafe { ffi::wxd_Event_GetEventType(self.0) } as WXDEventTypeCEnum;
        let evt = EventType::from_bits_retain(event_type_c);
        if !evt.is_recognized() {
            return None;
        }
        Some(evt)
    }

    /// Controls whether the event is processed further.
    pub fn skip(&self, skip: bool) {
        if self.0.is_null() {
            return;
        }
        unsafe { ffi::wxd_Event_Skip(self.0, skip) };
    }

    // --- Common Event Data Accessors ---

    /// Gets the string associated with a command event.
    pub fn get_string(&self) -> Option<String> {
        if self.0.is_null() {
            return None;
        }
        let len = unsafe { ffi::wxd_CommandEvent_GetString(self.0, std::ptr::null_mut(), 0) };
        if len < 0 {
            return None;
        }
        let mut buf = vec![0; len as usize + 1];
        unsafe { ffi::wxd_CommandEvent_GetString(self.0, buf.as_mut_ptr(), buf.len()) };
        Some(unsafe { CStr::from_ptr(buf.as_ptr()).to_string_lossy().to_string() })
    }

    /// Checks if a command event represents a "checked" state.
    pub fn is_checked(&self) -> Option<bool> {
        if self.0.is_null() {
            return None;
        }
        Some(unsafe { ffi::wxd_CommandEvent_IsChecked(self.0) })
    }

    /// Gets the mouse position associated with a mouse event.
    pub fn get_position(&self) -> Option<Point> {
        if self.0.is_null() {
            return None;
        }
        let c_point = unsafe { ffi::wxd_MouseEvent_GetPosition(self.0) };
        if c_point.x == -1 && c_point.y == -1 {
            None
        } else {
            Some(Point {
                x: c_point.x,
                y: c_point.y,
            })
        }
    }

    /// Gets the wheel rotation value associated with a mouse wheel event.
    /// Returns the wheel rotation amount in multiples of wheel delta.
    /// Positive values indicate forward/up scrolling, negative values indicate backward/down scrolling.
    pub fn get_wheel_rotation(&self) -> i32 {
        if self.0.is_null() {
            return 0;
        }
        unsafe { ffi::wxd_MouseEvent_GetWheelRotation(self.0) }
    }

    /// Gets the wheel delta value associated with a mouse wheel event.
    /// This is the basic unit of wheel rotation, typically 120 on most systems.
    /// The actual rotation can be calculated as get_wheel_rotation() / get_wheel_delta().
    pub fn get_wheel_delta(&self) -> i32 {
        if self.0.is_null() {
            return 120; // Default wheel delta
        }
        unsafe { ffi::wxd_MouseEvent_GetWheelDelta(self.0) }
    }

    /// Gets which axis a mouse wheel event occurred on. Vertical is the common case;
    /// horizontal happens with dedicated horizontal scroll wheels or two-finger trackpad
    /// panning.
    pub fn get_wheel_axis(&self) -> MouseWheelAxis {
        if self.0.is_null() {
            return MouseWheelAxis::Vertical;
        }
        MouseWheelAxis::from_raw(unsafe { ffi::wxd_MouseEvent_GetWheelAxis(self.0) })
    }

    /// Gets the magnification factor for a pinch-to-zoom (magnify) event, e.g. from a
    /// trackpad. Positive values mean zoom in, negative values mean zoom out.
    pub fn get_magnification(&self) -> f32 {
        if self.0.is_null() {
            return 0.0;
        }
        unsafe { ffi::wxd_MouseEvent_GetMagnification(self.0) }
    }

    /// Gets the key code associated with a key event. Compare against the
    /// `WXK_*` constants in [`crate::keycode`] for non-printable keys.
    pub fn get_key_code(&self) -> Option<i32> {
        if self.0.is_null() {
            return None;
        }
        let key_code = unsafe { ffi::wxd_KeyEvent_GetKeyCode(self.0) };
        if key_code == 0 { None } else { Some(key_code) }
    }

    /// Gets the key unicode value associated with a key event.
    pub fn get_unicode_key(&self) -> Option<i32> {
        if self.0.is_null() {
            return None;
        }
        let key_code = unsafe { ffi::wxd_KeyEvent_GetUnicodeKey(self.0) };
        if key_code == 0 { None } else { Some(key_code) }
    }

    /// Gets the platform's own code for the key of a key event, wrapping
    /// `wxKeyEvent::GetRawKeyCode`: the virtual key code on Windows, the GDK
    /// key value on GTK and the key code on macOS. `None` if this isn't a key
    /// event or the platform gave no code.
    pub fn get_raw_key_code(&self) -> Option<u32> {
        if self.0.is_null() {
            return None;
        }
        let key_code = unsafe { ffi::wxd_KeyEvent_GetRawKeyCode(self.0) };
        if key_code == 0 { None } else { Some(key_code) }
    }

    /// Gets the platform's own flags for a key event, wrapping
    /// `wxKeyEvent::GetRawKeyFlags`: `lParam` on Windows, whose bits 16 to 23
    /// hold the scan code, and the hardware key code on GTK. Unlike the key
    /// code, these identify a physical key whatever the keyboard layout.
    /// `None` only for a null event; any other event that isn't a key event
    /// gives `Some(0)`, since 0 is also valid flags for a key event.
    pub fn get_raw_key_flags(&self) -> Option<u32> {
        if self.0.is_null() {
            return None;
        }
        Some(unsafe { ffi::wxd_KeyEvent_GetRawKeyFlags(self.0) })
    }

    /// Gets the integer value associated with a command event.
    pub fn get_int(&self) -> Option<i32> {
        if self.0.is_null() {
            return None;
        }
        let int_val = unsafe { ffi::wxd_CommandEvent_GetInt(self.0) };
        if int_val == -1 { None } else { Some(int_val) }
    }

    /// Check if the Control key is pressed during this key event
    pub fn control_down(&self) -> bool {
        if self.0.is_null() {
            return false;
        }
        unsafe { ffi::wxd_KeyEvent_ControlDown(self.0) }
    }

    /// Check if the Shift key is pressed during this key event
    pub fn shift_down(&self) -> bool {
        if self.0.is_null() {
            return false;
        }
        unsafe { ffi::wxd_KeyEvent_ShiftDown(self.0) }
    }

    /// Check if the Alt key is pressed during this key event
    pub fn alt_down(&self) -> bool {
        if self.0.is_null() {
            return false;
        }
        unsafe { ffi::wxd_KeyEvent_AltDown(self.0) }
    }

    /// Check if the Meta key is pressed during this key event (Cmd on macOS, Windows key on Windows)
    pub fn meta_down(&self) -> bool {
        if self.0.is_null() {
            return false;
        }
        unsafe { ffi::wxd_KeyEvent_MetaDown(self.0) }
    }

    /// Check if the platform-specific command key is pressed (Cmd on macOS, Ctrl on Windows/Linux)
    pub fn cmd_down(&self) -> bool {
        if self.0.is_null() {
            return false;
        }
        unsafe { ffi::wxd_KeyEvent_CmdDown(self.0) }
    }

    /// Requests more idle events to be sent.
    /// This should only be called from an idle event handler.
    /// When `need_more` is true, the system will continue sending idle events.
    /// When false, idle events will stop until triggered by other activity.
    pub fn request_more(&self, need_more: bool) {
        if self.0.is_null() {
            return;
        }
        unsafe {
            ffi::wxd_IdleEvent_RequestMore(self.0, need_more);
        }
    }

    /// Returns true if more idle events have been requested.
    /// This can be used to check if the idle event handler requested more processing.
    pub fn more_requested(&self) -> bool {
        if self.0.is_null() {
            return false;
        }
        unsafe { ffi::wxd_IdleEvent_MoreRequested(self.0) }
    }

    /// Checks if an event can be vetoed.
    /// This works with all vetable events (close events, tree events, list events, etc.)
    /// to determine if the application can prevent the event's default action.
    /// Note: This method now uses the general veto system and works with all vetable events.
    pub fn can_veto(&self) -> bool {
        if self.0.is_null() {
            return false;
        }
        unsafe { ffi::wxd_Event_CanVeto(self.0) }
    }

    /// Vetos an event, preventing its default action.
    /// This should only be called if `can_veto()` returns true.
    /// Works with all vetable events (close events, tree events, list events, etc.).
    /// When called on a close event, it prevents the window from being closed.
    /// When called on other events, it prevents their respective default actions.
    /// The event handler should provide feedback to the user about why the action was cancelled.
    /// Note: This method now uses the general veto system and works with all vetable events.
    pub fn veto(&self) {
        if self.0.is_null() {
            return;
        }
        unsafe { ffi::wxd_Event_Veto(self.0) }
    }

    /// General method to check if any event was vetoed.
    /// Works with all vetable events (wxCloseEvent, wxNotifyEvent derivatives, etc.)
    pub fn is_vetoed(&self) -> bool {
        if self.0.is_null() {
            return false;
        }
        unsafe { ffi::wxd_Event_IsVetoed(self.0) }
    }

    /// Sets whether an event can be vetoed.
    /// This method only applies to events that support veto functionality.
    /// For wxCloseEvent: controls whether the close event can be cancelled
    /// For other vetable events: this method exists for API completeness but may not have effect
    /// as most other vetable events (derived from wxNotifyEvent) are always vetable
    pub fn set_can_veto(&self, can_veto: bool) {
        if self.0.is_null() {
            return;
        }
        unsafe { ffi::wxd_Event_SetCanVeto(self.0, can_veto) }
    }
}

type EventCallback = ReentrantCallback<Box<dyn FnMut(Event) + 'static>>;

// --- WxEvtHandler Trait ---

/// Event binding and unbinding for wxWidgets objects.
///
/// Each `FnMut` callback runs at most once at a time. If synchronous dispatch or
/// a nested event loop would re-enter the same callback, that invocation is
/// skipped with a warning, without consuming the nested event. Other callbacks
/// can still run, and the skipped invocation is not queued for later.
pub trait WxEvtHandler {
    /// Returns the raw event handler pointer for this widget.
    ///
    /// # Safety
    /// The caller must ensure the returned pointer is valid and not null.
    /// The pointer must point to a valid wxEvtHandler object that remains valid
    /// for the lifetime of this widget.
    unsafe fn get_event_handler_ptr(&self) -> *mut ffi::wxd_EvtHandler_t;

    // Internal implementation with crate visibility
    #[doc(hidden)]
    fn bind_internal<F>(&self, event_type: EventType, callback: F) -> EventToken
    where
        F: FnMut(Event) + 'static,
    {
        let handler_ptr = unsafe { self.get_event_handler_ptr() };
        if handler_ptr.is_null() {
            /* ... error handling ... */
            return EventToken::INVALID_TOKEN;
        }

        let boxed_callback: Box<dyn FnMut(Event) + 'static> = Box::new(callback);
        let user_data = Box::into_raw(Box::new(EventCallback::new(boxed_callback))) as *mut c_void;

        type TrampolineFn = unsafe extern "C" fn(*mut c_void, *mut c_void);
        let trampoline_ptr: TrampolineFn = rust_event_handler_trampoline;
        let trampoline_c_void = trampoline_ptr as *mut c_void;

        // use the callback closure pointer as the token identifier
        let token = EventToken::from(user_data as usize);

        let et = event_type.bits();
        unsafe { ffi::wxd_EvtHandler_Bind(handler_ptr, et, trampoline_c_void, user_data, token.into()) };

        token
    }

    /// Unbind a specific event handler by token.
    ///
    /// Returns `true` if the handler was found and removed, `false` otherwise.
    /// The handlers wxDragon binds for its own bookkeeping are never removed.
    ///
    /// # Example
    ///
    /// ```ignore
    /// let token = button.on_click(|_| println!("clicked"));
    /// // ... later ...
    /// button.unbind(token);  // Remove this specific handler
    /// ```
    fn unbind(&self, token: EventToken) -> bool {
        let handler_ptr = unsafe { self.get_event_handler_ptr() };
        if handler_ptr.is_null() || !token.is_valid() {
            return false;
        }

        unsafe { ffi::wxd_EvtHandler_Unbind(handler_ptr, token.into()) }
    }

    /// Unbind all event handlers currently attached to this handler.
    ///
    /// Returns the number of handlers removed. The handlers wxDragon binds for its
    /// own bookkeeping, such as the one that tells [`crate::window::WindowHandle`]
    /// the window was destroyed, stay bound and are not counted.
    fn unbind_all(&self) -> usize {
        let handler_ptr = unsafe { self.get_event_handler_ptr() };
        if handler_ptr.is_null() {
            return 0;
        }
        unsafe { ffi::wxd_EvtHandler_UnbindAll(handler_ptr) as usize }
    }

    // Internal implementation with ID support for tools and menu items
    #[doc(hidden)]
    fn bind_with_id_internal<F>(&self, event_type: EventType, id: i32, callback: F) -> EventToken
    where
        F: FnMut(Event) + 'static,
    {
        let handler_ptr = unsafe { self.get_event_handler_ptr() };
        if handler_ptr.is_null() {
            /* ... error handling ... */
            return EventToken::INVALID_TOKEN;
        }

        let boxed_callback: Box<dyn FnMut(Event) + 'static> = Box::new(callback);
        let user_data = Box::into_raw(Box::new(EventCallback::new(boxed_callback))) as *mut c_void;

        type TrampolineFn = unsafe extern "C" fn(*mut c_void, *mut c_void);
        let trampoline_ptr: TrampolineFn = rust_event_handler_trampoline;
        let trampoline_c_void = trampoline_ptr as *mut c_void;

        // use the callback closure pointer as the token identifier
        let token = EventToken::from(user_data as usize);

        let et = event_type.bits();
        unsafe { ffi::wxd_EvtHandler_BindWithId(handler_ptr, et, id, trampoline_c_void, user_data, token.into()) };

        token
    }
}

/// Binds a handler that wxDragon needs for as long as the window lives, such as the
/// `DESTROY` handler that invalidates a [`crate::window::WindowHandle`] or frees
/// per-widget data. [`WxEvtHandler::unbind`] and [`WxEvtHandler::unbind_all`] leave
/// it in place: it is released with the rest when the window is destroyed.
pub(crate) fn bind_lifetime_internal<H, F>(handler: &H, event_type: EventType, callback: F)
where
    H: WxEvtHandler + ?Sized,
    F: FnMut(Event) + 'static,
{
    let handler_ptr = unsafe { handler.get_event_handler_ptr() };
    if handler_ptr.is_null() {
        return;
    }

    let boxed_callback: Box<dyn FnMut(Event) + 'static> = Box::new(callback);
    let user_data = Box::into_raw(Box::new(EventCallback::new(boxed_callback))) as *mut c_void;

    type TrampolineFn = unsafe extern "C" fn(*mut c_void, *mut c_void);
    let trampoline_ptr: TrampolineFn = rust_event_handler_trampoline;
    let token = EventToken::from(user_data as usize);

    let et = event_type.bits();
    unsafe { ffi::wxd_EvtHandler_BindInternal(handler_ptr, et, trampoline_ptr as *mut c_void, user_data, token.into()) };
}

// --- FFI Trampoline & Drop Functions (Updated for Simple Event) ---

/// Trampoline function: Called by C++.
/// `user_data` points to checked, independently borrowed callback storage.
///
/// # Safety
/// This function is called from C++ code and must maintain the following invariants:
/// - `user_data` must be a valid pointer to the callback storage allocated by binding
/// - `event_ptr_cvoid` must be valid during the call, or null for an empty event
/// - The pointers must remain valid for the duration of this function call
/// - This function must not be called from multiple threads simultaneously
#[unsafe(no_mangle)]
pub unsafe extern "C" fn rust_event_handler_trampoline(user_data: *mut c_void, event_ptr_cvoid: *mut c_void) {
    if user_data.is_null() {
        /* ... error handling ... */
        return;
    }

    // Only shared access to the storage is allowed before checking for re-entry.
    // C++ defers its drop until all nested dispatches have returned.
    let callback = unsafe { &*(user_data as *const EventCallback) };
    callback.call("rust_event_handler_trampoline", (), |closure| {
        let safe_event = unsafe { Event::from_ptr(event_ptr_cvoid as *mut ffi::wxd_Event_t) };
        closure(safe_event);
    });
}

/// Function called by C++ to drop the Rust closure Box.
/// `ptr` points to the callback storage allocated by binding.
///
/// # Safety
/// This function is called from C++ code to clean up Rust callbacks.
/// - `ptr` must be a valid pointer to callback storage previously allocated by binding
/// - All invocations of the callback must have returned before it is dropped
/// - The pointer must not be used after this function returns
/// - This function must only be called once per pointer
#[unsafe(no_mangle)]
pub unsafe extern "C" fn drop_rust_event_closure_box(ptr: *mut c_void) {
    crate::utils::guard_ffi_callback("drop_rust_event_closure_box", (), || {
        if !ptr.is_null() {
            log::trace!("Dropping Rust event closure box at ptr: {ptr:?}");
            let _ = unsafe { Box::from_raw(ptr as *mut EventCallback) };
        }
    })
}

#[cfg(test)]
mod tests {
    use super::*;
    use crate::prelude::*;
    use crate::widgets::{Frame, Panel};
    use std::cell::{Cell, RefCell};
    use std::rc::Rc;

    // These trampolines use empty events and never access native wx state.
    #[test]
    fn reentrant_event_trampoline_skips_only_the_nested_invocation() {
        let calls = Rc::new(Cell::new(0));
        let calls_in_callback = calls.clone();
        let user_data = Rc::new(Cell::new(std::ptr::null_mut()));
        let user_data_in_callback = user_data.clone();
        let callback: Box<dyn FnMut(Event)> = Box::new(move |event| {
            assert!(event.is_null());
            calls_in_callback.set(calls_in_callback.get() + 1);
            unsafe { rust_event_handler_trampoline(user_data_in_callback.get(), std::ptr::null_mut()) };
        });
        let ptr = Box::into_raw(Box::new(EventCallback::new(callback))) as *mut c_void;
        user_data.set(ptr);
        unsafe {
            rust_event_handler_trampoline(ptr, std::ptr::null_mut());
            rust_event_handler_trampoline(ptr, std::ptr::null_mut());
            drop_rust_event_closure_box(ptr);
        }
        assert_eq!(calls.get(), 2);
    }

    #[test]
    fn reentrant_event_trampoline_releases_the_borrow_after_panic() {
        let calls = Rc::new(Cell::new(0));
        let calls_in_callback = calls.clone();
        let callback: Box<dyn FnMut(Event)> = Box::new(move |_| {
            calls_in_callback.set(calls_in_callback.get() + 1);
            if calls_in_callback.get() == 1 {
                panic!("callback panic must not poison the borrow");
            }
        });
        let ptr = Box::into_raw(Box::new(EventCallback::new(callback))) as *mut c_void;
        unsafe {
            rust_event_handler_trampoline(ptr, std::ptr::null_mut());
            rust_event_handler_trampoline(ptr, std::ptr::null_mut());
            drop_rust_event_closure_box(ptr);
        }
        assert_eq!(calls.get(), 2);
    }

    const NOT_RUN: u8 = 0;
    const STARTED: u8 = 1;
    const FINISHED: u8 = 2;

    /// Command id the dispatch tests bind and fire. Arbitrary, just not a stock wx id.
    const CMD_ID: i32 = 4321;

    /// Runs `body` against a fresh panel inside a wx main loop that a one-shot
    /// timer exits again (see the `window.rs` and `combobox.rs` tests). Panics
    /// in the init callback are swallowed by `crate::main`, so the body's
    /// progress is tracked: started-but-unfinished fails the test, never-started
    /// (wx could not initialise) only logs. Skipped on macOS, where the test
    /// thread is not the OS main thread.
    ///
    /// The body gets the panel rather than the frame on purpose: the loop's exit
    /// timer binds on the frame, and one of these tests calls `unbind_all`.
    fn with_panel(body: impl FnOnce(&Panel) + 'static) {
        let _gui_test = crate::app::GUI_TEST_LOCK.lock().unwrap();
        SystemOptions::set_option_by_int("msw.no-manifest-check", 1);
        let progress = Rc::new(Cell::new(NOT_RUN));
        let progress_in_loop = progress.clone();
        let timer_store: Rc<RefCell<Option<Timer<Frame>>>> = Rc::new(RefCell::new(None));
        let timer_store_clone = timer_store.clone();

        let res = crate::main(move |app| {
            let frame = Frame::builder().with_title("event dispatch test").build();
            let panel = Panel::builder(&frame).build();

            progress_in_loop.set(STARTED);
            body(&panel);
            progress_in_loop.set(FINISHED);

            let timer = Timer::new(&frame);
            let app_clone = app;
            let timer_store_cleanup = timer_store_clone.clone();
            timer.on_tick(move |_evt| {
                timer_store_cleanup.borrow_mut().take();
                app_clone.exit_main_loop();
            });
            timer.start(100, true);
            timer_store_clone.borrow_mut().replace(timer);
        });
        if let Err(e) = res {
            log::warn!("Test failed with error: {e:?}");
        }
        assert_ne!(progress.get(), STARTED, "test body panicked inside the wx main loop");
    }

    /// Binds a `CMD_ID` handler that records `tag` and then runs `extra`, which
    /// is where each test does its mid-dispatch bind or unbind.
    fn bind_recorder(
        panel: &Panel,
        log: &Rc<RefCell<Vec<&'static str>>>,
        tag: &'static str,
        mut extra: impl FnMut() + 'static,
    ) -> EventToken {
        let log = log.clone();
        panel.bind_with_id_internal(EventType::MENU, CMD_ID, move |_| {
            log.borrow_mut().push(tag);
            extra();
        })
    }

    #[cfg_attr(target_os = "macos", ignore)]
    #[test]
    fn a_handler_can_unbind_itself_during_dispatch() {
        with_panel(|panel| {
            let log = Rc::new(RefCell::new(Vec::new()));
            let own_token = Rc::new(Cell::new(EventToken::INVALID_TOKEN));

            let panel_copy = *panel;
            let token_for_closure = own_token.clone();
            let token = bind_recorder(panel, &log, "a", move || {
                panel_copy.unbind(token_for_closure.get());
            });
            own_token.set(token);
            bind_recorder(panel, &log, "b", || {});
            bind_recorder(panel, &log, "c", || {});

            panel.process_menu_command(CMD_ID);
            assert_eq!(*log.borrow(), ["a", "b", "c"], "the remaining handlers should still run");

            log.borrow_mut().clear();
            panel.process_menu_command(CMD_ID);
            assert_eq!(*log.borrow(), ["b", "c"], "the self-unbound handler should be gone");
        });
    }

    #[cfg_attr(target_os = "macos", ignore)]
    #[test]
    fn unbinding_a_later_handler_during_dispatch_skips_it() {
        with_panel(|panel| {
            let log = Rc::new(RefCell::new(Vec::new()));
            let b_token = Rc::new(Cell::new(EventToken::INVALID_TOKEN));

            let panel_copy = *panel;
            let token_for_closure = b_token.clone();
            bind_recorder(panel, &log, "a", move || {
                panel_copy.unbind(token_for_closure.get());
            });
            b_token.set(bind_recorder(panel, &log, "b", || {}));
            bind_recorder(panel, &log, "c", || {});

            panel.process_menu_command(CMD_ID);
            assert_eq!(*log.borrow(), ["a", "c"], "a handler unbound mid-dispatch must not run");
        });
    }

    #[cfg_attr(target_os = "macos", ignore)]
    #[test]
    fn binding_during_dispatch_waits_for_the_next_event() {
        with_panel(|panel| {
            let log = Rc::new(RefCell::new(Vec::new()));

            let panel_copy = *panel;
            let log_for_new = log.clone();
            let already_bound = Cell::new(false);
            bind_recorder(panel, &log, "a", move || {
                if already_bound.replace(true) {
                    return;
                }
                let log_inner = log_for_new.clone();
                panel_copy.bind_with_id_internal(EventType::MENU, CMD_ID, move |_| {
                    log_inner.borrow_mut().push("d");
                });
            });
            bind_recorder(panel, &log, "b", || {});

            panel.process_menu_command(CMD_ID);
            assert_eq!(*log.borrow(), ["a", "b"], "a handler bound mid-dispatch should not run yet");

            log.borrow_mut().clear();
            panel.process_menu_command(CMD_ID);
            assert_eq!(*log.borrow(), ["a", "b", "d"]);
        });
    }

    #[cfg_attr(target_os = "macos", ignore)]
    #[test]
    fn unbind_all_from_inside_a_handler_stops_the_dispatch() {
        with_panel(|panel| {
            let log = Rc::new(RefCell::new(Vec::new()));

            let panel_copy = *panel;
            bind_recorder(panel, &log, "a", move || {
                panel_copy.unbind_all();
            });
            bind_recorder(panel, &log, "b", || {});
            bind_recorder(panel, &log, "c", || {});

            panel.process_menu_command(CMD_ID);
            assert_eq!(*log.borrow(), ["a"], "handlers removed by unbind_all must not run");

            log.borrow_mut().clear();
            panel.process_menu_command(CMD_ID);
            assert!(log.borrow().is_empty(), "nothing should remain bound");
        });
    }
}
