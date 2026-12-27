//! Regression for event data types reading an event of another kind. Their accessors used
//! to cast the event to the class they expected without checking it, and read past the end
//! of a smaller event. Requires a graphical session.
use std::cell::{Cell, RefCell};
use std::rc::Rc;
use wxdragon::event::FSWatcherEventData;
use wxdragon::prelude::*;
use wxdragon::widgets::colour_picker_ctrl::ColourPickerCtrlEventData;
use wxdragon::widgets::list_ctrl::ListCtrlEventData;

const CMD_ID: i32 = ID_HIGHEST + 1;

/// Sends `panel` a menu command, a plain command event, and gives it to each event data
/// type that wraps a larger event class.
fn verify(panel: Panel) -> usize {
    let checks = Rc::new(Cell::new(0));

    let done = checks.clone();
    panel.bind_with_id_internal(EventType::MENU, CMD_ID, move |event| {
        let data = ColourPickerCtrlEventData::new(event);
        assert_eq!(data.get_colour(), Some(Colour::new(0, 0, 0, 0)));
        done.set(done.get() + 1);
    });

    let done = checks.clone();
    panel.bind_with_id_internal(EventType::MENU, CMD_ID, move |event| {
        let data = ListCtrlEventData::new(event);
        assert_eq!(data.get_item_index(), -1);
        assert_eq!(data.get_column(), None);
        assert_eq!(data.get_label(), None);
        assert_eq!(data.is_edit_cancelled(), Some(true));
        done.set(done.get() + 1);
    });

    let done = checks.clone();
    panel.bind_with_id_internal(EventType::MENU, CMD_ID, move |event| {
        let data = FSWatcherEventData::new(event);
        assert_eq!(data.get_change_type().bits(), 0);
        assert_eq!(data.get_path(), "");
        assert_eq!(data.get_new_path(), "");
        assert!(!data.is_error());
        assert_eq!(data.get_error_description(), "");
        done.set(done.get() + 1);
    });

    panel.process_menu_command(CMD_ID);
    panel.unbind_all();
    checks.get()
}

fn main() {
    SystemOptions::set_option_by_int("msw.no-manifest-check", 1);
    let checks = Rc::new(Cell::new(0));
    let checks_in_loop = checks.clone();
    let timer_store: Rc<RefCell<Option<Timer<Frame>>>> = Rc::new(RefCell::new(None));
    wxdragon::main(move |app| {
        let frame = Frame::builder().with_title("Event data of another kind").build();
        let panel = Panel::builder(&frame).build();
        // Install the exit timer first: a failed assertion must not hang the test.
        let timer = Timer::new(&frame);
        let cleanup = timer_store.clone();
        timer.on_tick(move |_| {
            cleanup.borrow_mut().take();
            app.exit_main_loop();
        });
        timer.start(100, true);
        timer_store.borrow_mut().replace(timer);
        checks_in_loop.set(verify(panel));
    })
    .expect("could not initialize wxWidgets");
    assert_eq!(checks.get(), 3, "not every handler ran its checks");
}
