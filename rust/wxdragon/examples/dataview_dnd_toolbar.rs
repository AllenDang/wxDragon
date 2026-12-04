//! Run with: cargo run -p wxdragon --features aui --example dataview_dnd_toolbar
use std::cell::Cell;
use wxdragon::prelude::*;

const ROWS: [&str; 4] = ["Alpha", "Bravo", "Charlie", "Delta"];
const TOOL_ID: i32 = 1001;

fn create_view(parent: &Panel, title: &str, rows: &[&str]) -> (DataViewCtrl, DataViewListModel) {
    let view = DataViewCtrl::builder(parent).with_style(DataViewStyle::RowLines).build();
    let model = DataViewListModel::new();
    model.append_column(title);
    for (row, name) in rows.iter().enumerate() {
        model.append_row();
        model.set_value(row, 0, Variant::from_string(name));
    }
    view.associate_model(&model);
    view.append_text_column(title, 0, 250, DataViewAlign::Left, DataViewColumnFlags::Resizable);
    (view, model)
}

fn toolbar_bitmap(color: [u8; 4], circle: bool) -> Bitmap {
    const SIZE: usize = 24;
    let mut rgba = [0; SIZE * SIZE * 4];
    for y in 0..SIZE as i32 {
        for x in 0..SIZE as i32 {
            let dx = x - 12;
            let dy = y - 12;
            if if circle {
                dx * dx + dy * dy < 81
            } else {
                dx.abs() < 9 && dy.abs() < 9
            } {
                let offset = (y as usize * SIZE + x as usize) * 4;
                rgba[offset..offset + 4].copy_from_slice(&color);
            }
        }
    }
    Bitmap::from_rgba(&rgba, SIZE as u32, SIZE as u32).expect("toolbar bitmap")
}

fn main() {
    SystemOptions::set_option_by_int("msw.no-manifest-check", 1);
    wxdragon::main(|_| {
        let frame = Frame::builder()
            .with_title("wxDragon: DataView DnD + AUI Toolbar")
            .with_size(Size::new(680, 380))
            .build();
        let panel = Panel::builder(&frame).build();
        let (source, source_model) = create_view(&panel, "Drag a row from here", &ROWS);
        let (target, target_model) = create_view(&panel, "Drop here", &["Drop onto this row or below it"]);
        let status = StaticText::builder(&panel)
            .with_label("Ready. Drag a row from the left list to the right list.")
            .build();
        let format = DataFormat::custom("org.wxdragon.example.row").unwrap();
        source.enable_drag_source(&format); // Native Cocoa doesn't require source registration.
        assert!(target.enable_drop_target(&format), "could not register drop target");
        let source_format = format.clone();
        source.on_item_begin_drag(move |event| {
            let row = usize::try_from(event.get_row()?).ok()?;
            let name = source_model.get_value(row, 0)?.get_string()?;
            Some(DataViewDragData::Custom {
                format: source_format.clone(),
                bytes: name.into_bytes(),
            })
        });
        let target_format = format.clone();
        target.on_item_drop_possible(move |event| {
            if event.has_data_format(&target_format) {
                event.set_drop_effect(DragResult::Copy);
            } else {
                event.veto();
            }
        });
        target.on_item_drop(move |event| {
            let Some(name) = event
                .get_data()
                .filter(|_| event.has_data_format(&format))
                .and_then(|bytes| String::from_utf8(bytes).ok())
            else {
                event.veto();
                return;
            };
            let len = target_model.get_item_count();
            let row = event.get_proposed_drop_index().unwrap_or(len).min(len);
            if !target_model.insert_row(row) || !target_model.set_value(row, 0, name.as_str()) {
                event.veto();
                return;
            }
            event.set_drop_effect(DragResult::Copy);
            status.set_label(&format!("Copied {name} to row {}.", row + 1));
        });

        let toolbar = AuiToolBar::builder(&panel)
            .with_style(AuiToolBarStyle::Text | AuiToolBarStyle::Horizontal)
            .build();
        toolbar.add_tool(TOOL_ID, "Bitmap preview", "Normal or disabled bitmap", WidgetItemKind::Normal);
        let blue = toolbar_bitmap([37, 99, 235, 255], true);
        let orange = toolbar_bitmap([234, 88, 12, 255], false);
        toolbar.set_tool_bitmap(TOOL_ID, &blue);
        toolbar.set_tool_disabled_bitmap(TOOL_ID, &toolbar_bitmap([126, 78, 182, 255], true));
        toolbar.realize();
        let swap = Button::builder(&panel).with_label("Swap icon").build();
        let toggle = Button::builder(&panel).with_label("Disable / enable tool").build();
        let show_orange = Cell::new(false);
        swap.on_click(move |_| {
            let next = !show_orange.get();
            show_orange.set(next);
            toolbar.set_tool_bitmap(TOOL_ID, if next { &orange } else { &blue });
        });
        let enabled = Cell::new(true);
        toggle.on_click(move |_| {
            let next = !enabled.get();
            enabled.set(next);
            toolbar.enable_tool(TOOL_ID, next);
        });

        let content = BoxSizer::builder(Orientation::Horizontal).build();
        content.add(&source, 1, SizerFlag::Expand | SizerFlag::All, 6);
        content.add(&target, 1, SizerFlag::Expand | SizerFlag::All, 6);
        let controls = BoxSizer::builder(Orientation::Horizontal).build();
        controls.add(&swap, 0, SizerFlag::All, 6);
        controls.add(&toggle, 0, SizerFlag::All, 6);
        let layout = BoxSizer::builder(Orientation::Vertical).build();
        layout.add(&toolbar, 0, SizerFlag::Expand | SizerFlag::All, 6);
        layout.add_sizer(&controls, 0, SizerFlag::Expand, 0);
        layout.add_sizer(&content, 1, SizerFlag::Expand, 0);
        layout.add(&status, 0, SizerFlag::Expand | SizerFlag::All, 8);
        panel.set_sizer(layout, true);
        frame.centre();
        frame.show(true);
    })
    .expect("wxWidgets failed to start");
}
