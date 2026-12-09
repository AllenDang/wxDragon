//! GUI regression for loading macOS's SF Symbols as bitmap bundles. Requires a desktop.
#[cfg(target_os = "macos")]
fn main() {
    use std::cell::{Cell, RefCell};
    use std::rc::Rc;
    use wxdragon::prelude::*;

    let finished = Rc::new(Cell::new(false));
    let finished_in_loop = finished.clone();
    let timer_store: Rc<RefCell<Option<Timer<Frame>>>> = Rc::new(RefCell::new(None));
    let timer_in_loop = timer_store.clone();
    wxdragon::main(move |app| {
        let frame = Frame::builder().with_title("System symbols").build();
        let timer = Timer::new(&frame);
        let timer_cleanup = timer_in_loop.clone();
        timer.on_tick(move |_| {
            timer_cleanup.borrow_mut().take();
            app.exit_main_loop();
        });
        timer.start(100, true);
        timer_in_loop.borrow_mut().replace(timer);

        let icon = BitmapBundle::from_system_symbol("gearshape").expect("macOS 11 and later have the gearshape symbol");
        assert!(icon.is_ok(), "the gearshape bundle should hold an image");
        let size = icon.get_default_size();
        assert!(
            size.width > 0 && size.height > 0,
            "the gearshape symbol has no size: {size:?}"
        );
        assert!(
            icon.get_bitmap(Size::new(32, 32)).is_some_and(|bitmap| bitmap.is_ok()),
            "the symbol should draw at a size it was asked for"
        );
        assert!(
            BitmapBundle::from_system_symbol("no.such.symbol.anywhere").is_none(),
            "an unknown symbol should give None"
        );
        assert!(
            BitmapBundle::from_system_symbol("").is_none(),
            "an empty name should give None"
        );
        finished_in_loop.set(true);
    })
    .expect("could not initialize wxWidgets for the system symbol regression");
    assert!(finished.get(), "system symbol assertions did not finish");
}

#[cfg(not(target_os = "macos"))]
fn main() {}
