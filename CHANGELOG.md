# Changelog

## Unreleased

### Breaking Changes

- **WebView**: On Windows and Linux, file downloads are now blocked unless the app allows them, following wxWidgets 3.4.0. Before, depending on the backend, the file was saved or the user was asked where to save it. Migration: bind `on_download_requested` and call `allow` on its event for each download that should go ahead.
- **ListCtrl**: On Linux and macOS, `hit_test` and mouse events in report view now use coordinates that include the header, as on Windows, following wxWidgets 3.4.0. Migration: remove any adjustment for the header's height.
- **Events**: `Event` and the event data types that hold it, such as `CommandEventData`, `MouseButtonEvent`, `WindowEventData` and each widget's event data, now have a lifetime, `Event<'a>`, that ends when the handler returns. wxWidgets destroys the event after the handler, but `Event` is `Copy` and a public field of the event data, so safe code could keep a copy and read the destroyed event later. The compiler now rejects that. Handler closures don't change, but a struct field or `impl` block that names one of these types needs a lifetime, such as `CommandEventData<'a>` or `impl CommandEventData<'_>`. Migration: keep owned values from the event, such as `get_id()`, `get_position()` or `get_string()`, instead of the event or its data (#237).

### New Features

- **WebView**: Added `on_download_requested`, binding `wxEVT_WEBVIEW_DOWNLOAD_REQUESTED`, and `WebViewEventData::allow`, wrapping `wxNotifyEvent::Allow`. wxWidgets vetoes a download before sending the event, so it only goes ahead if a handler allows it. `get_url` gives the file's URL. macOS doesn't send the event.
- **Tasks**: Added the `tasks` module, with `spawn_local` and `spawn_for`, to run futures on the GUI thread. A task may hold widgets and other values that can't cross threads between its awaits, and continues on the GUI thread when a future that finished on another thread wakes it. `spawn_for` cancels the task when its window is destroyed. It uses `async-task` and no async runtime.
- **App**: `call_after` now takes the closure itself. Passing a `Box`ed closure, as before, still compiles.
- **Dialogs**: Added `PreferencesEditor` and `StockPreferencesPage`, wrapping `wxPreferencesEditor`, `wxPreferencesPage` and `wxStockPreferencesPage`. An app gets the platform's own settings window: on macOS a modeless window with a toolbar of page icons that resizes to each page, on GTK a modeless dialog with tabs, and on Windows a modal dialog with tabs and OK and Cancel. A closure builds each page's window. `should_apply_changes_immediately` and `shown_modally` say whether a page should save each change as it's made.
- **Events**: Added `on_init_dialog`, binding `wxEVT_INIT_DIALOG`, and `init_dialog` on `WxWidget`, wrapping `wxWindow::InitDialog`. A dialog sends the event as it's shown, and macOS's `PreferencesEditor` window sends it to a page as the page is built and each time the window comes to the front, so a page can show settings that changed elsewhere.
- **Accessibility**: Added `set_accessible_elements`, `set_accessible_table` and `set_accessible_current_row` to `WxWidget`, with the `AccessibleElement` and `AccessibleRow` types, wrapping wxWidgets' `wxPrivate::SetAccessibleElements`, `SetAccessibleTable` and `SetAccessibleCurrentRow`. A window that draws itself, such as a custom list or a status bar, can show screen readers its rows or parts, and tell them which row is current, so VoiceOver and Orca can read it. wxWidgets implements them on macOS and GTK 3; on Windows they do nothing, and a custom `Accessible` describes such a window instead.

- **Choice**: Added `delete`, `find_string`, `set_string` and `set_string_selection`, wrapping the `wxChoice` methods of the same names. An index out of range does nothing rather than failing a wxWidgets assertion.
- **CheckBox**: Added `get_three_state_value`, `set_three_state_value`, `is_three_state` and `is_third_state_allowed_for_user`, with the `CheckBoxState` enum, wrapping `wxCheckBox::Get3StateValue`, `Set3StateValue`, `Is3State` and `Is3rdStateAllowedForUser`. A checkbox with the `ThreeState` style could be created before, but its undetermined state couldn't be read or set.
- **Slider**: Added `set_line_size`, `get_line_size`, `set_page_size`, `get_page_size`, `set_tick_freq`, `get_tick_freq`, `set_tick`, `clear_ticks`, `set_selection`, `get_sel_start`, `get_sel_end` and `clear_sel`, wrapping the `wxSlider` methods of the same names, and the `SelRange` and `Inverse` styles. The selection range is only shown on Windows, and macOS keeps the line size, page size and tick interval without using them.
- **ListBox**: Added `get_selections`, `is_selected`, `deselect` and `deselect_all`, wrapping `wxListBox::GetSelections`, `IsSelected`, `Deselect` and `DeselectAll`. A list box with the `Multiple` or `Extended` style had no way to give all its selected items.
- **Gauge**: Added `pulse`, wrapping `wxGauge::Pulse`, which puts the gauge in indeterminate mode for work whose length isn't known, and `get_range`, wrapping `wxGauge::GetRange`.
- **Dialogs**: Added `RichMessageDialog`, wrapping `wxRichMessageDialog`: a message dialog with an optional check box, such as "Don't ask again", collapsed details and a footer. Also added `MessageDialog::set_extended_message`, for a second, less prominent message.

### Bug Fixes

- **Cursor**: `from_data` now refuses data shorter than wxWidgets reads. It asked for `(width * height + 7) / 8` bytes, but each row of the bitmap starts on a new byte, so wxWidgets reads `(width + 7) / 8 * height`, and read past the end of the slice for any width that isn't a multiple of 8. The same goes for the mask.
- **ComboBox**: `get_range` now gives an empty string for a negative start, instead of aborting the program. wxWidgets throws a C++ exception for one, and the exception left the C++ layer for Rust.
- **App**: `call_after` now posts its callback to the event loop like `wxEvtHandler::CallAfter`, rather than leaving it for the next idle event. A callback queued from another thread used to wait until something else woke the loop, such as the mouse moving, and callbacks ran at most ten per idle event, so a busy window could hold them up. They now wake the loop, run before idle events and inside modal dialogs' loops, and all run in one pass.
- **CheckBox**: `is_checked` and `get_value` no longer fail a wxWidgets assertion on a checkbox with the `ThreeState` style. They now give `true` only in the checked state.
- **ListBox**: `get_selection` and `get_string_selection` no longer fail a wxWidgets assertion on a list box with the `Multiple` or `Extended` style on Windows and GTK. They give the first selected item, as documented. `get_string_selection` also gives `None` rather than an empty string when nothing is selected.
- **AUI**: `AuiManager`'s event methods, such as `on_pane_close` and `on_render`, no longer corrupt memory or crash. They bound the handler on wxDragon's own wrapper around the `wxAuiManager` as if it were an event handler. They now bind it on the managed window, where wxWidgets sends a manager's events first.
- **Events**: `ListCtrlEventData`, `ColourPickerCtrlEventData` and `FSWatcherEventData` no longer read past the end of an event of another class. Their accessors cast the event to `wxListEvent`, `wxColourPickerEvent` or `wxFileSystemWatcherEvent` without checking it, though a handler can be given any event, such as a list box's command event that reaches an editable list box's list handlers. They now give the same value as for no event.
- **Notebook, SimpleBook**: `get_page` now gives `None` for an index with no page, as documented, instead of aborting the program. wxWidgets throws a C++ exception for such an index, and the exception left the C++ layer for Rust. An empty notebook's `get_page(0)` was enough. `AuiNotebook::get_page` no longer fails wxWidgets' assertion for one either.
- **MultiChoiceDialog**: `get_selections` no longer writes past the end of its buffer when more than 1000 items are selected. It passed a fixed array of 1000 indices and the C++ layer copied every selection into it. It now asks how many selections there are first.
- **TreeCtrl**: `insert_item_before` now gives `None` for a position past the parent's children, instead of corrupting memory on macOS and GTK or failing wxWidgets' assertion on Windows. The generic control inserted into the parent's list of children at the position without checking it. The number of children and `usize::MAX` still append.
- **Events**: A handler's captures are no longer freed while it is still running when its window is deleted under it. `destroy` on a child window waits for the next turn of the event loop, so a handler that destroyed its window and then showed a modal dialog, a popup menu or anything else with its own event loop had the window deleted inside that loop, and came back to freed captures. They are now dropped once the handler has returned.
- **DataView**: `DataViewListModel` and `DataViewListCtrl` now refuse a row or a column that doesn't exist, instead of reading or writing outside the list. `wxDataViewListStore` uses both as indices without checking them, so `DataViewListModel::new().get_value(5, 5)` crashed. This covers getting and setting values, inserting and deleting rows, selection by row and item data. `DataViewListModel::set_value` also wrote to the wrong row, or outside the list, once a row had been inserted or deleted, and a model that got a column after its first row could no longer be given rows.
- **Bitmap**: `from_rgba` and `new` no longer overflow working out the size of the pixel data. For a bitmap of 2^30 pixels or more, such as 32768 by 32768, a debug build panicked and a release build wrapped the size round, so that `from_rgba` accepted a slice far shorter than the C++ layer then read. Both now give `None` for a size they can't handle.

### Build

- **wxWidgets**: Updated the bundled wxWidgets from 3.3.4 to 3.4.0 and refreshed its SHA256 checksum. A custom `WXWIDGETS_DIR` must now hold wxWidgets 3.4.x.
- **Linux**: Linked fontconfig and PangoFT2, which wxWidgets 3.4.0 uses for private fonts by default on GTK.
- **Debug information**: Debug builds now leave out the debug information of wxWidgets and libwxdragon if the Cargo profile sets `debug = false` for `wxdragon-sys`, except with MSVC. On macOS this makes the static libraries about an eighth of the size.

## 0.9.25

### Breaking Changes

- **DropSource**: `set_data` now takes `&mut self` and a data object by value with a `'static` bound, rather than borrowing it. `wxDropSource` only stores the object's address, so passing a temporary or dropping the object before `do_drag_drop` left it pointing at freed memory. `DropSource` now owns the data until it is replaced or the source is dropped. Migration: make the source mutable and use `source.set_data(data)` instead of `source.set_data(&data)` (#263).
- **DataView**: `CustomDataViewTreeModel::new`, its notification methods (`item_added`, `items_added`, `item_deleted`, `items_deleted`, `item_changed`, `items_changed` and `item_value_changed`), and `DataViewItem::from_id_ptr` are now `unsafe`. The model turns item IDs back into node references without checking them, so previously safe code could trigger undefined behaviour by supplying a made-up pointer or freeing a node while a control could still query it. Migration: audit pointer validity, stable node addresses and deletion notifications against the methods' safety contracts, then wrap calls in `unsafe` blocks. Examples now demonstrate these requirements (#261).

### New Features

- **Events**: Added `get_raw_key_code` and `get_raw_key_flags` to key events, wrapping `wxKeyEvent::GetRawKeyCode` and `GetRawKeyFlags`. The flags hold the scan code on Windows and the hardware key code on GTK, so an app can tell which physical key was pressed whatever the keyboard layout, which `get_key_code` and `get_unicode_key` can't.
- **Dialogs**: Added `Dialog::set_layout_adaptation_mode`, `get_layout_adaptation_mode`, `enable_layout_adaptation` and `is_layout_adaptation_enabled`, with the `DialogLayoutAdaptation` enum, wrapping wxWidgets' dialog layout adaptation. A dialog with it on moves its contents into a scrolled window when it's too big for the display, such as with large fonts or a low resolution, and keeps its standard buttons outside it.
- **App**: Added `is_main_thread`, wrapping `wxIsMainThread`, so code that can run on any thread can tell whether it may touch widgets directly or has to go through `call_after`.
- **Slider**: Added `SliderBuilder::with_natural_keys`. The Windows trackbar lowers a slider's value for Up and Page Up; with natural keys, Up and Right raise it, Down and Left lower it, Page Up and Page Down move a tenth of the range, and Home and End go to the ends, on every platform. Each change sends `wxEVT_SCROLL_CHANGED` and `wxEVT_SLIDER`, so `on_slider` handlers see it.

### Bug Fixes

- **Window**: Fixed `Window` values returned by `get_page`, `get_parent`, `get_event_object` and other getters accessing freed windows after destruction. They now use `WindowHandle`, like concrete widgets: `as_ptr` returns null and widget methods become no-ops once the window is destroyed. Added `Window::window_handle`. Repeatedly wrapping the same live window now reuses its registration instead of adding another registry entry and destroy callback, and windows already being deleted are not registered again (#258).
- **Window / Events**: Kept windows valid during their own destroy handlers, so `get_event_object().as_ptr()` can still be compared with the window to distinguish its destruction from a child's. Application destroy handlers now run before internal cleanup, which still runs if a handler consumes the event. A deferred destroy request no longer invalidates the handle before the event arrives, while repeated requests through cloned handles remain no-ops (#268).
- **Events**: Fixed `unbind_all` removing wxDragon's internal destroy handlers, which left freed windows registered as valid and prevented `TreeCtrl`, `ListCtrl` and `AuiManager` cleanup. Internal lifetime bindings now survive both `unbind` and `unbind_all`, and `unbind_all` counts only application handlers it removes (#257).
- **TreeCtrl / ListCtrl**: Fixed a child's destroy event freeing all custom item data while the control was still alive. Destroy events propagate to parents, so deleting the in-place label editor after an edit triggered the control's cleanup. Cleanup now runs only when the event object is the control itself (#259).
- **DataView**: Fixed custom tree-model child arrays being freed with the wrong allocation layout when `get_children` returned a vector whose capacity exceeded its length. The FFI array now uses a boxed slice instead of rebuilding a vector with an assumed capacity; empty vectors with spare capacity no longer leak either (#260).
- **DataView**: Fixed `DataViewTreeCtrl::get_column` reading beyond the column vector for an out-of-range position. The shared C shim now checks the column count, and the Rust getter returns `None` for positions that do not fit in `u32` rather than truncating them (#262).

## 0.9.24

### Breaking Changes

- **Accessibility**: Fixed accessible states reaching screen readers as other states on Windows. The `WXD_ACC_STATE_SYSTEM_*` defines carried the `STATE_SYSTEM_*` values from `oleacc.h`, but `wxAccessible::GetState` takes wxWidgets' own `wxACC_STATE_SYSTEM_*` numbering and converts it, so no state given through `AccessibleImpl::get_state` or `set_accessibility_state` arrived as itself: `AccState::CHECKED` was reported as busy, `SELECTABLE` as read only, and `FOCUSED | SELECTED` as two alert levels. The defines now carry wxWidgets' values, and Windows builds check each one against wxWidgets. `AccState::SIZEABLE`, `MOVEABLE`, `LINKED`, `TRAVERSED` and `HASPOPUP` and their `WXD_ACC_STATE_SYSTEM_*` defines are removed: wxWidgets has no such states, so none of them ever reached a screen reader as itself, and code naming them has to drop them (#250)

### New Features

- **Window**: Added `on_mouse_left_double_click`, `on_mouse_right_double_click` and `on_mouse_middle_double_click`, binding `wxEVT_LEFT_DCLICK`, `wxEVT_RIGHT_DCLICK` and `wxEVT_MIDDLE_DCLICK`. A custom-drawn control had no way to tell a double-click from two clicks, short of timing `LeftDown` events against the system double-click time and distance itself. The events carry the usual `MouseButtonEvent` data, and `wxd_IsMouseButtonEvent` now accepts them
- **ScrolledWindow**: Added `get_view_start`, wrapping `wxScrolled::GetViewStart`. Without it a scrolled window drawn by hand couldn't find out where the user had scrolled to with the scroll bar or the mouse wheel, so it couldn't tell which part of its contents to paint
- **Notebook**: Added `set_page_text` and `get_page_text`, wrapping `wxNotebook::SetPageText` and `GetPageText`. Before, the text on a tab could only be set when the page was added, so an app that shows a count or a state in a tab had to remove the page and add it again to change the text. Both return `false` or `None` for an index with no page, instead of the wxWidgets assertion
- **WebView**: Added `WebViewEventData::get_url` and `get_target`, wrapping `wxWebViewEvent::GetURL` and `GetTarget`. A webview event keeps its URL and target frame in their own fields and not in the command string, which is empty for navigation events, so a handler for `on_navigating` had no way to tell where the navigation was going. The doc comment on `get_string` said it returned the URL and now says what it does return, the body of a script message or the title of a title change. `wxd_WebViewEvent_GetURL` and `wxd_WebViewEvent_GetTarget` return `-1` for an event that isn't a webview event (#249)

### Bug Fixes

- **Window**: Fixed `navigate` going the wrong way. The constant extractor hard-coded `wxNAVIGATION_NEXT` as 0 and `wxNAVIGATION_PREVIOUS` as 1, but `wxWindow::Navigate` takes `wxNavigationKeyEvent` flags, where 0 is `IsBackward` and 1 is `IsForward`. So `navigate(true)` moved focus to the previous control and `navigate(false)` to the next one. A control that handles Tab itself (with `wxWANTS_CHARS`) and passes it on with `navigate(!shift_down)` sent Tab backwards and Shift+Tab forwards. The extractor now takes the values from `wxNavigationKeyEvent`, and the generated constants are corrected
- **Printing**: Fixed `Printer::print` never starting a print job on Windows and macOS. The printout shim overrode `OnBeginDocument` and `OnEndDocument` to run the Rust callbacks and never called `wxPrintout`'s own versions, which are the only place `StartDoc` and `EndDoc` are called on the printer DC. Every page was drawn on a DC with no document open, so nothing was printed: Microsoft Print to PDF never asked where to save and wrote no file, and `print` still returned `true`. The shim now starts the document before `on_begin_document` runs and ends it after `on_end_document`. Returning `false` from `on_begin_document` now stops printing, which wxWidgets reports as an error ("Could not start printing.") without calling `on_end_document`; before, the C callback type returned nothing and the answer was dropped. A panic in `on_begin_document` now stops printing the same way instead of carrying on. Code passing its own begin-document callback to `wxd_Printout_CreateWithCallbacks` through `wxdragon-sys` must now return `bool` (#246)
- **WebView / Events**: Fixed `veto` doing nothing on an event whose class info names a base it does not derive from. `wxWebViewEvent` derives from `wxNotifyEvent` but is registered with `wxIMPLEMENT_DYNAMIC_CLASS(wxWebViewEvent, wxCommandEvent)`, and `wxd_Event_Veto`, `wxd_Event_CanVeto`, `wxd_Event_SetCanVeto` and the dispatcher's `IsEventVetoed` looked for a `wxNotifyEvent` with `wxDynamicCast`, which follows that class info and never found one. So a `WEBVIEW_NAVIGATING` handler could not cancel a navigation and `can_veto` returned `false`. They use `dynamic_cast` now, which follows the real C++ hierarchy, as most other event types in that file already did (#249)

### Build

- **Linux / taskbar**: Added a default-on `appindicator` feature. wxWidgets detects Ayatana AppIndicator for `wxTaskBarIcon`, but the build links the bundled wxWidgets by hand and does not keep the CMake target's transitive dependencies, so a static build that detected AppIndicator failed to link. The build now probes `ayatana-appindicator3-0.1` with pkg-config when the feature is on or the cached wxWidgets configuration has `wxUSE_APPINDICATOR` enabled, and forwards its linker search paths and libraries. When pkg-config does not find it, the build warns instead of failing, so a wxWidgets with AppIndicator support can still be configured on a machine without it

## 0.9.23

### New Features

- **Window**: Added `on_char_hook`, binding `wxEVT_CHAR_HOOK`. The hook runs on the focused window and every ancestor before the key reaches the control, which is the only way to act on combinations a control consumes itself: a multiline `TextCtrl` swallows Ctrl+Enter, and a `ListBox` answers Alt+Enter with a system beep, so neither ever reaches a `key_down` handler. Skip the event to let it carry on to the control. The C++ side already mapped `WXD_EVENT_TYPE_CHAR_HOOK` and `wxd_IsKeyboardEvent` already accepted it; only the Rust binding was missing. See `examples/rust/char_hook_demo`
- **ListBox**: Added `append_items`, `insert_items` and `set_items`, wrapping the `wxItemContainer` overloads that take a `wxArrayString`, the same trio `ComboBox` got in 0.9.21. Filling a list one `append` at a time costs a Rust-to-C++ call, a string conversion and wxWidgets' own per-change bookkeeping for every row, and on MSW the native list box grows its storage a little at a time; the array overloads reserve room for every row up front (`LB_INITSTORAGE`) and update once. Loading 26,934 rows into a `ListBox` went from about 2.3 s to 1.3 s on Windows. The builder's `with_choices` now goes through `append_items` too
- **Dialogs**: Added five style flags whose constants wxDragon already extracted on every platform but no style enum exposed, so the only way to use them was `from_bits_retain` with the raw value. `DialogStyle::NoParent` (`wxDIALOG_NO_PARENT`) makes a dialog a top-level window of its own, so one opened from a global hotkey while another application is in front comes forward instead of opening behind it. `MessageDialogStyle::NoDefault` and `CancelDefault` (`wxNO_DEFAULT`, `wxCANCEL_DEFAULT`) make the safe answer the default button, which matters for a question like "Do you want to exit?" where a stray Return should not be the answer that closes the app. `MessageDialogStyle::StayOnTop` (`wxSTAY_ON_TOP`) and `TextEntryDialogStyle::MultiLine` (`wxTE_MULTILINE`) complete what `wxMessageDialog` and `wxTextEntryDialog` document
- **Accessibility**: Added `enable_focus_from_keyboard` and `disable_focus_from_keyboard` on `WxWidget`, including opt-in Tab access to single-line read-only text controls on Windows. See `examples/rust/accessibility_demo` (#229).
- **DataView**: Added `CustomDataViewTreeModel::set_container_columns`, an opt-in for displaying all columns on container rows. This exposes group text to macOS accessibility when the first column is a toggle and the text/expander column is elsewhere. The default remains first-column-only; changing the setting rebuilds associated views and may reset selection/expansion (#160).
- **TextValidator**: Added `TextValidator` and `TextValidatorStyle` for filtering text input by character class or include/exclude lists. Attach one with `WxWidget::set_text_validator` and validate a window and its children with `WxWidget::validate` (#226).
- **TreeCtrl**: Added `get_custom_data_direct(&TreeItemId)` to read item data without converting the item ID through `u64`, matching `set_custom_data_direct` (#241).
- **AUI**: Added `PaneInfo::dock_size` for setting dock dimensions.

### Bug Fixes

- **TaskBarIcon**: Fixed tray icon events never firing on Windows and Linux. When the taskbar event types moved from `event.cpp` into `taskbar.cpp`, the mapper and its registrar landed inside the existing `#ifdef __WXOSX__` block that only guarded `wx/osx/private.h`, so they were compiled on macOS alone. Everywhere else `on_left_up`, `on_left_down`, `on_left_double_click` and the other taskbar handlers bound to `wxEVT_NULL` and silently never ran. The guard now covers just the macOS header again
- **AuiManager**: Fixed every `AuiManager` leaking its `wxAuiManager`. `AuiManagerBuilder::build` allocated the manager and the destroy handler on the managed window only removed its handle from the registry, so nothing ever deleted it. The handler now frees it through `wxd_AuiManager_Delete`, which defers the delete until the next idle: floating pane frames are children of the managed window, are destroyed after its destroy event, and use the manager from their destructor
- **App**: Fixed the macOS application handlers leaking their closures. `on_open_files`, `on_open_url`, `on_new_file`, `on_reopen_app`, `on_print_files`, `on_should_terminate` and `on_will_terminate` boxed the closure and handed it to `WxdApp`, which kept it in a `std::vector` that nothing ever freed, so every call leaked one closure. Each registration now carries a drop callback, `~WxdApp()` runs it for every stored handler, and a handler that is rejected (null app or callback) is freed right away (#239)
- **Callbacks**: Prevented recursive invocation of the same `FnMut` callback in events, drag-and-drop and IPC. A re-entered callback is skipped with a warning and an appropriate fallback; other handlers and default event processing still run. Active drag-and-drop and IPC calls also retain their callback data until they return (#238).
- **FFI callbacks**: Guarded Rust callbacks invoked from C++ against unwinding across the FFI boundary, including app, data view, event, drag-and-drop, IPC, printing, translations, list control and WebView callbacks (#231).
- **Strings / accessibility**: Fixed truncation of long file paths, directory-dialog messages, dropped filenames and font face names by allocating FFI buffers to the reported length (#233). Zero-initialized native accessibility callback buffers so partially filled strings cannot read uninitialized memory (#232).
- **Image lists / fonts / DataView**: Fixed image-list ownership leaks in `DataViewTreeCtrl`, `Notebook`, `TreeCtrl` and `ListCtrl` (#234); stopped leaking fonts passed to `set_font` and `FontPickerCtrl::set_selected_font` (#235); freed custom data-view renderer callbacks when the renderer is destroyed (#236).

### Refactoring

- **wxdragon-sys**: Removed 39 C shim functions that nothing called. Nine were declared in a header with no definition, so any use failed to link (the `wxd_TreeItemData_*` functions, `wxd_RichTextCtrl_ShowPosition`/`ScrollIntoView`/`IsPositionVisible`, `wxd_SearchCtrl_GetCancelButton`, `wxd_DataViewCtrl_CreateTextColumn` ). Nine were stubs that did nothing or always returned null, such as `wxd_GetCursor`, `wxd_Cursor_SetHotSpot`, `wxd_TreeCtrl_EnableItem` and the `wxd_DataViewCustomRenderer_Release*` functions. The rest were superseded: the old drop target set in `dnd.cpp` (replaced by the `*_CreateFull` functions), per-type window `Destroy` functions, the flat-callback `wxd_DataViewModel_Create` and its model class, and duplicates of functions the Rust side already uses. The safe `wxdragon` API is unchanged; code calling these symbols through `wxdragon-sys` directly would need updating
- **Accessibility**: Routed `set_accessibility_label` through wxWidgets 3.3.4's `SetAccessibleName` on Windows and macOS. Removed duplicate name storage and direct Cocoa label handling; retained the other property overrides and the legacy macOS C entry point as a forwarding alias. Empty labels now restore the default accessible name (#229).
- **Events**: Moved event-type mapping out of `event.cpp` into the owning widget and grid implementation files, with a shared event-type registry (#224).

### Build

- **wxWidgets**: Updated the bundled wxWidgets from 3.3.3 to 3.3.4 and refreshed its SHA256 checksum.
- **Build features**: Added default-on `wx-printing`, `wx-tiff`, `wx-jpeg`, `wx-asserts`, `wx-tango-icons`, `wx-extra-image-formats` and `wx-regex` features, which can be disabled to reduce bundled wxWidgets builds. Printing wrappers are omitted when printing is disabled. Added `wx-xpm`, enabled when STC or extra image formats need XPM (#225).
- **Linux / CI**: Linked zlib for static wxWidgets on Linux and installed its development package in CI; corrected Windows drag-result test types and initialized the MSVC environment for native tests. Windows Cargo tests now run in PowerShell.

## 0.9.22

### Breaking Changes

- **DataViewColumn / DataViewCtrl / DataViewTreeCtrl**: `DataViewColumn::new` now takes its renderer by value, and `append_column` / `prepend_column` / `insert_column` now take the column by value. `wxDataViewColumn` deletes its renderer and `wxDataViewCtrl` deletes its columns, but both were taken by reference, so the same C++ object could be handed to two owners and deleted twice at teardown — `dvc.append_column(&col); dvc2.append_column(&col);`, or one renderer shared by two columns. Move semantics now prevent it. The `DataViewCustomRenderer` docs previously demonstrated sharing one renderer across two columns; they are corrected. Migration: drop the `&` at both call sites, and where code kept using a column after adding it, fetch it back with `DataViewCtrl::get_column(pos)`
- **Bitmap / Variant / Menu**: Replaced `impl From<*mut wxd_*_t>` with `pub unsafe fn from_raw`. The `From` impl was safe but claimed ownership, so pairing it with the (also safe) `as_mut_ptr` produced a double free with no `unsafe` anywhere: `Bitmap::from(bmp.as_mut_ptr())` gave a second owner of a live bitmap and both destroyed it. Adopting a raw pointer is now `unsafe`, as it is for `Box::from_raw`. Migration: `T::from(ptr)` on a `*mut` becomes `unsafe { T::from_raw(ptr) }`; the non-owning `T::from(ptr as *const _)` is unchanged and stays safe
- **DataViewItem**: Replaced `impl From<*const wxd_DataViewItem_t>` with `pub unsafe fn from_raw`. The `From` impl was safe but adopted the pointer, and `DataViewItem` also derefs to that raw pointer, so `DataViewItem::from(*item)` produced a second owner and both released the same item. Migration: `DataViewItem::from(ptr)` becomes `unsafe { DataViewItem::from_raw(ptr) }`; `from_id_ptr`, which allocates a fresh item for a model node, is unchanged and stays safe

### Bug Fixes

- **DataViewListCtrl**: Fixed `get_text_value` reading freed memory. The shim returned `wxString::utf8_str().data()`, and on a wide-character wxString build (Windows, macOS) `utf8_str()` hands back a `wxScopedCharBuffer` that owns the converted bytes and frees them when the temporary dies at the end of that return statement. The thread-local `wxString` kept the wide string alive but not the UTF-8 conversion. `wxd_DataViewListCtrl_GetTextValue` now takes a `(buffer, buffer_len)` pair and returns the length, the same convention as every other string getter in the shim
- **Events**: Fixed heap corruption when an event handler binds or unbinds handlers on the widget that is dispatching it. `DispatchEvent` iterated the closure list by reference while calling into Rust, so an `unbind` erased from the vector under the loop and a `bind` could reallocate it; `unbind` also handed the closure box back to Rust while that closure was still running. Dispatch now works from a copy of the list, skips handlers removed part-way through, and defers closure drops until the outermost dispatch has unwound. A handler that unbinds itself (the "run once" pattern) previously crashed
- **TreeCtrl**: Fixed custom item data leaking when items were removed. Cleanup now releases data attached to leaf items and descendants before `delete`, `delete_children`, or `delete_all_items` invalidates their IDs; the new `clear_custom_data_direct` helper also avoids the broken reference-to-`u64` conversion path on 32-bit targets (#214)

### New Features

- **Standard IDs**: Added `ID_SAVE`, `ID_CLOSE`, and `ID_CONTEXT_HELP` and exported them through the prelude (#216)
- **GLCanvas**: Wrapped `wxGLCanvas`, `wxGLContext`, `wxGLAttributes` and `wxGLContextAttrs` for OpenGL drawing — the pixel-format and context-attribute builders, both canvas constructors, `IsDisplaySupported`, swap interval, extension queries and `ParseAttribList`. `GLContext::proc_address` resolves GL entry points through wxWidgets, so a GL loader needs no per-platform symbol lookup, and `GLCanvas::pixel_size` gives the physical-pixel size a viewport wants on a scaled display

### Build

- **wxWidgets dependencies**: Propagated the system OpenGL, EGL, Wayland EGL, gspell, macOS OpenGL framework, and Windows `opengl32` libraries used by the bundled static wxWidgets build, fixing link failures when the corresponding backends are enabled

## 0.9.21

### New Features

- **ComboBox**: Added the remaining `wxTextEntry` and `wxItemContainer` methods (`change_value`, `write_text`, `delete`, `find_string`, `set_items`, ...), `popup` / `dismiss`, and the `DROPDOWN` / `CLOSEUP` events (#209)
- **Window**: Added `from_dip`/`to_dip` (plus `_int` and `_point` variants) wrapping `wxWindow::FromDIP`/`ToDIP`, for converting between the device-independent pixels UI sizes are written in and the physical pixels a per-monitor DPI aware app is handed (#210)

### Build

- Download wxWidgets into a custom `WXWIDGETS_DIR` when the directory does not exist yet or is empty (#207)
- Preserve the file timestamps of the wxWidgets source when extracting the archive, so a re-downloaded source no longer triggers a full wxWidgets rebuild (#208)
- Fixed the Linux `media-ctrl` feature by enabling wxMediaCtrl in the wxWidgets build and linking its GStreamer dependencies (#212)

## 0.9.20

### Bug Fixes

- **ListCtrl**: Fixed `get_item_text` truncating the last character and replacing it with a NUL byte; multi-byte UTF-8 text is no longer corrupted (#205)

## 0.9.19

### New Features

- **InfoBar / RichToolTip**: Added `InfoBar` and `RichToolTip` widgets, plus reworked `NotificationMessage` backend selection (#192)
- **FileSystemWatcher**: Wrapped `wxFileSystemWatcher` for filesystem change notifications (#191)
- **Display**: Wrapped `wxDisplay` for multi-monitor enumeration (#177)
- **SystemSettings**: Wrapped `wxSystemSettings` for system colours, fonts, and metrics (#175)
- **StandardPaths**: Added `StandardPaths` for platform-appropriate filesystem locations (#174)
- **ColourDatabase**: Added `ColourDatabase` wrapper for `wxTheColourDatabase` (#178)
- **Key Code Constants**: Added `WXK_*` key code constants (#184)
- **DataViewListCtrl**: Exposed selection and visibility helpers (#204)
- **AUI**: Added AUI pane visibility APIs (#180)
- **MediaCtrl**: Added `wxMEDIABACKEND_*` name constants (#180)

### Event System

- **CHAR_HOOK**: Added `CHAR_HOOK` event type for catching keyboard shortcuts regardless of focused child (#185)
- **SYS_COLOUR_CHANGED**: Added `SYS_COLOUR_CHANGED` event for live light/dark mode change notifications (#187)
- **Session End Events**: Added application session end event support
- **MAGNIFY**: Exposed `wxEVT_MAGNIFY` and `wxMouseEvent::GetWheelAxis` (#172)

### Frame Enhancements

- **Full Screen**: Added `ShowFullScreen` and `IsFullScreen` support (#181)
- **Title Bar Buttons**: Added `EnableCloseButton`, `EnableMaximizeButton`, and `EnableMinimizeButton` (#190)
- **Represented Filename**: Added `SetRepresentedFilename` for native title bar proxy icons on macOS (#186)

### macOS

- **Quit Hooks**: Added `OSXOnShouldTerminate` and `OSXOnWillTerminate` quit hooks (#189)
- **Smart Substitutions**: Added `DisableAllSmartSubstitutions` for `TextCtrl` on macOS (#188)

### Widget Enhancements

- **TextCtrl**: Added `set_password_mode` method
- **Sound**: Added `Sound::from_data` for creating sounds from in-memory WAV bytes (#171)
- **MessageDialog**: Added `set_yes_no_labels` and `set_ok_cancel_labels` for custom button labels (#173)
- **StatusBar**: Added `GetFieldRect`, `SetStatusStyles`, `SetMinHeight`, `GetFieldsCount` bindings (#170)
- **StyledTextCtrl**: Added `SetUndoCollection` binding
- **Utilities**: Added `launch_default_application`, `get_mouse_position`, `get_key_state` (#175)

### Bug Fixes

- **Timer**: Fixed owner-based tick callback routing (#193)
- **HiDPI**: Fixed position/size bugs in 14 widget and dialog constructors (#203)
- **String Safety**: Hardened `read_string_with_retry` against untrusted retry-call length (#202)
- **Destroy Events**: Isolated destroy events to their owning windows (#179)

### Safety Fixes (UB / Memory)

- Removed unjustified `unsafe impl Send/Sync` (BREAKING) (#198)
- Fixed double-destroy race in `Clone`-able dialog wrappers (#197)
- Fixed cross-allocator mismatch freeing `strdup`'d strings (#201)
- Fixed memory leak: `Accessible` never freed its boxed implementation (#199)
- Added missing null checks to `wxd_TextAttr_*` functions (#196)
- Fixed invalid downcast in `StaticBitmap` on Windows XRC path (#195)
- Replaced unchecked `mem::transmute` int-to-enum conversions (#194)
- Removed dead placeholder code and stale misleading comment (#200)

### Build

- Allow relocating CMake build dirs via environment variables (#183)
- Applied `msw.no-manifest-check` for every example
- Fixed aarch64 Linux build on arm64 machines
- Fixed CI: rustfmt + clippy fallout from removing Send/Sync (#198)

### New Features

- **PropertyGrid**: Wrapped wxPropertyGrid widget with standard property types and full event support wired into the Rust event system (#169)
- **Accessibility**: Added accessible name/role/description/value/state setters to `WxWidget`, with `AccRole`, `AccState`, `AccStatus`, `NavDir`, and `AccObjectType` modeled as real Rust types instead of raw FFI aliases (#158)
- **Translations**: Added a custom Rust-backed translations loader, so message catalogs can be supplied from anywhere (for example `.mo` bytes embedded in the binary) instead of only from files on disk (#159)
- **Notebook**: Added the `NOTEBOOK_PAGE_CHANGING` event (#161)

### Enhancements

- **wxWidgets**: Updated the bundled wxWidgets from 3.3.2 to 3.3.3 and refreshed its SHA256 (#165)
- **Build**: Made libnotify linking on Linux optional, and link libSDL when it is enabled in the CMake cache (#166, #167)
- **Build**: Aligned the MSVC CMake profile with wxDragon link outputs and added debug builds to CI (#163)
- **Build**: Added the X11 session management library to fix Ubuntu CI builds

### Bug Fixes

- **Window**: Fixed a crash when calling `destroy()` on a widget from its own event handler (#164)
- **Build**: Fixed aarch64/ARM builds by using `c_char` instead of a hardcoded `i8` for FFI char pointers (#168)
- **Examples**: Fixed conflicting wxSizer flags in `mdi_demo` by using `SizerFlag::All` instead of `SizerFlag::all()`

## 0.9.17

### New Features

- **WebView**: Exposed `wxWebViewHandler` / `RegisterHandler` for serving custom URI scheme resources (#152)
- **DataView**: Exposed `select`, `unselect`, and `ensure_visible` (#149)
- **VirtualList**: Added text callback support with a demo (#148)
- **macOS Accessibility**: Added VoiceOver accessibility helpers and label support to `WxWidget` (#150)
- **wxWakeUpIdle**: Wrapped `wxWakeUpIdle` (#146)
- **macOS**: Added `wxd_App_ActivateMac` to bring the app to the front on dock click

### Enhancements

- **Clipboard**: Extended clipboard text support to include Unicode text
- **Build**: Switched `wxdragon-sys` reqwest TLS from rustls to native-tls (#154)
- **Build**: Detect the Visual Studio generator dynamically
- **CI**: Added Windows ARM64 workflow coverage and upgraded checkout actions to v6

### Bug Fixes

- **Enums**: Reordered `wxd_AccRole` to match `wxAccRole`'s alphabetical order (#155)
- **Build**: Fixed ARM64 MSVC library search path handling
- **Build**: Fixed Linux build issues and iconv link path resolution

## 0.9.16

### New Features

- **TextCtrl / TextAttr**: Added `wxTextAttr` wrapper for native RTF-style character and paragraph formatting, plus `TextCtrl::set_style`, `write_text`, `change_value`, `replace`, and `remove` (#142)
- **TextCtrl positional API**: Added `position_to_xy`, `xy_to_position`, and `get_line_length` (#142)
- **TextAttr coverage**: Added missing getters/setters across font, formatting, bullet, list, and style name methods (#144)
- **ColourDialog**: Added `choose_full` and `custom_colour` options to `ColourDialogBuilder` for fully expanded native colour pickers (#142)
- **Activate event**: Wrapped the `wxActivateEvent` to Rust (#143)

### Bug Fixes

- **WebView**: Fixed WebView linking on ARM64 Windows (#140, #141)

## 0.9.15

### New Features

- **Font/FontData**: Added strikethrough, encoding, and color support (#135, #137)

### Bug Fixes

- **Safety**: Addressed use-after-free and soundness issues in `data_object`, `font`, and `taskbar_icon` (#138)

## 0.9.14

### Enhancements

- **Safety**: Marked `BitmapBundle::from_ptr_owned()` as `unsafe` (#134)
- **Gallery**: Added separator and Exit tool to gallery toolbar
- **Build**: Added macOS aarch64-to-x86_64 cross-compilation CI job
- **Local Fork Support**: Made it possible to use a local fork of wxWidgets with wxDragon

### Bug Fixes

- Fixed taskbar icon event handling on GTK
- Fixed `WindowHandle` invalidation and added regression test
- Fixed gallery page addition order and Treebook title spacing

## 0.9.13

### Update wxwidgets to 3.3.2

## 0.9.12

### New Features

- **wxApp Methods**: Added many new wxApp methods including `set_top_window`, `get_top_window`, `is_main_loop_running`, `exit_main_loop`, `set_exit_on_frame_delete`, `get_exit_on_frame_delete`, `set_app_name`, `get_app_name`, `set_app_display_name`, `get_app_display_name`, `set_vendor_name`, `get_vendor_name`, `set_vendor_display_name`, `get_vendor_display_name`
- **BitmapToggleButton XRC**: Added BitmapToggleButton support in XRC macro

### Bug Fixes

- Fixed truncated string getters across widgets (StyledTextCtrl, TreeListCtrl, WebView) that could return corrupted text
- Auto cleanup DDE connections on Windows to prevent resource leaks

## 0.9.10

### New Features

- **wxGrid**: Wrapped wxGrid widget with full event support wired into the Rust event system
- **wxMDIParentFrame/wxMDIChildFrame**: Added MDI (Multiple Document Interface) support
- **wxPrinter/wxPrintout**: Added printing support with printing dialogs
- **wxStdDialogButtonSizer**: Wrapped wxStdDialogButtonSizer for standard dialog button layouts
- **wxAccessible**: Added accessibility support wrapper
- **wxSound**: Added wxSound for WAV playback

### Enhancements

- **wxGrid**: Added additional grid functions beyond initial wrapping
- **wxIPC**: Refined wxServer/wxClient/wxConn to use DDE on Windows and TCP on Linux/macOS
- **wxTopLevelWindow**: Added `RequestUserAttention` wrapper

### Bug Fixes

- Fixed `get_value` and related functions returning null bytes in the middle of strings

## 0.9.9

### New Features

- **BitmapToggleButton**: Added BitmapToggleButton widget
- **wxConfig**: Added wxConfig wrapper for persistent configuration storage
- **wxUIActionSimulator**: Added UI automation support for testing
- **wxSingleInstanceChecker**: Added single instance application support
- **wxIPC**: Added inter-process communication support
- **AboutBox**: Added AboutBox dialog and `Button::set_default()`

### Enhancements

- **Menu/MenuBar**: Added `find_item()`, full menu item insertion and removal wrappers
- **ListBox**: Added `set_string()`, `ensure_visible()`, and `insert()` methods
- **CheckListBox/Choice/ComboBox**: Added `insert()` method
- **AuiNotebook**: Wrapped missing functions
- **TreeCtrl**: Added missing tree control functions
- **wxLocale/wxUILocale**: Added comprehensive locale support including `find_language_info()` and language name lookup
- **MSWDisableComposited**: Added Windows-specific composited rendering control

### Bug Fixes

- Fixed issue #109
- Fixed cross-platform integer type conversion compatibility
- Fixed various clippy warnings

### Build System

- Added static CRT linking support for MSVC targets
- Fixed zigbuild linking with proper libc++ for C++ runtime symbols
- Improved Linux CI build compatibility

## 0.9.8

### Enhancements

- Wrap wxTranslations
- Implement escape handling API for dialog

## 0.9.7

### Enhancements

- Use thread-local registry to track window handle, avoid double-free

## 0.9.6

### Enhancements

- **Widget Copy Trait**: Implemented `Copy` trait for all widgets
  - All widgets now implement `Copy`, eliminating the need to clone widgets before using them in closures
  - Simplifies event handler code by allowing direct widget usage without explicit cloning

## 0.9.5

### New Features

- **WebView Widget**: Added WebView widget with Edge/WebView2 backend support for Windows
  - Added Edge/WebView2 backend support for modern Windows rendering
  - Auto-switch zoom type to Layout when WebView backend is IE
  - Disable zoom in/out for IE backend
  - Cross-platform WebView support with backend selection via enum

### Enhancements

- **DPI Awareness**: Apply DIP (Device Independent Pixels) awareness when converting wxPoint and wxSize

- **TextCtrl**: Added `set_insertion_point_end()` method for convenient cursor positioning at end of text

- **Drag and Drop Improvements**:
  - Fixed Drag-N-Drop closures memory leakage
  - Refined TextDropTarget implementation
  - Refined FileDropTarget implementation

## 0.9.4

### Enhancements

- Refined gauge logic in gallery example for better demonstration
- Improved development workflow with default features enabled in wxdragon crate
- Added wxUSE_NO_MANIFEST=1 flag for better Windows compatibility

### Bug Fixes

- Fixed Tool::on_click event handling for Linux platform
- Resolved cross-platform issues with tool events (EVT_TOOL)

### Refactoring

- Renamed ScrollEvent to ScrollEventType and ScrollEventData to ScrollEvent for better clarity
- Removed unused ScrollEvents trait implementation from Slider widget
- Added dedicated Slider::on_slider method for slider-specific event handling
- Enhanced simple_xrc_test and neat_demo examples with improved code organization

### Platform Support

- Enhanced Linux compatibility for tool events and window icons
- Improved cross-platform consistency for event handling
- Added cross-compiling support from Linux to Windows

## 0.9.3

### New Features

- Added MenuBar::enable_item & MenuBar::is_item_enabled
- Added Menu::enable_item & Menu::is_item_enabled
- Added Point::DEFAULT_POSITION & Size::DEFAULT_SIZE constants
- Added TreeCtrl::expand method

### Enhancements

- Added WxWidget::process_menu_command & WxWidget::post_menu_command methods
- Added CustomDataViewTreeModel::item_added
- Added DataViewCtrl::set_sorting_column method
- Refactored wxDragon::Menu
- Improved CustomDataViewTreeModel

### Bug Fixes

- Fixed taskbar issues in macOS
- Fixed popup_menu issue in menu_events_demo example
- Fixed DataViewEventData::get_position

### Examples

- Completed neat_demo example
- Refined menu_events_demo, dataviewtree, and dark_mode_demo examples

### Refactoring

- Renamed dataview example to dataviewtree
- Renamed TreeViewEventHandler to DataViewTreeEventHandler
- Renamed DataViewEvent to DataViewEventType
- Renamed DataViewEventData to DataViewEvent

## 0.9.2

### New Features

- **Dialog Icon Support**: Added `set_icon()` method to Dialog widget for setting window icons

### Bug Fixes

- **Calendar Widget**: Fixed double adding month issue in calendar widget
- **Build System**: Fixed wxWidgets source path issue in CMakeLists.txt

### Enhancements

- **DataViewModel Trait Simplification**: Simplified the DataViewModel trait for better usability

- **Memory Management Improvements**: Enhanced reference counting and memory safety
  - Corrected reference count handling for DataViewListModel struct
  - Implemented Weak reference usage in event closures to ensure proper Drop behavior
  - Prevents memory leaks by ensuring proper cleanup of DataView-related objects

- **DataView Virtual List Refinements**: Multiple improvements to CustomDataViewVirtualListModel
  - Cleaned up WxdCustomDataViewVirtualListModel C++ class implementation
  - Removed unnecessary callback_data field for simplified architecture
  - Refined CustomDataViewVirtualListModel struct for better performance

- **API Improvements**: Enhanced existing APIs for better developer experience
  - Renamed `VariantType::to_type_string` to `VariantType::as_str` for Rust conventions

- **Build System Enhancements**: Improved build reliability and developer experience
  - Enhanced SHA256 verification for downloaded wxWidgets zip archives
  - Improved wxWidgets search path handling in C++ projects
  - Better resource file detection (wx.rc) for gallery example

### Examples

- **neat_demo**: Added new comprehensive example showcasing wxDragon features
  - Demonstrates modern UI patterns and best practices
  - Clean, minimal example for getting started with wxDragon

- **Gallery & Menu Events**: Refined gallery and menu_events_demo examples
  - Improved DataView virtual tab demonstration
  - Enhanced example code quality and documentation
  - Better resource file handling

## 0.9.1

### Bug Fixes

- **Build System**: Various build system improvements and fixes
- **Code Quality**: General code refinements and cleanups

## 0.9.0

### New Features

- **App Events Trait with macOS Implementation**: Added comprehensive application event handling system

### Enhancements

- **Build System Improvements**: Major refactoring of the build system for better maintainability
  - Now downloads wxWidgets as a zip archive during build

- **DataViewItem API Enhancement**: Improved DataViewItem functionality
  - Added `is_ok()` method for validity checking
  - Added `get_id()` method for retrieving item identifiers
  - Better item state management

- **Code Quality Improvements**: Enhanced code maintainability and safety
  - Removed `lazy_static` dependency in favor of modern alternatives
  - Fixed potential memory leak in `wxDragon::main`
  - Refactored `argc` & `argv` handling for better memory safety
  - Refined `wxd_Main` function implementation
  - Removed unsafe calls from user code where possible
  - Cleaned up unused code and dependencies

- **DataViewTreeModel Implementation**: Added comprehensive tree model support for DataView controls
  - Full implementation of hierarchical data models
  - Enhanced DataView functionality with tree-based data structures

### Bug Fixes

- **Type Safety**: Improved type handling throughout the codebase
  - Using `Option<T>` instead of `-1` sentinel values for better type safety
  - Enhanced null-safety patterns

### Refactoring

- **Build Configuration**: Streamlined build process

### Examples

- **Gallery Example Updates**: Improved gallery example presentation

### Platform Support

- ✅ **Enhanced macOS Support**: Full application event handling support
- ✅ **Improved Windows GNU Support**: Better cross-compilation from macOS
- ✅ **Linux**: All improvements fully compatible

## 0.8.30

- Implement From and Into Bitmap for NullBitmap

## 0.8.29

### Enhancements

- **DataViewCtrl Context Menu Support**: Added context menu event support for DataViewCtrl
  - Implemented `on_item_context_menu` event handler for DataViewCtrl
  - Added DataViewEventData `get_position` method for retrieving context menu position
  - Enhanced DataViewCtrl integration with menu_events_demo example
  - Improved event handling for DataView controls with position information

### Bug Fixes

- **Event System**: Fixed WXDEventTypeCEnum issue with negative value handling
  - Added a negative value to WXDEventTypeCEnum for proper event type representation
  - Resolved event enum discriminant issues across platforms
  - Fixed EventType enum cross-platform compatibility issues

- **Popup Menu Fix**: Fixed WxWidget::popup_menu method implementation
  - Corrected duplicate popup_menu implementation issues
  - Improved popup menu behavior across different widget types
  - Enhanced menu positioning and context menu support

### Refactoring

- **DataViewItem Architecture**: Refactored struct wxd_DataViewItem_t and related functionality
  - Improved DataViewItem internal structure for better memory management
  - Enhanced DataView event data handling
  - Added DataViewEventData to prelude module for easier access

- **Bitmap Support**: Added NullBitmap support for better null bitmap handling
  - Provides a safe way to represent and check for null bitmaps
  - Improves bitmap-related API consistency

### Documentation

- **Development Guidelines**: Added copilot-instructions.md for project development guidance
  - Provides coding standards and best practices for contributors
  - Documents architectural patterns and design decisions

## 0.8.28

### Enhancements

- **Widget Traits Organization**: Embedded WindowEvents and MenuEvents trait implementations into widget_traits
  - Improved trait implementation structure for better organization
  - Enhanced widget trait system with embedded event handling capabilities

### Bug Fixes

- **Popup Menu**: Fixed duplicate popup_menu implementation
  - Resolved code duplication issue in popup menu functionality
  - Ensured consistent popup menu behavior across widgets

## 0.8.27

### New Features

- **TreeListCtrl Widget**: Added TreeListCtrl widget for hierarchical data display with column support
  - Combines tree structure with list/table functionality
  - Enhanced tree control with column-based data display
  - Advanced hierarchical data management capabilities

- **Menu Event Handlers**: Added comprehensive menu event handling system
  - Enhanced menu system with event handler support
  - Improved menu interaction and callback functionality
  - Better menu event management across the framework

- **SearchAnchor Functionality**: Added SearchAnchor support for text search operations
  - Added SearchAnchor call and binding implementation
  - Enhanced text search capabilities in text controls
  - Improved text navigation and search functionality

### Enhancements

- **TextCtrl Selection Management**: Enhanced TextCtrl with comprehensive selection methods
  - Added GetSelection/SetSelection methods for text selection control
  - Added SelectAll method for complete text selection
  - Added GetStringSelection method for retrieving selected text content
  - Improved text manipulation and selection handling

- **StyledTextCtrl Text Wrapping**: Added text wrapping functionality to StyledTextCtrl
  - Added SetWrapMode/GetWrapMode methods for configurable text wrapping
  - Enhanced text display with flexible wrapping options
  - Improved code editor functionality with wrap mode control

- **Focus Management**: Enhanced focus handling for widgets
  - Added AcceptsFocusFromKeyboard method for keyboard focus control
  - Added SetCanFocus method for focus behavior configuration
  - Improved widget focus management and accessibility

- **SystemOptions Integration**: Added SystemOptions support for system-level configuration
  - Enhanced system configuration access through SystemOptions
  - Better integration with wxWidgets system options
  - Improved cross-platform system setting management

### Bug Fixes

- **SpinCtrl Initial Values**: Fixed SpinCtrl and SpinCtrlDouble initial value handling issues
  - Corrected widget initialization problems with spin controls
  - Improved default value handling for numeric input controls
  - Enhanced spin control reliability and consistency

- **Code Generation Issues**: Resolved const_generator compilation and functionality issues
  - Fixed constant generation problems affecting build process
  - Improved cross-platform constant handling
  - Enhanced build system reliability

### Contributors

- @mjfs - SearchAnchor functionality and improvements

## 0.8.26

### New Features

- **ComboBox Text Manipulation**: Added comprehensive text manipulation functions for ComboBox widget
  - Added text insertion, deletion, selection and manipulation methods
  - Enhanced ComboBox API with text editing capabilities
  - Improved ComboBox usability for dynamic text content

- **TabCtrl Widget Functions**: Added extensive TabCtrl functionality for tab management
  - Enhanced tab control operations and management
  - Added comprehensive tab manipulation methods
  - Improved TabCtrl widget capabilities

### Enhancements

- **Event Data Modifier State**: Added modifier state checking in event data
  - Enhanced event handling with keyboard modifier detection
  - Improved event system with modifier key state information
  - Better support for keyboard shortcuts and modifier combinations

- **Widget Builder Improvements**: Enhanced widget builders with better initialization options
  - Added `ChoiceBuilder::with_selection()` method for initial selection setting
  - Added `CheckBoxBuilder::with_value()` method for initial checkbox state
  - Improved builder pattern consistency across widgets

### Bug Fixes

- **Cross-Platform Event Enum**: Fixed EventType enum cross-platform compatibility issues
  - Resolved enum discriminant inconsistencies between platforms
  - Applied bitflags to EventType for better type safety
  - Fixed compilation errors with Rust compiler v1.90.0

- **Windows ComboBox Compatibility**: Fixed compilation errors for new ComboBox functions on Windows
  - Resolved Windows-specific build issues with ComboBox text functions
  - Improved cross-platform compatibility for ComboBox widget

- **Widget Initial Values**: Fixed SpinCtrl and CheckBox initial value issues
  - Corrected widget initialization problems
  - Improved default value handling for form controls

## 0.8.25

### New Features

- **Dialog Builder**: Added Dialog builder to support creating generic dialog directly
  - Enables creating custom dialogs with builder pattern
  - Provides direct access to generic dialog functionality
  - Simplifies custom dialog creation workflow

### Enhancements

- **Virtual List Refinements**: Refined virtual list implementation
  - Improved virtual list performance and stability
  - Enhanced virtual list behavior consistency
  - Better handling of edge cases in virtual list operations

## 0.8.24

### New Features

- **DataViewTreeCtrl Clear Columns**: Added `clear_columns()` method to DataViewTreeCtrl for removing all columns at once
  - Enables dynamic column management for data view controls
  - Useful for rebuilding column layouts or clearing view state

### Bug Fixes

- **Issue #42**: Fixed reported issue in the codebase

### Contributors

- @mjfs - Issue fix and improvements

## 0.8.23

### New Features

- **WxWidget Freeze/Thaw Support**: Added freeze() and thaw() methods to WxWidget trait for improved performance during bulk updates
  - Prevents flicker and improves responsiveness when making multiple UI changes
  - Automatically suspends window redraws until thaw() is called
  - Useful for bulk operations like populating large lists or complex layout changes

### Enhancements

- **Frame Widget Enhancement**: Added access to internal window in Frame widget
  - Enables advanced window manipulation and integration with platform-specific APIs
  - Provides access to underlying wxWindow for specialized operations
- **Keyboard Event Support**: Added GetUnicodeKey() method to keyboard events
  - Better Unicode character handling in key events
  - Improved international keyboard support
- **Window API Extensions**: Added wxWindow::GetHandle() method for native window handle access
  - Enables integration with platform-specific windowing systems
  - Provides access to HWND on Windows, NSWindow on macOS, GtkWidget on Linux

### Bug Fixes

- **TextCtrl Position Visibility**: Fixed wxd_Window_IsPositionVisible() implementation for TextCtrl
  - Corrected position visibility checking for text controls
  - Improved text control scrolling and positioning behavior
- **Code Quality**: Resolved cargo clippy warnings and formatting issues
  - Improved code consistency and maintainability
  - Enhanced build process reliability

### Contributors

- @Merisy-Thing - Freeze/Thaw functionality
- @lologor - Window handle API and Frame enhancements

## 0.8.22

- Fix "stc,xrc,aui" features build on windows and linux, add github CI to verify the cross-platform feature-enabled build

## 0.8.21

- Wrap wxSimpleBook with xrc support

## 0.8.20

- Add more functions to various widgets
  ListBox
  .delete
  .popup_menu
  .set_string_selection
  Menu: selected event
  .on_selected
  Notebook
  .remove_page
  AppProgressIndicator

Contributed by @Merisy-Thing

## 0.8.19

### Fix

- Fix show notification on windows will block quit, use wxGenericNotificationMessage on windows instead of native one

### Enhancements

- Refine cmake script, contributed by @ssrlive

## 0.8.18

### Fix

- Incorrect font constants mapping issue

## 0.8.17

### Fix

- Abnormal high CPU usage reported by issue #30

## 0.8.16

### Features

- Add Event::set_can_veto
- Add Frame::close(force:bool)

## 0.8.14

### Features

- Update to wxWidgets 3.3.1

### Fixes

- Fix event.veto doesn't work reported by issue #21

### Enhancements

- Improve prebuilt library handling with fixed target folder

## 0.8.13

### Features

Add event.can_veto() and event.veto().

## 0.8.11

### Fix

Try fix linux build error, provide compact util to dealing with different glib versions.

## 0.8.10

### Fix

Fix linux build error reported via issue `#12`

## 0.8.9

### New Features

- **TaskBarIcon Widget**: Added comprehensive system tray/taskbar icon widget with full cross-platform support
  - **Platform-Aware Implementation**: Intelligent platform detection for optimal user experience
    - **Windows**: Shows in system tray (notification area) with full event support
    - **macOS**: Shows in dock or menu bar (CustomStatusItem) with native click behavior
    - **Linux**: Shows in system tray with GTK backend integration (varies by desktop environment)
  - **Icon Type Management**: Flexible icon type configuration with `TaskBarIconType` enum
    - `Default`: Platform-appropriate default behavior (CustomStatusItem on macOS, Dock elsewhere)
    - `Dock`: Traditional dock icon placement (typically macOS dock)
    - `CustomStatusItem`: Menu bar/system tray placement (macOS menu bar, Windows system tray)
  - **Automatic Popup Menus**: Native popup menu functionality using wxWidgets' `CreatePopupMenu()` override
    - `set_popup_menu()` and `get_popup_menu()` methods for menu management
    - Automatic menu display when taskbar icon is clicked (platform-specific behavior)
    - Menu creates copies for wxWidgets ownership while preserving original template
  - **Event Handling System**: Comprehensive event system with platform-specific conditional compilation
    - Menu events handled directly by TaskBarIcon via `on_menu()` method (not routed to parent frame)
    - Cross-platform basic events: left click, double-click (Windows/Linux only)
    - Windows-specific events: mouse movement, right-click, balloon tooltips with proper conditional compilation
    - Platform events gracefully degrade on unsupported platforms (return `wxEVT_NULL`)
  - **Builder Pattern Integration**: Full wxDragon builder pattern with fluent API
    - `with_icon_type()`, `with_icon()`, `with_icon_bundle()`, `with_tooltip()` configuration methods
    - Immediate icon setting during construction for streamlined initialization

### Enhancements

- **Cross-Platform FFI Layer**: Enhanced C++ binding layer with robust platform detection
  - **TaskBarIcon C++ Class**: Custom `wxdTaskBarIcon` class extending `wxTaskBarIcon` with automatic popup menu support
  - **Platform-Specific Icon Type Mapping**: Intelligent default icon type selection based on platform capabilities
  - **Event Type Safety**: Enhanced event mapping with individual constant checking to prevent compilation errors
  - **Memory Management**: Proper menu copying and ownership handling for wxWidgets integration
- **Menu System Integration**: Enhanced Menu widget with TaskBarIcon-specific functionality
  - Added `from_ptr()` method to Menu for FFI pointer conversion support
  - Seamless integration between TaskBarIcon popup menus and existing menu event handling
- **Build System Robustness**: Improved cross-platform compilation with conditional event support
  - **Windows Cross-Compilation**: Fixed TaskBarIcon event constants availability checking
  - **Conditional Compilation**: Platform-specific event mapping with graceful fallback for unavailable events
  - **FFI Constant Generation**: Enhanced constant generation across all platforms (GTK, MSW, OSX)

### Platform Support

- **Enhanced Cross-Platform Compatibility**: Full TaskBarIcon support across all wxDragon target platforms
  - ✅ **Windows (MSVC/MinGW)**: Complete system tray support with balloon tooltips and full event system
  - ✅ **macOS**: Native menu bar integration with CustomStatusItem support and automatic popup menus
  - ✅ **Linux (GTK)**: System tray integration with desktop environment compatibility
  - ✅ **Cross-Compilation**: Fixed Windows cross-compilation from macOS with proper event constant handling

### Bug Fixes

- **Windows Cross-Compilation**: Fixed critical compilation errors when building for Windows targets
  - Resolved `wxEVT_TASKBAR_*` undefined symbol errors by adding proper conditional compilation guards
  - Enhanced event mapping to check individual event constants rather than assuming platform availability
  - Fixed event type mapping to gracefully handle missing event constants with `wxEVT_NULL` fallback
- **FFI Constant Mapping**: Corrected TaskBarIcon type constant values across all platforms
  - Fixed incorrect FFI constant values that were causing icon type mismapping
  - Ensured consistent constant values: `WXD_TBI_DEFAULT_TYPE: 0`, `WXD_TBI_DOCK: 1`, `WXD_TBI_CUSTOM_STATUSITEM: 2`
  - Validated constant mapping across all platform-specific constant files (GTK, MSW, OSX)

### Examples

- **taskbar_demo**: New comprehensive example demonstrating complete TaskBarIcon functionality
  - Full popup menu creation with multiple menu items (Open, Settings, About, Exit)
  - Automatic popup menu display when clicking the taskbar icon
  - Menu event handling with status updates and application control
  - Icon creation using ArtProvider with fallback bitmap support
  - Cross-platform icon visibility verification and error handling
  - Demonstrates proper TaskBarIcon lifecycle management and cleanup

### Technical Enhancements

- **C++ Implementation**: Advanced TaskBarIcon C++ wrapper with virtual method override
  - Custom `wxdTaskBarIcon` class extending `wxTaskBarIcon` with `CreatePopupMenu()` override
  - Automatic menu copying system preserving item properties (enabled state, checkable status)
  - Platform-aware icon type selection with conditional compilation support
- **Event Architecture**: Sophisticated event handling system with platform-specific feature detection
  - Conditional compilation guards for platform-specific TaskBarIcon events
  - Event type safety with individual constant availability checking
  - Graceful degradation for unsupported events returning `wxEVT_NULL`
- **Memory Safety**: Enhanced memory management patterns for TaskBarIcon lifecycle
  - Special Drop implementation preserving system tray icon visibility
  - Proper menu template management without affecting original menu references
  - Safe FFI pointer handling with comprehensive null pointer checks

### API Changes

- Added new `TaskBarIcon` widget with complete builder pattern support
- Added `TaskBarIconType` enum for platform-aware icon type configuration
- Enhanced `Menu` widget with `from_ptr()` method for TaskBarIcon integration
- Added TaskBarIcon-specific event handling methods with platform conditional compilation
- All new APIs follow wxDragon's established patterns for memory safety and cross-platform compatibility
- No breaking changes - all additions are backward compatible

### Migration Notes

- **TaskBarIcon Usage**: New TaskBarIcon widget provides modern system tray integration
- **Cross-Platform Behavior**: TaskBarIcon automatically adapts to platform conventions (menu bar on macOS, system tray on Windows/Linux)
- **Event Handling**: TaskBarIcon menu events are handled by the icon itself, not parent windows
- **Build Compatibility**: Enhanced build system ensures successful compilation across all supported platforms

## 0.8.8

### New Features

- **Enhanced Virtual List System**: Major refactoring with comprehensive bug fixes and performance improvements
  - **New Cache Algorithm**: Introduced progressive measurement cache system with LRU eviction (100-item limit)
  - **Horizontal Layout Support**: Complete implementation of horizontal virtual list layout mode
    - Items arranged horizontally (columns) with proper width calculation
    - Text wrapping and natural flow measurement for horizontal text content
    - Seamless switching between vertical and horizontal modes
  - **Two-Pass Measurement System**: Implemented sophisticated measurement approach for consistent positioning
    - PASS 1: Determine potentially visible items using cache-first approach
    - PASS 2: Measure only confirmed visible items to avoid position inconsistencies
    - Eliminates measurement window shifting that caused item overlap issues

### Bug Fixes

- **Virtual List Critical Issues**: Resolved multiple severe rendering and interaction problems
  - **Vertical Mode Overlap Fix**: Fixed items overlapping in vertical mode due to improper panel positioning
    - Newly created panels are now hidden until properly positioned to prevent visual artifacts
    - Corrected initial panel sizing to use proper dimensions instead of temporary placeholder sizes
  - **Mouse Wheel vs Scrollbar Coordination**: Fixed synchronization issues between different scroll methods
    - Implemented boundary-based end-of-list detection instead of aggressive ratio-based triggers
    - Mouse wheel scrolling now uses the same safety padding logic as scrollbar dragging
    - Eliminated false triggers when scrolling near the end of content
  - **Last Item Clipping Resolution**: Fixed persistent clipping of the final item when scrolling to the end
    - Added configurable safety padding (20px default) to ensure last item full visibility
    - Enhanced end-of-list positioning logic with fresh measurement integration
    - Applied consistent safety padding across both scrollbar dragging and mouse wheel scrolling
  - **Scroll Position Consistency**: Resolved scroll position coordination problems between input methods
    - Fixed mouse wheel becoming non-functional after scrollbar drag to end
    - Implemented directional scroll detection to prevent infinite positioning loops
    - Enhanced total content size synchronization with proper padding coordination

### Examples

- **virtual_list_demo**: Enhanced example with comprehensive testing scenarios
  - Demonstrates both vertical and horizontal layout modes
  - Includes edge case testing (scrolling to end, rapid scrolling)
  - Shows proper configuration usage and error handling patterns

### Platform Support

- Enhanced cross-platform virtual list performance for all supported platforms:
  - ✅ **Linux**: Improved GTK backend virtual list rendering
  - ✅ **macOS**: Enhanced Cocoa virtual list performance
  - ✅ **Windows MSVC/MinGW**: Optimized Windows virtual list behavior
  - Consistent virtual list behavior and performance across all platforms

### API Changes

- Added configurable parameters in `VirtualListInternalParams`
- Enhanced virtual list configuration options for performance tuning
- All changes are backward compatible - no breaking changes to existing API
- New configuration parameters use sensible defaults for existing code

### Migration Notes

- **Existing Virtual Lists**: All existing virtual list implementations will automatically benefit from bug fixes and performance improvements
- **Configuration**: New configuration parameters use optimal defaults; no changes required for existing code
- **Performance**: Users may notice improved responsiveness and eliminated visual artifacts in virtual list scrolling

## 0.8.7

### New Features

- **Universal Widget Casting System**: Added comprehensive runtime widget type determination and casting for all 41 wxDragon widgets
  - Type-safe casting with `window.as_widget::<T>()` method using wxWidgets RTTI (GetClassName)
  - Zero performance overhead with O(1) string comparison and graceful failure handling
  - Complete coverage for all widget types: basic widgets (Button, TextCtrl), advanced widgets (TreeCtrl, DataView), container widgets (Frame, Notebook), and specialized widgets (ActivityIndicator, Calendar)
  - Automatic macro-based implementation for 37 standard widgets plus manual implementations for 4 complex widgets (Frame, SplitterWindow, CommandLinkButton, ScrolledWindow)
  - Enables powerful dynamic UI manipulation and significantly improves developer experience for complex applications

- **Windows 7 Target Support**: Added comprehensive Windows 7 compatible wxWidgets library support with pre-built binaries
  - **Official Target Detection**: Native support for official Windows 7 Rust targets (`i686-win7-windows-msvc`, `x86_64-win7-windows-msvc`)
  - **Environment Variable Override**: `WXDRAGON_TARGET_OVERRIDE` support for manual Windows 7 library selection
  - **Pre-built Libraries**: Complete wxWidgets 3.3.0 libraries for both 32-bit and 64-bit Windows 7 targets
  - **Build System Integration**: Enhanced build.rs with TARGET environment variable detection and fallback mechanisms
  - **Cross-Architecture Support**: Full support for both i686 (32-bit) and x86_64 (64-bit) Windows 7 architectures
  - **Usage Examples**:
    - Direct: `cargo build --target i686-win7-windows-msvc` (when target is available)
    - Override: `WXDRAGON_TARGET_OVERRIDE=i686-win7-windows-msvc cargo build --target i686-pc-windows-msvc`

### Enhancements

- **Enhanced Virtual List Example**: Added comprehensive `virtual_list_demo` example showcasing advanced DataView usage
  - Adaptive pooling system for efficient large dataset handling
  - Configuration-driven virtual list management
  - Demonstrates best practices for virtual list implementations with thousands of items
  - Advanced error handling and item context management

- **Improved C++ String Handling**: Fixed GetLabel/GetString API consistency across all widgets
  - Enhanced RichTextCtrl: GetValue, GetRange, GetSelectedText methods
  - Enhanced StyledTextCtrl: GetText, GetSelectedText, GetLineText methods
  - Enhanced CommandEvent: GetString method
  - Unified copy_wxstring_to_buffer pattern for consistent string handling across all widgets

- **wxWidgets Build Workflow**: Comprehensive build system for Windows 7 pre-built libraries
  - Automated GitHub Actions workflow for building Windows 7 compatible wxWidgets libraries
  - Support for both debug and release configurations for i686 and x86_64 architectures
  - Proper library organization with vc_lib (32-bit) and vc_x64_lib (64-bit) directory structures
  - Enhanced version information and Windows 7 compatibility metadata in distributed packages

### Technical Enhancements

- **Widget Casting Infrastructure**: Added comprehensive macro system for universal widget casting
  - `impl_widget_cast!` macro for automatic casting implementation across standard widgets
  - Manual casting implementations for complex widget patterns (tuple structs, composition patterns)
  - Enhanced window base functionality with GetClassName support for reliable type verification

- **Build System Improvements**: Enhanced cross-platform build compatibility
  - TARGET environment variable detection for official Windows 7 targets
  - Fallback logic maintaining backward compatibility with existing target detection
  - Improved library directory detection with architecture-specific handling
  - Enhanced setup_linking function with consistent artifact name resolution

- **FFI Layer Extensions**: Expanded C++ binding layer for new functionality
  - Enhanced window management API with GetClassName for widget type identification
  - Improved string handling functions across all widget types
  - Better memory management for string operations and widget casting

### Platform Support

- ✅ **Windows 7 Compatibility**: Full support for Windows 7 (32-bit and 64-bit) with dedicated pre-built libraries
- ✅ **Enhanced Windows MSVC**: Improved Windows MSVC build support with proper library organization
- ✅ **Cross-Platform Widget Casting**: Universal widget casting works consistently across Linux, macOS, and Windows
- ✅ **Build System Robustness**: Enhanced build reliability across all supported platforms

### Examples

- **virtual_list_demo**: New comprehensive example demonstrating advanced virtual list functionality
  - Showcases adaptive pooling for handling large datasets efficiently
  - Demonstrates configuration-driven virtual list management
  - Includes error handling and best practices for virtual list implementations

### API Changes

- Added `as_widget::<T>()` method to all widgets via `WxWidget` trait for runtime type casting
- Enhanced window module with GetClassName functionality for type identification
- All new APIs follow wxDragon's established patterns for memory safety and type consistency
- No breaking changes - all additions are backward compatible

### Migration Notes

- **Windows 7 Users**: Can now use dedicated Windows 7 targets for better compatibility
- **Widget Casting**: Existing code continues to work unchanged; new casting functionality is purely additive
- **Build System**: Enhanced target detection is transparent to existing users

## 0.8.6

### New Features

- **RichTextCtrl Widget**: Added comprehensive RichTextCtrl widget for advanced rich text editing
  - Full-featured rich text control with formatting capabilities (bold, italic, underline)
  - Color support for both text and background colors with selection-based and range-based methods
  - Complete file operations with native file dialogs (RTF and TXT format support)
  - Comprehensive API with 600+ lines of Rust bindings covering text manipulation, styling, and formatting
  - Support for undo/redo operations, clipboard integration (cut, copy, paste)
  - Advanced text selection and manipulation features
  - Seamless integration with gallery example showcasing all functionality
  - XRC support for loading RichTextCtrl from XML resource files

- **Generic Scrolling Trait (WxScrollable)**: Implemented comprehensive scrolling functionality for multiple widgets
  - Generic `WxScrollable` trait following the same inheritance pattern as `WxWidget` trait
  - Universal scrolling methods: `show_position()`, `scroll_into_view()`, `is_position_visible()`, `get_last_position()`
  - Cross-platform compatibility with intelligent widget detection (TextCtrl, RichTextCtrl, StyledTextCtrl)
  - Applied to key scrollable widgets: RichTextCtrl, TextCtrl, ListCtrl, TreeCtrl, ScrolledWindow, StyledTextCtrl
  - Enables auto-scroll functionality perfect for log display and content navigation
  - Type-safe position-based scrolling with fallback mechanisms for different widget types

### Enhancements

- **Enhanced Gallery Example**: Significantly expanded gallery with comprehensive RichText demonstration
  - Rich text editing with formatting buttons (bold, italic, underline, font size control)
  - Color manipulation tools (text color, background color, reset functionality)
  - Professional file operations using native file dialogs with proper error handling
  - Scrolling demonstrations with auto-scroll for log-like behavior
  - Real-time status updates showing cursor position and selection information
  - Advanced text manipulation showcasing the full power of RichTextCtrl

- **File Dialog Integration**: Enhanced file operations throughout examples
  - Proper save/load functionality with native file dialogs supporting multiple formats
  - Smart file type detection based on file extensions
  - Error handling with user-friendly status messages
  - Support for both RTF (rich text format) and TXT (plain text) files

- **Event System Enhancement**: Extended event system for rich text functionality
  - Added comprehensive RichText event constants (261-264) for stylesheet and content events
  - Enhanced event mapping in C++ layer with proper feature guards
  - Improved conditional compilation system for optional richtext feature

### Technical Enhancements

- **C++ API Extensions**: Added extensive C++ binding layer for rich text and scrolling
  - 75+ exported RichText functions covering all major functionality
  - Cross-platform scrolling implementations with intelligent widget detection
  - Enhanced window management with scrolling function additions
  - Proper memory management and error handling in C++ layer

- **Feature System**: Improved optional feature compilation
  - RichText functionality properly gated behind `richtext` feature flag
  - Conditional compilation throughout codebase for better modularity
  - Enhanced CMakeLists.txt with richtext conditional compilation support

- **API Exports**: Enhanced public API structure
  - Added `WxScrollable` trait to prelude for easy access
  - Improved module organization with dedicated scrollable functionality
  - Enhanced widget trait implementations following established patterns

### Examples

- **Enhanced Gallery**: Major improvements to the gallery example
  - New comprehensive RichText tab with full functionality demonstration
  - Updated imports and dependencies for modern wxDragon patterns
  - Improved user interface and interaction patterns

### Platform Support

- Enhanced cross-platform compatibility for all supported platforms:
  - ✅ **Linux**: Full RichText and scrolling support with GTK backend
  - ✅ **macOS**: Complete rich text functionality with native file dialogs
  - ✅ **Windows MSVC/MinGW**: Full feature parity across all Windows builds
  - Consistent behavior and performance across all platforms

### API Changes

- Added new `scrollable` module with comprehensive scrolling trait
- Extended `widgets` module with RichTextCtrl implementation
- Enhanced `event` system with rich text event support
- All new APIs follow wxDragon's established patterns for memory safety and type consistency
- No breaking changes - all additions are backward compatible

## 0.8.5

### Bug Fixes

- **Linux PIE Compatibility**: Enhanced Position Independent Executable (PIE) compilation support for modern Linux distributions
  - Replaced unreliable PIE detection with standard `CMAKE_POSITION_INDEPENDENT_CODE ON` approach
  - Always enables position independent code on Linux for maximum compatibility
  - Resolves `relocation R_X86_64_32 against .rodata can not be used when making a PIE object` compilation errors
  - Uses standard CMake methodology for handling position-independent compilation
  - **Impact**: Fixes build failures on PIE-enabled Linux distributions (Ubuntu 17.04+, Debian 9+, Fedora 23+)

- **32-bit Windows MSVC Support**: Added comprehensive support for 32-bit Windows MSVC builds (`i686-pc-windows-msvc`)
  - **Platform Detection**: Enhanced build script to support both `"x86"` and `"i686"` architecture naming variants
    - Fixed `Unsupported target platform: windows-x86-msvc` error in CI environments
    - Added dual architecture support throughout all platform detection functions
    - Unified artifact matching logic for consistent 32-bit target handling
  - **C++ Calling Convention**: Fixed calling convention mismatch in `wxListCompareFunction` for 32-bit Windows
    - Replaced `WXDLLEXPORT` with `wxCALLBACK` macro for proper calling convention
    - Ensures `__stdcall` on 32-bit Windows, `__cdecl` on 64-bit Windows
    - Resolves C2664 compilation errors: `cannot convert argument 1 from 'int (__cdecl *)' to 'wxListCtrlCompare'`
  - **Library Directory Detection**: Enhanced prebuilt library detection for 32-bit Windows packages
    - Added fallback logic from `vc_x86_lib/` to `vc_lib/` directory structure
    - Accommodates actual 32-bit package structure using generic `vc_lib/` directories
    - Maintains proper debug library suffix handling (`d` suffix for debug builds)
  - **32-bit Literal Compatibility**: Fixed literal overflow in `treectrl.rs` for 32-bit targets
    - Replaced hardcoded 64-bit literal `0x8000_0000_0000_0000` with architecture-agnostic `(usize::MAX / 2)`
    - Prevents compilation errors when `usize` is 32-bit on Windows x86 targets
    - Maintains identical functionality across all architectures

### Platform Support

- ✅ **Enhanced Linux Compatibility**: Improved PIE support for all modern Linux distributions
- ✅ **New Windows 32-bit Support**: Full `i686-pc-windows-msvc` target support added
- ✅ **CI Integration**: GitHub Actions now supports 32-bit Windows MSVC builds
- ✅ **Cross-Architecture**: Unified support for both `"x86"` and `"i686"` architecture detection

### Technical Details

- Simplified Linux CMake configuration by removing complex PIE detection logic
- Enhanced Windows build system with robust architecture variant handling
- Improved cross-platform consistency in platform detection and library management
- Maintains backward compatibility while adding support for new target configurations

## 0.8.4

### Bug Fixes

- **XRC Style Registration**: Fixed critical bug where `wxBORDER_THEME` and other border styles were not recognized in XRC files
  - Fixed `WxdPlatformAwareStaticBitmapHandler` constructor to properly call `AddWindowStyles()`
  - Resolved "XRC error: unknown style flag 'wxBORDER_THEME'" errors when using border styles in StaticBitmap widgets
  - All standard window border styles now work correctly in XRC files: `wxBORDER_THEME`, `wxBORDER_SIMPLE`, `wxBORDER_SUNKEN`, `wxBORDER_RAISED`, `wxBORDER_STATIC`, `wxBORDER_NONE`
  - **Root Cause**: wxDragon's custom StaticBitmap XRC handler wasn't registering style constants at runtime
  - **Impact**: Affects all platforms when using StaticBitmap widgets with border styles in XRC files
  - **Breaking**: No breaking changes - this is a pure bug fix that enables previously broken functionality

### Platform Support

- ✅ **macOS**: Confirmed `wxBORDER_THEME` now works correctly in XRC files
- ✅ **Windows**: Border styles now properly recognized in XRC StaticBitmap widgets
- ✅ **Linux**: Full XRC border style support restored

### Technical Details

- Enhanced `WxdPlatformAwareStaticBitmapHandler` to follow standard wxWidgets XRC handler patterns
- Added proper style registration in handler constructor following wxWidgets best practices
- Maintains platform-aware StaticBitmap functionality while fixing XRC compatibility
- No performance impact - style registration occurs once during handler initialization

## 0.8.3

### New Features

- **WindowStyle Enum**: Added comprehensive WindowStyle enum according to wxWidgets 3.3.0 standards
  - 20 standard window style flags: Border, Child, ClipChildren, ClipSiblings, Disabled, Group, Maximize, MaximizeBox, Minimize, MinimizeBox, Overlapped, Popup, SysMenu, TabStop, ThickFrame, Visible, VScroll, and more
  - Type-safe bit flag operations using wxDragon's widget_style_enum macro
  - Convenient style aliases: CHILD_WINDOW, ICONIC, SIZE_BOX, TILED for backward compatibility
  - Default style set to Overlapped for standard window behavior

- **Window Style Management API**: Added comprehensive window style management methods to WxWidget trait
  - `set_style(style: WindowStyle)` - Set window style flags with type safety
  - `set_style_raw(style: i64)` - Set raw style flags for advanced usage scenarios
  - `get_style_raw() -> i64` - Get current window style flags as raw value
  - `has_style(style: WindowStyle) -> bool` - Check if specific style flags are set
  - `add_style(style: WindowStyle)` - Add styles while preserving existing ones
  - `remove_style(style: WindowStyle)` - Remove specific styles without affecting others
  - Support for combined styles using bitwise OR operator (`|`)

### Enhancements

- **C++ API Extensions**: Added window style management functions to the C API layer
  - `wxd_Window_SetWindowStyle(window, style)` - Set window style implementation
  - `wxd_Window_GetWindowStyle(window) -> i64` - Get window style implementation
  - Enhanced wxd_window_base.h with comprehensive style management support

- **Constants Generation**: Extended const_extractor tool with window style constants
  - Added 20+ window style constants to const_extractor for cross-platform compatibility
  - Generated WXD*WS*\* constants for all supported platforms (GTK, MSW, OSX)
  - Ensured consistent constant values across different operating systems
  - Enhanced CMakeLists.txt and Makefile for const_extractor improvements

- **API Exports**: Added WindowStyle enum to public API exports
  - WindowStyle exported in prelude for convenient access
  - Full integration with existing wxDragon patterns and conventions
  - Comprehensive documentation with usage examples and platform notes

### Code Quality

- **Documentation**: Added extensive documentation for WindowStyle and related methods
  - Detailed API documentation with practical usage examples
  - Platform-specific behavior notes and style combination warnings
  - Clear guidance on mutually exclusive styles (e.g., Child vs Popup)

- **Example Enhancement**: Updated examples to demonstrate WindowStyle functionality
  - Enhanced window_features_test example with style management demonstrations
  - Updated simple example with improved UI structure using Panel and proper styling

### Platform Support

- Enhanced cross-platform window style constant generation for all supported platforms:
  - ✅ **Linux (GTK)**: Full window style constant support with proper GTK mappings
  - ✅ **Windows (MSW)**: Complete Windows-specific style constant generation
  - ✅ **macOS (OSX)**: Native macOS window style constants with Cocoa compatibility
  - Unified constant generation system ensuring consistent behavior across platforms

### API Changes

- Added new WindowStyle enum with comprehensive flag variants
- Extended WxWidget trait with 6 new window style management methods
- All new APIs follow wxDragon's established patterns for memory safety and type safety
- No breaking changes - all additions are backward compatible

## 0.8.2

### Bug Fixes

- **Linux PIE Compatibility**: Fixed Position Independent Executable (PIE) linker errors on modern Linux distributions
  - Added automatic PIE detection for Linux builds in CMakeLists.txt
  - Checks for `--enable-default-pie` in GCC compiler flags to detect PIE-enabled systems
  - Enables `CMAKE_POSITION_INDEPENDENT_CODE` when PIE is detected
  - Maintains backward compatibility with non-PIE Linux systems
  - Resolves `R_X86_64_32 relocation` errors on Ubuntu 17.04+, Debian 9+, Fedora 23+
  - Fixes linker error: `relocation R_X86_64_32 against .rodata can not be used when making a PIE object; recompile with -fPIE`

- **macOS arm64 Linking**: Fixed critical undefined symbol error for external projects using wxdragon from crates.io
  - Resolved `___isPlatformVersionAtLeast` undefined symbol error on macOS arm64 with newer Xcode versions (16.4+)
  - Added clang runtime library linking in build.rs for macOS arm64 builds
  - Uses `xcrun --find clang` to dynamically locate the correct clang toolchain path
  - Links `libclang_rt.osx.a` which provides the missing platform version checking symbols
  - Fixed compatibility with macOS 15.5+ and newer Xcode toolchains
  - Removed `.cargo/config.toml` that was masking the issue in CI testing
  - Ensures CI accurately represents external project usage scenarios
  - **Breaking**: External projects upgrading to 0.8.2 will now build successfully without requiring special configuration

### Platform Support

- ✅ **Enhanced Linux Compatibility**: Full support for modern Linux distributions with PIE enabled by default
- ✅ **Enhanced macOS Compatibility**: Full support for macOS 15.5 with Xcode 16.4
- ✅ **External Project Support**: Verified compatibility when used as a dependency from crates.io
- ✅ **CI Accuracy**: GitHub Actions now properly tests the same conditions external projects face

## 0.8.1

### New Features

- **Comprehensive Cursor API**: Added complete cursor management system with full wxWidgets 3.3.0 feature parity
  - 28 stock cursor types: Arrow, Hand, Cross, Wait, IBeam, Magnifier, sizing cursors, and more
  - Multiple cursor creation methods: stock cursors, file loading, bitmap conversion, raw data
  - Global cursor management with set_cursor() and busy cursor with nesting support
  - RAII BusyCursor wrapper for automatic cleanup and exception safety
  - Platform-aware implementation supporting macOS, Windows, and Linux
  - Cursor properties API: hotspot access, validity checking, native handle access
  - Per-window cursor management: set/get cursor for individual windows
  - Complete memory safety with proper Drop implementation and error handling

- **Dark Mode Support**: Added comprehensive dark mode support with wxWidgets 3.3.0+ appearance API
  - System appearance detection: detect if system is using dark/light mode
  - Application appearance control: set app to Light, Dark, or System mode
  - Cross-platform support: full macOS support, Windows 10 v2004+ dark theme support, basic Linux support
  - SystemAppearance API with platform-specific appearance name access (e.g., NSAppearanceNameDarkAqua)
  - Thread-safe implementation with Send + Sync traits for async applications
  - Conditional compilation with wxCHECK_VERSION guards for compatibility

- **Enhanced Window Management**: Extended window functionality for modern UI development
  - Z-order management: raise() and lower() methods for window layering
  - Mouse capture: capture_mouse() and release_mouse() for advanced input handling
  - Text measurement: get_text_extent() for precise UI layout calculations
  - Integrated cursor management per window instance

### Enhancements

- **Cross-Platform Enum Compatibility**: Comprehensive enum type system improvements
  - Fixed enum discriminant type compatibility across Linux/macOS (isize) and Windows (i32)
  - Replaced platform-specific explicit discriminant values with automatic assignment
  - Enhanced From implementations with explicit pattern matching for FFI constant mapping
  - Improved type safety with proper #[repr(C)] usage for C ABI compatibility
  - Consistent FFI constant usage following established patterns

- **FFI Layer Enhancements**: Expanded C++ binding layer for new functionality
  - Added comprehensive cursor FFI with 16 exported functions
  - Added appearance API with platform-aware conditional compilation
  - Enhanced window management FFI with z-order and mouse capture functions
  - Improved enum constant generation and usage patterns

### Bug Fixes

- **Windows Build Compatibility**: Resolved platform-specific build issues
  - Fixed Windows cursor constructor compatibility (C2661 compilation errors)
  - Corrected platform-specific cursor creation for Windows vs GTK/other platforms
  - Windows: Use wxImage-based cursor creation with hotspot options
  - GTK: Use raw bits constructor with proper foreground/background color parameters
  - Fixed cross-platform enum type mismatches in FFI layer

- **Code Quality**: Addressed clippy warnings and improved code standards
  - Fixed needless_borrows_for_generic_args warnings in build script
  - Removed unnecessary reference operators in function calls
  - Improved build script efficiency and clarity

### Examples

- **dark_mode_demo**: New comprehensive example demonstrating dark mode functionality
  - System appearance detection and dark mode checking
  - Application appearance mode switching (Light, Dark, System)
  - Platform-specific appearance information display
  - Demonstrates wxWidgets appearance limitations and best practices

- **window_features_test**: Enhanced example showcasing cursor and window management
  - Comprehensive cursor API demonstration with all 28 stock cursor types
  - Window management features: z-order control, mouse capture, text measurement
  - RAII BusyCursor usage patterns and cursor property access
  - Interactive UI for testing all cursor and window features

### Platform Support

- Enhanced cross-platform compatibility for all supported platforms:
  - ✅ **Linux**: Fixed enum type compatibility, cursor constructor issues
  - ✅ **macOS**: Full dark mode support, comprehensive cursor API
  - ✅ **Windows MSVC**: Fixed cursor constructor C2661 errors, enum type issues
  - ✅ **Windows MinGW**: Cross-platform enum compatibility, cursor creation fixes

### API Changes

- Added new modules: `cursor`, `appearance` with comprehensive APIs
- Enhanced `window` module with cursor management, z-order, and mouse capture
- Extended `app` module with appearance control functionality
- All new APIs follow wxDragon's established patterns for memory safety and error handling

## 0.8.0

### New Features

- **Pre-built wxWidgets Library Integration**: Major build system enhancement with pre-built wxWidgets libraries
  - Reduced build times from 20-30 minutes to seconds (99%+ improvement)
  - macOS debug/release builds: ~5 seconds
  - Windows cross-compilation: ~17 seconds
  - Automatic download of pre-built libraries from GitHub releases
  - Support for both debug and release configurations
  - Maintains full functionality with pre-built libraries

### Enhancements

- **Cross-Platform Build System**: Comprehensive build system improvements for all platforms
  - Enhanced Windows MSVC build support with proper Visual Studio integration
  - Improved MSYS2/MinGW64 build compatibility with static linking
  - Fixed cross-compilation from macOS to Windows
  - Unified library naming conventions and paths across platforms
  - Complete static linking support for Windows builds with dependency-free executables
- **CI/CD Improvements**: Extensive GitHub Actions workflow enhancements
  - Automated pre-built wxWidgets library generation for all platforms
  - Support for both debug and release library builds
  - Improved artifact packaging and distribution
  - Enhanced build diagnostics and error reporting

### Bug Fixes

- **Windows Build Fixes**: Resolved multiple Windows-specific build issues
  - Fixed MSVC setup.h include path issues and Unicode definitions
  - Resolved library placement and organization for Windows builds
  - Fixed cmake path detection for cross-platform CI compatibility
  - Corrected MSVC runtime linking based on build profile
- **Static Linking**: Complete static linking implementation for Windows
  - Resolved C++ standard library linking conflicts in MSYS2/MinGW64
  - Fixed missing std::basic_streambuf symbols
  - Added comprehensive static linking flags for all C++ runtime libraries

## 0.7.1

### New Features

- **GenericStaticBitmap Widget**: Added GenericStaticBitmap widget for enhanced cross-platform compatibility
  - Platform-aware StaticBitmap handling in XRC files
  - Automatic use of wxGenericStaticBitmap on Windows for better rendering consistency
  - Native wxStaticBitmap on other platforms for optimal performance
  - Seamless integration with existing StaticBitmap API

### Enhancements

- **Platform-Aware XRC Handling**: Enhanced XRC system with platform-specific widget selection
  - Intelligent StaticBitmap implementation selection based on target platform
  - Improved cross-platform rendering consistency
  - Better support for complex UI layouts across different operating systems

### Bug Fixes

- **Windows Build**: Fixed Windows build compatibility issues
- **XRC Integration**: Resolved StaticBitmap rendering issues in XRC-loaded interfaces

## 0.7.0

### New Features

- **Enhanced Build System**: Initial groundwork for pre-built library support
- **Cross-Platform Improvements**: Better support for Windows and cross-compilation scenarios

## 0.6.8

### New Features

- **Bitmap RGBA Data Extraction**: Added `get_rgba_data()` method to `Bitmap` for seamless integration with Rust image processing libraries
  - Extracts raw RGBA pixel data as `Vec<u8>` with 4 bytes per pixel (R, G, B, A)
  - Data is ordered row by row from top to bottom, left to right within each row
  - Handles both alpha and non-alpha bitmaps (non-alpha defaults to fully opaque)
  - Perfect for integration with the `image` crate: `image::RgbaImage::from_raw(width, height, rgba_data)`
  - Added comprehensive documentation with usage examples
  - Includes proper memory management with C++ allocated data cleanup

### Enhancements

- **FFI Layer**: Added `wxd_Bitmap_GetRGBAData()` and `wxd_Bitmap_FreeRGBAData()` C++ functions
  - Utilizes wxWidgets' `ConvertToImage()` and pixel data extraction APIs
  - Safe memory allocation and deallocation patterns
  - Proper alpha channel handling for all bitmap types

### Bug Fixes

- **MediaCtrl SeekMode**: Fixed clippy warning by using `#[derive(Default)]` instead of manual implementation

## 0.6.7

### Enhancements

- **WxWidget Trait**: Added `get_parent()` method to `WxWidget` trait for accessing parent windows
  - Returns `Option<Window>` - `Some(Window)` if widget has a parent, `None` for top-level windows
  - Enables child widgets to trigger refresh and layout updates on their parent containers
  - Improves widget update behavior by allowing proper parent notification
- **StaticBitmap Refresh Enhancement**: Enhanced StaticBitmap methods to refresh parent containers
  - Updated `set_scale_mode()`, `set_bitmap()`, and `set_bitmap_bundle()` to refresh parent instead of self
  - Ensures immediate visual updates when bitmap content or scaling changes
  - Eliminates the need to manually resize windows to see changes

## 0.6.6

### New Features

- **StaticBitmap Scale Mode Support**: Added comprehensive scale mode functionality for StaticBitmap widget
  - Added `ScaleMode` enum with variants: `None`, `Fill`, `AspectFit`, and `AspectFill`
  - Added `set_scale_mode()` and `get_scale_mode()` methods to StaticBitmap
  - Added `with_scale_mode()` builder method for convenient scale mode configuration
  - Enhanced StaticBitmap builder to support scale mode initialization
  - Scale modes control how bitmaps are displayed within the control boundaries:
    - `None`: Display bitmap at original size (no scaling)
    - `Fill`: Scale to fill entire control (may change aspect ratio)
    - `AspectFit`: Scale to fit within control while maintaining aspect ratio
    - `AspectFill`: Scale to fill control while maintaining aspect ratio (may crop)

### Enhancements

- **API Exports**: Added `ScaleMode` enum to public API exports in prelude and widgets module
- **FFI Layer**: Extended C++ bindings with `wxd_StaticBitmap_SetScaleMode` and `wxd_StaticBitmap_GetScaleMode` functions
- **Type Safety**: Implemented safe conversion between Rust enum and C++ scale mode constants

## 0.6.5

### Bug Fixes

- **XRC Loading from String**: Fixed critical UTF-8 encoding bug in `wxd_XmlResource_LoadFromString` function
  - Corrected memory stream size calculation to use actual UTF-8 byte length instead of Unicode character count
  - Fixed truncated XRC data when loading XML with non-ASCII characters (e.g., Chinese characters)
  - Resolved "Failed to parse XML document" errors when using wxFormBuilder-generated XRC files
  - **wxDragon is now fully compatible with wxFormBuilder-generated XRC files without requiring manual cleanup**

### Enhancements

- **DataViewCustomRenderer GetSizeCallback**: Enhanced the `GetSizeCallback` signature to receive both the variant value and default cell size as parameters, making it more practical for content-aware sizing
  - The callback now has the signature `Fn(&Variant, Size) -> Size` instead of `Fn() -> Size`
  - Allows renderers to adjust their size based on the actual data content

## 0.6.4

### New Features

- **DataView Custom Renderers**: Added comprehensive custom renderer support for DataView controls
  - Implemented `DataViewCustomRenderer` with full editor functionality
  - Added editor-related APIs for custom DataView rendering with edit capabilities
  - Enhanced DataView widget with custom renderer integration
  - Added `custom_dataview_renderer` example demonstrating custom rendering functionality

### Enhancements

- **Feature Gates**: Added granular feature flags for better build customization
  - Added `webview` feature flag for WebView widget support
  - Added `media-ctrl` feature flag for MediaCtrl widget support
  - Added `stc` feature flag for StyledTextCtrl widget support
  - Added `xrc` feature flag for XML Resource support
  - Added `aui` feature flag for Advanced User Interface components
  - Updated examples to use appropriate feature flags
- **Build System Improvements**: Enhanced cross-platform build compatibility
  - Fixed build failures across all platforms when enabling HTML with both XRC and WebView features
  - Improved Linux build stability with build script optimizations
  - Enhanced MSVC and MinGW64 build support
  - Better CMake configuration for conditional feature compilation
- **Widget API Enhancements**: Extended widget functionality and API surface
  - Enhanced menu system with additional functionality
  - Improved toolbar and scrolled window implementations
  - Added window-related utility functions

### Bug Fixes

- **Cross-Platform Build**: Fixed critical build issues affecting all platforms
  - Resolved HTML feature conflicts when both XRC and WebView features are enabled
  - Fixed Linux-specific build errors in the build script
  - Improved build stability for MSVC and MinGW64 toolchains
- **DataView Renderer**: Fixed implementation issues in custom DataView rendering
  - Optimized C++ implementation for better performance
  - Improved memory management in custom renderer implementations

### Examples

- **custom_dataview_renderer**: New comprehensive example showcasing custom DataView renderer functionality
  - Demonstrates custom cell rendering and editing capabilities
  - Shows integration with custom data models
  - Includes practical use cases for advanced DataView customization

### Platform Support

- Enhanced cross-platform compatibility for Linux, Windows (MSVC/MinGW64), and macOS
- Improved feature gate system for platform-specific functionality
- Better conditional compilation support across different build environments

## 0.6.2

### Bug Fixes

- **DataView Event System**: Fixed critical issue where `event.get_row()` always returned 0 for custom DataView virtual list models
  - Corrected `wxd_DataViewEvent_GetRow` implementation to use proper wxWidgets 3.2.8 API (`GetModel()` instead of non-existent `GetDataViewCtrl()`)
  - Added support for both `wxDataViewVirtualListModel` and `wxDataViewIndexListModel` row index conversion
  - Enhanced fallback mechanism for other model types with proper manual decoding
  - Fixed compilation errors by using correct wxWidgets API methods
  - Added comprehensive test case in gallery example with double-click row index verification

### Enhancements

- **Prelude Module**: Added `DataViewEventHandler` trait to prelude for easier access to DataView event handling methods
  - Enables direct usage of methods like `on_item_activated()` without explicit trait imports
  - Improves developer experience for DataView event handling

### Examples

- **Gallery Example**: Enhanced DataView Virtual tab with double-click testing functionality
  - Added `on_item_activated` event handler to demonstrate correct row index reporting
  - Includes console output showing employee details for clicked rows
  - Serves as verification for the DataView event fix

## 0.6.1

### New Features

- **Enhanced Idle Event System**: Significantly improved idle event support for better async runtime integration
  - Added `Event::request_more()` and `Event::more_requested()` methods for intelligent idle event control
  - Added `IdleEvent` struct with static methods `set_mode()` and `get_mode()` for global idle mode management
  - Added `IdleMode` enum with `ProcessAll` and `ProcessSpecified` variants for fine-grained control
  - Added `ExtraWindowStyle::ProcessIdle` flag for per-window idle event processing control
  - Enhanced window event handling with proper idle event data structures

### Examples

- **tokio_async_demo**: Added comprehensive example demonstrating async runtime integration
  - Shows recommended patterns for tokio channel communication with GUI
  - Demonstrates efficient idle event usage with `request_more()` for optimal CPU usage
  - Includes counter updates, status messages, and background task coordination
  - Uses `ProcessSpecified` idle mode with per-window control for maximum efficiency

### Enhancements

- **Window API**: Added extra window style management methods to `WxWidget` trait
  - `set_extra_style()`, `get_extra_style_raw()`, `has_extra_style()`
  - `add_extra_style()`, `remove_extra_style()` for fine-grained style control
- **FFI Layer**: Extended C++ binding with new idle event and window style APIs
  - Added idle event control functions in `wxd_event_api.h`
  - Enhanced window base functionality in `wxd_window_base.h`
  - Cross-platform constant generation for idle event modes

### Platform Support

- Enhanced cross-platform idle event constants for GTK, MSW, and OSX
- Improved async integration compatibility across all supported platforms

## 0.6.0

### New Features

- **StyledTextCtrl Widget**: Added comprehensive StyledTextCtrl widget for advanced text editing
  - Full-featured text editor component with syntax highlighting support
  - Extensive API with 1600+ lines of Rust bindings
  - Support for text styling, markers, indicators, and annotations
  - Advanced text manipulation and editor functionality
- **CollapsiblePane Widget**: Added CollapsiblePane widget for expandable/collapsible content areas
  - Configurable expand/collapse behavior
  - Integration with layout system for dynamic UI layouts

### Enhancements

- **Build System Improvements**:
  - Enhanced static linking support from macOS to Windows via GNU toolchain
  - Added Windows manifest embedding for gallery example
  - Improved cross-platform build compatibility

### Bug Fixes

- **Windows Build**: Fixed Windows build by adding missing imm32 library dependency

### Examples

- Added `simple_stc_test` example demonstrating StyledTextCtrl functionality
- Updated gallery example with CollapsiblePane demonstration
- Enhanced custom_widget example documentation with README and GIF demonstration

### Platform Support

- Improved Windows build stability and compatibility
- Enhanced cross-compilation support from macOS to Windows

## 0.5.0

### New Features

- **New Sizer Types**:
  - **WrapSizer**: Wrapping sizer with configurable wrapping behavior
    - `WrapSizerFlag` enum for controlling wrap behavior
  - **GridSizer**: Basic grid layout sizer with configurable rows, columns, and gaps
  - **GridBagSizer**: Advanced grid layout with position and span control
    - `GBPosition` and `GBSpan` types for precise grid positioning
    - Support for item positioning, spanning, and cell size management
    - Empty cell size configuration
- **Enhanced Frame Support**:
  - Added `set_icon` function for Frame widget to set window icons
- **Enhanced Device Context (DC) Module**:
  - Added `AutoBufferedPaintDC` for automatic double buffering
  - Significantly expanded DC functionality with additional drawing methods
  - Enhanced DC constants and type definitions

### Breaking Changes

- **Event System Refactoring**: Major refactor of the event system to allow multiple bindings to one event
  - Improved event handling architecture for better flexibility
  - More robust event binding mechanism
- **API Cleanup**: Cleaned up `lib.rs` and `prelude.rs` for better organization
  - Streamlined imports and exports
  - Improved public API structure

### Enhancements

- **MediaCtrl Feature Flag**: Enhanced conditional compilation for MediaCtrl event handling
  - Better feature flag support for optional components
- **Build System Improvements**:
  - Enhanced CMake configuration
  - Better header isolation between wxWidgets and wrapper headers
  - Improved cross-platform build support

### Examples

- Added `wrapsizer_test` example demonstrating WrapSizer functionality
- Added `gridsizer_test` example showing GridSizer usage
- Added `gridbagsizer_test` example with advanced GridBagSizer positioning
- Added `custom_widget` example showcasing:
  - `AutoBufferedPaintDC` usage
  - Custom widget implementation with `anim_fill_button.rs`
  - Pie chart widget implementation with `pie_chart.rs`

### Refactoring

- **Event System Architecture**: Complete refactoring to support multiple event bindings
- **DC Module Enhancement**: Expanded drawing capabilities and constants
- **Code Organization**: Better module structure and cleaner API surface

## 0.4.0

### New Features

- Added XRC (XML Resource) support for loading UI definitions from XML files
- Added Clipboard support with full text, file, and bitmap functionality
- Added Timer widget for scheduled events and callbacks
- Added BitmapBundle support for high-DPI displays and multiple image resolutions
- Added RearrangeList widget for reorderable list controls
- Added new dialog widgets:
  - DirDialog for directory selection
  - SingleChoiceDialog for single item selection
  - MultiChoiceDialog for multiple item selection

### Enhancements

- Enhanced Button widget with BitmapBundle support for better image handling
- Enhanced StaticBitmap widget with BitmapBundle support
- Enhanced Toolbar widget with BitmapBundle support for high-DPI icons
- Enhanced ArtProvider with additional functions and capabilities
- Improved cross-compilation support from macOS to Windows

### Refactoring

- Unified file naming conventions across the codebase
- Improved data object architecture for clipboard and drag-and-drop operations
- Enhanced build system for better cross-platform compatibility

### Examples

- Added clipboard_test example demonstrating clipboard functionality
- Added simple_xrc_test example showing XRC usage
- Updated gallery example with new widgets and features

## 0.3.0

### New Features

- Added DataViewCtrl support with various components:
  - DataViewTreeCtrl for hierarchical data display
  - DataViewVirtualListModel for efficient large dataset handling
  - Multiple renderer types (text, toggle, progress, bitmap, etc.)
- Added image support for Button widget
- Added ImageList support for Notebook and TreeCtrl
- Added get_bitmap functionality to StaticBitmap widget
- Added more functions to FileDialog

### Enhancements

- Comprehensive event system refactoring with three-tier approach:
  - Window events common to all widgets
  - Category-specific events for related controls
  - Widget-specific event handlers
- Added type-safe event data via strongly-typed wrappers
- Added event handlers for checkboxes, choice controls, color pickers and more
- Added more DataView-related functions

### Refactoring

- Refactored SizerFlag constants to use enums for better type safety
- Removed all raw pointer constants (\*.PTR) in favor of safer alternatives
- Removed libc dependency from wxdragon
- Updated C++ event infrastructure with proper ownership management

### Bug Fixes

- Fixed bitmap issue with DataViewVirtualListModel
- Fixed potential memory leak in variant handling

## 0.2.0

### New Features

- Added MediaPlayer widget for audio/video playback
- Added EditableListBox widget
- Added TimePicker widget
- Added NotificationMessage widget
- Added AnimationCtrl widget
- Added various dialog widgets:
  - MessageDialog
  - FileDialog
  - TextEntryDialog
  - ColourDialog
  - FontDialog
  - ProgressDialog
- Added picker controls:
  - FilePickerCtrl
  - DirPickerCtrl
  - FontPickerCtrl
- Added AUI (Advanced User Interface) components:
  - AuiMdiParentFrame
  - AuiMdiChildFrame
  - AuiNotebook
  - AuiToolbar
- Added Drag and Drop (DnD) support with full callback implementation
- Added Device Context (DC) related APIs
- Added `app::call_after` for scheduling work on the main thread

### Enhancements

- Added more size-related functions to Window
- Added more functions to ListCtrl
- Added more functions and styles to TextCtrl
- Added more colors and font functions
- Enhanced memory management for Bitmap
- Added enable/disable functions to widgets
- Added general set_font capability to all widgets
- Added sizer.detach and widget.destroy methods
- Added TreeItemData support
- Improved FileDataObject with proper get_filenames implementation
- Added general set_font capability to all widgets

### Refactoring

- Refactored TreeCtrl to use unified item_data mechanism
- Refined dialog code for better usability
- Refined ListCtrl implementation
- Applied widget macros to existing widgets for consistent implementation
- Refined constant handling by converting to Rust enums
- Restructured wxdragon.h to use separate modules

### Platform Support

- Added Windows theme support
- Improved cross-compilation from macOS to Windows

### Breaking Changes

- Removed RawWxPtr in favor of a more robust approach

## 0.1.0

- Initial release of wxdragon and wxdragon-sys
