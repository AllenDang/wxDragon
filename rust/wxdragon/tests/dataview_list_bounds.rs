//! GUI regression for rows and columns a DataView list model or list control doesn't have.
//! wxDataViewListStore uses a row and a column as indices without checking them. Requires a
//! desktop.
use std::cell::{Cell, RefCell};
use std::rc::Rc;
use wxdragon::prelude::*;

const TOO_LARGE: usize = u32::MAX as usize + 1;

fn text(value: Option<Variant>) -> Option<String> {
    value.and_then(|v| v.get_string())
}

fn verify_model() {
    let model = DataViewListModel::new();

    // Nothing is there to read, write, insert after or delete in an empty model.
    assert!(model.get_value(0, 0).is_none());
    assert!(model.get_value(5, 5).is_none());
    assert!(!model.set_value(0, 0, "x"));
    assert!(!model.delete_item(0));
    assert!(!model.insert_row(1));

    assert!(model.append_column("A"));
    assert!(model.append_column("B"));
    assert!(model.append_row());
    assert!(model.append_row());
    assert!(model.set_value(0, 0, "first"));
    assert!(model.set_value(1, 1, "second"));
    assert_eq!(text(model.get_value(0, 0)).as_deref(), Some("first"));
    assert_eq!(text(model.get_value(1, 1)).as_deref(), Some("second"));

    // A row or a column past the end is refused.
    assert!(model.get_value(2, 0).is_none());
    assert!(model.get_value(0, 2).is_none());
    assert!(model.get_value(usize::MAX, usize::MAX).is_none());
    assert!(!model.set_value(2, 0, "x"));
    assert!(!model.set_value(0, 2, "x"));
    assert!(!model.delete_item(2));
    assert!(!model.insert_row(3));
    // An index that doesn't fit the C ABI's u32 must not wrap round to row 0.
    assert!(!model.delete_item(TOO_LARGE));
    assert!(!model.insert_row(TOO_LARGE));
    assert_eq!(model.get_item_count(), 2);

    // After a row is inserted, a row number still names the row at that position.
    assert!(model.insert_row(0));
    assert_eq!(model.get_item_count(), 3);
    assert!(model.set_value(1, 1, "was first"));
    assert_eq!(text(model.get_value(1, 0)).as_deref(), Some("first"));
    assert_eq!(text(model.get_value(1, 1)).as_deref(), Some("was first"));
    assert_eq!(text(model.get_value(2, 1)).as_deref(), Some("second"));
    assert!(model.delete_item(0));
    assert!(model.set_value(0, 1, "first again"));
    assert_eq!(text(model.get_value(0, 1)).as_deref(), Some("first again"));

    // A row added before a column was appended gets an empty value for that column, and
    // rows can still be added after it.
    assert!(model.append_column("C"));
    assert!(model.get_value(0, 2).is_some());
    assert!(model.set_value(0, 2, "third column"));
    assert_eq!(text(model.get_value(0, 2)).as_deref(), Some("third column"));
    assert!(model.get_value(0, 3).is_none());

    // The row count is the last valid insert position.
    assert!(model.insert_row(2));
    assert_eq!(model.get_item_count(), 3);
    assert!(model.delete_item(2));
    assert!(model.delete_item(1));
    assert!(model.delete_item(0));
    assert!(!model.delete_item(0));
    assert_eq!(model.get_item_count(), 0);
}

