//! A small directory browser demonstrating system file-type icons.
use std::cell::RefCell;
use std::collections::HashMap;
use std::ffi::OsString;
use std::io;
use std::path::{Path, PathBuf};
use std::rc::Rc;
use wxdragon::prelude::*;

struct Entry {
    path: PathBuf,
    name: OsString,
    is_dir: bool,
}

struct Browser {
    path: TextCtrl,
    list: ListCtrl,
    status: StaticText,
    directory: RefCell<PathBuf>,
    entries: RefCell<Vec<Entry>>,
}

impl Browser {
    fn navigate(&self, requested: &Path) {
        let requested = self.directory.borrow().join(requested);
        if let Err(error) = self.load(&requested) {
            self.status
                .set_label(&format!("Cannot read {}: {error}", requested.display()));
            // Restore the field to match the listing that is still on screen.
            self.path.change_value(&self.directory.borrow().to_string_lossy());
        }
    }

    fn load(&self, requested: &Path) -> io::Result<()> {
        // This small demo reads synchronously. Production file managers should
        // scan in a worker, then perform wxWidgets icon lookup on the GUI thread.
        let directory = requested.canonicalize()?;
        let mut entries = std::fs::read_dir(&directory)?
            .map(|entry| {
                let entry = entry?;
                let path = entry.path();
                Ok(Entry {
                    is_dir: path.is_dir(),
                    path,
                    name: entry.file_name(),
                })
            })
            .collect::<io::Result<Vec<_>>>()?;
        entries.sort_by(|a, b| b.is_dir.cmp(&a.is_dir).then_with(|| a.name.cmp(&b.name)));

        let size = self.list.from_dip(Size::new(16, 16));
        let images = ImageList::new(size.width, size.height, true, 8);
        let stock = |id| ArtProvider::get_bitmap(id, ArtClient::Other, Some(size));
        let folder = MimeTypesManager::get_file_type_from_mime_type("inode/directory")
            .and_then(|file_type| file_type.get_icon_bitmap(Some(size)))
            .or_else(|| stock(ArtId::Folder))
            .map_or(-1, |bitmap| images.add_bitmap(&bitmap));
        let file = stock(ArtId::NormalFile).map_or(-1, |bitmap| images.add_bitmap(&bitmap));
        let mut icons = HashMap::new();
        // Resolve icons once per extension, including failed lookups. Drawing
        // the list never queries the MIME database or loads bitmap files.
        let row_icons: Vec<_> = entries
            .iter()
            .map(|entry| {
                if entry.is_dir {
                    return folder;
                }
                let extension = entry.path.extension().unwrap_or_default().to_os_string();
                *icons.entry(extension.clone()).or_insert_with(|| {
                    extension
                        .to_str()
                        .and_then(MimeTypesManager::get_file_type_from_extension)
                        .and_then(|file_type| file_type.get_icon_bitmap(Some(size)))
                        .map(|bitmap| images.add_bitmap(&bitmap))
                        .filter(|index| *index >= 0)
                        .unwrap_or(file)
                })
            })
            .collect();

        self.list.freeze();
        self.list.delete_all_items();
        // The list takes ownership and releases the previous native image list.
        self.list
            .set_image_list(images, wxdragon::widgets::list_ctrl::image_list_type::SMALL);
        for (row, (entry, icon)) in entries.iter().zip(row_icons).enumerate() {
            let index = self.list.insert_item(row as i64, &entry.name.to_string_lossy(), Some(icon));
            self.list
                .set_item_text_by_column(i64::from(index), 1, if entry.is_dir { "Folder" } else { "File" });
        }
        self.list.thaw();
        let folders = entries.iter().filter(|entry| entry.is_dir).count();
        self.status.set_label(&format!(
            "{folders} folders, {} files — double-click a folder to open it",
            entries.len() - folders
        ));
        self.path.change_value(&directory.to_string_lossy());
        self.entries.replace(entries);
        self.directory.replace(directory);
        Ok(())
    }
}

fn main() {
    let working_directory = std::env::current_dir().expect("could not get current directory");
    let initial = std::env::args_os()
        .nth(1)
        .map(PathBuf::from)
        .unwrap_or_else(|| working_directory.clone());
    SystemOptions::set_option_by_int("msw.no-manifest-check", 1);
    wxdragon::main(move |_| {
        let frame = Frame::builder()
            .with_title("System file icons")
            .with_size(Size::new(800, 560))
            .build();
        let panel = Panel::builder(&frame).build();
        let label = StaticText::builder(&panel).with_label("Directory:").build();
        let path = TextCtrl::builder(&panel).with_style(TextCtrlStyle::ProcessEnter).build();
        path.set_accessibility_label("Directory");
        path.set_tooltip("Enter a directory path and press Enter. Relative paths use the displayed directory.");
        let go = Button::builder(&panel).with_label("Go").build();
        let up = Button::builder(&panel).with_label("Up").build();
        let list = ListCtrl::builder(&panel)
            .with_style(ListCtrlStyle::Report | ListCtrlStyle::SingleSel)
            .build();
        list.insert_column(0, "Name", ListColumnFormat::Left, 560);
        list.insert_column(1, "Kind", ListColumnFormat::Left, 110);
        let status = StaticText::builder(&panel).with_label("").build();
        status.set_min_size(Size::new(1, -1));
        let margin = panel.from_dip_int(8);
        let navigation = BoxSizer::builder(Orientation::Horizontal).build();
        navigation.add(&label, 0, SizerFlag::AlignCenterVertical | SizerFlag::Right, margin);
        navigation.add(&path, 1, SizerFlag::Expand | SizerFlag::Right, margin);
        navigation.add(&go, 0, SizerFlag::Right, margin);
        navigation.add(&up, 0, SizerFlag::empty(), 0);
        let layout = BoxSizer::builder(Orientation::Vertical).build();
        layout.add_sizer(&navigation, 0, SizerFlag::Expand | SizerFlag::All, margin);
        layout.add(&list, 1, SizerFlag::Expand | SizerFlag::Left | SizerFlag::Right, margin);
        layout.add(&status, 0, SizerFlag::Expand | SizerFlag::All, margin);
        panel.set_sizer(layout, true);

        let browser = Rc::new(Browser {
            path,
            list,
            status,
            directory: RefCell::new(working_directory.clone()),
            entries: RefCell::new(Vec::new()),
        });
        let browse = browser.clone();
        path.on_text_enter(move |_| browse.navigate(Path::new(&path.get_value())));
        let browse = browser.clone();
        go.on_click(move |_| browse.navigate(Path::new(&path.get_value())));
        let browse = browser.clone();
        up.on_click(move |_| {
            let parent = browse.directory.borrow().parent().map(Path::to_path_buf);
            if let Some(parent) = parent {
                browse.navigate(&parent);
            }
        });
        let browse = browser.clone();
        list.on_item_activated(move |event| {
            let directory = usize::try_from(event.get_item_index()).ok().and_then(|row| {
                browse
                    .entries
                    .borrow()
                    .get(row)
                    .filter(|entry| entry.is_dir)
                    .map(|entry| entry.path.clone())
            });
            if let Some(directory) = directory {
                browse.navigate(&directory);
            }
        });
        browser.navigate(&initial);
        frame.centre();
        frame.show(true);
        path.set_focus();
        path.select_all();
    })
    .expect("could not initialize wxWidgets");
}
