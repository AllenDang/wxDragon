#[cfg(target_os = "windows")]
use crate::accessible::{AccRole, AccState, Accessible};
use crate::accessible_table::{AccessibleElement, AccessibleRow, FfiElements, to_ffi_index};
use crate::event::{EventType, WxEvtHandler};
use crate::font::Font;
use crate::geometry::{Point, Size};
use crate::sizers::WxSizer;
use std::cell::RefCell;
use std::collections::{HashMap, HashSet};
use std::ffi::CStr;
use std::sync::atomic::{AtomicU64, Ordering};
use wxdragon_sys as ffi;

// ============================================================================
// WindowHandle: Safe, Copy-able handle to wxWidgets windows
// ============================================================================

/// Counter for generating unique handle IDs
static NEXT_HANDLE_ID: AtomicU64 = AtomicU64::new(1);

thread_local! {
    /// Maps handle IDs to raw window pointers
    static WINDOW_REGISTRY: RefCell<HashMap<u64, *mut ffi::wxd_Window_t>> =
        RefCell::new(HashMap::new());
    /// Reverse mapping: pointer address to handle ID (for destroy callback lookup)
    static REVERSE_REGISTRY: RefCell<HashMap<usize, u64>> =
        RefCell::new(HashMap::new());
    /// Handles whose window has been asked to destroy itself and is waiting for wxWidgets
    /// to delete it. They stay valid until then, but are not destroyed a second time.
    static DESTROY_REQUESTED: RefCell<HashSet<u64>> = RefCell::new(HashSet::new());
}

/// A safe, Copy-able handle to a wxWidgets window.
///
/// Unlike raw pointers, `WindowHandle` automatically tracks when the underlying
/// window is destroyed (via wxEVT_DESTROY) and returns `None` from `get_ptr()`
/// after destruction. This prevents use-after-free bugs.
///
/// # Example
/// ```ignore
/// let button = Button::builder(&frame).build();
///
/// // WindowHandle is Copy - no clone needed for closures!
/// button.bind_click(move |_| {
///     // Safe: if button was destroyed, this is a no-op
///     button.set_label("Clicked!");
/// });
///
/// frame.destroy();
/// assert!(!button.is_valid()); // Handle knows window is gone
/// ```
#[derive(Clone, Copy, PartialEq, Eq, Hash, Debug, Default)]
pub struct WindowHandle(u64);

impl WindowHandle {
    /// Returns the handle for a window pointer, registering it for destroy notification
    /// the first time the pointer is seen.
    ///
    /// Every live window has at most one registry entry and one destroy callback, so
    /// calling this repeatedly for the same pointer (for example from
    /// `Event::get_event_object` or `MenuItem::from_ptr`) returns the same handle instead
    /// of growing the registry. A window whose destruction has already started is not
    /// registered: its `wxEVT_DESTROY` has already been sent, so the entry could never be
    /// removed. The returned handle is invalid in that case.
    ///
    /// # Safety
    /// The caller must ensure `ptr` points to a valid wxWindow that hasn't been destroyed.
    pub(crate) fn new(ptr: *mut ffi::wxd_Window_t) -> Self {
        if ptr.is_null() {
            return WindowHandle(0); // Invalid handle for null pointers
        }

        if let Some(existing) = Self::from_ptr(ptr) {
            return existing;
        }

        if unsafe { ffi::wxd_Window_IsBeingDeleted(ptr) } {
            return WindowHandle(0);
        }

        let handle_id = NEXT_HANDLE_ID.fetch_add(1, Ordering::SeqCst);

        // Register in both directions for O(1) lookup either way
        WINDOW_REGISTRY.with(|r| r.borrow_mut().insert(handle_id, ptr));
        REVERSE_REGISTRY.with(|r| r.borrow_mut().insert(ptr as usize, handle_id));

        // Bind destroy event using existing event infrastructure
        // This closure runs when wxWidgets destroys the window (by any cause)
        let window = Window(WindowHandle(handle_id));
        // Bind a destroy event handler _on the window itself_.
        // wxWidgets bubbles destroy events from children up to parents, so without
        // filtering we would mistakenly invalidate the parent when any child is
        // destroyed.  Only invalidate the handle when the event's object matches the
        // tracked window pointer. The raw event object is compared directly rather than
        // through `get_event_object()` so this runs no registry lookups during teardown.
        crate::event::bind_lifetime_internal(&window, EventType::DESTROY, move |event| {
            if event.event_object_ptr() == ptr {
                Self::invalidate(handle_id);
            }
        });

        WindowHandle(handle_id)
    }

    /// Get the raw pointer if the window is still valid, `None` if destroyed.
    #[inline]
    pub fn get_ptr(&self) -> Option<*mut ffi::wxd_Window_t> {
        if self.0 == 0 {
            return None;
        }
        WINDOW_REGISTRY.with(|r| r.borrow().get(&self.0).copied())
    }

    /// Check if the underlying window is still valid (not destroyed).
    #[inline]
    pub fn is_valid(&self) -> bool {
        self.get_ptr().is_some()
    }

    /// Idempotently destroys the underlying window exactly once.
    ///
    /// `wxd_Window_Destroy` defers the actual C++ deletion (via
    /// `wxPendingDelete`/`CallAfter`), processed later at idle time - the
    /// `wxEVT_DESTROY`-driven invalidation in [`Self::new`] does NOT fire
    /// synchronously. So if this were called twice before the event loop
    /// reaches idle (e.g. from two `Clone`s of the same widget being dropped
    /// back-to-back), the underlying pointer would be queued for deletion
    /// twice - a double-free once wxWidgets processes its pending-delete list.
    ///
    /// This method closes that race by recording the request, so a second call
    /// through any handle sharing this id does nothing. The handle itself stays
    /// valid until the window's `wxEVT_DESTROY` has been handled, since the
    /// window is still alive until then: a destroy handler can still compare
    /// its event object with the window. Returns `false` (no-op) if the window
    /// is already gone or already asked to destroy itself.
    pub(crate) fn destroy(&self) -> bool {
        let Some(ptr) = self.get_ptr() else {
            return false;
        };
        if !DESTROY_REQUESTED.with(|requested| requested.borrow_mut().insert(self.0)) {
            return false;
        }
        unsafe { ffi::wxd_Window_Destroy(ptr) };
        true
    }

    /// Internal: Remove handle from registry (called when window is destroyed)
    fn invalidate(handle_id: u64) {
        DESTROY_REQUESTED.with(|requested| requested.borrow_mut().remove(&handle_id));
        WINDOW_REGISTRY.with(|r| {
            if let Some(ptr) = r.borrow_mut().remove(&handle_id) {
                log::trace!("WindowHandle::invalidate id={handle_id} ptr={ptr:p}");
                REVERSE_REGISTRY.with(|rr| {
                    rr.borrow_mut().remove(&(ptr as usize));
                });
            }
        });
    }

    /// Look up an existing handle by pointer address.
    /// Returns None if no handle exists for this pointer.
    pub(crate) fn from_ptr(ptr: *mut ffi::wxd_Window_t) -> Option<Self> {
        if ptr.is_null() {
            return None;
        }
        REVERSE_REGISTRY.with(|r| r.borrow().get(&(ptr as usize)).map(|&id| WindowHandle(id)))
    }
}

// Forward declare the new FFI functions until they're auto-generated by bindgen
unsafe extern "C" {
    unsafe fn wxd_Window_FindWindowByName(
        window: *mut ffi::wxd_Window_t,
        name: *const std::os::raw::c_char,
    ) -> *mut ffi::wxd_Window_t;
    unsafe fn wxd_Window_FindWindowById(window: *mut ffi::wxd_Window_t, id: std::os::raw::c_int) -> *mut ffi::wxd_Window_t;
    #[cfg(target_os = "windows")]
    unsafe fn wxd_Window_MSWDisableComposited(window: *mut ffi::wxd_Window_t);
    #[cfg(target_os = "macos")]
    unsafe fn wxd_Window_SetAccessibilityHelp(window: *mut ffi::wxd_Window_t, help: *const std::os::raw::c_char);
    #[cfg(target_os = "macos")]
    unsafe fn wxd_Window_SetAccessibilityValue(window: *mut ffi::wxd_Window_t, value: *const std::os::raw::c_char);
    #[cfg(target_os = "macos")]
    pub(crate) unsafe fn wxd_App_ActivateMac();
    #[cfg(target_os = "macos")]
    unsafe fn wxd_Window_SetRepresentedFilename(window: *mut ffi::wxd_Window_t, path: *const std::os::raw::c_char);
}

/// Marshals `s` to a C string and passes it to a `(window, *const c_char)` FFI setter.
/// Shared by the platform arms of the `set_accessibility_*` string setters.
fn set_accessibility_string(
    handle: *mut ffi::wxd_Window_t,
    s: &str,
    setter: unsafe extern "C" fn(*mut ffi::wxd_Window_t, *const std::os::raw::c_char),
) {
    let c_string = std::ffi::CString::new(s).unwrap_or_default();
    unsafe { setter(handle, c_string.as_ptr()) };
}

// Use the widget_style_enum macro to define ExtraWindowStyle
crate::widget_style_enum!(
    name: ExtraWindowStyle,
    doc: "Extra window style flags that control special window behaviors beyond standard styles.",
    variants: {
        ValidateRecursively: ffi::WXD_WS_EX_VALIDATE_RECURSIVELY, "Enable recursive validation - validation will be applied to child windows as well. This is the default behavior on most platforms.",
        BlockEvents: ffi::WXD_WS_EX_BLOCK_EVENTS, "Block all events from being processed in this window. Events are still generated but are not delivered to the window's event handlers.",
        Transient: ffi::WXD_WS_EX_TRANSIENT, "Mark this window as transient for its parent. This is primarily used for dialogs and popup windows.",
        ContextHelp: ffi::WXD_WS_EX_CONTEXTHELP, "Enable context help for this window. Shows a question mark cursor when hovering over the window.",
        ProcessIdle: ffi::WXD_WS_EX_PROCESS_IDLE, "Process idle events for this window. When IdleMode is set to ProcessSpecified, only windows with this flag receive idle events. This is essential for async integration with idle event processing.",
        ProcessUiUpdates: ffi::WXD_WS_EX_PROCESS_UI_UPDATES, "Process UI update events for this window. Similar to ProcessIdle but for UI update events."
    },
    default_variant: ValidateRecursively
);