fn verify_list_ctrl(frame: &Frame) {
    let list = DataViewListCtrl::builder(frame).build();
    assert!(list.append_text_column("Name", 0, DataViewAlign::Left, 80, DataViewColumnFlags::Resizable));
    assert!(list.append_toggle_column("On", 1, DataViewAlign::Center, 40, DataViewColumnFlags::Resizable));

    // An empty list has no row to read, write, insert after or delete.
    assert!(list.get_value(0, 0).is_none());
    assert_eq!(list.get_text_value(0, 0), "");
    assert!(!list.get_toggle_value(0, 1));
    list.set_text_value(0, 0, "x");
    list.set_toggle_value(0, 1, true);
    list.set_value(0, 0, "x");
    assert!(!list.delete_item(0));
    assert!(!list.insert_item(1, &[Variant::from("x"), Variant::from(false)]));
    assert!(list.row_to_item(0).is_none());
    assert!(!list.is_row_selected(0));
    list.unselect_row(0);
    assert_eq!(list.get_item_count(), 0);

    assert!(list.append_item(&[Variant::from("a"), Variant::from(true)]));
    assert!(list.append_item(&[Variant::from("b"), Variant::from(false)]));
    assert_eq!(list.get_text_value(1, 0), "b");
    assert!(list.get_toggle_value(0, 1));

    // A row or a column past the end is refused.
    assert!(list.get_value(2, 0).is_none());
    assert!(list.get_value(0, 2).is_none());
    assert_eq!(list.get_text_value(2, 0), "");
    assert_eq!(list.get_text_value(0, 2), "");
    assert!(!list.get_toggle_value(2, 1));
    list.set_text_value(2, 0, "x");
    list.set_text_value(0, 2, "x");
    list.set_toggle_value(2, 1, true);
    list.set_value(2, 0, "x");
    assert!(!list.delete_item(2));
    assert!(!list.insert_item(3, &[Variant::from("x"), Variant::from(false)]));
    assert!(list.row_to_item(2).is_none());
    assert!(!list.is_row_selected(2));
    list.unselect_row(2);

    // An index that doesn't fit the C ABI's u32 must not wrap round to row or column 0.
    assert!(list.get_value(TOO_LARGE, 0).is_none());
    assert!(list.get_value(0, TOO_LARGE).is_none());
    assert_eq!(list.get_text_value(TOO_LARGE, 0), "");
    list.set_text_value(TOO_LARGE, 0, "wrapped");
    list.set_text_value(0, TOO_LARGE, "wrapped");
    assert!(!list.delete_item(TOO_LARGE));
    assert!(list.row_to_item(TOO_LARGE).is_none());
    assert_eq!(list.get_text_value(0, 0), "a");
    assert_eq!(list.get_item_count(), 2);

    // An item keeps its data only while its row exists.
    let item = list.row_to_item(1).expect("row 1 has an item");
    list.set_item_data(&item, 7);
    assert_eq!(list.get_item_data(&item), 7);
    assert!(list.delete_item(1));
    assert_eq!(list.get_item_data(&item), 0);
    list.set_item_data(&item, 9);
    assert_eq!(list.get_item_count(), 1);

    // The row count is the last valid insert position.
    assert!(list.insert_item(1, &[Variant::from("c"), Variant::from(false)]));
    assert!(list.insert_item(0, &[Variant::from("z"), Variant::from(false)]));
    assert_eq!(list.get_text_value(0, 0), "z");
    assert_eq!(list.get_text_value(1, 0), "a");
    assert_eq!(list.get_text_value(2, 0), "c");
}

fn main() {
    SystemOptions::set_option_by_int("msw.no-manifest-check", 1);
    let finished = Rc::new(Cell::new(false));
    let finished_in_loop = finished.clone();
    let timer_store: Rc<RefCell<Option<Timer<Frame>>>> = Rc::new(RefCell::new(None));
    let timer_in_loop = timer_store.clone();
    wxdragon::main(move |app| {
        let frame = Frame::builder().with_title("DataView list bounds").build();
        // Install the exit timer first: caught assertion panics must not hang the test.
        let timer = Timer::new(&frame);
        let timer_cleanup = timer_in_loop.clone();
        timer.on_tick(move |_| {
            timer_cleanup.borrow_mut().take();
            app.exit_main_loop();
        });
        timer.start(100, true);
        timer_in_loop.borrow_mut().replace(timer);

        verify_model();
        verify_list_ctrl(&frame);
        finished_in_loop.set(true);
    })
    .expect("could not initialize wxWidgets for DataView list bounds regressions");
    assert!(finished.get(), "DataView list bounds assertions did not finish");
}
