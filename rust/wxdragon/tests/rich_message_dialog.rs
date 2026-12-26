//! GUI regression for RichMessageDialog's check box state. Requires a desktop.
use std::cell::{Cell, RefCell};
use std::rc::Rc;
use wxdragon::prelude::*;

fn verify_check_box(frame: &Frame) {
    let dialog = RichMessageDialog::builder(frame, "Delete “Café”?", "Delete")
        .with_style(MessageDialogStyle::YesNo | MessageDialogStyle::IconWarning)
        .build();
    assert!(!dialog.is_check_box_checked(), "there is no check box yet");
    dialog.show_check_box("&Don't ask again", true);
    assert!(dialog.is_check_box_checked());
    dialog.show_check_box("&Don't ask again", false);
    assert!(!dialog.is_check_box_checked());
    dialog.set_extended_message("It can't be undone.");
    dialog.show_detailed_text("C:\\Café.txt");
    dialog.set_footer_text("Files on a network drive skip the Recycle Bin.");
    dialog.set_footer_icon(MessageDialogStyle::IconInformation);
    dialog.set_yes_no_labels("&Delete", "&Keep");
    dialog.set_ok_cancel_labels("&Go", "&Stop");
    // Two clones going away must destroy the dialog only once.
    drop(dialog.clone());

    let plain = MessageDialog::builder(frame, "Delete it?", "Delete").build();
    plain.set_extended_message("It can't be undone.");
}

fn main() {
    SystemOptions::set_option_by_int("msw.no-manifest-check", 1);
    let finished = Rc::new(Cell::new(false));
    let finished_in_loop = finished.clone();
    let timer_store: Rc<RefCell<Option<Timer<Frame>>>> = Rc::new(RefCell::new(None));
    let timer_in_loop = timer_store.clone();
    wxdragon::main(move |app| {
        let frame = Frame::builder().with_title("Rich message dialog").build();
        // Install the exit timer first: caught assertion panics must not hang the test.
        let timer = Timer::new(&frame);
        let timer_cleanup = timer_in_loop.clone();
        timer.on_tick(move |_| {
            timer_cleanup.borrow_mut().take();
            app.exit_main_loop();
        });
        timer.start(100, true);
        timer_in_loop.borrow_mut().replace(timer);

        verify_check_box(&frame);
        finished_in_loop.set(true);
    })
    .expect("could not initialize wxWidgets for rich message dialog regressions");
    assert!(finished.get(), "rich message dialog assertions did not finish");
}