// Use the widget_style_enum macro to define WindowStyle
crate::widget_style_enum!(
    name: WindowStyle,
    doc: "Standard window style flags that control fundamental window behaviors and appearance according to wxWidgets 3.3.0.",
    variants: {
        Border: ffi::WXD_WS_BORDER, "The window has a thin-line border.",
        Child: ffi::WXD_WS_CHILD, "The window is a child window. Cannot have a menu bar and cannot be used with Popup style.",
        ClipChildren: ffi::WXD_WS_CLIPCHILDREN, "Excludes the area occupied by child windows when drawing occurs within the parent window.",
        ClipSiblings: ffi::WXD_WS_CLIPSIBLINGS, "Clips child windows relative to each other to prevent overlap drawing issues.",
        Disabled: ffi::WXD_WS_DISABLED, "The window is initially disabled and cannot receive user input.",
        Group: ffi::WXD_WS_GROUP, "The window is the first control of a group of controls for dialog navigation.",
        Maximize: ffi::WXD_WS_MAXIMIZE, "The window is initially maximized.",
        MaximizeBox: ffi::WXD_WS_MAXIMIZEBOX, "The window has a maximize button. Cannot be combined with ContextHelp extra style.",
        Minimize: ffi::WXD_WS_MINIMIZE, "The window is initially minimized.",
        MinimizeBox: ffi::WXD_WS_MINIMIZEBOX, "The window has a minimize button. Cannot be combined with ContextHelp extra style.",
        Overlapped: ffi::WXD_WS_OVERLAPPED, "The window is an overlapped window with a title bar and border.",
        Popup: ffi::WXD_WS_POPUP, "The window is a pop-up window. Cannot be used with Child style.",
        SysMenu: ffi::WXD_WS_SYSMENU, "The window has a system menu on its title bar. Caption style must also be specified.",
        TabStop: ffi::WXD_WS_TABSTOP, "The window can receive keyboard focus when the user presses the TAB key.",
        ThickFrame: ffi::WXD_WS_THICKFRAME, "The window has a sizing border.",
        Visible: ffi::WXD_WS_VISIBLE, "The window is initially visible.",
        VScroll: ffi::WXD_WS_VSCROLL, "The window has a vertical scroll bar."
    },
    default_variant: Overlapped
);

impl WindowStyle {
    /// Alias for `Child` - marks the window as a child window.
    pub const CHILD_WINDOW: WindowStyle = WindowStyle::Child;

    /// Alias for `Minimize` - the window is initially minimized/iconified.
    pub const ICONIC: WindowStyle = WindowStyle::Minimize;

    /// Alias for `ThickFrame` - the window has a sizing border.
    pub const SIZE_BOX: WindowStyle = WindowStyle::ThickFrame;

    /// Alias for `Overlapped` - the window is an overlapped window with title bar and border.
    pub const TILED: WindowStyle = WindowStyle::Overlapped;
}

/// Background style for windows, affecting how background painting is handled.
#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub enum BackgroundStyle {
    /// The background is erased automatically by the system.
    /// This is the default for most controls and is suitable for most cases.
    Erase,
    /// The background is erased by the system as in Erase, but using the
    /// current background color instead of the default one.
    System,
    /// The background is not erased automatically, and the application
    /// is responsible for painting the entire background in its paint handler.
    /// This is optimal for custom drawing and animation as it prevents flicker.
    Paint,
    /// Similar to Paint, but the background is filled with the background colour
    /// before calling the paint event handler.
    Colour,
}

impl BackgroundStyle {
    /// Convert to the raw FFI value
    pub fn to_raw(&self) -> i32 {
        match self {
            BackgroundStyle::Erase => wxdragon_sys::WXD_BG_STYLE_ERASE as i32,
            BackgroundStyle::System => wxdragon_sys::WXD_BG_STYLE_SYSTEM as i32,
            BackgroundStyle::Paint => wxdragon_sys::WXD_BG_STYLE_PAINT as i32,
            BackgroundStyle::Colour => wxdragon_sys::WXD_BG_STYLE_COLOUR as i32,
        }
    }

    /// Create from raw FFI value
    pub fn from_raw(value: i32) -> Self {
        match value as i64 {
            v if v == wxdragon_sys::WXD_BG_STYLE_ERASE => BackgroundStyle::Erase,
            v if v == wxdragon_sys::WXD_BG_STYLE_SYSTEM => BackgroundStyle::System,
            v if v == wxdragon_sys::WXD_BG_STYLE_PAINT => BackgroundStyle::Paint,
            v if v == wxdragon_sys::WXD_BG_STYLE_COLOUR => BackgroundStyle::Colour,
            _ => BackgroundStyle::System, // Default fallback
        }
    }
}

/// A non-owning, `Copy` reference to any wxWidgets window.
///
/// This is what APIs such as [`Event::get_event_object`](crate::event::Event::get_event_object),
/// [`WxWidget::get_parent`] or `Notebook::get_page` return. Like the concrete widget types it is
/// backed by a [`WindowHandle`], so once the underlying window is destroyed every method becomes a
/// no-op (and [`Window::as_ptr`] returns null) instead of touching freed memory.
#[derive(Clone, Copy, PartialEq, Eq, Hash)]
pub struct Window(WindowHandle);

impl std::fmt::Debug for Window {
    fn fmt(&self, f: &mut std::fmt::Formatter<'_>) -> std::fmt::Result {
        f.debug_struct("Window").field("ptr", &self.as_ptr()).finish()
    }
}

impl Window {
    /// Creates a new Window wrapper from a raw pointer.
    /// # Safety
    /// The caller must ensure the pointer is null or points to a live wxWindow.
    /// This is typically called internally by concrete widget constructors.
    pub(crate) unsafe fn from_ptr(ptr: *mut ffi::wxd_Window_t) -> Self {
        Self(WindowHandle::new(ptr))
    }

    /// Returns the raw underlying pointer, or null if the window has been destroyed.
    /// Temporary: Made public for FFI callbacks until safe event handling is done.
    pub fn as_ptr(&self) -> *mut ffi::wxd_Window_t {
        self.0.get_ptr().unwrap_or(std::ptr::null_mut())
    }

    /// Returns the [`WindowHandle`] backing this window.
    pub fn window_handle(&self) -> WindowHandle {
        self.0
    }

    /// Checks if the window is null or has been destroyed.
    pub fn is_null(&self) -> bool {
        !self.0.is_valid()
    }

    /// Sets the window's sizer.
    /// Takes ownership of the Sizer object (caller should `std::mem::forget` it).
    /// `delete_old_sizer`: If true, the previous sizer (if any) is deleted.
    pub fn set_sizer(&self, sizer: impl WxSizer, delete_old_sizer: bool) {
        let window_ptr = self.handle_ptr();
        let sizer_ptr = sizer.as_sizer_ptr(); // Get pointer before potential forget
        if !window_ptr.is_null() && !sizer_ptr.is_null() {
            // Forget the Rust wrapper BEFORE passing pointer ownership to C++
            std::mem::forget(sizer);
            unsafe {
                ffi::wxd_Window_SetSizer(window_ptr, sizer_ptr, delete_old_sizer);
            }
        }
        // Sizer ownership is transferred to C++.
    }

    /// Sets the window's sizer and calls `Fit()` on the window.
    /// Takes ownership of the Sizer object (caller should `std::mem::forget` it).
    /// `delete_old_sizer`: If true, the previous sizer (if any) is deleted.
    pub fn set_sizer_and_fit(&self, sizer: impl WxSizer, delete_old_sizer: bool) {
        let window_ptr = self.handle_ptr();
        let sizer_ptr = sizer.as_sizer_ptr(); // Get pointer before potential forget
        if !window_ptr.is_null() && !sizer_ptr.is_null() {
            // Forget the Rust wrapper BEFORE passing pointer ownership to C++
            std::mem::forget(sizer);
            unsafe {
                ffi::wxd_Window_SetSizerAndFit(window_ptr, sizer_ptr, delete_old_sizer);
            }
        }
        // Sizer ownership is transferred to C++.
    }
}

/// Trait for common wxWidget operations.
pub trait WxWidget: std::any::Any {
    /// Returns the raw underlying window pointer.
    /// Unsafe because the lifetime is not tied to self.
    /// Primarily for internal use or passing back to FFI.
    ///
    /// Note: For widgets using WindowHandle internally, this returns
    /// `None` (as null pointer) if the window has been destroyed.
    fn handle_ptr(&self) -> *mut ffi::wxd_Window_t;

    /// Check if this widget is still valid (not destroyed).
    ///
    /// Returns `true` if the underlying wxWidgets window exists and can be used.
    /// Returns `false` if the window has been destroyed (by explicit destroy()
    /// call, parent destruction, or any other means).
    ///
    /// # Example
    /// ```ignore
    /// let button = Button::builder(&frame).build();
    /// assert!(button.is_valid());
    ///
    /// frame.destroy();
    /// assert!(!button.is_valid()); // Button was destroyed with frame
    /// ```
    fn is_valid(&self) -> bool {
        // Default implementation: check if pointer is non-null
        // Widgets using WindowHandle will override this
        !self.handle_ptr().is_null()
    }

    /// Returns the window ID for this widget.
    fn get_id(&self) -> i32 {
        let handle = self.handle_ptr();
        if handle.is_null() {
            ffi::WXD_ID_ANY as i32 // Return ID_ANY if handle is null
        } else {
            // Call the new C API function to get the real ID
            unsafe { ffi::wxd_Window_GetId(handle) }
        }
    }

    /// Adjusts the window size to fit its contents or its sizer.
    fn fit(&self) {
        let handle = self.handle_ptr();
        if !handle.is_null() {
            unsafe { ffi::wxd_Window_Fit(handle) };
        }
    }

    /// Forces the window to recalculate its layout using its sizer.
    /// This is called when the window size changes to update the positions
    /// and sizes of child widgets according to the sizer constraints.
    fn layout(&self) {
        let handle = self.handle_ptr();
        if !handle.is_null() {
            unsafe { ffi::wxd_Window_Layout(handle) };
        }
    }

    /// Gets the window's sizer-calculated best size.
    fn get_best_size(&self) -> crate::geometry::Size {
        let handle = self.handle_ptr();
        if handle.is_null() {
            crate::geometry::Size { width: -1, height: -1 }
        } else {
            let c_size = unsafe { ffi::wxd_Window_GetBestSize(handle) };
            crate::geometry::Size {
                width: c_size.width,
                height: c_size.height,
            }
        }
    }

    /// Shows or hides the widget.
    fn show(&self, show: bool) {
        let handle = self.handle_ptr();
        if !handle.is_null() {
            unsafe { ffi::wxd_Window_Show(handle, show) };
        }
    }

    /// Sets the window's background color.
    fn set_background_color(&self, color: crate::color::Colour) {
        let window_ptr = self.handle_ptr();
        if !window_ptr.is_null() {
            unsafe {
                ffi::wxd_Window_SetBackgroundColor(window_ptr, color.into());
            }
        }
    }

    /// Sets the background style for the window.
    ///
    /// The background style determines how the window's background is painted:
    /// - `BackgroundStyle::Erase`: Default behavior, background erased automatically
    /// - `BackgroundStyle::System`: Background erased with current background color  
    /// - `BackgroundStyle::Paint`: No automatic background erasing, app handles it
    /// - `BackgroundStyle::Colour`: Background filled with background color before paint
    ///
    /// For smooth custom drawing and animations, use `BackgroundStyle::Paint`.
    fn set_background_style(&self, style: BackgroundStyle) {
        let window_ptr = self.handle_ptr();
        if !window_ptr.is_null() {
            unsafe {
                ffi::wxd_Window_SetBackgroundStyle(window_ptr, style.to_raw());
            }
        }
    }

    /// Gets the background style for the window.
    fn get_background_style(&self) -> BackgroundStyle {
        let window_ptr = self.handle_ptr();
        if !window_ptr.is_null() {
            let raw_style = unsafe { ffi::wxd_Window_GetBackgroundStyle(window_ptr) };
            BackgroundStyle::from_raw(raw_style)
        } else {
            BackgroundStyle::System // Default fallback
        }
    }

