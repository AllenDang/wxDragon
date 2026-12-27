//! Window-level events that are common to all widgets.

use crate::event::event_data::{KeyEventData, MouseEventData};
use crate::event::{Event, EventType};
use crate::geometry::Size;
use std::fmt::Debug;
use wxdragon_sys as ffi;

/// Base window events that are common to all widgets
#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub enum WindowEvent {
    // Mouse events
    LeftDown,
    LeftUp,
    RightDown,
    RightUp,
    MiddleDown,
    MiddleUp,
    /// The second press of a double-click; the first arrives as `LeftDown` as usual.
    LeftDoubleClick,
    RightDoubleClick,
    MiddleDoubleClick,
    Motion,
    MouseWheel,
    Magnify,
    EnterWindow,
    LeaveWindow,

    // Keyboard events
    KeyDown,
    KeyUp,
    Char,
    /// Fires on the window with focus and every ancestor before `KeyDown`
    /// reaches the focused control, so a frame can act on a key its
    /// children would otherwise consume. Skip the event to let it carry on.
    CharHook,

    // Window events
    Size,
    Move, // Now implemented in C++ layer
    Paint,
    Erase,     // Now implemented in C++ layer
    SetFocus,  // Now implemented in C++ layer
    KillFocus, // Now implemented in C++ layer
    Activate,  // Now implemented in C++ layer
    /// Sent by `init_dialog`, which a dialog calls as it's shown and macOS's preferences window
    /// calls on a page as it's built and each time the window comes to the front, so the page can
    /// show the current settings. Its default handler calls `TransferDataToWindow`.
    InitDialog,

    // Misc events
    Idle,
    Close,
    EndSession,
    QueryEndSession,
    Destroy,
}

