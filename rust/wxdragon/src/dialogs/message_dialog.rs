use crate::dialogs::Dialog; // Use the Dialog from the parent module
use crate::window::WxWidget; // Keep this
use std::ffi::CString;
use wxdragon_sys as ffi;

// Opaque C pointer for wxMessageDialog
pub type MessageDialogPtr = *mut ffi::wxd_MessageDialog;

// Define MessageDialogStyle enum using the widget_style_enum macro
widget_style_enum!(
    name: MessageDialogStyle,
    doc: "Style flags for MessageDialog.",
    variants: {
        OK: ffi::WXD_OK, "Default button is 'OK'.",
        Cancel: ffi::WXD_CANCEL, "Include 'Cancel' button.",
        YesNo: ffi::WXD_YES_NO, "Use 'Yes' and 'No' buttons instead of 'OK' and 'Cancel'.",
        Yes: ffi::WXD_YES, "Include 'Yes' button.",
        No: ffi::WXD_NO, "Include 'No' button.",
        IconNone: ffi::WXD_ICON_NONE, "No icon.",
        IconWarning: ffi::WXD_ICON_WARNING, "Same as IconExclamation.",
        IconError: ffi::WXD_ICON_ERROR, "Same as IconHand.",
        IconQuestion: ffi::WXD_ICON_QUESTION, "Show a question mark icon.",
        IconInformation: ffi::WXD_ICON_INFORMATION, "Show an information symbol.",
        IconAuthNeeded: ffi::WXD_ICON_AUTH_NEEDED, "Show an authentication needed symbol.",
        Centre: ffi::WXD_CENTRE, "Center the dialog on its parent.",
        NoDefault: ffi::WXD_NO_DEFAULT, "Make 'No' the default button instead of 'Yes'. Only valid with YesNo.",
        CancelDefault: ffi::WXD_CANCEL_DEFAULT, "Make 'Cancel' the default button. Only valid with Cancel.",
        StayOnTop: ffi::WXD_STAY_ON_TOP, "Keep the message box on top of all other windows, not only its parent (MSW and GTK)."
    },
    default_variant: OK
);

// --- MessageDialog ---
#[derive(Clone)]
pub struct MessageDialog {
    // ptr: MessageDialogPtr, // This would be specific
    dialog_base: Dialog, // Composition: MessageDialog IS A Dialog
}

impl MessageDialog {
    /// Creates a new MessageDialog from a raw pointer.
    /// # Safety
    /// The pointer must be a valid pointer to a wxMessageDialog.
    pub unsafe fn from_ptr(ptr: MessageDialogPtr) -> Self {
        MessageDialog {
            dialog_base: unsafe { Dialog::from_ptr(ptr as *mut ffi::wxd_Dialog_t) },
        }
    }

    pub fn builder<'a>(parent: &'a dyn WxWidget, message: &str, caption: &str) -> MessageDialogBuilder<'a> {
        MessageDialogBuilder::new(parent, message, caption)
    }

    /// Shows the dialog modally.
    /// Returns an integer value which is usually one of the standard dialog return codes
    /// (e.g., ID_OK, ID_CANCEL, ID_YES, ID_NO).
    pub fn show_modal(&self) -> i32 {
        self.dialog_base.show_modal()
    }

    /// Overrides the default labels of the "Yes" and "No" buttons. Must be called
    /// before `show_modal()`. Only takes effect if the dialog was created with the
    /// `YesNo` style.
    pub fn set_yes_no_labels(&self, yes: &str, no: &str) {
        let c_yes = CString::new(yes).expect("CString::new failed for yes label");
        let c_no = CString::new(no).expect("CString::new failed for no label");
        unsafe {
            ffi::wxd_MessageDialog_SetYesNoLabels(self.as_ptr(), c_yes.as_ptr(), c_no.as_ptr());
        }
    }

    /// Overrides the default labels of the "OK" and "Cancel" buttons. Must be called
    /// before `show_modal()`.
    pub fn set_ok_cancel_labels(&self, ok: &str, cancel: &str) {
        let c_ok = CString::new(ok).expect("CString::new failed for ok label");
        let c_cancel = CString::new(cancel).expect("CString::new failed for cancel label");
        unsafe {
            ffi::wxd_MessageDialog_SetOKCancelLabels(self.as_ptr(), c_ok.as_ptr(), c_cancel.as_ptr());
        }
    }

    /// Adds a second, less prominent message below the main one. Must be called before `show_modal()`.
    pub fn set_extended_message(&self, message: &str) {
        let c_message = CString::new(message).expect("CString::new failed for extended message");
        unsafe {
            ffi::wxd_MessageDialog_SetExtendedMessage(self.as_ptr(), c_message.as_ptr());
        }
    }

    pub fn as_ptr(&self) -> MessageDialogPtr {
        self.dialog_base.as_ptr() as MessageDialogPtr
    }
}

impl WxWidget for MessageDialog {
    fn handle_ptr(&self) -> *mut ffi::wxd_Window_t {
        self.dialog_base.handle_ptr()
    }
}

// MessageDialogs are Windows (via Dialog base)

// MessageDialogs are EvtHandlers (via Dialog base)

impl Drop for MessageDialog {
    fn drop(&mut self) {
        // destroy_once() is idempotent across Clones of this dialog - see its
        // doc comment for why calling wxd_Window_Destroy directly here would
        // risk a double-free.
        self.dialog_base.destroy_once();
    }
}

// --- MessageDialogBuilder ---
pub struct MessageDialogBuilder<'a> {
    parent: &'a dyn WxWidget,
    message: String,
    caption: String,
    style: MessageDialogStyle, // Using the enum instead of i64
}

impl<'a> MessageDialogBuilder<'a> {
    pub fn new(parent: &'a dyn WxWidget, message: &str, caption: &str) -> Self {
        MessageDialogBuilder {
            parent,
            message: message.to_string(),
            caption: caption.to_string(),
            style: MessageDialogStyle::OK, // Default style
        }
    }

    pub fn with_style(mut self, style: MessageDialogStyle) -> Self {
        self.style = style;
        self
    }

    // Convenience methods for common styles might be added later, e.g.:
    // pub fn ok(mut self) -> Self { self.style = MessageDialogStyle::OK; self }
    // pub fn yes_no(mut self) -> Self { self.style = MessageDialogStyle::YesNo; self }

    pub fn build(self) -> MessageDialog {
        let c_message = CString::new(self.message).expect("CString::new failed for message");
        let c_caption = CString::new(self.caption).expect("CString::new failed for caption");
        let parent_ptr = self.parent.handle_ptr();
        assert!(!parent_ptr.is_null(), "MessageDialog requires a valid parent window pointer.");

        let ptr = unsafe {
            ffi::wxd_MessageDialog_Create(
                parent_ptr,
                c_message.as_ptr(),
                c_caption.as_ptr(),
                self.style.bits() as ffi::wxd_Style_t,
            )
        };
        if ptr.is_null() {
            panic!("Failed to create wxMessageDialog");
        }
        unsafe { MessageDialog::from_ptr(ptr) }
    }
}
