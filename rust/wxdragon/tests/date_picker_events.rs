//! GUI regression for the date a date picker's change event carries. Requires a desktop.
//!
//! The key needs a real key event, which only Windows can post to a window without taking focus,
//! so the check runs there and other platforms only build it.

#[cfg(windows)]
mod windows {
    use std::cell::{Cell, RefCell};
    use std::ffi::c_void;
    use std::rc::Rc;
    use wxdragon::prelude::*;

    #[link(name = "user32")]
    unsafe extern "system" {
        fn PostMessageW(window: *mut c_void, message: u32, wparam: usize, lparam: isize) -> i32;
    }

    const WM_KEYDOWN: u32 = 0x0100;
    const VK_UP: usize = 0x26;

    type Day = Option<(i32, u16, i16)>;

    fn day(date: Option<DateTime>) -> Day {
        date.map(|date| (date.year(), date.month(), date.day()))
    }

    pub fn run() {
        SystemOptions::set_option_by_int("msw.no-manifest-check", 1);
        // The date each change event carried, and the picker's value when it arrived.
        let seen: Rc<RefCell<Vec<(Day, Day)>>> = Rc::new(RefCell::new(Vec::new()));
        let seen_in_loop = seen.clone();
        let finished = Rc::new(Cell::new(false));
        let finished_in_loop = finished.clone();
        let timer_store: Rc<RefCell<Option<Timer<Frame>>>> = Rc::new(RefCell::new(None));
        let timer_in_loop = timer_store.clone();
        wxdragon::main(move |app| {
            let frame = Frame::builder().with_title("Date picker events").build();
            let picker = DatePickerCtrl::builder(&frame).build();
            picker.set_value(&DateTime::new(2026, 12, 5, 0, 0, 0));
            frame.show(true);
            let seen_events = seen_in_loop.clone();
            picker.on_date_changed(move |event| {
                seen_events
                    .borrow_mut()
                    .push((day(event.get_date()), day(picker.get_value())));
            });
            // Install the exit timer first: a key that never arrives must not hang the test.
            let timer = Timer::new(&frame);
            let timer_cleanup = timer_in_loop.clone();
            let finished_in_tick = finished_in_loop.clone();
            timer.on_tick(move |_| {
                finished_in_tick.set(true);
                timer_cleanup.borrow_mut().take();
                app.exit_main_loop();
            });
            timer.start(500, true);
            timer_in_loop.borrow_mut().replace(timer);
            let posted = unsafe { PostMessageW(picker.get_handle(), WM_KEYDOWN, VK_UP, 1) };
            assert_ne!(posted, 0, "could not post a key to the date picker");
        })
        .expect("could not initialize wxWidgets for date picker event regressions");
        assert!(finished.get(), "date picker event checks did not finish");
        let seen = seen.borrow();
        assert_eq!(seen.len(), 1, "one change event for one key");
        let (carried, value) = seen[0];
        assert!(value.is_some(), "the picker holds a date");
        assert_eq!(carried, value, "the event carries the picker's new date");
    }
}

fn main() {
    #[cfg(windows)]
    windows::run();
}
