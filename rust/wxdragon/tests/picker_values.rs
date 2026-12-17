//! GUI regression for reading the value of a date or time picker. Requires a desktop.
use std::cell::{Cell, RefCell};
use std::rc::Rc;
use wxdragon::prelude::*;

fn verify_values(frame: Frame) {
    let date = DatePickerCtrl::builder(&frame)
        .with_style(DatePickerCtrlStyle::AllowNone)
        .build();
    // macOS does not support AllowNone.
    #[cfg(not(target_os = "macos"))]
    {
        date.set_value(&DateTime::default());
        assert!(date.get_value().is_none());
    }

    date.set_value(&DateTime::new(2026, 12, 5, 0, 0, 0));
    let chosen = date.get_value().expect("the date that was set");
    assert_eq!((chosen.year(), chosen.month(), chosen.day()), (2026, 12, 5));

    let time = TimePickerCtrl::builder(&frame).build();
    time.set_value(&DateTime::new(2026, 12, 5, 14, 30, 0));
    let chosen = time.get_value().expect("the time that was set");
    assert_eq!((chosen.hour(), chosen.minute()), (14, 30));
}

fn main() {
    SystemOptions::set_option_by_int("msw.no-manifest-check", 1);
    let finished = Rc::new(Cell::new(false));
    let finished_in_loop = finished.clone();
    let timer_store: Rc<RefCell<Option<Timer<Frame>>>> = Rc::new(RefCell::new(None));
    let timer_in_loop = timer_store.clone();
    wxdragon::main(move |app| {
        let frame = Frame::builder().with_title("Picker values").build();
        // Install the exit timer first: caught assertion panics must not hang the test.
        let timer = Timer::new(&frame);
        let timer_cleanup = timer_in_loop.clone();
        timer.on_tick(move |_| {
            timer_cleanup.borrow_mut().take();
            app.exit_main_loop();
        });
        timer.start(100, true);
        timer_in_loop.borrow_mut().replace(timer);

        verify_values(frame);
        finished_in_loop.set(true);
    })
    .expect("could not initialize wxWidgets for picker value regressions");
    assert!(finished.get(), "picker value assertions did not finish");
}
