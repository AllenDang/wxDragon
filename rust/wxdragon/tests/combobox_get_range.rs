//! GUI regression for a combo box's text range. A range starting before the text made
//! wxWidgets throw a C++ exception, which aborted the program. Requires a desktop.
use std::cell::{Cell, RefCell};
use std::rc::Rc;
use wxdragon::prelude::*;

fn verify(frame: &Frame) {
    let combo = ComboBox::builder(frame).with_value("abcdef").build();
    assert_eq!(combo.get_range(0, 6), "abcdef");
    assert_eq!(combo.get_range(1, 3), "bc");
    // A range that isn't within the text is empty.
    assert_eq!(combo.get_range(-1, 2), "");
    assert_eq!(combo.get_range(i64::MIN, 2), "");
    assert_eq!(combo.get_range(-3, -1), "");
    assert_eq!(combo.get_range(2, 7), "");
    // Positions too large for a C `long` on Windows must not be cut down to ones in the text.
    assert_eq!(combo.get_range(1 << 32, (1 << 32) + 2), "");
    assert_eq!(combo.get_range(0, (1 << 32) + 2), "");
    assert_eq!(combo.get_range(0, i64::MAX), "");
    assert_eq!(combo.get_range(3, 3), "");
    assert_eq!(combo.get_range(4, 2), "");
}

fn main() {
    SystemOptions::set_option_by_int("msw.no-manifest-check", 1);
    let finished = Rc::new(Cell::new(false));
    let finished_in_loop = finished.clone();
    let timer_store: Rc<RefCell<Option<Timer<Frame>>>> = Rc::new(RefCell::new(None));
    let timer_in_loop = timer_store.clone();
    wxdragon::main(move |app| {
        let frame = Frame::builder().with_title("Combo box text range").build();
        // Install the exit timer first: caught assertion panics must not hang the test.
        let timer = Timer::new(&frame);
        let timer_cleanup = timer_in_loop.clone();
        timer.on_tick(move |_| {
            timer_cleanup.borrow_mut().take();
            app.exit_main_loop();
        });
        timer.start(100, true);
        timer_in_loop.borrow_mut().replace(timer);

        verify(&frame);
        finished_in_loop.set(true);
    })
    .expect("could not initialize wxWidgets for combo box text range regressions");
    assert!(finished.get(), "combo box text range assertions did not finish");
}