    /// Sets the window's minimum size.
    fn set_min_size(&self, size: crate::geometry::Size) {
        let window_ptr = self.handle_ptr();
        if !window_ptr.is_null() {
            unsafe { ffi::wxd_Window_SetMinSize(window_ptr, size.into()) };
        }
    }

    /// Refreshes the window, optionally erasing the background and specifying a rectangle.
    fn refresh(&self, erase_background: bool, rect: Option<&crate::geometry::Rect>) {
        let window_ptr = self.handle_ptr();
        if !window_ptr.is_null() {
            let c_rect_storage: wxdragon_sys::wxd_Rect;
            let c_rect_ptr: *const wxdragon_sys::wxd_Rect;
            if let Some(r_borrowed) = rect {
                // Need to convert from &crate::base::Rect to wxdragon_sys::wxd_Rect
                // Assuming crate::base::Rect has an into() or from() for wxdragon_sys::wxd_Rect
                // or we construct it manually if fields are compatible.
                // Let's assume Rect has x, y, width, height and `into()` exists
                c_rect_storage = (*r_borrowed).into();
                c_rect_ptr = &c_rect_storage as *const _;
            } else {
                c_rect_ptr = std::ptr::null();
            }
            unsafe {
                // Ensure eraseBackground is passed as int (0 or 1)
                ffi::wxd_Window_Refresh(window_ptr, if erase_background { 1 } else { 0 }, c_rect_ptr);
            }
        }
    }

    /// Repaints all invalid areas of the window immediately.
    ///
    /// This function forces an immediate repaint of any areas marked as invalid
    /// by previous calls to `refresh()`. Unlike `refresh()` which only marks
    /// areas as needing repaint, `update()` causes the paint event to be processed
    /// immediately rather than waiting for the next event loop iteration.
    ///
    /// This is typically used when you need to ensure the window is redrawn
    /// before continuing with other operations, such as during animation or
    /// progress display.
    ///
    /// # Example
    /// ```ignore
    /// // Mark the window as needing repaint
    /// window.refresh(true, None);
    /// // Force immediate repaint
    /// window.update();
    /// ```
    fn update(&self) {
        let window_ptr = self.handle_ptr();
        if !window_ptr.is_null() {
            unsafe {
                ffi::wxd_Window_Update(window_ptr);
            }
        }
    }

    /// Sets the tooltip string for this widget.
    fn set_tooltip(&self, tip: &str) {
        let handle = self.handle_ptr();
        if !handle.is_null() {
            match std::ffi::CString::new(tip) {
                Ok(c_tip) => unsafe {
                    ffi::wxd_Window_SetToolTip(handle, c_tip.as_ptr());
                },
                Err(_) => {
                    // Handle CString creation error, perhaps log it or do nothing
                    // For now, do nothing if the string can't be converted (e.g., contains null bytes)
                }
            }
        }
    }

    /// Explicitly destroys the underlying wxWidgets object.
    /// After calling this, the widget wrapper should not be used further.
    /// This is useful for dynamically creating and destroying widgets.
    fn destroy(&self) {
        let handle = self.handle_ptr();
        if !handle.is_null() {
            // It's important that the Rust wrapper doesn't try to access
            // the object after this. The object will be scheduled for deletion.
            unsafe { ffi::wxd_Window_Destroy(handle) };
            // Note: We might want to nullify the internal pointer in the specific widget's struct
            // if the struct allows mutable access to itself after destroy is called, though
            // typically after destroy(), the Rust wrapper instance should be dropped or not used.
        }
    }

    fn set_font(&self, font: &Font) {
        unsafe {
            ffi::wxd_Window_SetFont(self.handle_ptr(), font.as_ptr());
        }
    }

    /// Gets the font currently used for this widget.
    ///
    /// Returns `Some(Font)` if a valid font is found, or `None` if no font is set or the widget handle is invalid.
    fn get_font(&self) -> Option<crate::font::Font> {
        let handle = self.handle_ptr();
        if handle.is_null() {
            return None;
        }

        let font_ptr = unsafe { ffi::wxd_Window_GetFont(handle) };
        if font_ptr.is_null() {
            return None;
        }

        // Create a Font object that takes ownership of the returned font pointer
        Some(unsafe { crate::font::Font::from_ptr(font_ptr, true) })
    }

    /// Gets the sizer currently assigned to this widget.
    ///
    /// Returns `Some(Sizer)` if a sizer is assigned, or `None` if no sizer is set or the widget handle is invalid.
    /// The returned sizer is a wrapper around the existing sizer - no ownership is transferred.
    fn get_sizer(&self) -> Option<crate::sizers::Sizer> {
        let handle = self.handle_ptr();
        if handle.is_null() {
            return None;
        }

        let sizer_ptr = unsafe { ffi::wxd_Window_GetSizer(handle) };
        if sizer_ptr.is_null() {
            return None;
        }

        // Create a Sizer wrapper around the existing sizer pointer
        // Note: This does not take ownership - the sizer is still owned by the window
        unsafe { crate::sizers::Sizer::from_ptr(sizer_ptr) }
    }

    /// Sets the window's sizer.
    ///
    /// Takes ownership of the Sizer object.
    /// `delete_old_sizer`: If true, the previous sizer (if any) is deleted.
    ///
    /// No-op if the widget has been destroyed.
    fn set_sizer(&self, sizer: impl crate::sizers::WxSizer, delete_old_sizer: bool)
    where
        Self: Sized,
    {
        let window_ptr = self.handle_ptr();
        let sizer_ptr = sizer.as_sizer_ptr();
        if !window_ptr.is_null() && !sizer_ptr.is_null() {
            // Forget the Rust wrapper BEFORE passing pointer ownership to C++
            std::mem::forget(sizer);
            unsafe {
                ffi::wxd_Window_SetSizer(window_ptr, sizer_ptr, delete_old_sizer);
            }
        }
        // Sizer ownership is transferred to C++.
    }

    /// Sets the window's sizer and calls `Fit()` on the window.
    ///
    /// Takes ownership of the Sizer object.
    /// `delete_old_sizer`: If true, the previous sizer (if any) is deleted.
    ///
    /// No-op if the widget has been destroyed.
    fn set_sizer_and_fit(&self, sizer: impl crate::sizers::WxSizer, delete_old_sizer: bool)
    where
        Self: Sized,
    {
        let window_ptr = self.handle_ptr();
        let sizer_ptr = sizer.as_sizer_ptr();
        if !window_ptr.is_null() && !sizer_ptr.is_null() {
            // Forget the Rust wrapper BEFORE passing pointer ownership to C++
            std::mem::forget(sizer);
            unsafe {
                ffi::wxd_Window_SetSizerAndFit(window_ptr, sizer_ptr, delete_old_sizer);
            }
        }
        // Sizer ownership is transferred to C++.
    }

    /// Enables or disables the widget.
    ///
    /// A disabled widget does not receive user input and is usually visually distinct.
    fn enable(&self, enable: bool) {
        let handle = self.handle_ptr();
        if !handle.is_null() {
            unsafe { ffi::wxd_Window_Enable(handle, enable) }
        }
    }

    /// Returns `true` if the widget is enabled, `false` otherwise.
    fn is_enabled(&self) -> bool {
        let handle = self.handle_ptr();
        if !handle.is_null() {
            unsafe { ffi::wxd_Window_IsEnabled(handle) }
        } else {
            false // If handle is null, widget can't be enabled
        }
    }

    /// Gets the window's position relative to its parent.
    fn get_position(&self) -> Point {
        let handle = self.handle_ptr();
        if handle.is_null() {
            Point { x: -1, y: -1 }
        } else {
            let pos = unsafe { ffi::wxd_Window_GetPosition(handle) };
            Point { x: pos.x, y: pos.y }
        }
    }

    /// Gets the window's size.
    fn get_size(&self) -> Size {
        let handle = self.handle_ptr();
        if handle.is_null() {
            Size { width: -1, height: -1 }
        } else {
            let size = unsafe { ffi::wxd_Window_GetSize(handle) };
            Size {
                width: size.width,
                height: size.height,
            }
        }
    }

    /// Converts a size from device-independent pixels to physical pixels, for the display this
    /// window is on.
    ///
    /// Sizes hardcoded in UI code are written for a display at 100% scaling. On a per-monitor
    /// DPI aware application nothing scales them automatically, so a dialog asked for 800x600
    /// is 800x600 physical pixels: two thirds of its intended size on a 150% display. Passing
    /// every such size through here is what keeps a layout the size it was designed to be, on
    /// whichever monitor the window happens to be on.
    ///
    /// This is `wxWindow::FromDIP`. On platforms that hand wx logical coordinates already
    /// (GTK, macOS) it returns its input unchanged, so it is safe to apply unconditionally.
    ///
    /// ```no_run
    /// # use wxdragon::prelude::*;
    /// # fn example(parent: &Frame) {
    /// let size = parent.from_dip(Size::new(400, 300));
    /// let list = ListCtrl::builder(parent).with_size(size).build();
    /// # }
    /// ```
    // Named for `wxWindow::FromDIP`, which every other method here mirrors too; clippy reads
    // the `from_` prefix as a constructor.
    #[allow(clippy::wrong_self_convention)]
    fn from_dip(&self, size: Size) -> Size {
        let handle = self.handle_ptr();
        if handle.is_null() {
            return size;
        }
        let converted = unsafe { ffi::wxd_Window_FromDIPSize(handle, size.into()) };
        Size {
            width: converted.width,
            height: converted.height,
        }
    }

    /// [`from_dip`](WxWidget::from_dip) for a single value, e.g. a sizer's border width.
    #[allow(clippy::wrong_self_convention)]
    fn from_dip_int(&self, value: i32) -> i32 {
        let handle = self.handle_ptr();
        if handle.is_null() {
            return value;
        }
        unsafe { ffi::wxd_Window_FromDIPInt(handle, value) }
    }

    /// [`from_dip`](WxWidget::from_dip) for a point.
    #[allow(clippy::wrong_self_convention)]
    fn from_dip_point(&self, point: Point) -> Point {
        let handle = self.handle_ptr();
        if handle.is_null() {
            return point;
        }
        let converted = unsafe { ffi::wxd_Window_FromDIPPoint(handle, point.into()) };
        Point {
            x: converted.x,
            y: converted.y,
        }
    }

    /// Converts a size from physical pixels back to device-independent pixels, the inverse of
    /// [`from_dip`](WxWidget::from_dip).
    ///
    /// This is `wxWindow::ToDIP`. Useful for storing a user-resized window's geometry in a
    /// config file, so it restores to the same apparent size on a display with different
    /// scaling.
    fn to_dip(&self, size: Size) -> Size {
        let handle = self.handle_ptr();
        if handle.is_null() {
            return size;
        }
        let converted = unsafe { ffi::wxd_Window_ToDIPSize(handle, size.into()) };
        Size {
            width: converted.width,
            height: converted.height,
        }
    }

    /// [`to_dip`](WxWidget::to_dip) for a single value.
    fn to_dip_int(&self, value: i32) -> i32 {
        let handle = self.handle_ptr();
        if handle.is_null() {
            return value;
        }
        unsafe { ffi::wxd_Window_ToDIPInt(handle, value) }
    }

