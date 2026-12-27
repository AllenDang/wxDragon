//! GUI regression for a slider's line and page sizes, ticks and selection range. Requires a desktop.
use std::cell::{Cell, RefCell};
use std::rc::Rc;
use wxdragon::prelude::*;

fn verify_slider(frame: Frame) {
    let slider = Slider::builder(&frame)
        .with_min_value(0)
        .with_max_value(100)
        .with_style(SliderStyle::AutoTicks | SliderStyle::SelRange)
        .build();

    slider.set_line_size(5);
    assert_eq!(slider.get_line_size(), 5);
    slider.set_page_size(25);
    assert_eq!(slider.get_page_size(), 25);

    slider.set_tick_freq(10);
    assert_eq!(slider.get_tick_freq(), 10);
    slider.set_tick(33);
    slider.clear_ticks();

    slider.set_selection(20, 60);
    // Only the Windows trackbar has a selection range.
    #[cfg(windows)]
    {
        assert_eq!((slider.get_sel_start(), slider.get_sel_end()), (20, 60));
        slider.clear_sel();
        assert_eq!(slider.get_sel_start(), slider.get_sel_end());
    }
    #[cfg(not(windows))]
    slider.clear_sel();
}

fn main() {
    SystemOptions::set_option_by_int("msw.no-manifest-check", 1);
    let finished = Rc::new(Cell::new(false));
    let finished_in_loop = finished.clone();
    let timer_store: Rc<RefCell<Option<Timer<Frame>>>> = Rc::new(RefCell::new(None));
    let timer_in_loop = timer_store.clone();
    wxdragon::main(move |app| {
        let frame = Frame::builder().with_title("Slider ticks and steps").build();
        // Install the exit timer first: caught assertion panics must not hang the test.
        let timer = Timer::new(&frame);
        let timer_cleanup = timer_in_loop.clone();
        timer.on_tick(move |_| {
            timer_cleanup.borrow_mut().take();
            app.exit_main_loop();
        });
        timer.start(100, true);
        timer_in_loop.borrow_mut().replace(timer);

        verify_slider(frame);
        finished_in_loop.set(true);
    })
    .expect("could not initialize wxWidgets for slider regressions");
    assert!(finished.get(), "slider assertions did not finish");
}
