//! GUI regression for reading the selection of a multiple-selection list box. Requires a desktop.
use std::cell::{Cell, RefCell};
use std::rc::Rc;
use wxdragon::prelude::*;

const ITEMS: [&str; 5] = ["a", "b", "c", "d", "e"];

fn verify_selections(frame: Frame) {
    let multiple = ListBox::builder(&frame).with_style(ListBoxStyle::Multiple).build();
    multiple.set_items(&ITEMS);
    assert!(multiple.get_selections().is_empty());
    // These used to fail wxWidgets' assertion on Windows and GTK.
    assert_eq!(multiple.get_selection(), None);
    assert_eq!(multiple.get_string_selection(), None);

    multiple.set_selection(3, true);
    multiple.set_selection(1, true);
    assert_eq!(multiple.get_selections(), vec![1, 3]);
    assert!(multiple.is_selected(1));
    assert!(!multiple.is_selected(2));
    assert_eq!(multiple.get_selection(), Some(1));
    assert_eq!(multiple.get_string_selection().as_deref(), Some("b"));

    multiple.deselect(1);
    assert_eq!(multiple.get_selections(), vec![3]);
    multiple.deselect_all();
    assert!(multiple.get_selections().is_empty());

    let extended = ListBox::builder(&frame).with_style(ListBoxStyle::Extended).build();
    extended.set_items(&ITEMS);
    extended.set_selection(0, true);
    extended.set_selection(4, true);
    assert_eq!(extended.get_selections(), vec![0, 4]);

    let single = ListBox::builder(&frame).build();
    single.set_items(&ITEMS);
    assert_eq!(single.get_string_selection(), None);
    single.set_selection(2, true);
    assert_eq!(single.get_selections(), vec![2]);
    assert_eq!(single.get_selection(), Some(2));
    assert_eq!(single.get_string_selection().as_deref(), Some("c"));
    single.deselect_all();
    assert_eq!(single.get_selection(), None);
}

fn main() {
    SystemOptions::set_option_by_int("msw.no-manifest-check", 1);
    let finished = Rc::new(Cell::new(false));
    let finished_in_loop = finished.clone();
    let timer_store: Rc<RefCell<Option<Timer<Frame>>>> = Rc::new(RefCell::new(None));
    let timer_in_loop = timer_store.clone();
    wxdragon::main(move |app| {
        let frame = Frame::builder().with_title("List box selections").build();
        // Install the exit timer first: caught assertion panics must not hang the test.
        let timer = Timer::new(&frame);
        let timer_cleanup = timer_in_loop.clone();
        timer.on_tick(move |_| {
            timer_cleanup.borrow_mut().take();
            app.exit_main_loop();
        });
        timer.start(100, true);
        timer_in_loop.borrow_mut().replace(timer);

        verify_selections(frame);
        finished_in_loop.set(true);
    })
    .expect("could not initialize wxWidgets for list box selection regressions");
    assert!(finished.get(), "list box selection assertions did not finish");
}