    /// [`to_dip`](WxWidget::to_dip) for a point.
    fn to_dip_point(&self, point: Point) -> Point {
        let handle = self.handle_ptr();
        if handle.is_null() {
            return point;
        }
        let converted = unsafe { ffi::wxd_Window_ToDIPPoint(handle, point.into()) };
        Point {
            x: converted.x,
            y: converted.y,
        }
    }

    /// Sets the window's size.
    fn set_size(&self, size: Size) {
        let handle = self.handle_ptr();
        if !handle.is_null() {
            unsafe { ffi::wxd_Window_SetSize(handle, size.into()) }
        }
    }

    /// Sets the window's position and size.
    fn set_size_with_pos(&self, x: i32, y: i32, width: i32, height: i32) {
        let handle = self.handle_ptr();
        if !handle.is_null() {
            unsafe { ffi::wxd_Window_SetSizeWithPos(handle, x, y, width, height, ffi::WXD_SIZE_AUTO as i32) }
        }
    }

    /// Sets the window's client area size (the area inside borders, scrollbars, etc).
    fn set_client_size(&self, size: Size) {
        let handle = self.handle_ptr();
        if !handle.is_null() {
            unsafe { ffi::wxd_Window_SetClientSize(handle, size.into()) }
        }
    }

    /// Gets the client area size.
    fn get_client_size(&self) -> Size {
        let handle = self.handle_ptr();
        if handle.is_null() {
            Size { width: -1, height: -1 }
        } else {
            let size = unsafe { ffi::wxd_Window_GetClientSize(handle) };
            Size {
                width: size.width,
                height: size.height,
            }
        }
    }

    /// Gets the window's minimum size.
    fn get_min_size(&self) -> Size {
        let handle = self.handle_ptr();
        if handle.is_null() {
            Size { width: -1, height: -1 }
        } else {
            let size = unsafe { ffi::wxd_Window_GetMinSize(handle) };
            Size {
                width: size.width,
                height: size.height,
            }
        }
    }

    /// Moves the window to the specified position.
    fn move_window(&self, x: i32, y: i32) {
        let handle = self.handle_ptr();
        if !handle.is_null() {
            unsafe { ffi::wxd_Window_Move(handle, x, y) }
        }
    }

    /// Centers the window relative to its parent.
    fn center(&self) {
        let handle = self.handle_ptr();
        if !handle.is_null() {
            unsafe { ffi::wxd_Window_Center(handle) }
        }
    }

    /// UK spelling alias for center()
    fn centre(&self) {
        self.center()
    }

    /// Converts client coordinates to screen coordinates.
    fn client_to_screen(&self, pt: Point) -> Point {
        let handle = self.handle_ptr();
        if handle.is_null() {
            return pt; // Return the same point if the handle is null
        }

        let result = unsafe { ffi::wxd_Window_ClientToScreen(handle, pt.into()) };
        Point {
            x: result.x,
            y: result.y,
        }
    }

    /// Converts screen coordinates to client coordinates.
    fn screen_to_client(&self, pt: Point) -> Point {
        let handle = self.handle_ptr();
        if handle.is_null() {
            return pt; // Return the same point if the handle is null
        }

        let result = unsafe { ffi::wxd_Window_ScreenToClient(handle, pt.into()) };
        Point {
            x: result.x,
            y: result.y,
        }
    }

    /// Gets the window label (title or text).
    /// Returns `None` if the label is not set, cannot be converted to UTF-8, or an error occurs.
    fn get_label(&self) -> Option<String> {
        let handle = self.handle_ptr();
        if handle.is_null() {
            return None;
        }

        let len = unsafe { ffi::wxd_Window_GetLabel(handle, std::ptr::null_mut(), 0) };
        if len < 0 {
            return None; // No label set
        }

        let mut buf = vec![0; len as usize + 1];
        unsafe { ffi::wxd_Window_GetLabel(handle, buf.as_mut_ptr(), buf.len()) };
        Some(unsafe { CStr::from_ptr(buf.as_ptr()).to_string_lossy().to_string() })
    }

    /// Sets the window label (title or text).
    ///
    /// # Arguments
    /// * `label` - The label text to set
    fn set_label(&self, label: &str) {
        let handle = self.handle_ptr();
        if !handle.is_null() {
            match std::ffi::CString::new(label) {
                Ok(c_label) => unsafe {
                    ffi::wxd_Window_SetLabel(handle, c_label.as_ptr());
                },
                Err(_) => {
                    // Handle CString creation error (e.g., contains null bytes)
                    // For now, do nothing if the string can't be converted
                }
            }
        }
    }

    /// Sets the extra window style flags.
    ///
    /// Extra window styles are additional style flags that control special window behaviors.
    /// You can combine multiple styles using the bitwise OR operator (`|`).
    ///
    /// # Arguments
    /// * `extra_style` - The extra style flags to set
    ///
    /// # Example
    /// ```ignore
    /// use wxdragon::prelude::*;
    ///
    /// // Enable idle event processing for this window
    /// window.set_extra_style(ExtraWindowStyle::ProcessIdle);
    ///
    /// // Enable multiple features
    /// window.set_extra_style(ExtraWindowStyle::ProcessIdle | ExtraWindowStyle::ValidateRecursively);
    /// ```
    fn set_extra_style(&self, extra_style: ExtraWindowStyle) {
        let window_ptr = self.handle_ptr();
        if !window_ptr.is_null() {
            unsafe {
                ffi::wxd_Window_SetExtraStyle(window_ptr, extra_style.bits());
            }
        }
    }

    /// Sets extra window style flags using raw i64 value.
    ///
    /// This is provided for cases where you need to set flags not covered by the enum.
    /// For normal usage, prefer `set_extra_style()` with the enum.
    fn set_extra_style_raw(&self, extra_style: i64) {
        let window_ptr = self.handle_ptr();
        if !window_ptr.is_null() {
            unsafe {
                ffi::wxd_Window_SetExtraStyle(window_ptr, extra_style);
            }
        }
    }

    /// Gets the current extra window style flags as raw value.
    ///
    /// # Returns
    /// The currently set extra style flags for this window as a raw i64 value.
    /// Use `ExtraWindowStyle` variants to check for specific flags.
    fn get_extra_style_raw(&self) -> i64 {
        let window_ptr = self.handle_ptr();
        if !window_ptr.is_null() {
            unsafe { ffi::wxd_Window_GetExtraStyle(window_ptr) }
        } else {
            0
        }
    }

    /// Checks if a specific extra window style flag is set.
    ///
    /// # Arguments
    /// * `style` - The style flag to check for
    ///
    /// # Returns
    /// `true` if the style flag is set, `false` otherwise
    ///
    /// # Example
    /// ```ignore
    /// if window.has_extra_style(ExtraWindowStyle::ProcessIdle) {
    ///     println!("Window will receive idle events");
    /// }
    /// ```
    fn has_extra_style(&self, style: ExtraWindowStyle) -> bool {
        let current_style = self.get_extra_style_raw();
        (current_style & style.bits()) != 0
    }

    /// Adds extra window style flags to the current set.
    ///
    /// This is equivalent to `set_extra_style(get_extra_style_raw() | new_style.bits())`
    /// but more convenient for adding flags without removing existing ones.
    fn add_extra_style(&self, style: ExtraWindowStyle) {
        let current_style = self.get_extra_style_raw();
        self.set_extra_style_raw(current_style | style.bits());
    }

    /// Removes extra window style flags from the current set.
    ///
    /// This removes the specified flags while preserving other flags.
    fn remove_extra_style(&self, style: ExtraWindowStyle) {
        let current_style = self.get_extra_style_raw();
        self.set_extra_style_raw(current_style & !style.bits());
    }

    /// Gets the parent window of this widget.
    ///
    /// # Returns
    /// `Some(Window)` if the widget has a parent, `None` if it's a top-level window or an error occurs.
    fn get_parent(&self) -> Option<Window> {
        let handle = self.handle_ptr();
        if handle.is_null() {
            return None;
        }

        let parent_ptr = unsafe { ffi::wxd_Window_GetParent(handle) };
        if parent_ptr.is_null() {
            None
        } else {
            Some(unsafe { Window::from_ptr(parent_ptr) })
        }
    }

    // --- Color Management ---

    /// Sets the foreground color of the window.
    ///
    /// The foreground color is typically used for text and other foreground elements.
    fn set_foreground_color(&self, color: crate::color::Colour) {
        let handle = self.handle_ptr();
        if !handle.is_null() {
            unsafe {
                ffi::wxd_Window_SetForegroundColor(handle, color.into());
            }
        }
    }

    /// Gets the foreground color of the window.
    ///
    /// # Returns
    /// The current foreground color, or black if the window handle is invalid.
    fn get_foreground_color(&self) -> crate::color::Colour {
        let handle = self.handle_ptr();
        if handle.is_null() {
            return crate::color::Colour::new(0, 0, 0, 255); // Default black
        }
        let color = unsafe { ffi::wxd_Window_GetForegroundColor(handle) };
        crate::color::Colour::new(color.r, color.g, color.b, color.a)
    }

    /// Gets the background color of the window.
    ///
    /// # Returns
    /// The current background color, or white if the window handle is invalid.
    fn get_background_color(&self) -> crate::color::Colour {
        let handle = self.handle_ptr();
        if handle.is_null() {
            return crate::color::Colour::new(255, 255, 255, 255); // Default white
        }
        let color = unsafe { ffi::wxd_Window_GetBackgroundColor(handle) };
        crate::color::Colour::new(color.r, color.g, color.b, color.a)
    }

    // --- Focus Management ---

    /// Sets the focus to this window.
    ///
    /// This makes the window the active window that receives keyboard input.
    fn set_focus(&self) {
        let handle = self.handle_ptr();
        if !handle.is_null() {
            unsafe { ffi::wxd_Window_SetFocus(handle) };
        }
    }

    /// Returns `true` if this window currently has focus.
    fn has_focus(&self) -> bool {
        let handle = self.handle_ptr();
        if !handle.is_null() {
            unsafe { ffi::wxd_Window_HasFocus(handle) }
        } else {
            false
        }
    }

    /// Returns true if this window or one of its descendants has keyboard focus.
    /// Useful for composite controls whose internal windows receive focus.
    /// Returns false after the window has been destroyed.
    fn contains_focus(&self) -> bool {
        let handle = self.handle_ptr();
        !handle.is_null() && unsafe { ffi::wxd_Window_ContainsFocus(handle) }
    }

    /// Returns `true` if this window can accept focus.
    ///
    /// This is typically `true` for interactive controls like buttons and text fields,
    /// and `false` for static controls like labels.
    fn can_accept_focus(&self) -> bool {
        let handle = self.handle_ptr();
        if !handle.is_null() {
            unsafe { ffi::wxd_Window_CanAcceptFocus(handle) }
        } else {
            false
        }
    }

    /// Returns `true` if this window accepts focus from keyboard navigation.
    ///
    /// This determines whether the window can receive focus when the user presses Tab
    /// or other keyboard navigation keys. By default, this returns the same as `can_accept_focus()`,
    /// but some controls may override this to accept focus from mouse clicks but not keyboard navigation.
    fn accepts_focus_from_keyboard(&self) -> bool {
        let handle = self.handle_ptr();
        if !handle.is_null() {
            unsafe { ffi::wxd_Window_AcceptsFocusFromKeyboard(handle) }
        } else {
            false
        }
    }