/// Data for window events that can be converted to appropriate specific event type
#[derive(Debug)]
pub enum WindowEventData<'a> {
    MouseButton(MouseButtonEvent<'a>),
    MouseMotion(MouseMotionEvent<'a>),
    MouseEnter(MouseEnterEvent<'a>),
    MouseLeave(MouseLeaveEvent<'a>),
    Magnify(MagnifyEvent<'a>),
    Keyboard(KeyboardEvent<'a>),
    Size(WindowSizeEvent<'a>),
    Idle(IdleEventData<'a>),
    Activate(ActivateEventData<'a>),
    Session(SessionEventData<'a>),
    General(Event<'a>),
}

impl<'a> WindowEventData<'a> {
    /// Create a new WindowEventData from an Event, based on the event type
    pub fn new(event: Event<'a>) -> Self {
        // Replace the unsafe block with a direct call
        let win_event = event._as_ptr();
        if win_event.is_null() {
            return WindowEventData::General(event);
        }

        // Check for mouse button events
        if unsafe { wxdragon_sys::wxd_IsMouseButtonEvent(win_event) > 0 } {
            return WindowEventData::MouseButton(MouseButtonEvent::new(event));
        }

        // Check for mouse motion events
        if unsafe { wxdragon_sys::wxd_IsMouseMotionEvent(win_event) > 0 } {
            return WindowEventData::MouseMotion(MouseMotionEvent::new(event));
        }

        // Check for keyboard events
        if unsafe { wxdragon_sys::wxd_IsKeyboardEvent(win_event) > 0 } {
            return WindowEventData::Keyboard(KeyboardEvent::new(event));
        }

        // Check for size events and mouse enter/leave events
        if let Some(event_type) = event.get_event_type() {
            if event_type == EventType::SIZE {
                return WindowEventData::Size(WindowSizeEvent::new(event));
            } else if event_type == EventType::ENTER_WINDOW {
                return WindowEventData::MouseEnter(MouseEnterEvent::new(event));
            } else if event_type == EventType::LEAVE_WINDOW {
                return WindowEventData::MouseLeave(MouseLeaveEvent::new(event));
            } else if event_type == EventType::MAGNIFY {
                return WindowEventData::Magnify(MagnifyEvent::new(event));
            } else if event_type == EventType::IDLE {
                return WindowEventData::Idle(IdleEventData::new(event));
            } else if event_type == EventType::ACTIVATE {
                return WindowEventData::Activate(ActivateEventData::new(event));
            } else if event_type == EventType::END_SESSION || event_type == EventType::QUERY_END_SESSION {
                return WindowEventData::Session(SessionEventData::new(event));
            }
        }

        // Default to general event
        WindowEventData::General(event)
    }

    /// Skip this event, allowing it to propagate to parent handlers
    pub fn skip(&self, skip: bool) {
        match self {
            WindowEventData::MouseButton(event) => event.event.skip(skip),
            WindowEventData::MouseMotion(event) => event.event.skip(skip),
            WindowEventData::MouseEnter(event) => event.event.skip(skip),
            WindowEventData::MouseLeave(event) => event.event.skip(skip),
            WindowEventData::Magnify(event) => event.event.skip(skip),
            WindowEventData::Keyboard(event) => event.event.skip(skip),
            WindowEventData::Size(event) => event.event.skip(skip),
            WindowEventData::Idle(event) => event.event.skip(skip),
            WindowEventData::Activate(event) => event.event.skip(skip),
            WindowEventData::Session(event) => event.event.skip(skip),
            WindowEventData::General(event) => event.skip(skip),
        }
    }
}

/// Mouse button events (left/right/middle click, up/down)
#[derive(Debug)]
pub struct MouseButtonEvent<'a> {
    pub event: MouseEventData<'a>,
}

impl<'a> MouseButtonEvent<'a> {
    pub fn new(event: Event<'a>) -> Self {
        Self {
            event: MouseEventData::new(event),
        }
    }

    pub fn get_position(&self) -> Option<crate::geometry::Point> {
        self.event.get_position()
    }
}

/// Mouse motion events
#[derive(Debug)]
pub struct MouseMotionEvent<'a> {
    pub event: MouseEventData<'a>,
}

impl<'a> MouseMotionEvent<'a> {
    pub fn new(event: Event<'a>) -> Self {
        Self {
            event: MouseEventData::new(event),
        }
    }

    pub fn get_position(&self) -> Option<crate::geometry::Point> {
        self.event.get_position()
    }
}

/// Mouse enter events
#[derive(Debug)]
pub struct MouseEnterEvent<'a> {
    pub event: MouseEventData<'a>,
}

impl<'a> MouseEnterEvent<'a> {
    pub fn new(event: Event<'a>) -> Self {
        Self {
            event: MouseEventData::new(event),
        }
    }

    pub fn get_position(&self) -> Option<crate::geometry::Point> {
        self.event.get_position()
    }
}

/// Mouse leave events
#[derive(Debug)]
pub struct MouseLeaveEvent<'a> {
    pub event: MouseEventData<'a>,
}

impl<'a> MouseLeaveEvent<'a> {
    pub fn new(event: Event<'a>) -> Self {
        Self {
            event: MouseEventData::new(event),
        }
    }

    pub fn get_position(&self) -> Option<crate::geometry::Point> {
        self.event.get_position()
    }
}

/// Pinch-to-zoom (magnify) events, e.g. from a trackpad gesture.
#[derive(Debug)]
pub struct MagnifyEvent<'a> {
    pub event: MouseEventData<'a>,
}

impl<'a> MagnifyEvent<'a> {
    pub fn new(event: Event<'a>) -> Self {
        Self {
            event: MouseEventData::new(event),
        }
    }

    pub fn get_position(&self) -> Option<crate::geometry::Point> {
        self.event.get_position()
    }

    /// The magnification factor. Positive means zoom in, negative means zoom out.
    pub fn get_magnification(&self) -> f32 {
        self.event.get_magnification()
    }
}

/// Keyboard events
#[derive(Debug)]
pub struct KeyboardEvent<'a> {
    pub event: KeyEventData<'a>,
}

impl<'a> KeyboardEvent<'a> {
    pub fn new(event: Event<'a>) -> Self {
        Self {
            event: KeyEventData::new(event),
        }
    }

    pub fn get_key_code(&self) -> Option<i32> {
        self.event.get_key_code()
    }

    pub fn get_unicode_key(&self) -> Option<i32> {
        self.event.get_unicode_key()
    }

    /// See [`Event::get_raw_key_code`](crate::event::Event::get_raw_key_code).
    pub fn get_raw_key_code(&self) -> Option<u32> {
        self.event.get_raw_key_code()
    }

    /// See [`Event::get_raw_key_flags`](crate::event::Event::get_raw_key_flags).
    pub fn get_raw_key_flags(&self) -> Option<u32> {
        self.event.get_raw_key_flags()
    }

    /// Check if the Control key is pressed during this key event
    pub fn control_down(&self) -> bool {
        self.event.control_down()
    }

    /// Check if the Shift key is pressed during this key event
    pub fn shift_down(&self) -> bool {
        self.event.shift_down()
    }

    /// Check if the Alt key is pressed during this key event
    pub fn alt_down(&self) -> bool {
        self.event.alt_down()
    }

    /// Check if the Meta key is pressed during this key event (Cmd on macOS, Windows key on Windows)
    pub fn meta_down(&self) -> bool {
        self.event.meta_down()
    }

    /// Check if the platform-specific command key is pressed (Cmd on macOS, Ctrl on Windows/Linux)
    pub fn cmd_down(&self) -> bool {
        self.event.cmd_down()
    }
}

/// Window size events
#[derive(Debug)]
pub struct WindowSizeEvent<'a> {
    pub event: Event<'a>,
}

impl<'a> WindowSizeEvent<'a> {
    pub fn new(event: Event<'a>) -> Self {
        Self { event }
    }

    pub fn get_size(&self) -> Option<Size> {
        if self.event.is_null() {
            return None;
        }
        let c_size = unsafe { ffi::wxd_SizeEvent_GetSize(self.event.0) };
        if c_size.width == -1 && c_size.height == -1 {
            return None;
        }
        Some(Size {
            width: c_size.width,
            height: c_size.height,
        })
    }
}

/// Idle events
#[derive(Debug)]
pub struct IdleEventData<'a> {
    pub event: Event<'a>,
}

impl<'a> IdleEventData<'a> {
    pub fn new(event: Event<'a>) -> Self {
        Self { event }
    }

    /// Request more idle events to be sent.
    /// When `need_more` is true, the system will continue sending idle events.
    /// When false, idle events will stop until triggered by other activity.
    pub fn request_more(&self, need_more: bool) {
        self.event.request_more(need_more);
    }

    /// Returns true if more idle events have been requested.
    pub fn more_requested(&self) -> bool {
        self.event.more_requested()
    }
}

/// Activate events (window gaining or losing focus at the OS level)
#[derive(Debug)]
pub struct ActivateEventData<'a> {
    pub event: Event<'a>,
}

/// Data for application/session termination events.
#[derive(Debug)]
pub struct SessionEventData<'a> {
    pub event: Event<'a>,
}

