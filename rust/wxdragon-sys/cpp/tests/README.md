# Native accessibility regressions

These tests query the actual native accessibility name (MSAA on Windows, Cocoa on
macOS), check property/name setter ordering and custom accessible preservation,
and exercise keyboard-focus controls. On Windows they also check that each state
flag wxWidgets maps to an MSAA state reaches MSAA as itself when set on a window,
and that the states a custom accessible returns for two rows of a check list reach
MSAA as themselves. They run on the OS main thread.

From the repository root, after `cargo build -p wxdragon`:

```sh
cmake -S rust/wxdragon-sys/cpp -B target/debug/wxdragon_sys_cmake_build/build -DWXD_BUILD_TESTS=ON
cmake --build target/debug/wxdragon_sys_cmake_build/build --target window_accessibility_test --config Debug
ctest --test-dir target/debug/wxdragon_sys_cmake_build/build -C Debug -R '^window_accessibility$' --output-on-failure
```

The DataView regression for #160 also runs on the OS main thread. It checks the
default and opt-in container-column policies, shared-model refresh, label/state
updates, sorting, expansion, deletion and callback cleanup. On macOS it queries
the real `NSOutlineView` accessibility rows and their text/checkbox/disclosure
elements (not just model values). It also verifies the attribute callback for
#271, including colour and font conversion and the default styling fallback:

```sh
cmake --build target/debug/wxdragon_sys_cmake_build/build --target dataview_container_columns_test --config Debug
ctest --test-dir target/debug/wxdragon_sys_cmake_build/build -C Debug -R '^dataview_container_columns$' --output-on-failure
cargo test -p wxdragon --test dataview_container_columns
```

The Rust test verifies the safe API through rendering callbacks, cloned model
handles, enabling/disabling after association, and release of model userdata.
It checks that a visible custom-tree cell requests its attributes through Rust.

This reuses Cargo's CMake cache and downloaded wxWidgets source. Adjust the build
path if using a custom `CARGO_TARGET_DIR` or `WXDRAGON_SYS_BUILD_DIR`.

A desktop session is required. On headless Linux, run the CTest command under
`xvfb-run -a`. The Windows name assertions require `wxUSE_ACCESSIBILITY`.

The Rust-side lifecycle regression runs with:

```sh
cargo test -p wxdragon --test window_accessibility
```

See `examples/rust/accessibility_demo/README.md` for screen-reader checks that
cannot be established by these automated tests.

## Printing (#246)

The printing regression checks that the printout shim starts and ends the
document through `wxPrintout`, which is what calls `StartDoc` and `EndDoc` on the
printer DC, and that the begin-document callback's answer is passed on. It uses
a DC that records those calls, so no printer is involved. It needs the CMake
configure step and the notes above:

```sh
cmake --build target/debug/wxdragon_sys_cmake_build/build --target printout_document_test --config Debug
ctest --test-dir target/debug/wxdragon_sys_cmake_build/build -C Debug -R '^printout_document$' --output-on-failure
cargo test -p wxdragon --lib printing::
```

The Rust tests check that `Printout::on_begin_document`'s answer reaches the
shim, and that a panic in it answers `false`.

## Drag-and-drop result conversion

Text and file drop targets convert results by named cases in `OnEnter`,
`OnDragOver`, and `OnData`, preserving the public C ABI. Direct casts were
incorrect because the enums have different numeric values:

| Result | wxWidgets `wxDragResult` | C ABI `wxd_DragResult` |
| --- | ---: | ---: |
| Error | 0 | 5 |
| None | 1 | 0 |
| Copy | 2 | 1 |
| Move | 3 | 2 |
| Link | 4 | 3 |
| Cancel | 5 | 4 |

For example, returning C ABI Copy previously became native None and rejected
the drop. The native regression checks both conversion directions and payload
rejection for text and file targets without moving the pointer, accessing the
clipboard, or modifying files.

After configuring `WXD_BUILD_TESTS=ON` as described above:

```sh
cmake --build target/debug/wxdragon_sys_cmake_build/build --target drop_target_results_test --config Debug
ctest --test-dir target/debug/wxdragon_sys_cmake_build/build -C Debug -R '^drop_target_results$' --output-on-failure
cargo test -p wxdragon --lib dnd::
```

On Windows, run CMake from an x64 Visual Studio developer environment. With
Ninja, the build type comes from `CMAKE_BUILD_TYPE`; `--config Debug` does not
change it. On headless Linux, prefix CTest with
`xvfb-run -a env GDK_BACKEND=x11`.

Also test real text/file drops, source Copy/Move completion results, rejection,
and Escape cancellation on each supported desktop. wxGTK's default drag icons
require `wx-xpm` when testing real drags with a minimal feature set.

## MIME manager, file types and icons

The native regression supplies synthetic `wxFileTypeInfo` objects, in-memory fallback
associations and a temporary ICO file. It verifies UTF-8 lengths and short buffers,
command expansion without execution, extension/MIME queries, null and missing results,
thread restrictions, icon resource indices, sizing and independent file-type/location/bitmap
ownership. It does not
change system associations. On macOS, wxWidgets returns dynamic UTI-backed objects
for unknown types instead of using the fallback associations; the tests check this
behavior and use directly constructed file types for deterministic metadata checks.
The Rust smoke test also queries the current desktop and permits unavailable metadata.
On Windows, registered TXT/PNG/PDF types must yield a bitmap through the location loader
or Shell type-icon fallback. The C++ Windows
smoke checks also cover ZIP/EXE and 16x16, 24x20 and 32x32 dimensions.

After configuring `WXD_BUILD_TESTS=ON` as above:

```sh
cmake --build target/debug/wxdragon_sys_cmake_build/build --target mimetype_test --config Debug
ctest --test-dir target/debug/wxdragon_sys_cmake_build/build -C Debug -R '^mimetype$' --output-on-failure
cargo test -p wxdragon --lib mimetype::
cargo test -p wxdragon --test mimetype
```

Run the native and integration tests on a desktop (or under `xvfb-run -a` on
headless Linux). Windows/MSVC passed the C++ test and Rust MIME/virtual-list smoke
tests on 2026-12-09 with Windows build 26300, MSVC 14.52 and wxWidgets 3.3.4
(Ninja, RelWithDebInfo). This includes packaged Notepad/Photos resource locations;
macOS still requires its own native run. Icon loading uses wxIcon and the enabled
image handlers; Windows additionally uses SHGetFileInfoW with
SHGFI_USEFILEATTRIBUTES when an icon location cannot be loaded directly. It requests
a type icon using a dummy filename, without opening a real file. SVG-only themes
on other platforms can return no bitmap.
Requested sizes resample the loaded image rather than choosing another theme asset.
The public API is read-only; association mutation and per-file shell artwork are
not exposed by this binding.
