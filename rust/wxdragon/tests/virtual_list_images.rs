//! Native virtual text/image dispatch and callback ownership regression.
use std::cell::{Cell, RefCell};
use std::rc::Rc;
use wxdragon::prelude::*;

struct DropProbe(Rc<Cell<usize>>);

impl Drop for DropProbe {
    fn drop(&mut self) {
        self.0.set(self.0.get() + 1);
    }
}

// The public getter probes length and then reads, invoking a virtual callback twice.
// Use one native read when checking a callback that changes its registration.
fn get_text_once(list: ListCtrl) -> String {
    let mut buffer = [0; 64];
    let length = unsafe {
        wxdragon_sys::wxd_ListCtrl_GetItemText(list.handle_ptr().cast(), 0, 0, buffer.as_mut_ptr(), buffer.len() as i32)
    };
    assert!((0..buffer.len() as i32).contains(&length));
    unsafe { std::ffi::CStr::from_ptr(buffer.as_ptr()) }
        .to_string_lossy()
        .into_owned()
}

fn main() {
    SystemOptions::set_option_by_int("msw.no-manifest-check", 1);
    let finished = Rc::new(Cell::new(false));
    let completed = finished.clone();
    let retained = Rc::new(Cell::new(0));
    let captured = retained.clone();
    let destroyed = Rc::new(Cell::new(None));
    let saved = destroyed.clone();
    let timers = Rc::new(RefCell::new(None));
    wxdragon::main(move |app| {
        let frame = Frame::builder().with_title("Virtual list image regression").build();
        let list = ListCtrl::builder(&frame)
            .with_style(ListCtrlStyle::Report | ListCtrlStyle::Virtual)
            .build();
        list.insert_column(0, "Name", ListColumnFormat::Left, 200);
        assert!(list.set_virtual_text_callback(|row, _| format!("Item {row}")));
        let images = ImageList::new(16, 16, true, 2);
        for id in [ArtId::Folder, ArtId::NormalFile] {
            let icon = ArtProvider::get_bitmap(id, ArtClient::Other, Some(Size::new(16, 16))).unwrap();
            assert!(images.add_bitmap(&icon) >= 0);
        }
        list.set_image_list(images, wxdragon::widgets::list_ctrl::image_list_type::SMALL);
        list.set_item_count(100_000);
        assert_eq!(list.get_item_text(99_999, 0), "Item 99999");
        let text_drops = Rc::new(Cell::new(0));
        let probe = DropProbe(text_drops.clone());
        assert!(list.set_virtual_text_callback(move |_, _| {
            let drops = probe.0.clone();
            list.clear_virtual_text_callback();
            assert_eq!(drops.get(), 0, "text closure dropped during self-clear");
            "self-cleared".to_owned()
        }));
        assert_eq!(get_text_once(list), "self-cleared");
        assert_eq!(text_drops.get(), 1);
        assert_eq!(list.get_item_text(0, 0), "");
        let probe = DropProbe(text_drops.clone());
        assert!(list.set_virtual_text_callback(move |_, _| {
            let drops = probe.0.clone();
            assert!(list.set_virtual_text_callback(|_, _| "replacement".to_owned()));
            assert_eq!(drops.get(), 1, "text closure dropped during self-replacement");
            "original".to_owned()
        }));
        assert_eq!(get_text_once(list), "original");
        assert_eq!(text_drops.get(), 2);
        assert_eq!(list.get_item_text(0, 0), "replacement");
        assert!(list.set_virtual_text_callback(|_, _| panic!("intentional text callback panic")));
        assert_eq!(list.get_item_text(0, 0), "");
        assert!(list.set_virtual_text_callback(|row, _| format!("Item {row}")));
        let counter = captured.clone();
        assert!(list.set_virtual_image_callback(move |row| {
            counter.set(counter.get() + 1);
            (row % 2) as i32
        }));
        assert_eq!(list.get_item_image(0), 0);
        assert_eq!(list.get_item_image(99_999), 1);
        assert!(captured.get() >= 2);
        assert!(list.set_virtual_image_callback(|_| 1));
        assert_eq!(Rc::strong_count(&captured), 2); // main + this setup closure
        assert_eq!(list.get_item_image(0), 1);
        assert!(list.set_virtual_image_callback(move |_| {
            list.clear_virtual_image_callback();
            0
        }));
        assert_eq!(list.get_item_image(1), 0);
        assert_eq!(list.get_item_image(1), -1);
        assert!(list.set_virtual_image_callback(|_| panic!("intentional callback panic")));
        assert_eq!(list.get_item_image(0), -1);
        list.clear_virtual_image_callback();
        assert_eq!(list.get_item_image(0), -1);
        let counter = captured.clone();
        assert!(list.set_virtual_image_callback(move |_| counter.get() as i32));
        list.show_sort_indicator(0, true);
        assert_eq!(list.get_item_image(-1), -1);
        assert_eq!(list.get_item_image(100_000), -1);
        let counter = captured.clone();
        assert!(list.set_virtual_text_callback(move |row, _| {
            counter.set(counter.get() + 1);
            format!("Item {row}")
        }));
        saved.set(Some(list));
        list.destroy();
        let timer = Timer::new(&frame);
        let storage = timers.clone();
        let done = completed.clone();
        timer.on_tick(move |_| {
            done.set(true);
            storage.borrow_mut().take();
            app.exit_main_loop();
        });
        timer.start(150, true);
        timers.borrow_mut().replace(timer);
    })
    .expect("could not initialize wxWidgets");
    assert!(finished.get());
    assert_eq!(Rc::strong_count(&retained), 1);
    let list = destroyed.get().unwrap();
    assert!(!list.is_valid());
    assert_eq!(list.get_item_image(0), -1);
    assert_eq!(list.get_top_item(), -1);
    assert!(!list.set_virtual_image_callback(|_| 0));
    assert!(!list.set_virtual_text_callback(|_, _| String::new()));
}