impl<'a> SessionEventData<'a> {
    pub fn new(event: Event<'a>) -> Self {
        Self { event }
    }

    /// Returns whether this event can be vetoed.
    pub fn can_veto(&self) -> bool {
        self.event.can_veto()
    }

    /// Prevents the session termination from proceeding.
    pub fn veto(&self) {
        self.event.veto();
    }
}

impl<'a> ActivateEventData<'a> {
    pub fn new(event: Event<'a>) -> Self {
        Self { event }
    }

    /// Returns true if the window is being activated, false if deactivated.
    pub fn is_active(&self) -> bool {
        if self.event.is_null() {
            return false;
        }
        unsafe { wxdragon_sys::wxd_ActivateEvent_IsActive(self.event._as_ptr()) }
    }
}

// Use the macro to implement the trait
crate::implement_window_category_event_handlers!(
    WindowEvents, WindowEvent, WindowEventData,
    LeftDown => mouse_left_down, EventType::LEFT_DOWN,
    LeftUp => mouse_left_up, EventType::LEFT_UP,
    RightDown => mouse_right_down, EventType::RIGHT_DOWN,
    RightUp => mouse_right_up, EventType::RIGHT_UP,
    MiddleDown => mouse_middle_down, EventType::MIDDLE_DOWN,
    MiddleUp => mouse_middle_up, EventType::MIDDLE_UP,
    LeftDoubleClick => mouse_left_double_click, EventType::LEFT_DCLICK,
    RightDoubleClick => mouse_right_double_click, EventType::RIGHT_DCLICK,
    MiddleDoubleClick => mouse_middle_double_click, EventType::MIDDLE_DCLICK,
    Motion => mouse_motion, EventType::MOTION,
    MouseWheel => mouse_wheel, EventType::MOUSEWHEEL,
    Magnify => magnify, EventType::MAGNIFY,
    EnterWindow => mouse_enter, EventType::ENTER_WINDOW,
    LeaveWindow => mouse_leave, EventType::LEAVE_WINDOW,
    KeyDown => key_down, EventType::KEY_DOWN,
    KeyUp => key_up, EventType::KEY_UP,
    Char => char, EventType::CHAR,
    CharHook => char_hook, EventType::CHAR_HOOK,
    Size => size, EventType::SIZE,
    Move => move_event, EventType::MOVE,
    Paint => paint, EventType::PAINT,
    Erase => erase_background, EventType::ERASE,
    SetFocus => set_focus, EventType::SET_FOCUS,
    KillFocus => kill_focus, EventType::KILL_FOCUS,
    Activate => activate, EventType::ACTIVATE,
    InitDialog => init_dialog, EventType::INIT_DIALOG,
    Idle => idle, EventType::IDLE,
    Close => close, EventType::CLOSE_WINDOW,
    EndSession => end_session, EventType::END_SESSION,
    QueryEndSession => query_end_session, EventType::QUERY_END_SESSION,
    Destroy => destroy, EventType::DESTROY
);