    /// Allows this window to receive focus through keyboard navigation (Tab).
    ///
    /// In particular, single-line read-only `TextCtrl` controls on Windows do not
    /// accept keyboard focus by default. Call this to make them reachable by
    /// keyboard and screen-reader users. This undoes `disable_focus_from_keyboard`;
    /// it does not enable a disabled window or make a non-focusable control focusable.
    fn enable_focus_from_keyboard(&self) {
        let handle = self.handle_ptr();
        if !handle.is_null() {
            unsafe { ffi::wxd_Window_EnableFocusFromKeyboard(handle) };
        }
    }

    /// Skips this window during keyboard navigation (Tab).
    ///
    /// It can still receive focus by clicking if otherwise focusable. This undoes
    /// `enable_focus_from_keyboard` without disabling the control itself.
    fn disable_focus_from_keyboard(&self) {
        let handle = self.handle_ptr();
        if !handle.is_null() {
            unsafe { ffi::wxd_Window_DisableFocusFromKeyboard(handle) };
        }
    }

    /// Sets whether this window can accept focus.
    ///
    /// This can be used to enable or disable focus for a window. When set to `false`,
    /// the window will not be able to receive keyboard focus through any means.
    /// When set to `true`, the window's ability to receive focus depends on its type
    /// and other factors.
    ///
    /// # Arguments
    /// * `can_focus` - Whether the window should be able to accept focus
    ///
    /// # Example
    /// ```ignore
    /// // Disable focus for a button
    /// button.set_can_focus(false);
    ///
    /// // Re-enable focus later
    /// button.set_can_focus(true);
    /// ```
    fn set_can_focus(&self, can_focus: bool) {
        let handle = self.handle_ptr();
        if !handle.is_null() {
            unsafe { ffi::wxd_Window_SetCanFocus(handle, can_focus) };
        }
    }

    // --- Visibility ---

    /// Returns `true` if the window is currently shown.
    ///
    /// This checks the window's visibility state, which may be different from
    /// whether it's actually visible on screen (e.g., if it's covered by other windows).
    fn is_shown(&self) -> bool {
        let handle = self.handle_ptr();
        if !handle.is_null() {
            unsafe { ffi::wxd_Window_IsShown(handle) }
        } else {
            false
        }
    }

    /// Hides the window.
    ///
    /// This is equivalent to calling `show(false)`.
    fn hide(&self) {
        self.show(false);
    }

    // --- Size Constraints ---

    /// Sets the maximum size for the window.
    ///
    /// The window will not be allowed to grow larger than this size.
    /// Use `Size { width: -1, height: -1 }` to remove size constraints.
    fn set_max_size(&self, size: crate::geometry::Size) {
        let handle = self.handle_ptr();
        if !handle.is_null() {
            unsafe {
                ffi::wxd_Window_SetMaxSize(handle, size.into());
            }
        }
    }

    /// Gets the maximum size for the window.
    ///
    /// # Returns
    /// The maximum size, or `Size { width: -1, height: -1 }` if no maximum is set
    /// or the window handle is invalid.
    fn get_max_size(&self) -> crate::geometry::Size {
        let handle = self.handle_ptr();
        if handle.is_null() {
            crate::geometry::Size { width: -1, height: -1 }
        } else {
            let size = unsafe { ffi::wxd_Window_GetMaxSize(handle) };
            crate::geometry::Size {
                width: size.width,
                height: size.height,
            }
        }
    }

    // --- Window Properties ---

    /// Sets the window name.
    ///
    /// The window name is different from the label and is used for identification
    /// purposes, such as finding windows by name.
    fn set_name(&self, name: &str) {
        let handle = self.handle_ptr();
        if !handle.is_null() {
            match std::ffi::CString::new(name) {
                Ok(c_name) => unsafe {
                    ffi::wxd_Window_SetName(handle, c_name.as_ptr());
                },
                Err(_) => {
                    // Handle CString creation error (e.g., contains null bytes)
                    // For now, do nothing if the string can't be converted
                }
            }
        }
    }

    /// Gets the window name.
    ///
    /// # Returns
    /// The window name, or an empty string if no name is set or an error occurs.
    fn get_name(&self) -> String {
        let handle = self.handle_ptr();
        if handle.is_null() {
            return String::new();
        }

        let len = unsafe { ffi::wxd_Window_GetName(handle, std::ptr::null_mut(), 0) };
        if len <= 0 {
            return String::new();
        }

        let mut b = vec![0; len as usize + 1];
        unsafe { ffi::wxd_Window_GetName(handle, b.as_mut_ptr(), b.len()) };
        unsafe { CStr::from_ptr(b.as_ptr()).to_string_lossy().to_string() }
    }

    /// Attempts to close the window.
    ///
    /// This generates a close event which can be vetoed by the application.
    /// For top-level windows, this is typically equivalent to clicking the close button.
    ///
    /// # Arguments
    /// * `force` - If `true`, the window is destroyed even if the close event is vetoed
    ///
    /// # Returns
    /// `true` if the window was closed, `false` if the close was vetoed
    fn close(&self, force: bool) -> bool {
        let handle = self.handle_ptr();
        if !handle.is_null() {
            unsafe { ffi::wxd_Window_Close(handle, force) }
        } else {
            false
        }
    }

    // --- Window Finding ---

    /// Finds a child window by name.
    ///
    /// This searches all child windows recursively for a window with the specified name.
    /// The name is set using `set_name()` and is different from the label.
    ///
    /// # Arguments
    /// * `name` - The name of the window to find
    ///
    /// # Returns
    /// `Some(Window)` if a window with the given name is found, `None` otherwise
    ///
    /// # Example
    /// ```ignore
    /// // Set a name on a child control
    /// label.set_name("status_label");
    ///
    /// // Later, find it by name
    /// if let Some(status_label) = panel.find_window_by_name("status_label") {
    ///     // Use the found window
    /// }
    /// ```
    fn find_window_by_name(&self, name: &str) -> Option<Window> {
        let handle = self.handle_ptr();
        if handle.is_null() {
            return None;
        }

        match std::ffi::CString::new(name) {
            Ok(c_name) => {
                let child_ptr = unsafe { wxd_Window_FindWindowByName(handle, c_name.as_ptr()) };
                if child_ptr.is_null() {
                    None
                } else {
                    Some(unsafe { Window::from_ptr(child_ptr) })
                }
            }
            Err(_) => None, // CString creation failed (e.g., name contains null bytes)
        }
    }

    /// Finds a child window by ID.
    ///
    /// This searches all child windows recursively for a window with the specified ID.
    ///
    /// # Arguments
    /// * `id` - The ID of the window to find
    ///
    /// # Returns
    /// `Some(Window)` if a window with the given ID is found, `None` otherwise
    ///
    /// # Example
    /// ```ignore
    /// // Find a window by its ID
    /// if let Some(button) = panel.find_window_by_id(1001) {
    ///     // Use the found window
    /// }
    /// ```
    fn find_window_by_id(&self, id: i32) -> Option<Window> {
        let handle = self.handle_ptr();
        if handle.is_null() {
            return None;
        }

        let child_ptr = unsafe { wxd_Window_FindWindowById(handle, id) };
        if child_ptr.is_null() {
            None
        } else {
            Some(unsafe { Window::from_ptr(child_ptr) })
        }
    }

    // --- Validators ---

    /// Associates a validator restricting what can be typed into this window.
    fn set_text_validator(&self, validator: &crate::validators::TextValidator) {
        let handle = self.handle_ptr();
        if !handle.is_null() {
            unsafe {
                ffi::wxd_Window_SetTextValidator(handle, validator.as_ptr());
            }
        }
    }

    /// Validates the contents of this window and of all its children.
    fn validate(&self) -> bool {
        let handle = self.handle_ptr();
        if handle.is_null() {
            return false;
        }

        unsafe { ffi::wxd_Window_Validate(handle) }
    }

    // --- Cursor Management ---

    /// Sets the cursor for this window.
    ///
    /// The cursor will be displayed when the mouse pointer is over this window.
    /// Pass `None` to reset to the default cursor.
    ///
    /// # Arguments
    /// * `cursor` - The cursor to set, or `None` for default
    fn set_cursor(&self, cursor: Option<&crate::cursor::Cursor>) {
        let handle = self.handle_ptr();
        if !handle.is_null() {
            let cursor_ptr = cursor.map(|c| c.as_ptr()).unwrap_or(std::ptr::null_mut());
            unsafe {
                ffi::wxd_Window_SetCursor(handle, cursor_ptr);
            }
        }
    }

    /// Gets the cursor currently associated with this window.
    ///
    /// # Returns
    /// `Some(Cursor)` if a cursor is set, `None` if no cursor is set or an error occurs
    fn get_cursor(&self) -> Option<crate::cursor::Cursor> {
        let handle = self.handle_ptr();
        if handle.is_null() {
            return None;
        }

        let cursor_ptr = unsafe { ffi::wxd_Window_GetCursor(handle) };
        if cursor_ptr.is_null() {
            None
        } else {
            unsafe { crate::cursor::Cursor::from_ptr(cursor_ptr) }
        }
    }

    // --- Z-Order Management ---

    /// Raises the window to the top of the window hierarchy (Z-order).
    ///
    /// This makes the window appear on top of other windows.
    fn raise(&self) {
        let handle = self.handle_ptr();
        if !handle.is_null() {
            unsafe { ffi::wxd_Window_Raise(handle) };
        }
    }

    /// Lowers the window to the bottom of the window hierarchy (Z-order).
    ///
    /// This makes the window appear behind other windows.
    fn lower(&self) {
        let handle = self.handle_ptr();
        if !handle.is_null() {
            unsafe { ffi::wxd_Window_Lower(handle) };
        }
    }

    // --- Dialog Data ---

    /// Sends this window an `InitDialog` event, handled by `on_init_dialog`, whose default
    /// handler calls `TransferDataToWindow`. Call it to have a window show its data again.
    fn init_dialog(&self) {
        let handle = self.handle_ptr();
        if !handle.is_null() {
            unsafe { ffi::wxd_Window_InitDialog(handle) };
        }
    }

    // --- Mouse Capture ---

    /// Directs all mouse input to this window.
    ///
    /// Use `release_mouse()` to release the capture.
    /// Only one window can capture the mouse at a time.
    fn capture_mouse(&self) {
        let handle = self.handle_ptr();
        if !handle.is_null() {
            unsafe { ffi::wxd_Window_CaptureMouse(handle) };
        }
    }

    /// Releases mouse capture.
    ///
    /// This should be called after `capture_mouse()` when mouse capture is no longer needed.
    fn release_mouse(&self) {
        let handle = self.handle_ptr();
        if !handle.is_null() {
            unsafe { ffi::wxd_Window_ReleaseMouse(handle) };
        }
    }

    /// Returns `true` if this window currently has mouse capture.
    fn has_capture(&self) -> bool {
        let handle = self.handle_ptr();
        if !handle.is_null() {
            unsafe { ffi::wxd_Window_HasCapture(handle) }
        } else {
            false
        }
    }

