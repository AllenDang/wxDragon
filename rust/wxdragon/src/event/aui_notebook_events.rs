//! AUI notebook events. Event data is borrowed from native dispatch: use it only
//! inside the callback and copy indices/IDs before scheduling deferred work.
use crate::event::{Event, EventType};
use wxdragon_sys as ffi;

/// Events emitted by an AUI notebook.
#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub enum AuiNotebookEvent {
    /// Before selecting a page; may be vetoed.
    PageChanging,
    /// After selecting a page.
    PageChanged,
    /// Before a user closes a page; may be vetoed. DeletePage does not emit this.
    PageClose,
    /// After a user closes a page. Selection is the removed logical index,
    /// not the newly selected page. DeletePage does not emit this.
    PageClosed,
    /// After a drag completes. Query the notebook's visual order again.
    DragDone,
}

/// A native AUI notebook event, valid only during its callback.
#[derive(Debug)]
pub struct AuiNotebookEventData<'a> {
    event: Event<'a>,
}

impl<'a> AuiNotebookEventData<'a> {
    pub fn new(event: Event<'a>) -> Self {
        Self { event }
    }

    /// Logical page index (not visual tab position), or None for wxNOT_FOUND.
    pub fn get_selection(&self) -> Option<usize> {
        let index = unsafe { ffi::wxd_AuiNotebookEvent_GetSelection(self.event._as_ptr()) };
        usize::try_from(index).ok()
    }

    /// Previous selection as reported by wxWidgets. For PageClose this is the
    /// visual position of the closing tab within its tab control.
    pub fn get_old_selection(&self) -> Option<usize> {
        let index = unsafe { ffi::wxd_AuiNotebookEvent_GetOldSelection(self.event._as_ptr()) };
        usize::try_from(index).ok()
    }

    pub fn skip(&self, skip: bool) {
        self.event.skip(skip);
    }
    pub fn can_veto(&self) -> bool {
        matches!(
            self.event.get_event_type(),
            Some(EventType::AUI_NOTEBOOK_PAGE_CHANGING | EventType::AUI_NOTEBOOK_PAGE_CLOSE)
        )
    }
    pub fn veto(&self) {
        if self.can_veto() {
            self.event.veto();
        }
    }
    pub fn is_allowed(&self) -> bool {
        !self.event.is_vetoed()
    }
    /// Clears a veto on PageChanging or PageClose.
    pub fn allow(&self) {
        if self.can_veto() {
            unsafe {
                ffi::wxd_AuiNotebookEvent_Allow(self.event._as_ptr());
            }
        }
    }
}

crate::implement_category_event_handlers!(
    AuiNotebookEvents, AuiNotebookEvent, AuiNotebookEventData,
    PageChanging => page_changing, EventType::AUI_NOTEBOOK_PAGE_CHANGING,
    PageChanged => page_changed, EventType::AUI_NOTEBOOK_PAGE_CHANGED,
    PageClose => page_close, EventType::AUI_NOTEBOOK_PAGE_CLOSE,
    PageClosed => page_closed, EventType::AUI_NOTEBOOK_PAGE_CLOSED,
    DragDone => drag_done, EventType::AUI_NOTEBOOK_DRAG_DONE
);
