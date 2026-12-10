//! Safe API smoke test on the OS main thread. Requires a desktop.
use std::cell::{Cell, RefCell};
use std::rc::Rc;
use wxdragon::prelude::*;

fn main() {
    SystemOptions::set_option_by_int("msw.no-manifest-check", 1);
    let finished = Rc::new(Cell::new(false));
    let done = finished.clone();
    let timers = Rc::new(RefCell::new(None));
    wxdragon::main(move |app| {
        assert!(MimeTypesManager::get_file_type_from_extension("").is_none());
        assert!(MimeTypesManager::get_file_type_from_extension(".").is_none());
        assert!(MimeTypesManager::get_file_type_from_mime_type("").is_none());
        assert!(MimeTypesManager::get_file_type_from_extension("txt\0exe").is_none());
        // macOS creates a dynamic UTI even for an unregistered type. A returned
        // FileType does not imply that any association metadata is available.
        let unknown = MimeTypesManager::get_file_type_from_mime_type("application/x-wxdragon-not-registered-917813");
        #[cfg(target_os = "macos")]
        {
            let unknown = unknown.expect("macOS should return a dynamic file type");
            assert!(unknown.get_mime_type().is_none());
            assert!(unknown.get_mime_types().is_none());
        }
        #[cfg(not(target_os = "macos"))]
        assert!(unknown.is_none());
        assert!(MimeTypesManager::enum_all_file_types().is_some());
        std::thread::spawn(|| {
            assert!(MimeTypesManager::get_file_type_from_extension("txt").is_none());
            assert!(MimeTypesManager::enum_all_file_types().is_none());
        })
        .join()
        .unwrap();

        // The deterministic C++ regression supplies synthetic in-memory types.
        // This smoke test also exercises the real desktop database when available.
        for extension in ["txt", ".txt", "png", "pdf"] {
            let Some(file_type) = MimeTypesManager::get_file_type_from_extension(extension) else {
                println!("No system association for {extension}");
                continue;
            };
            println!(
                "{extension}: {:?}, {:?}",
                file_type.get_mime_type(),
                file_type.get_description()
            );
            let _ = file_type.get_mime_types();
            let _ = file_type.get_extensions();
            assert!(file_type.get_open_command("bad\0name", None).is_none());
            assert!(file_type.get_print_command("name", Some("bad\0mime")).is_none());
            let _ = file_type.get_open_command("a b.txt", None);
            let _ = file_type.get_print_command("a b.txt", None);
            assert!(file_type.get_icon_bitmap(Some(Size::new(0, 16))).is_none());
            let bitmap = file_type.get_icon_bitmap(Some(Size::new(16, 16)));
            #[cfg(windows)]
            assert!(bitmap.is_some(), "Windows type icon unavailable for {extension}");
            if let Some(bitmap) = bitmap {
                assert!(bitmap.is_owned() && bitmap.is_ok());
                assert_eq!((bitmap.get_width(), bitmap.get_height()), (16, 16));
            }
            let location = file_type.get_icon();
            drop(file_type);
            if let Some(location) = location {
                assert!(location.get_file_name().is_some());
                let _ = location.get_index();
                assert!(location.load_bitmap(Some(Size::new(0, 16))).is_none());
                assert!(location.load_bitmap(Some(Size::new(-1, -1))).is_none());
                let bitmap = location.load_bitmap(Some(Size::new(24, 20)));
                drop(location);
                if let Some(bitmap) = bitmap {
                    assert!(bitmap.is_owned());
                    assert!(bitmap.is_ok());
                    assert_eq!((bitmap.get_width(), bitmap.get_height()), (24, 20));
                    let images = ImageList::new(24, 20, true, 1);
                    assert_eq!(images.add_bitmap(&bitmap), 0);
                }
            }
        }
        done.set(true);
        let frame = Frame::builder().with_title("MIME bindings regression").build();
        let timer = Timer::new(&frame);
        let cleanup = timers.clone();
        timer.on_tick(move |_| {
            cleanup.borrow_mut().take();
            app.exit_main_loop();
        });
        timer.start(50, true);
        timers.borrow_mut().replace(timer);
    })
    .expect("could not initialize wxWidgets");
    assert!(finished.get());
}
