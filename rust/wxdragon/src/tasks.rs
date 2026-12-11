//! Async tasks that run on the GUI thread.
//!
//! A task is a future that the event loop polls between events. It runs on the GUI
//! thread only, so it may hold widgets, `Rc`s and other values that can't cross threads
//! between its awaits, and call any widget method directly.
//!
//! No async runtime is involved. A future that finishes on another thread, such as a
//! channel's receiver or a runtime's join handle, wakes the task from that thread, and the
//! task then continues on the GUI thread.
//!
//! ```no_run
//! use wxdragon::prelude::*;
//! use wxdragon::tasks;
//! # async fn download() -> String { String::new() }
//!
//! # fn demo(frame: &Frame, button: &Button, label: StaticText) {
//! let frame = *frame;
//! button.on_click(move |_| {
//!     // Cancelled if the frame is destroyed before the download finishes.
//!     tasks::spawn_for(&frame, async move {
//!         label.set_label("Downloading...");
//!         let text = download().await;
//!         label.set_label(&text);
//!     });
//! });
//! # }
//! ```

use std::cell::RefCell;
use std::collections::HashMap;
use std::collections::hash_map::Entry;

use async_task::Runnable;
pub use async_task::Task;

use crate::event::{EventType, WxEvtHandler};
use crate::window::WxWidget;

thread_local! {
    /// The tasks started by `spawn_for`, by the window they belong to.
    static OWNED: RefCell<HashMap<usize, Vec<Task<()>>>> = RefCell::new(HashMap::new());
}

/// Runs `future` on the GUI thread and returns a [`Task`] to await its output.
///
/// Dropping the returned [`Task`] cancels the future: it isn't polled again, and is
/// dropped at the await it was waiting on. Call [`Task::detach`] to let it run on its own,
/// or use [`spawn_for`] to tie it to a window.
///
/// The future is first polled from the event loop, not inside this call, so the caller may
/// keep borrowing what the future uses until it returns. A task still running when the
/// event loop exits is never polled again.
///
/// # Panics
///
/// If called from a thread other than the GUI thread.
pub fn spawn_local<F>(future: F) -> Task<F::Output>
where
    F: Future + 'static,
    F::Output: 'static,
{
    assert!(
        crate::app::is_main_thread(),
        "wxdragon::tasks::spawn_local must be called on the GUI thread"
    );
    let (runnable, task) = async_task::spawn_local(future, schedule);
    runnable.schedule();
    task
}

// Every poll is a callback of its own rather than part of whoever woke the task, which
// may be another thread, or GUI code still borrowing what the task uses.
fn schedule(runnable: Runnable) {
    crate::app::call_after(move || {
        runnable.run();
    });
}

/// Runs `future` on the GUI thread like [`spawn_local`], and cancels it when `window` is
/// destroyed.
///
/// Use it for work that only matters while the window exists, such as loading what a
/// dialog shows. Does nothing if `window` has already been destroyed.
///
/// # Panics
///
/// If called from a thread other than the GUI thread.
pub fn spawn_for<W, F>(window: &W, future: F)
where
    W: WxWidget + WxEvtHandler,
    F: Future<Output = ()> + 'static,
{
    let window_ptr = window.handle_ptr();
    if window_ptr.is_null() {
        return;
    }
    let task = spawn_local(future);
    let first = OWNED.with_borrow_mut(|owned| match owned.entry(window_ptr as usize) {
        Entry::Occupied(mut tasks) => {
            tasks.get_mut().retain(|task| !task.is_finished());
            tasks.get_mut().push(task);
            false
        }
        Entry::Vacant(slot) => {
            slot.insert(vec![task]);
            true
        }
    });
    if first {
        crate::event::bind_lifetime_internal(window, EventType::DESTROY, move |event| {
            // Destroy events from the window's children reach it too.
            if event.event_object_ptr() == window_ptr {
                // Dropped after the borrow ends, since dropping a task may run code that
                // spawns another.
                let tasks = OWNED.with_borrow_mut(|owned| owned.remove(&(window_ptr as usize)));
                drop(tasks);
            }
        });
    }
}
