//! GUI regression for asking a book control for a page it doesn't have. wxWidgets throws a
//! C++ exception for one, which aborted the program. Requires a desktop.
use std::cell::{Cell, RefCell};
use std::rc::Rc;
use wxdragon::prelude::*;
use wxdragon::widgets::SimpleBook;

fn verify_notebook(frame: &Frame) {
    let notebook = Notebook::builder(frame).build();
    assert_eq!(notebook.get_page(0), None);
    let page = Panel::builder(&notebook).build();
    assert!(notebook.add_page(&page, "Only", true, None));
    assert_eq!(notebook.get_page(0).map(|p| p.as_ptr()), Some(page.handle_ptr()));
    assert_eq!(notebook.get_page(1), None);
    assert_eq!(notebook.get_page(usize::MAX), None);
}

fn verify_simplebook(frame: &Frame) {
    let book = SimpleBook::builder(frame).build();
    assert_eq!(book.get_page(0), None);
    let page = Panel::builder(&book).build();
    assert!(book.add_page(&page, "Only", true, None));
    assert_eq!(book.get_page(0).map(|p| p.as_ptr()), Some(page.handle_ptr()));
    assert_eq!(book.get_page(1), None);
    assert_eq!(book.get_page(usize::MAX), None);
}

#[cfg(feature = "aui")]
fn verify_aui_notebook(frame: &Frame) {
    let notebook = AuiNotebook::builder(frame).build();
    assert!(notebook.get_page(0).is_none());
    let page = Panel::builder(&notebook).build();
    assert!(notebook.add_page(&page, "Only", true));
    assert_eq!(notebook.get_page(0), Some(page.window_handle()));
    assert!(notebook.get_page(1).is_none());
    assert!(notebook.get_page(usize::MAX).is_none());
}

fn main() {
    SystemOptions::set_option_by_int("msw.no-manifest-check", 1);
    let finished = Rc::new(Cell::new(false));
    let finished_in_loop = finished.clone();
    let timer_store: Rc<RefCell<Option<Timer<Frame>>>> = Rc::new(RefCell::new(None));
    let timer_in_loop = timer_store.clone();
    wxdragon::main(move |app| {
        let frame = Frame::builder().with_title("Book page bounds").build();
        // Install the exit timer first: caught assertion panics must not hang the test.
        let timer = Timer::new(&frame);
        let timer_cleanup = timer_in_loop.clone();
        timer.on_tick(move |_| {
            timer_cleanup.borrow_mut().take();
            app.exit_main_loop();
        });
        timer.start(100, true);
        timer_in_loop.borrow_mut().replace(timer);

        verify_notebook(&frame);
        verify_simplebook(&frame);
        #[cfg(feature = "aui")]
        verify_aui_notebook(&frame);
        finished_in_loop.set(true);
    })
    .expect("could not initialize wxWidgets for book page bounds regressions");
    assert!(finished.get(), "book page bounds assertions did not finish");
}