    /// Returns the window that currently has mouse capture.
    ///
    /// This is a static function that can be called on any window instance.
    ///
    /// # Returns
    /// `Some(Window)` if a window has capture, `None` if no window has capture
    fn get_capture() -> Option<Window>
    where
        Self: Sized,
    {
        let window_ptr = unsafe { ffi::wxd_Window_GetCapture() };
        if window_ptr.is_null() {
            None
        } else {
            Some(unsafe { Window::from_ptr(window_ptr) })
        }
    }

    // --- Painting The Window ---

    /// Freeze the window: don't redraw it until it is thawed
    fn freeze(&self) {
        let handle = self.handle_ptr();
        if !handle.is_null() {
            unsafe { ffi::wxd_Window_Freeze(handle) }
        }
    }

    /// Thaw the window: redraw it after it had been frozen
    fn thaw(&self) {
        let handle = self.handle_ptr();
        if !handle.is_null() {
            unsafe { ffi::wxd_Window_Thaw(handle) }
        }
    }

    /// Return true if window had been frozen and not unthawed yet
    fn is_frozen(&self) -> bool {
        let handle = self.handle_ptr();
        if !handle.is_null() {
            unsafe { ffi::wxd_Window_IsFrozen(handle) }
        } else {
            false
        }
    }

    // --- Text Measurement ---

    /// Gets the dimensions of the string as it would be drawn on the window with the currently selected font.
    ///
    /// # Arguments
    /// * `text` - The text to measure
    ///
    /// # Returns
    /// The size of the text in pixels
    fn get_text_extent(&self, text: &str) -> crate::geometry::Size {
        let handle = self.handle_ptr();
        if handle.is_null() {
            return crate::geometry::Size { width: 0, height: 0 };
        }

        match std::ffi::CString::new(text) {
            Ok(c_text) => {
                let size = unsafe { ffi::wxd_Window_GetTextExtent(handle, c_text.as_ptr()) };
                crate::geometry::Size {
                    width: size.width,
                    height: size.height,
                }
            }
            Err(_) => crate::geometry::Size { width: 0, height: 0 },
        }
    }

    /// Gets the full dimensions of the string as it would be drawn on the window.
    ///
    /// This provides more detailed information than `get_text_extent()`.
    ///
    /// # Arguments
    /// * `text` - The text to measure
    /// * `font` - Optional font to use for measurement (uses window's font if None)
    ///
    /// # Returns
    /// A tuple containing:
    /// - `Size`: The width and height of the text
    /// - `i32`: The descent (portion below baseline)
    /// - `i32`: The external leading (spacing between lines)
    fn get_full_text_extent(&self, text: &str, font: Option<&crate::font::Font>) -> (crate::geometry::Size, i32, i32) {
        let handle = self.handle_ptr();
        if handle.is_null() {
            return (crate::geometry::Size { width: 0, height: 0 }, 0, 0);
        }

        match std::ffi::CString::new(text) {
            Ok(c_text) => {
                let mut size = wxdragon_sys::wxd_Size { width: 0, height: 0 };
                let mut descent = 0i32;
                let mut external_leading = 0i32;
                let font_ptr = font.map(|f| f.as_ptr()).unwrap_or(std::ptr::null_mut());

                unsafe {
                    ffi::wxd_Window_GetFullTextExtent(
                        handle,
                        c_text.as_ptr(),
                        &mut size as *mut _,
                        &mut descent as *mut _,
                        &mut external_leading as *mut _,
                        font_ptr,
                    );
                }

                (
                    crate::geometry::Size {
                        width: size.width,
                        height: size.height,
                    },
                    descent,
                    external_leading,
                )
            }
            Err(_) => (crate::geometry::Size { width: 0, height: 0 }, 0, 0),
        }
    }

    /// Returns the character height for this window using the current font.
    ///
    /// # Returns
    /// The height of a character in pixels
    fn get_char_height(&self) -> i32 {
        let handle = self.handle_ptr();
        if !handle.is_null() {
            unsafe { ffi::wxd_Window_GetCharHeight(handle) }
        } else {
            0
        }
    }

    /// Returns the average character width for this window using the current font.
    ///
    /// # Returns
    /// The average width of a character in pixels
    fn get_char_width(&self) -> i32 {
        let handle = self.handle_ptr();
        if !handle.is_null() {
            unsafe { ffi::wxd_Window_GetCharWidth(handle) }
        } else {
            0
        }
    }

    // --- Window Style Management ---

    /// Sets the window style flags.
    ///
    /// Window styles control fundamental behaviors and appearance of the window.
    /// You can combine multiple styles using the bitwise OR operator (`|`).
    ///
    /// # Arguments
    /// * `style` - The window style flags to set
    ///
    /// # Example
    /// ```
    /// # use wxdragon::prelude::*;
    /// # use wxdragon::WindowStyle;
    /// # fn example(window: &Window) {
    /// // Set window to be visible with a overlapped and resize border
    /// window.set_style(WindowStyle::Visible | WindowStyle::Overlapped | WindowStyle::ThickFrame);
    ///
    /// // Make window a popup window
    /// window.set_style(WindowStyle::Popup | WindowStyle::Visible);
    /// # }
    /// ```
    ///
    /// # Note
    /// Some style changes may not take effect until the window is recreated or refreshed.
    /// Certain style combinations are mutually exclusive (e.g., Child and Popup).
    fn set_style(&self, style: WindowStyle) {
        let window_ptr = self.handle_ptr();
        if !window_ptr.is_null() {
            unsafe {
                ffi::wxd_Window_SetWindowStyle(window_ptr, style.bits());
            }
        }
    }

    /// Sets window style flags using raw i64 value.
    ///
    /// This is provided for cases where you need to set flags not covered by the enum.
    /// For normal usage, prefer `set_style()` with the WindowStyle enum.
    ///
    /// # Arguments
    /// * `style` - The raw style flags value
    fn set_style_raw(&self, style: i64) {
        let window_ptr = self.handle_ptr();
        if !window_ptr.is_null() {
            unsafe {
                ffi::wxd_Window_SetWindowStyle(window_ptr, style);
            }
        }
    }

    /// Gets the current window style flags as raw value.
    ///
    /// # Returns
    /// The currently set window style flags for this window as a raw i64 value.
    /// Use `WindowStyle` variants to check for specific flags.
    ///
    /// # Example
    /// ```
    /// # use wxdragon::prelude::*;
    /// # use wxdragon::WindowStyle;
    /// # fn example(window: &Window) {
    /// let current_style = window.get_style_raw();
    /// if (current_style & WindowStyle::Visible.bits()) != 0 {
    ///     println!("Window is visible");
    /// }
    /// # }
    /// ```
    fn get_style_raw(&self) -> i64 {
        let window_ptr = self.handle_ptr();
        if !window_ptr.is_null() {
            unsafe { ffi::wxd_Window_GetWindowStyle(window_ptr) }
        } else {
            0
        }
    }

    /// Checks if a specific window style flag is set.
    ///
    /// # Arguments
    /// * `style` - The style flag to check for
    ///
    /// # Returns
    /// `true` if the style flag is set, `false` otherwise
    ///
    /// # Example
    /// ```
    /// # use wxdragon::prelude::*;
    /// # use wxdragon::WindowStyle;
    /// # fn example(window: &Window) {
    /// if window.has_style(WindowStyle::Visible) {
    ///     println!("Window is visible");
    /// }
    ///
    /// if window.has_style(WindowStyle::Overlapped | WindowStyle::SysMenu) {
    ///     println!("Window has both overlapped and system menu");
    /// }
    /// # }
    /// ```
    fn has_style(&self, style: WindowStyle) -> bool {
        let current_style = self.get_style_raw();
        (current_style & style.bits()) == style.bits()
    }

    /// Adds window style flags to the current set.
    ///
    /// This is equivalent to `set_style_raw(get_style_raw() | new_style.bits())`
    /// but more convenient for adding flags without removing existing ones.
    ///
    /// # Arguments
    /// * `style` - The style flags to add
    ///
    /// # Example
    /// ```ignore
    /// // Add visible flag while preserving other styles
    /// window.add_style(WindowStyle::Visible);
    /// ```
    fn add_style(&self, style: WindowStyle) {
        let current_style = self.get_style_raw();
        self.set_style_raw(current_style | style.bits());
    }

    /// Removes window style flags from the current set.
    ///
    /// This removes the specified flags while preserving other flags.
    ///
    /// # Arguments
    /// * `style` - The style flags to remove
    ///
    /// # Example
    /// ```ignore
    /// // Remove maximize box while preserving other styles
    /// window.remove_style(WindowStyle::MaximizeBox);
    /// ```
    fn remove_style(&self, style: WindowStyle) {
        let current_style = self.get_style_raw();
        self.set_style_raw(current_style & !style.bits());
    }

    // Other common methods (SetSize, GetSize, etc.) can be added here
    // if corresponding wxd_Window_* functions are added to the C API.

    /// Gets the native handle of the window (platform-specific).
    ///
    /// # Returns
    /// A raw pointer to the native window, or null if not available
    ///
    /// # Safety
    /// The returned pointer should not be used to modify the window and may
    /// only be valid for the lifetime of this `Window` instance.
    ///
    fn get_handle(&self) -> *mut std::ffi::c_void {
        let handle = self.handle_ptr();
        if handle.is_null() {
            return std::ptr::null_mut();
        }
        unsafe { ffi::wxd_Window_GetHandle(handle) }
    }

    /// Disables compositing for the window (Windows only).
    ///
    /// This can be useful for avoiding flickering or other issues with some controls.
    /// This method is only available on Windows.
    #[cfg(target_os = "windows")]
    fn msw_disable_composited(&self) {
        let handle = self.handle_ptr();
        if !handle.is_null() {
            unsafe { wxd_Window_MSWDisableComposited(handle) }
        }
    }

    /// Sets the accessible name (label) for the window.
    ///
    /// This is the primary string a screen reader announces for the control.
    ///
    /// Uses wxWidgets' native accessible-name API on Windows (where
    /// `wxUSE_ACCESSIBILITY` is enabled) and macOS; a no-op on other platforms.
    /// Pass an empty string to restore the default name.
    ///
    /// On macOS, native controls without their own label can automatically use
    /// the immediately preceding label sibling created before them. Prefer that
    /// association when it describes the control correctly; an explicit name is
    /// useful for controls without a label or needing a different name. There is
    /// no need to hide every adjacent `StaticText` from accessibility.
    fn set_accessibility_label(&self, label: &str) {
        let handle = self.handle_ptr();
        if handle.is_null() {
            return;
        }
        set_accessibility_string(handle, label, ffi::wxd_Window_SetAccessibleName);
    }

    /// Lets screen readers see the parts of a window that draws itself, each read as static text, the way
    /// wxWidgets describes the fields of its generic status bar.
    ///
    /// Calling it again replaces the elements given before, and does nothing if they didn't change, so it's fine
    /// to call whenever they might have. An empty slice removes them.
    ///
    /// wxWidgets implements this on macOS and GTK 3, and it does nothing on other platforms. On Windows, a custom
    /// `Accessible` set with `set_accessible` can describe the window instead.
    fn set_accessible_elements(&self, elements: &[AccessibleElement]) {
        let handle = self.handle_ptr();
        if handle.is_null() {
            return;
        }
        let elements = FfiElements::new(elements);
        unsafe { ffi::wxd_Window_SetAccessibleElements(handle, elements.elements.as_ptr(), elements.elements.len()) };
    }

