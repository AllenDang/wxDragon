//! TaskBarIcon event types and data structures
//!
//! **Note**: This module is only available on Windows and Linux platforms where TaskBarIcon events are supported.
//!
//! ## Platform Support
//!
//! TaskBarIcon events have different levels of support across platforms:
//!
//! - **Windows**: Full support for all events including mouse movements, clicks, double-clicks, and balloon tooltips
//! - **Linux**: Limited support - tray activation is available, but GTK does not provide a
//!   distinct native double-click event for status icons
//! - **macOS**: ❌ Not supported - macOS uses menu-based interaction only
//!
//! ## Usage
//!
//! For maximum cross-platform compatibility, use the `popup_menu()` method to show context menus
//! rather than relying on mouse events. `on_left_down()` is available on Windows and Linux,
//! and `on_left_double_click()` is available on both platforms, although on Linux it is
//! synthesized from repeated tray activations rather than delivered as a native GTK event.
//!
//! ## Example
//!
//! ```rust,no_run
//! use wxdragon::prelude::*;
//!
//! let taskbar = TaskBarIcon::builder().build();
//!
//! // Cross-platform events (Windows and Linux)
//! taskbar.on_left_down(|_| {
//!     println!("Left click on taskbar icon");
//! });
//!
//! // Windows-only events (conditional compilation)
//! #[cfg(target_os = "windows")]
//! taskbar.on_balloon_click(|_| {
//!     println!("Balloon tooltip clicked");
//! });
//! ```
//!
//! # Platform Support
//!
//! TaskBarIcon events have different levels of support across platforms:
//!
//! ## Windows
//! - Full support for all mouse events (move, up/down, double-click)
//! - Balloon tooltip events (timeout, click)
//!
//! ## Linux/GTK
//! - Reliable support for click/activation and popup menu
//! - No distinct native double-click event for tray icons in wxGTK
//! - `on_left_double_click()` is synthesized from two close `on_left_down()` activations
//! - No mouse up/move events, no balloon events
//!
//! ## macOS
//! - No mouse events (uses menu-based approach)
//! - Events may not fire on macOS - use `CreatePopupMenu` instead
//!
//! For maximum compatibility, use `CreatePopupMenu` for menu handling rather than relying on mouse events.

#![cfg(any(target_os = "windows", target_os = "linux"))]

use crate::event::Event;
use crate::event::event_data::MouseEventData;
use crate::geometry::Point;

/// Event types specific to TaskBarIcon widgets
#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub enum TaskBarIconEvent {
    /// Left mouse button pressed on the taskbar icon (Windows, Linux)
    LeftDown,
    /// Left mouse button double-clicked on the taskbar icon (Windows, synthesized on Linux)
    LeftDoubleClick,

    // Windows-only events
    #[cfg(target_os = "windows")]
    /// Mouse movement over the taskbar icon (Windows only)
    Move,
    #[cfg(target_os = "windows")]
    /// Left mouse button released on the taskbar icon (Windows only)
    LeftUp,
    #[cfg(target_os = "windows")]
    /// Right mouse button pressed on the taskbar icon (Windows only)
    RightDown,
    #[cfg(target_os = "windows")]
    /// Right mouse button released on the taskbar icon (Windows only)
    RightUp,
    #[cfg(target_os = "windows")]
    /// Right mouse button double-clicked on the taskbar icon (Windows only)
    RightDoubleClick,
    #[cfg(target_os = "windows")]
    /// Balloon tooltip timeout (Windows only)
    BalloonTimeout,
    #[cfg(target_os = "windows")]
    /// Balloon tooltip clicked (Windows only)
    BalloonClick,
}

// Event conversion methods are handled by the implement_widget_local_event_handlers macro

/// Data associated with TaskBarIcon events
#[derive(Debug)]
pub struct TaskBarIconEventData<'a> {
    pub event: MouseEventData<'a>,
}

impl<'a> TaskBarIconEventData<'a> {
    pub fn new(event: Event<'a>) -> Self {
        Self {
            event: MouseEventData::new(event),
        }
    }

    /// Create from a raw Event if it's a taskbar event
    pub fn from_event(event: Event<'a>) -> Option<Self> {
        // The macro handles event type validation, so we can create the event data directly
        Some(Self::new(event))
    }

    /// Get the mouse position for the event
    pub fn get_position(&self) -> Option<Point> {
        self.event.get_position()
    }
}
