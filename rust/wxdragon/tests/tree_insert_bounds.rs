//! GUI regression for inserting a tree item at a position past its parent's children. The
//! generic wxTreeCtrl inserted into the parent's vector of children there, outside it.
//! Requires a desktop.
use std::cell::{Cell, RefCell};
use std::rc::Rc;
use wxdragon::prelude::*;

/// The texts of `parent`'s children, in order.
fn children(tree: &TreeCtrl, parent: &TreeItemId) -> Vec<String> {
    let mut texts = Vec::new();
    let mut next = tree.get_first_child(parent).map(|(item, _)| item);
    while let Some(item) = next {
        texts.push(tree.get_item_text(&item).unwrap_or_default());
        next = tree.get_next_sibling(&item);
    }
    texts
}

fn verify(frame: &Frame) {
    let tree = TreeCtrl::builder(frame).build();
    let root = tree.add_root("Root", None, None).expect("root");

    // A position past the children is refused, on a parent with no children and with some.
    assert!(tree.insert_item_before(&root, 1, "Nowhere", None, None).is_none());
    assert!(
        tree.insert_item_before(&root, usize::MAX / 2, "Nowhere", None, None)
            .is_none()
    );
    assert!(tree.insert_item_before(&root, 0, "b", None, None).is_some());
    assert!(tree.insert_item_before(&root, 2, "Nowhere", None, None).is_none());
    assert!(
        tree.insert_item_before(&root, usize::MAX - 1, "Nowhere", None, None)
            .is_none()
    );

    // Every position up to the number of children is taken, and usize::MAX appends.
    assert!(tree.insert_item_before(&root, 0, "a", None, None).is_some());
    assert!(tree.insert_item_before(&root, 2, "d", None, None).is_some());
    assert!(tree.insert_item_before(&root, 2, "c", None, None).is_some());
    assert!(tree.insert_item_before(&root, usize::MAX, "e", None, None).is_some());
    assert_eq!(children(&tree, &root), ["a", "b", "c", "d", "e"]);
    assert_eq!(tree.get_children_count(&root, false), 5);
}

fn main() {
    SystemOptions::set_option_by_int("msw.no-manifest-check", 1);
    let finished = Rc::new(Cell::new(false));
    let finished_in_loop = finished.clone();
    let timer_store: Rc<RefCell<Option<Timer<Frame>>>> = Rc::new(RefCell::new(None));
    let timer_in_loop = timer_store.clone();
    wxdragon::main(move |app| {
        let frame = Frame::builder().with_title("Tree insert bounds").build();
        // Install the exit timer first: caught assertion panics must not hang the test.
        let timer = Timer::new(&frame);
        let timer_cleanup = timer_in_loop.clone();
        timer.on_tick(move |_| {
            timer_cleanup.borrow_mut().take();
            app.exit_main_loop();
        });
        timer.start(100, true);
        timer_in_loop.borrow_mut().replace(timer);

        verify(&frame);
        finished_in_loop.set(true);
    })
    .expect("could not initialize wxWidgets for tree insert regressions");
    assert!(finished.get(), "tree insert assertions did not finish");
}
