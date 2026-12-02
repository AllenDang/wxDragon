//! Native selection/veto, visual-order and callback cleanup regression.
//! Requires a graphical session. Run with --features aui --test aui_notebook_events.
use std::cell::{Cell, RefCell};
use std::rc::Rc;
use wxdragon::prelude::*;

fn verify(frame: Frame) -> (AuiNotebook, Rc<Cell<usize>>) {
    assert_eq!(AuiNotebookStyle::Default.bits(), 10545);
    let notebook = AuiNotebook::builder(&frame)
        .with_style(AuiNotebookStyle::Top | AuiNotebookStyle::TabMove)
        .build();
    assert!(notebook.get_active_tab_ctrl().is_none());
    let a = Panel::builder(&notebook).build();
    let b = Panel::builder(&notebook).build();
    assert!(notebook.add_page(&a, "A", true));
    assert!(notebook.add_page(&b, "B", false));
    assert_eq!(notebook.get_page_order(), vec![0, 1]);
    assert!(notebook.get_active_tab_ctrl().unwrap().is_valid());
    let changes = Rc::new(Cell::new(0));
    let captured = changes.clone();
    let token = notebook.on_page_changed(move |event| {
        assert_eq!(event.get_selection(), Some(1));
        assert_eq!(event.get_old_selection(), Some(0));
        assert!(!event.can_veto());
        captured.set(captured.get() + 1);
        event.skip(true);
    });
    let veto = notebook.on_page_changing(|event| {
        assert!(event.can_veto());
        event.veto();
        assert!(!event.is_allowed());
    });
    notebook.set_selection(1);
    assert_eq!(notebook.get_selection(), 0);
    assert_eq!(changes.get(), 0);
    notebook.unbind(veto);
    let allow = notebook.on_page_changing(|event| {
        event.veto();
        event.allow();
        assert!(event.is_allowed());
        event.skip(true);
    });
    notebook.set_selection(1);
    assert_eq!(notebook.get_selection(), 1);
    assert_eq!(changes.get(), 1);
    notebook.unbind(token);
    assert_eq!(Rc::strong_count(&changes), 1);
    notebook.unbind(allow);
    assert!(notebook.remove_page(0));
    assert!(notebook.insert_page(1, &a, "A", false));
    assert_eq!(notebook.get_page_index(&b), 0);
    assert_eq!(notebook.get_page_index(&a), 1);
    assert_eq!(notebook.get_page_order(), vec![0, 1]);
    let captured = changes.clone();
    notebook.on_page_close(move |event| {
        captured.set(99);
        event.veto();
    });
    assert!(notebook.delete_page(1)); // programmatic deletion does not emit PageClose
    assert_eq!(changes.get(), 1);
    notebook.destroy();
    // wxDragon schedules native destruction; inspect handles after the loop drains.
    (notebook, changes)
}

fn main() {
    SystemOptions::set_option_by_int("msw.no-manifest-check", 1);
    let finished = Rc::new(Cell::new(false));
    let checked = finished.clone();
    let timer_store: Rc<RefCell<Option<Timer<Frame>>>> = Rc::new(RefCell::new(None));
    let pending = Rc::new(RefCell::new(None));
    let pending_in_loop = pending.clone();
    wxdragon::main(move |app| {
        let frame = Frame::builder().with_title("AUI notebook regression").build();
        let timer = Timer::new(&frame);
        let cleanup = timer_store.clone();
        timer.on_tick(move |_| {
            cleanup.borrow_mut().take();
            app.exit_main_loop();
        });
        timer.start(100, true);
        timer_store.borrow_mut().replace(timer);
        pending_in_loop.borrow_mut().replace(verify(frame));
        checked.set(true);
    })
    .expect("could not initialize wxWidgets");
    assert!(finished.get(), "AUI assertions did not finish");
    let (notebook, changes) = pending.borrow_mut().take().unwrap();
    assert_eq!(Rc::strong_count(&changes), 1);
    assert!(!notebook.is_valid());
    assert!(notebook.get_page_order().is_empty());
    assert!(notebook.get_active_tab_ctrl().is_none());
    assert!(!notebook.contains_focus());
}
