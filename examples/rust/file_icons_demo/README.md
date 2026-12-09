# System file icons

Run from the wxDragon repository root:

```sh
cargo run -p file_icons_demo
cargo run -p file_icons_demo -- /path/to/directory
```

Enter a directory in the TextCtrl and press **Enter** or **Go**. Relative paths
use the displayed directory. Double-click a folder (or press Enter on its row)
to browse it; **Up** opens its parent. Files are displayed but not launched.
Directories appear first. An unreadable path reports an error and keeps the last
successful listing.

The example uses `MimeTypesManager` and `FileType::get_icon_bitmap` for file-type
icons, and `inode/directory` where available for folders. `ArtProvider` supplies
generic fallbacks. Icons, including failed lookups, are cached by extension for
each directory load, and the ListCtrl owns the resulting ImageList.

This is a small synchronous example: very large or slow directories can pause
the UI. A production browser should scan in a worker and keep wxWidgets icon
lookup on the GUI thread. Icons are file-type icons, not thumbnails or per-file
shell overlays. Icon availability depends on the desktop and enabled image
handlers; SVG-only themes may use the generic fallback. Icon size is calculated
from the current DPI whenever a directory is loaded.
