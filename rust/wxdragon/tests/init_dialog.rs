//! GUI regression for the InitDialog event and `init_dialog`. Requires a desktop.
use std::cell::{Cell, RefCell};
use std::rc::Rc;
use wxdragon::prelude::*;

fn main() {
    SystemOptions::set_option_by_int("msw.no-manifest-check", 1);
    let finished = Rc::new(Cell::new(false));
    let finished_in_loop = finished.clone();
    let timer_store: Rc<RefCell<Option<Timer<Frame>>>> = Rc::new(RefCell::new(None));
    let timer_in_loop = timer_store.clone();
    wxdragon::main(move |app| {
        let frame = Frame::builder().with_title("Init dialog").build();
        let panel = Panel::builder(&frame).build();
        let timer = Timer::new(&frame);
        let timer_cleanup = timer_in_loop.clone();
        timer.on_tick(move |_| {
            timer_cleanup.borrow_mut().take();
            app.exit_main_loop();
        });
        timer.start(100, true);
        timer_in_loop.borrow_mut().replace(timer);

        let (on_panel, on_frame) = (Rc::new(Cell::new(0)), Rc::new(Cell::new(0)));
        let panel_count = on_panel.clone();
        panel.on_init_dialog(move |event| {
            panel_count.set(panel_count.get() + 1);
            event.skip(true);
        });
        let frame_count = on_frame.clone();
        frame.on_init_dialog(move |_| frame_count.set(frame_count.get() + 1));

        panel.init_dialog();
        assert_eq!(on_panel.get(), 1, "init_dialog should send the window one InitDialog event");
        assert_eq!(on_frame.get(), 0, "InitDialog shouldn't reach the window's parent");
        panel.init_dialog();
        assert_eq!(on_panel.get(), 2, "each init_dialog should send another InitDialog event");
        finished_in_loop.set(true);
    })
    .expect("could not initialize wxWidgets for the InitDialog regression");
    assert!(finished.get(), "InitDialog assertions did not finish");
}
