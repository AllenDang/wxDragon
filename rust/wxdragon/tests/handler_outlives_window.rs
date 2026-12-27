//! GUI regression for a window that is deleted while one of its own event handlers is
//! running. The handler's captures used to be freed under it. Requires a desktop.
use std::cell::{Cell, RefCell};
use std::rc::Rc;
use wxdragon::prelude::*;

const CMD_ID: i32 = ID_HIGHEST + 1;
const CAPTURED: &str = "a string the handler captured";

struct DropProbe(Rc<Cell<usize>>);

impl Drop for DropProbe {
    fn drop(&mut self) {
        self.0.set(self.0.get() + 1);
    }
}

/// A handler asks for its own window's destruction, then shows a modal dialog. The dialog's
/// event loop carries the destruction out while the handler is still on the stack.
fn verify_destroy_then_nested_loop(frame: Frame) {
    let panel = Panel::builder(&frame).build();
    let drops = Rc::new(Cell::new(0));
    let probe = DropProbe(drops.clone());
    let drops_in_handler = drops.clone();
    let text = String::from(CAPTURED);
    let finished = Rc::new(Cell::new(false));
    let finished_in_handler = finished.clone();
    let later_calls = Rc::new(Cell::new(0));
    let later_recorded = later_calls.clone();

    panel.bind_with_id_internal(EventType::MENU, CMD_ID, move |_| {
        let _keep_capture = &probe;
        panel.destroy();

        let dialog = Dialog::builder(&frame, "Nested event loop").build();
        let timer = Timer::new(&dialog);
        timer.on_tick(move |_| dialog.end_modal(ID_OK));
        timer.start(50, true);
        dialog.show_modal();
        drop(timer);
        dialog.destroy();

        // The panel is gone, but what this handler captured is not.
        assert!(!panel.is_valid(), "the nested event loop did not delete the panel");
        assert_eq!(drops_in_handler.get(), 0, "the captures were dropped while the handler ran");
        assert_eq!(text, CAPTURED);
        finished_in_handler.set(true);
    });
    // A handler bound after it doesn't run once the window is gone.
    panel.bind_with_id_internal(EventType::MENU, CMD_ID, move |_| {
        later_recorded.set(later_recorded.get() + 1);
    });

    panel.process_menu_command(CMD_ID);
    assert!(finished.get(), "the handler did not run to its end");
    assert_eq!(later_calls.get(), 0);
    // The captures go as soon as the handler has returned.
    assert_eq!(drops.get(), 1);
    assert_eq!(Rc::strong_count(&later_calls), 1);
}

fn main() {
    SystemOptions::set_option_by_int("msw.no-manifest-check", 1);
    let finished = Rc::new(Cell::new(false));
    let finished_in_loop = finished.clone();
    let timer_store: Rc<RefCell<Option<Timer<Frame>>>> = Rc::new(RefCell::new(None));
    let timer_in_loop = timer_store.clone();
    wxdragon::main(move |app| {
        let frame = Frame::builder().with_title("Handler outlives its window").build();
        // Install the exit timer first: caught assertion panics must not hang the test.
        let timer = Timer::new(&frame);
        let timer_cleanup = timer_in_loop.clone();
        timer.on_tick(move |_| {
            timer_cleanup.borrow_mut().take();
            app.exit_main_loop();
        });
        timer.start(500, true);
        timer_in_loop.borrow_mut().replace(timer);

        verify_destroy_then_nested_loop(frame);
        finished_in_loop.set(true);
    })
    .expect("could not initialize wxWidgets");
    assert!(finished.get(), "the assertions did not finish");
}
