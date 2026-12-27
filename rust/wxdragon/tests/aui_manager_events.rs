//! Regression for binding an `AuiManager`'s events, which used to bind them on wxDragon's
//! wrapper around the manager instead of on the manager, and crash.
//! Requires a graphical session. Run with --features aui --test aui_manager_events.
use std::cell::{Cell, RefCell};
use std::rc::Rc;
use wxdragon::prelude::*;

fn main() {
    SystemOptions::set_option_by_int("msw.no-manifest-check", 1);
    let renders = Rc::new(Cell::new(0));
    let renders_in_loop = renders.clone();
    let drops = Rc::new(Cell::new(0));
    let drops_in_loop = drops.clone();
    let finished = Rc::new(Cell::new(false));
    let finished_in_loop = finished.clone();
    let timer_store: Rc<RefCell<Option<Timer<Frame>>>> = Rc::new(RefCell::new(None));
    let manager_store = Rc::new(Cell::new(None));
    let manager_in_loop = manager_store.clone();
    wxdragon::main(move |_| {
        let frame = Frame::builder().with_title("AUI manager events").build();
        let manager = AuiManager::builder(&frame).build();
        let pane = Panel::builder(&frame).build();
        assert!(manager.add_pane(&pane, DockDirection::Left, "Pane"));

        struct CountDrop(Rc<Cell<usize>>);
        impl Drop for CountDrop {
            fn drop(&mut self) {
                self.0.set(self.0.get() + 1);
            }
        }
        let probe = CountDrop(drops_in_loop.clone());
        let recorded = renders_in_loop.clone();
        manager.on_render(move |event| {
            let _keep_capture = &probe;
            recorded.set(recorded.get() + 1);
            event.skip();
        });
        manager.on_pane_button(|_| {});
        manager.on_pane_close(|_| {});
        manager.on_pane_maximize(|_| {});
        manager.on_pane_restore(|_| {});
        manager.on_pane_activated(|_| {});

        frame.show(true);
        assert!(manager.update());
        manager_in_loop.set(Some(manager));

        // Give the frame time to paint, which is when the manager sends its render event,
        // then destroy it so the manager and its handlers go too.
        let timer = Timer::new(&frame);
        let cleanup = timer_store.clone();
        let done = finished_in_loop.clone();
        timer.on_tick(move |_| {
            cleanup.borrow_mut().take();
            done.set(true);
            frame.destroy();
        });
        timer.start(500, true);
        timer_store.borrow_mut().replace(timer);
    })
    .expect("could not initialize wxWidgets");
    assert!(finished.get(), "the frame was never destroyed");
    assert!(renders.get() > 0, "the manager's render handler never ran");
    assert!(!manager_store.get().expect("manager was built").is_valid());
    assert_eq!(drops.get(), 1, "the render handler's captures were not dropped exactly once");
}