    /// Lets screen readers see a window that draws itself as a table, or as a list if each row has one cell, the
    /// way wxWidgets describes its generic list control.
    ///
    /// Give only the rows that are shown, since there may be too many to describe, and the number of rows in all
    /// as `row_count`. Call it again whenever the rows, or which of them are shown, change: it updates what
    /// screen readers already see rather than starting over where it can.
    ///
    /// Screen readers follow the focus, but can't tell where it is inside a window that draws itself, so call
    /// [`set_accessible_current_row`](WxWidget::set_accessible_current_row) as well when the current row changes.
    ///
    /// wxWidgets implements this on macOS and GTK 3, and it does nothing on other platforms. On Windows, a custom
    /// `Accessible` set with `set_accessible` can describe the window instead.
    fn set_accessible_table(&self, rows: &[AccessibleRow], row_count: usize) {
        let handle = self.handle_ptr();
        if handle.is_null() {
            return;
        }
        let cells: Vec<FfiElements> = rows.iter().map(|row| FfiElements::new(&row.cells)).collect();
        let rows: Vec<ffi::wxd_AccessibleRow> = rows
            .iter()
            .zip(&cells)
            .map(|(row, cells)| ffi::wxd_AccessibleRow {
                index: to_ffi_index(row.index),
                rect: row.rect.into(),
                cells: cells.elements.as_ptr(),
                cell_count: cells.elements.len(),
                selected: row.selected,
            })
            .collect();
        unsafe { ffi::wxd_Window_SetAccessibleTable(handle, rows.as_ptr(), rows.len(), to_ffi_index(row_count)) };
    }

    /// Tells screen readers which row of a window described by
    /// [`set_accessible_table`](WxWidget::set_accessible_table) is the current one, by its
    /// [`AccessibleRow::index`], or that none is. They announce it when it changes. A row that isn't among those
    /// last given is ignored.
    ///
    /// wxWidgets implements this on macOS and GTK 3, and it does nothing on other platforms.
    fn set_accessible_current_row(&self, row: Option<usize>) {
        let handle = self.handle_ptr();
        if handle.is_null() {
            return;
        }
        unsafe { ffi::wxd_Window_SetAccessibleCurrentRow(handle, row.map_or(-1, to_ffi_index)) };
    }

    /// Sets the accessible description for the window.
    ///
    /// - **Windows:** stored on a built-in accessible object (active where
    ///   `wxUSE_ACCESSIBILITY` is compiled in).
    /// - **macOS:** applied via the native accessibility help.
    /// - **GTK/other:** currently a no-op.
    fn set_accessibility_description(&self, description: &str) {
        let handle = self.handle_ptr();
        if handle.is_null() {
            return;
        }
        #[cfg(target_os = "macos")]
        set_accessibility_string(handle, description, wxd_Window_SetAccessibilityHelp);
        #[cfg(target_os = "windows")]
        set_accessibility_string(handle, description, ffi::wxd_Window_SetAccessibleDescription);
        #[cfg(not(any(target_os = "macos", target_os = "windows")))]
        let _ = description;
    }

    /// Sets a top level window's title bar proxy icon to represent the given file
    /// path (macOS only). Lets the user Cmd-click the title bar to reveal the
    /// file's location in Finder, or drag the proxy icon to move/copy the file.
    /// Pass an empty string to clear it.
    ///
    /// No-op if this window is not a top level window (a `Frame` or `Dialog`), and
    /// a no-op on other platforms.
    fn set_represented_filename(&self, path: &str) {
        let handle = self.handle_ptr();
        if handle.is_null() {
            return;
        }
        #[cfg(target_os = "macos")]
        set_accessibility_string(handle, path, wxd_Window_SetRepresentedFilename);
        #[cfg(not(target_os = "macos"))]
        let _ = path;
    }

    /// Sets the accessible value for the window.
    ///
    /// - **Windows:** stored on a built-in accessible object (active where
    ///   `wxUSE_ACCESSIBILITY` is compiled in).
    /// - **macOS:** applied via the native accessibility value.
    /// - **GTK/other:** currently a no-op.
    fn set_accessibility_value(&self, value: &str) {
        let handle = self.handle_ptr();
        if handle.is_null() {
            return;
        }
        #[cfg(target_os = "macos")]
        set_accessibility_string(handle, value, wxd_Window_SetAccessibilityValue);
        #[cfg(target_os = "windows")]
        set_accessibility_string(handle, value, ffi::wxd_Window_SetAccessibleValue);
        #[cfg(not(any(target_os = "macos", target_os = "windows")))]
        let _ = value;
    }

    /// Sets the accessible role for the window.
    ///
    /// The role uses the MSAA role set ([`AccRole`], e.g. `AccRole::Text`). This is
    /// **Windows-only** (stored on a built-in accessible object where `wxUSE_ACCESSIBILITY`
    /// is compiled in); the method is unavailable on macOS and GTK, whose native
    /// accessibility roles do not map to this enum.
    #[cfg(target_os = "windows")]
    fn set_accessibility_role(&self, role: AccRole) {
        let handle = self.handle_ptr();
        if handle.is_null() {
            return;
        }
        unsafe {
            ffi::wxd_Window_SetAccessibleRole(handle, role.to_ffi());
        }
    }

    /// Sets the accessible state for the window.
    ///
    /// The state is a bitmask of [`AccState`] flags, which wxWidgets converts to MSAA states, e.g.
    /// `AccState::FOCUSED | AccState::SELECTED`. This is **Windows-only** (stored on a
    /// built-in accessible object where `wxUSE_ACCESSIBILITY` is compiled in); the method
    /// is unavailable on macOS and GTK, which have no equivalent state bitmask.
    #[cfg(target_os = "windows")]
    fn set_accessibility_state(&self, state: AccState) {
        let handle = self.handle_ptr();
        if handle.is_null() {
            return;
        }
        unsafe {
            ffi::wxd_Window_SetAccessibleState(handle, state.bits() as std::os::raw::c_long);
        }
    }

    // --- Tab Order Functions ---

    /// Moves this window to appear after the specified window in the tab order.
    ///
    /// This changes the tab order so that when tabbing through controls,
    /// this window will be visited immediately after `win`.
    ///
    /// # Arguments
    /// * `win` - The window that this window should appear after in tab order
    ///
    /// # Example
    /// ```ignore
    /// // Make button2 come after button1 in tab order
    /// button2.move_after_in_tab_order(&button1);
    /// ```
    fn move_after_in_tab_order(&self, win: &dyn WxWidget) {
        let handle = self.handle_ptr();
        let win_handle = win.handle_ptr();
        if !handle.is_null() && !win_handle.is_null() {
            unsafe { ffi::wxd_Window_MoveAfterInTabOrder(handle, win_handle) };
        }
    }

    /// Moves this window to appear before the specified window in the tab order.
    ///
    /// This changes the tab order so that when tabbing through controls,
    /// this window will be visited immediately before `win`.
    ///
    /// # Arguments
    /// * `win` - The window that this window should appear before in tab order
    ///
    /// # Example
    /// ```ignore
    /// // Make button1 come before button2 in tab order
    /// button1.move_before_in_tab_order(&button2);
    /// ```
    fn move_before_in_tab_order(&self, win: &dyn WxWidget) {
        let handle = self.handle_ptr();
        let win_handle = win.handle_ptr();
        if !handle.is_null() && !win_handle.is_null() {
            unsafe { ffi::wxd_Window_MoveBeforeInTabOrder(handle, win_handle) };
        }
    }

    /// Gets the next sibling window in the parent's child list.
    ///
    /// # Returns
    /// `Some(Window)` if there is a next sibling, `None` if this is the last child
    /// or if the window has no parent.
    fn get_next_sibling(&self) -> Option<Window> {
        let handle = self.handle_ptr();
        if handle.is_null() {
            return None;
        }

        let sibling_ptr = unsafe { ffi::wxd_Window_GetNextSibling(handle) };
        if sibling_ptr.is_null() {
            None
        } else {
            Some(unsafe { Window::from_ptr(sibling_ptr) })
        }
    }

    /// Gets the previous sibling window in the parent's child list.
    ///
    /// # Returns
    /// `Some(Window)` if there is a previous sibling, `None` if this is the first child
    /// or if the window has no parent.
    fn get_prev_sibling(&self) -> Option<Window> {
        let handle = self.handle_ptr();
        if handle.is_null() {
            return None;
        }

        let sibling_ptr = unsafe { ffi::wxd_Window_GetPrevSibling(handle) };
        if sibling_ptr.is_null() {
            None
        } else {
            Some(unsafe { Window::from_ptr(sibling_ptr) })
        }
    }

    /// Navigates to the next or previous control.
    ///
    /// This is equivalent to pressing Tab (forward) or Shift+Tab (backward)
    /// to move between controls that can accept focus.
    ///
    /// # Arguments
    /// * `forward` - If `true`, navigate to the next control; if `false`, navigate to the previous control
    ///
    /// # Returns
    /// `true` if navigation was successful, `false` otherwise
    ///
    /// # Example
    /// ```
    /// # use crate::wxdragon::WxWidget;
    /// # fn show_menu(window: &wxdragon::Window) {
    /// // Navigate to the previously focused control
    /// if window.navigate(false) {
    ///     println!("Successfully navigated to previous control");
    /// }
    /// # }
    /// ```
    fn navigate(&self, forward: bool) -> bool {
        let handle = self.handle_ptr();
        if handle.is_null() {
            return false;
        }

        let flags = if forward {
            ffi::WXD_NAVIGATION_NEXT
        } else {
            ffi::WXD_NAVIGATION_PREVIOUS
        } as ::std::os::raw::c_int;
        unsafe { ffi::wxd_Window_Navigate(handle, flags) }
    }

    /// Shows a popup menu at the specified position or at the current mouse position.
    ///
    /// # Parameters
    ///
    /// * `menu` - The menu to display
    /// * `screen_pos` - Optional screen position where to show the menu. If `None`, the menu is shown at the current mouse position.
    ///
    /// # Returns
    ///
    /// `true` if a menu item was selected, `false` otherwise
    ///
    /// # Example
    ///
    /// ```
    /// # use wxdragon::prelude::*;
    /// # fn show_menu(window: &wxdragon::Window) {
    /// let mut menu = Menu::builder()
    ///     .append_item(1001, "Option 1", "")
    ///     .append_item(1002, "Option 2", "")
    ///     .build();
    /// window.popup_menu(&mut menu, None);
    /// # }
    /// ```
    fn popup_menu(&self, menu: &mut crate::Menu, screen_pos: Option<crate::geometry::Point>) -> bool {
        let handle = self.handle_ptr();
        if handle.is_null() || menu.as_mut_ptr().is_null() {
            return false;
        }
        let pos = screen_pos
            .map(|p| self.screen_to_client(p))
            .unwrap_or(Point::DEFAULT_POSITION);
        let pos_ptr = &pos as *const crate::geometry::Point as *const ffi::wxd_Point;

        unsafe { ffi::wxd_Window_PopupMenu(handle, menu.as_mut_ptr(), pos_ptr) }
    }

    /// Synchronously dispatch a wxEVT_MENU with the given command ID to this window.
    /// Returns true if any handler processed the event.
    fn process_menu_command(&self, id: i32) -> bool {
        let handle = self.handle_ptr();
        if handle.is_null() {
            return false;
        }
        unsafe { ffi::wxd_Window_ProcessMenuCommand(handle, id) }
    }

