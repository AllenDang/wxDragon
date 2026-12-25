//! GUI regression for a gauge's range and indeterminate mode. Requires a desktop.
use std::cell::{Cell, RefCell};
use std::rc::Rc;
use wxdragon::prelude::*;

fn verify_gauge(frame: Frame) {
    let gauge = Gauge::builder(&frame).with_range(40).build();
    assert_eq!(gauge.get_range(), 40);
    gauge.set_range(250);
    assert_eq!(gauge.get_range(), 250);

    gauge.pulse();
    gauge.pulse();
    // Setting a value leaves indeterminate mode.
    gauge.set_value(125);
    assert_eq!(gauge.get_value(), 125);
    assert_eq!(gauge.get_range(), 250);
}

fn main() {
    SystemOptions::set_option_by_int("msw.no-manifest-check", 1);
    let finished = Rc::new(Cell::new(false));
    let finished_in_loop = finished.clone();
    let timer_store: Rc<RefCell<Option<Timer<Frame>>>> = Rc::new(RefCell::new(None));
    let timer_in_loop = timer_store.clone();
    wxdragon::main(move |app| {
        let frame = Frame::builder().with_title("Gauge pulse and range").build();
        // Install the exit timer first: caught assertion panics must not hang the test.
        let timer = Timer::new(&frame);
        let timer_cleanup = timer_in_loop.clone();
        timer.on_tick(move |_| {
            timer_cleanup.borrow_mut().take();
            app.exit_main_loop();
        });
        timer.start(100, true);
        timer_in_loop.borrow_mut().replace(timer);

        verify_gauge(frame);
        finished_in_loop.set(true);
    })
    .expect("could not initialize wxWidgets for gauge regressions");
    assert!(finished.get(), "gauge assertions did not finish");
}
