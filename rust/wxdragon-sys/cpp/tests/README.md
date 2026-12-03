# Native regressions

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

The native drop targets must translate between two differently ordered enums:

| Result | wxWidgets `wxDragResult` | C ABI `wxd_DragResult` |
| --- | ---: | ---: |
| Error | 0 | 5 |
| None | 1 | 0 |
| Copy | 2 | 1 |
| Move | 3 | 2 |
| Link | 4 | 3 |
| Cancel | 5 | 4 |

Direct casts in the text/file targets' `OnEnter`, `OnDragOver`, and `OnData`
changed their meaning in both directions. For example, a native Copy proposal
reached the callback as Move, and returning Copy became native None: the cursor
could reach a file target, but it rejected the drop before receiving data.
Returning Move could report native Copy, giving the source the wrong completion
semantics. Keep the public C ABI values unchanged and convert by named cases.
The DropSource completion path already uses an explicit switch.

`drop_target_results` exercises the actual production target classes through
native virtual calls. It tests all 36 independent input/output pairs for both
OnEnter and OnDragOver, and all 18 accepted-input/output pairs for OnData, for
both text and files (180 cases). It also checks payload dispatch, coordinates,
failed data retrieval, and rejected payloads (four rejection cases). Separate
incoming and outgoing expectations prevent a pair of wrong casts from hiding
behind a successful roundtrip. Compile-time assertions cover all twelve helper
mappings, including Error and Cancel.

The fixture includes the production implementation to subclass its private
classes, replacing only the platform `GetData()` fetch with deterministic data.
It does not add public test hooks or test a duplicated implementation. wxWidgets'
base OnData and the actual payload/result callbacks still execute. The test uses
exceptions for checks because the wrapper CMake build defines NDEBUG. It needs
GUI initialization but does not move the pointer, access the clipboard, or
modify files; run it on the OS main thread, including Cocoa.

After configuring `WXD_BUILD_TESTS=ON` as above:

```sh
cmake --build target/debug/wxdragon_sys_cmake_build/build --target drop_target_results_test --config Debug
ctest --test-dir target/debug/wxdragon_sys_cmake_build/build -C Debug -R '^drop_target_results$' --output-on-failure
cargo test -p wxdragon --lib dnd::
```

On headless Linux, prefix CTest with `xvfb-run -a env GDK_BACKEND=x11`.
The Rust trampoline/re-entry tests complement this test, but cannot catch a
native enum mismatch by themselves: their inputs already use the C ABI enum.
This deterministic test does not validate OS drag negotiation; also check real
text/file drops, source completion results, rejection, and Escape cancellation
on each supported desktop. wxGTK's default drag icons need `wx-xpm` when testing
real drags with a minimal feature set; that feature is not needed by this fixture.

Validation on Linux/GTK 3 with wxWidgets 3.3.4: the native CTest and all 14 Rust
DnD tests passed. As a negative control, the same native fixture compiled against
the pre-fix implementation failed with `text OnEnter input=None output=None:
wrong incoming result`. Windows/MSVC and Cocoa execution remain unverified.