    /// Asynchronously post a wxEVT_MENU with the given command ID to this window.
    /// The event will be queued and delivered later by the main loop.
    fn post_menu_command(&self, id: i32) {
        let handle = self.handle_ptr();
        if handle.is_null() {
            return;
        }
        unsafe { ffi::wxd_Window_PostMenuCommand(handle, id) }
    }

    /// Sets the accessible object for this window.
    ///
    /// The window takes ownership of the accessible object.
    ///
    /// **Windows-only**: backed by `wxAccessible`/MSAA, which wxWidgets only supports
    /// under `__WXMSW__`. Unavailable on macOS and GTK.
    #[cfg(target_os = "windows")]
    fn set_accessible(&self, accessible: Accessible) {
        let handle = self.handle_ptr();
        if !handle.is_null() {
            let acc_ptr = accessible.as_ptr();
            // Window takes ownership, so we forget the Rust wrapper
            std::mem::forget(accessible);
            unsafe {
                ffi::wxd_Window_SetAccessible(handle, acc_ptr);
            }
        }
    }

    /// Gets the accessible object for this window.
    ///
    /// Note: The returned `Accessible` object is owned by the window.
    /// It should not be dropped by the caller.
    ///
    /// **Windows-only**: see [`WxWidget::set_accessible`].
    #[cfg(target_os = "windows")]
    fn get_accessible(&self) -> Option<Accessible> {
        let handle = self.handle_ptr();
        if handle.is_null() {
            return None;
        }
        let acc_ptr = unsafe { ffi::wxd_Window_GetAccessible(handle) };
        if acc_ptr.is_null() {
            None
        } else {
            Some(unsafe { Accessible::from_ptr(acc_ptr, false) })
        }
    }
}

/// Trait for widgets that can be cast from a Window using class name matching
pub trait FromWindowWithClassName: Sized {
    /// Returns the expected wxWidgets class name for this widget type
    fn class_name() -> &'static str;

    /// Safely construct this widget from a raw window pointer
    /// This should only be called after verifying the class name matches
    ///
    /// # Safety
    ///
    /// The caller must ensure that:
    /// - `ptr` is a valid, non-null pointer to a wxWidgets window object
    /// - The window object pointed to by `ptr` is actually of the correct widget type
    ///   (i.e., the class name has been verified to match `Self::class_name()`)
    /// - The window object will remain valid for the lifetime of the returned widget
    /// - No other Rust objects are concurrently accessing the same wxWidgets object
    ///   in a way that could cause memory safety issues
    unsafe fn from_ptr(ptr: *mut ffi::wxd_Window_t) -> Self;
}

impl Window {
    /// Gets the wxWidgets class name for this window using built-in RTTI
    pub fn get_class_name(&self) -> Option<String> {
        let handle = self.handle_ptr();
        if handle.is_null() {
            return None;
        }

        let len = unsafe { ffi::wxd_Window_GetClassName(handle, std::ptr::null_mut(), 0) };
        if len < 0 {
            return None;
        }

        let mut buf = vec![0; len as usize + 1];
        unsafe { ffi::wxd_Window_GetClassName(handle, buf.as_mut_ptr(), buf.len()) };
        Some(unsafe { CStr::from_ptr(buf.as_ptr()).to_string_lossy().to_string() })
    }

    /// Generic method to cast this window to a specific widget type
    /// Uses wxWidgets' built-in RTTI to safely verify the type before casting
    pub fn as_widget<T: FromWindowWithClassName>(&self) -> Option<T> {
        if let Some(class_name) = self.get_class_name() {
            if class_name == T::class_name() {
                Some(unsafe { T::from_ptr(self.handle_ptr()) })
            } else {
                None
            }
        } else {
            None
        }
    }
}

/// Trait for downcasting wxWidgets to specific types.
///
/// This trait is automatically implemented for any type that implements both
/// `WxWidget` and `Any`, providing safe downcasting functionality.
///
/// # Example
/// ```
/// # use wxdragon::WxWidget;
/// # use wxdragon::window::WxWidgetDowncast;
/// # use wxdragon::widgets::TextCtrl;
///
/// # fn handle_widget(widget: &dyn WxWidget) {
///     if let Some(text_ctrl) = widget.downcast_ref::<TextCtrl>() {
///         let value = text_ctrl.get_value();
///         println!("Text control value: {}", value);
///     }
/// # }
/// ```
pub trait WxWidgetDowncast {
    /// Attempts to downcast this widget to a specific type.
    /// Returns `Some(&T)` if the widget is of type `T`, `None` otherwise.
    fn downcast_ref<T: WxWidget + 'static>(&self) -> Option<&T>;

    /// Attempts to downcast this widget to a specific type (mutable).
    /// Returns `Some(&mut T)` if the widget is of type `T`, `None` otherwise.
    fn downcast_mut<T: WxWidget + 'static>(&mut self) -> Option<&mut T>;

    /// Returns the type name of this widget for debugging purposes.
    fn widget_type_name(&self) -> &'static str;
}

/// Blanket implementation: any type that implements both WxWidget and Any
/// automatically gets downcasting functionality.
impl<W> WxWidgetDowncast for W
where
    W: WxWidget + std::any::Any,
{
    fn downcast_ref<T: WxWidget + 'static>(&self) -> Option<&T> {
        (self as &dyn std::any::Any).downcast_ref::<T>()
    }

    fn downcast_mut<T: WxWidget + 'static>(&mut self) -> Option<&mut T> {
        (&mut *self as &mut dyn std::any::Any).downcast_mut::<T>()
    }

    fn widget_type_name(&self) -> &'static str {
        std::any::type_name::<Self>()
    }
}

// Provide downcasting for trait objects `dyn WxWidget` as well, so callers holding
// `&dyn WxWidget` or `&mut dyn WxWidget` (e.g., editor widgets) can downcast safely.
impl WxWidgetDowncast for dyn WxWidget {
    fn downcast_ref<T: WxWidget + 'static>(&self) -> Option<&T> {
        (self as &dyn std::any::Any).downcast_ref::<T>()
    }

    fn downcast_mut<T: WxWidget + 'static>(&mut self) -> Option<&mut T> {
        (self as &mut dyn std::any::Any).downcast_mut::<T>()
    }

    fn widget_type_name(&self) -> &'static str {
        std::any::type_name::<Self>()
    }
}

// Implement the trait for the base Window struct itself.
impl WxWidget for Window {
    fn handle_ptr(&self) -> *mut ffi::wxd_Window_t {
        self.as_ptr()
    }

    fn is_valid(&self) -> bool {
        self.0.is_valid()
    }
    // get_id, show use the default trait implementation.
    // set_sizer and set_sizer_and_fit REMOVED from trait
}

// --- Event Handling Implementation ---

impl crate::event::WindowEvents for Window {}

impl WxEvtHandler for Window {
    unsafe fn get_event_handler_ptr(&self) -> *mut ffi::wxd_EvtHandler_t {
        self.as_ptr() as *mut ffi::wxd_EvtHandler_t
    }
}

// ---------------------------------------------------------------------------
// Unit tests for WindowHandle behavior
// ---------------------------------------------------------------------------
#[cfg(test)]
mod tests {
    // This test exercises the wxWidgets main loop. On macOS the Cargo test
    // harness runs each test in a separate thread, which is *not* the OS main
    // thread. wxWidgets requires initialization and event handling on the main
    // thread; calling `wxdragon::main` from a worker thread causes the callback
    // to execute on the real main thread instead, so the test thread never
    // receives output or exits the loop.  As a result the test hangs and even the
    // initial `println!` inside the closure is never visible.
    //
    // The simplest workaround is to skip this test on macOS.  It still runs on
    // other platforms where the test harness thread may be treated as the
    // main thread, and the behavior being verified is platform‑agnostic.
    #[cfg_attr(target_os = "macos", ignore)]
    #[test]
    fn child_destroy_does_not_invalidate_parent() {
        use super::*;
        use crate::prelude::*;
        use crate::widgets::{Frame, Panel, StaticText};

        let _gui_test = crate::app::GUI_TEST_LOCK.lock().unwrap();
        SystemOptions::set_option_by_int("msw.no-manifest-check", 1);
        let timer_store: std::rc::Rc<std::cell::RefCell<Option<Timer<Frame>>>> = std::rc::Rc::new(std::cell::RefCell::new(None));
        let timer_store_clone = timer_store.clone();

        let res = crate::main(move |app| {
            let frame = Frame::builder().with_title("test").build();
            // frame.show(true);

            let panel = Panel::builder(&frame).build();
            assert!(panel.is_valid(), "panel should start valid");

            let label = StaticText::builder(&panel).with_label("temp").build();
            // explicitly destroy child
            label.destroy();

            // if the fix is correct, the parent should still be valid
            assert!(panel.is_valid(), "panel was invalidated by child destruction");

            // schedule exit via a one-shot timer after 100ms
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
            log::warn!("Test failed with error: {:?}", e);
        }
    }

    // `unbind_all` must leave the DESTROY binding that keeps the handle registry
    // honest. Before, it removed it too, and a child destroyed with its parent
    // stayed "valid" with a pointer to the freed window.
    #[cfg_attr(target_os = "macos", ignore)]
    #[test]
    fn unbind_all_keeps_handle_tracking_alive() {
        use super::*;
        use crate::prelude::*;
        use crate::widgets::{Frame, Panel, StaticText};
        use std::cell::{Cell, RefCell};
        use std::rc::Rc;

        let _gui_test = crate::app::GUI_TEST_LOCK.lock().unwrap();
        SystemOptions::set_option_by_int("msw.no-manifest-check", 1);
        let removed = Rc::new(Cell::new(None));
        let valid_after_destroy = Rc::new(Cell::new(None));
        let timer_store: Rc<RefCell<Option<Timer<Frame>>>> = Rc::new(RefCell::new(None));
        let (removed_in_loop, valid_in_loop, timer_in_loop) = (removed.clone(), valid_after_destroy.clone(), timer_store.clone());

        let res = crate::main(move |app| {
            let frame = Frame::builder().with_title("test").build();
            let panel = Panel::builder(&frame).build();
            let label = StaticText::builder(&panel).with_label("temp").build();
            label.bind_internal(EventType::DESTROY, |_| {});
            removed_in_loop.set(Some(label.unbind_all()));
            // Destroying the parent frees the label without going through the
            // label's own handle, so only its DESTROY binding can invalidate it.
            panel.destroy();

            let timer = Timer::new(&frame);
            let timer_cleanup = timer_in_loop.clone();
            let valid_in_tick = valid_in_loop.clone();
            timer.on_tick(move |_evt| {
                valid_in_tick.set(Some(label.is_valid()));
                timer_cleanup.borrow_mut().take();
                app.exit_main_loop();
            });
            timer.start(100, true);
            timer_in_loop.borrow_mut().replace(timer);
        });
        if let Err(e) = res {
            log::warn!("Test failed with error: {e:?}");
            return;
        }
        assert_eq!(removed.get(), Some(1), "unbind_all should count only the user's handler");
        assert_eq!(valid_after_destroy.get(), Some(false), "a destroyed child still looked valid");
    }
}
