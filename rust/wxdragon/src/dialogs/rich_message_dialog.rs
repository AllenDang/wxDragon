use crate::dialogs::Dialog;
use crate::dialogs::message_dialog::MessageDialogStyle;
use crate::window::WxWidget;
use std::ffi::CString;
use wxdragon_sys as ffi;

/// A message dialog that can also have a check box, such as "Don't ask again", details that start
/// collapsed, and a footer.
///
/// Windows shows its own task dialog. Other platforms show one made of ordinary controls, so prefer
/// [`MessageDialog`](crate::dialogs::message_dialog::MessageDialog) for a message that needs none of these.
///
/// ```no_run
/// # use wxdragon::prelude::*;
/// # fn ask(frame: &Frame) {
/// let dialog = RichMessageDialog::builder(frame, "Delete this file?", "Delete")
///     .with_style(MessageDialogStyle::YesNo | MessageDialogStyle::IconQuestion)
///     .build();
/// dialog.show_check_box("&Don't ask again", false);
/// let delete = dialog.show_modal() == ID_YES;
/// let ask_again = !dialog.is_check_box_checked();
/// # }
/// ```
#[derive(Clone)]
pub struct RichMessageDialog {
    dialog_base: Dialog,
}

fn c_string(text: &str) -> CString {
    CString::new(text).expect("RichMessageDialog text must not contain a null character")
}

impl RichMessageDialog {
    /// Creates a new RichMessageDialog from a raw pointer.
    /// # Safety
    /// The pointer must be a valid pointer to a wxRichMessageDialog.
    pub unsafe fn from_ptr(ptr: *mut ffi::wxd_RichMessageDialog_t) -> Self {
        RichMessageDialog {
            dialog_base: unsafe { Dialog::from_ptr(ptr as *mut ffi::wxd_Dialog_t) },
        }
    }

    pub fn builder<'a>(parent: &'a dyn WxWidget, message: &str, caption: &str) -> RichMessageDialogBuilder<'a> {
        RichMessageDialogBuilder {
            parent,
            message: message.to_string(),
            caption: caption.to_string(),
            style: MessageDialogStyle::OK,
        }
    }

    /// Shows the dialog modally and returns the ID of the button that closed it: `ID_OK`,
    /// `ID_CANCEL`, `ID_YES` or `ID_NO`.
    pub fn show_modal(&self) -> i32 {
        self.dialog_base.show_modal()
    }

    /// Shows a check box, or hides it when `label` is empty. Call it before `show_modal()`.
    pub fn show_check_box(&self, label: &str, checked: bool) {
        let label = c_string(label);
        unsafe { ffi::wxd_RichMessageDialog_ShowCheckBox(self.as_ptr(), label.as_ptr(), checked) }
    }

    /// Whether the check box is checked: as the user left it after `show_modal()`, and as
    /// [`show_check_box`](Self::show_check_box) set it before.
    pub fn is_check_box_checked(&self) -> bool {
        unsafe { ffi::wxd_RichMessageDialog_IsCheckBoxChecked(self.as_ptr()) }
    }

    /// Adds text that stays hidden until the user expands it, or removes it when `text` is empty.
    /// Call it before `show_modal()`.
    pub fn show_detailed_text(&self, text: &str) {
        let text = c_string(text);
        unsafe { ffi::wxd_RichMessageDialog_ShowDetailedText(self.as_ptr(), text.as_ptr()) }
    }

    /// Adds a second, less prominent message below the main one. Call it before `show_modal()`.
    pub fn set_extended_message(&self, message: &str) {
        let message = c_string(message);
        unsafe { ffi::wxd_RichMessageDialog_SetExtendedMessage(self.as_ptr(), message.as_ptr()) }
    }

    /// Sets the text at the bottom of the dialog, or removes it when `text` is empty. Call it before
    /// `show_modal()`.
    pub fn set_footer_text(&self, text: &str) {
        let text = c_string(text);
        unsafe { ffi::wxd_RichMessageDialog_SetFooterText(self.as_ptr(), text.as_ptr()) }
    }

    /// Sets the icon beside the footer text: `IconInformation`, `IconWarning`, `IconError` or
    /// `IconAuthNeeded`. wxWidgets doesn't allow `IconQuestion` here. Call it before `show_modal()`.
    pub fn set_footer_icon(&self, icon: MessageDialogStyle) {
        unsafe { ffi::wxd_RichMessageDialog_SetFooterIcon(self.as_ptr(), icon.bits() as i32) }
    }

    /// Overrides the labels of the "Yes" and "No" buttons of a dialog with the `YesNo` style. Call it
    /// before `show_modal()`.
    pub fn set_yes_no_labels(&self, yes: &str, no: &str) {
        let (yes, no) = (c_string(yes), c_string(no));
        unsafe { ffi::wxd_RichMessageDialog_SetYesNoLabels(self.as_ptr(), yes.as_ptr(), no.as_ptr()) }
    }

    /// Overrides the labels of the "OK" and "Cancel" buttons. Call it before `show_modal()`.
    pub fn set_ok_cancel_labels(&self, ok: &str, cancel: &str) {
        let (ok, cancel) = (c_string(ok), c_string(cancel));
        unsafe { ffi::wxd_RichMessageDialog_SetOKCancelLabels(self.as_ptr(), ok.as_ptr(), cancel.as_ptr()) }
    }

    pub fn as_ptr(&self) -> *mut ffi::wxd_RichMessageDialog_t {
        self.dialog_base.as_ptr() as *mut ffi::wxd_RichMessageDialog_t
    }
}

impl WxWidget for RichMessageDialog {
    fn handle_ptr(&self) -> *mut ffi::wxd_Window_t {
        self.dialog_base.handle_ptr()
    }
}

impl Drop for RichMessageDialog {
    fn drop(&mut self) {
        // Idempotent across clones of this dialog, unlike wxd_Window_Destroy.
        self.dialog_base.destroy_once();
    }
}

/// Builder for [`RichMessageDialog`].
pub struct RichMessageDialogBuilder<'a> {
    parent: &'a dyn WxWidget,
    message: String,
    caption: String,
    style: MessageDialogStyle,
}

impl RichMessageDialogBuilder<'_> {
    /// Sets the buttons and icon. The default is a single "OK" button.
    pub fn with_style(mut self, style: MessageDialogStyle) -> Self {
        self.style = style;
        self
    }

    pub fn build(self) -> RichMessageDialog {
        let message = c_string(&self.message);
        let caption = c_string(&self.caption);
        let parent = self.parent.handle_ptr();
        assert!(!parent.is_null(), "RichMessageDialog requires a valid parent window pointer.");
        let style = self.style.bits() as ffi::wxd_Style_t;
        let ptr = unsafe { ffi::wxd_RichMessageDialog_Create(parent, message.as_ptr(), caption.as_ptr(), style) };
        assert!(!ptr.is_null(), "Failed to create wxRichMessageDialog");
        unsafe { RichMessageDialog::from_ptr(ptr) }
    }
}
