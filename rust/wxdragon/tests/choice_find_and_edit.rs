//! GUI regression for finding, renaming and removing a choice control's items. Requires a desktop.
use std::cell::{Cell, RefCell};
use std::rc::Rc;
use wxdragon::prelude::*;

fn verify_choice(frame: Frame) {
    let choice = Choice::builder(&frame).build();
    for item in ["Red", "Green", "Blue"] {
        choice.append(item);
    }

    assert_eq!(choice.find_string("Green", true), Some(1));
    assert_eq!(choice.find_string("green", true), None);
    assert_eq!(choice.find_string("green", false), Some(1));
    assert_eq!(choice.find_string("Purple", false), None);

    assert!(choice.set_string_selection("blue"));
    assert_eq!(choice.get_selection(), Some(2));
    assert!(!choice.set_string_selection("Purple"));
    assert_eq!(choice.get_selection(), Some(2));

    choice.set_string(0, "Crimson");
    assert_eq!(choice.get_string(0).as_deref(), Some("Crimson"));
    // Out of range: wxWidgets would assert, so nothing happens.
    choice.set_string(10, "Nothing");
    choice.delete(10);
    assert_eq!(choice.get_count(), 3);

    choice.delete(1);
    assert_eq!(choice.get_count(), 2);
    assert_eq!(choice.get_string(1).as_deref(), Some("Blue"));
    assert_eq!(choice.find_string("Green", false), None);
}

fn main() {
    SystemOptions::set_option_by_int("msw.no-manifest-check", 1);
    let finished = Rc::new(Cell::new(false));
    let finished_in_loop = finished.clone();
    let timer_store: Rc<RefCell<Option<Timer<Frame>>>> = Rc::new(RefCell::new(None));
    let timer_in_loop = timer_store.clone();
    wxdragon::main(move |app| {
        let frame = Frame::builder().with_title("Choice find and edit").build();
        // Install the exit timer first: caught assertion panics must not hang the test.
        let timer = Timer::new(&frame);
        let timer_cleanup = timer_in_loop.clone();
        timer.on_tick(move |_| {
            timer_cleanup.borrow_mut().take();
            app.exit_main_loop();
        });
        timer.start(100, true);
        timer_in_loop.borrow_mut().replace(timer);

        verify_choice(frame);
        finished_in_loop.set(true);
    })
    .expect("could not initialize wxWidgets for choice regressions");
    assert!(finished.get(), "choice assertions did not finish");
}
