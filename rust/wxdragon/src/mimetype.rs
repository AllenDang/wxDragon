//! Read-only system file associations through wxTheMimeTypesManager.
//!
//! Use on the GUI thread after wxWidgets initialization, and drop file types before
//! application shutdown. Queries may be slow on first use: cache results outside
//! virtual-list drawing callbacks. Unavailable metadata returns `None`. On macOS,
//! unknown types can still yield a `FileType` backed by a dynamic uniform type
//! identifier (UTI), so a successful lookup does not prove a system association
//! exists. No method changes associations or executes a command.
//!
//! Icons describe a file type, not an individual file's thumbnails, overlays or
//! custom folder artwork. Desktop configuration and enabled wxWidgets image handlers
//! determine which icons can be loaded. Always provide a fallback.
//!
//! ```no_run
//! use wxdragon::prelude::*;
//!
//! # fn example() -> Option<Bitmap> {
//! // Call inside wxdragon::main, on the GUI thread.
//! let file_type = MimeTypesManager::get_file_type_from_extension("pdf")?;
//! file_type.get_icon_bitmap(Some(Size::new(16, 16)))
//! # }
//! ```

use std::ffi::{CStr, CString, c_char};
use std::marker::PhantomData;
use std::ptr::NonNull;
use std::rc::Rc;
use wxdragon_sys as ffi;

use crate::{bitmap::Bitmap, geometry::Size, utils::ArrayString};

/// Access to wxWidgets' global MIME manager; no separately owned manager is created.
///
/// Lookup and enumeration return `None` outside the initialized GUI thread.
pub struct MimeTypesManager;

impl MimeTypesManager {
    /// Looks up an extension, with or without a leading dot (for example `txt`).
    /// Empty input and embedded NULs return `None`. Unknown extensions can yield
    /// a file type without metadata on macOS, or `None` on other platforms.
    pub fn get_file_type_from_extension(extension: &str) -> Option<FileType> {
        let extension = CString::new(extension).ok()?;
        FileType::from_owned(unsafe { ffi::wxd_MimeTypesManager_GetFileTypeFromExtension(extension.as_ptr()) })
    }

    /// Looks up a MIME type such as `text/plain`.
    /// Unknown types can yield a file type without metadata on macOS.
    pub fn get_file_type_from_mime_type(mime_type: &str) -> Option<FileType> {
        let mime_type = CString::new(mime_type).ok()?;
        FileType::from_owned(unsafe { ffi::wxd_MimeTypesManager_GetFileTypeFromMimeType(mime_type.as_ptr()) })
    }

    /// Enumerates the known MIME types. An empty database returns `Some(vec![])`.
    pub fn enum_all_file_types() -> Option<Vec<String>> {
        take_strings(unsafe { ffi::wxd_MimeTypesManager_EnumAllFileTypes() })
    }

    /// Tests an exact MIME type or a category wildcard such as `image/*`, ignoring case.
    /// This pure comparison can be used without GUI initialization, on any thread.
    /// Empty inputs, embedded NULs or wildcards in `mime_type` return `false`.
    pub fn is_of_type(mime_type: &str, wildcard: &str) -> bool {
        let (Ok(mime_type), Ok(wildcard)) = (CString::new(mime_type), CString::new(wildcard)) else {
            return false;
        };
        unsafe { ffi::wxd_MimeTypesManager_IsOfType(mime_type.as_ptr(), wildcard.as_ptr()) }
    }
}

/// An owned wxFileType returned by the global MIME manager.
///
/// Freed on drop, and neither `Send` nor `Sync`. Keep it on the GUI thread and
/// destroy it before wxWidgets shuts down. Individual properties may be unavailable
/// even when the file type itself was found.
#[derive(Debug)]
pub struct FileType {
    ptr: NonNull<ffi::wxd_FileType_t>,
    _nosend_nosync: PhantomData<Rc<()>>,
}

impl FileType {
    fn from_owned(ptr: *mut ffi::wxd_FileType_t) -> Option<Self> {
        Some(Self {
            ptr: NonNull::new(ptr)?,
            _nosend_nosync: PhantomData,
        })
    }

    /// Returns the primary MIME type.
    pub fn get_mime_type(&self) -> Option<String> {
        read_string(|buffer, length| unsafe { ffi::wxd_FileType_GetMimeType(self.ptr.as_ptr(), buffer, length) })
    }

    /// Returns all MIME types associated with this file type.
    pub fn get_mime_types(&self) -> Option<Vec<String>> {
        take_strings(unsafe { ffi::wxd_FileType_GetMimeTypes(self.ptr.as_ptr()) })
    }

    /// Returns extensions without a leading dot. Windows may only return the
    /// extension used for the original lookup, rather than every associated extension.
    pub fn get_extensions(&self) -> Option<Vec<String>> {
        take_strings(unsafe { ffi::wxd_FileType_GetExtensions(self.ptr.as_ptr()) })
    }

    /// Returns the system's human-readable description, which may be empty.
    pub fn get_description(&self) -> Option<String> {
        read_string(|buffer, length| unsafe { ffi::wxd_FileType_GetDescription(self.ptr.as_ptr(), buffer, length) })
    }

    /// Returns an independent, owned icon location. This does not load the icon.
    pub fn get_icon(&self) -> Option<IconLocation> {
        let ptr = NonNull::new(unsafe { ffi::wxd_FileType_GetIcon(self.ptr.as_ptr()) })?;
        Some(IconLocation {
            ptr,
            _nosend_nosync: PhantomData,
        })
    }

    /// Loads this type's icon as an owned bitmap, optionally resampling to a size
    /// in physical pixels. On Windows, the Shell supplies a type icon when the
    /// location cannot be loaded directly, including packaged-app resources.
    /// No actual file is opened. See [`IconLocation::load_bitmap`] for sizing.
    pub fn get_icon_bitmap(&self, size: Option<Size>) -> Option<Bitmap> {
        if size.is_some_and(|s| s.width <= 0 || s.height <= 0) {
            return None;
        }
        let size = size.map_or(ffi::wxd_Size { width: -1, height: -1 }, Into::into);
        let ptr = unsafe { ffi::wxd_FileType_GetIconBitmap(self.ptr.as_ptr(), size) };
        if ptr.is_null() {
            None
        } else {
            Some(unsafe { Bitmap::from_raw(ptr) })
        }
    }

    /// Expands the associated open command for a UTF-8 filename and optional MIME
    /// type. Does not execute it. Embedded NULs return `None`.
    pub fn get_open_command(&self, filename: &str, mime_type: Option<&str>) -> Option<String> {
        let filename = CString::new(filename).ok()?;
        let mime_type = CString::new(mime_type.unwrap_or_default()).ok()?;
        read_string(|buffer, length| unsafe {
            ffi::wxd_FileType_GetOpenCommand(self.ptr.as_ptr(), filename.as_ptr(), mime_type.as_ptr(), buffer, length)
        })
    }

    /// Expands the associated print command without executing it.
    pub fn get_print_command(&self, filename: &str, mime_type: Option<&str>) -> Option<String> {
        let filename = CString::new(filename).ok()?;
        let mime_type = CString::new(mime_type.unwrap_or_default()).ok()?;
        read_string(|buffer, length| unsafe {
            ffi::wxd_FileType_GetPrintCommand(self.ptr.as_ptr(), filename.as_ptr(), mime_type.as_ptr(), buffer, length)
        })
    }
}

impl Drop for FileType {
    fn drop(&mut self) {
        unsafe { ffi::wxd_FileType_Destroy(self.ptr.as_ptr()) };
    }
}

/// An owned wxIconLocation. It remains valid after its originating FileType is dropped.
#[derive(Debug)]
pub struct IconLocation {
    ptr: NonNull<ffi::wxd_IconLocation_t>,
    _nosend_nosync: PhantomData<Rc<()>>,
}

impl IconLocation {
    /// Returns the icon's filename as UTF-8, or `None` if conversion fails.
    pub fn get_file_name(&self) -> Option<String> {
        read_string(|buffer, length| unsafe { ffi::wxd_IconLocation_GetFileName(self.ptr.as_ptr(), buffer, length) })
    }

    /// Returns the icon resource index on Windows, or zero on other platforms.
    pub fn get_index(&self) -> i32 {
        unsafe { ffi::wxd_IconLocation_GetIndex(self.ptr.as_ptr()) }
    }

    /// Loads an owned bitmap on the initialized GUI thread.
    ///
    /// `None` keeps the native loaded size; `Some(size)` resamples that image to
    /// positive physical-pixel dimensions, without an additional DPI conversion.
    /// It does not select a different theme asset for the requested size.
    /// Missing files, unsupported formats (including SVG-only themes when no
    /// suitable image handler is available), and invalid dimensions return `None`.
    pub fn load_bitmap(&self, size: Option<Size>) -> Option<Bitmap> {
        if size.is_some_and(|s| s.width <= 0 || s.height <= 0) {
            return None;
        }
        let size = size.map_or(ffi::wxd_Size { width: -1, height: -1 }, Into::into);
        let ptr = unsafe { ffi::wxd_IconLocation_LoadBitmap(self.ptr.as_ptr(), size) };
        if ptr.is_null() {
            None
        } else {
            Some(unsafe { Bitmap::from_raw(ptr) })
        }
    }
}

impl Drop for IconLocation {
    fn drop(&mut self) {
        unsafe { ffi::wxd_IconLocation_Destroy(self.ptr.as_ptr()) };
    }
}

fn take_strings(ptr: *mut ffi::wxd_ArrayString_t) -> Option<Vec<String>> {
    if ptr.is_null() {
        None
    } else {
        Some(ArrayString::from(ptr).get_strings())
    }
}

fn read_string(mut getter: impl FnMut(*mut c_char, usize) -> i32) -> Option<String> {
    let length = usize::try_from(getter(std::ptr::null_mut(), 0)).ok()?;
    let mut buffer = vec![0u8; length.checked_add(1)?];
    let actual = usize::try_from(getter(buffer.as_mut_ptr().cast(), buffer.len())).ok()?;
    // System associations could change between the size query and the read.
    // Do not return truncated text as if it were a complete filename or command.
    if actual >= buffer.len() {
        return None;
    }
    CStr::from_bytes_with_nul(&buffer[..=actual])
        .ok()?
        .to_str()
        .ok()
        .map(str::to_owned)
}

#[cfg(test)]
mod tests {
    use super::*;

    #[test]
    fn mime_patterns_and_invalid_inputs() {
        assert!(MimeTypesManager::is_of_type("text/plain", "text/*"));
        assert!(MimeTypesManager::is_of_type("TEXT/PLAIN", "text/plain"));
        assert!(!MimeTypesManager::is_of_type("image/png", "text/*"));
        assert!(!MimeTypesManager::is_of_type("text/*", "text/*"));
        assert!(!MimeTypesManager::is_of_type("text/plain", ""));
        assert!(!MimeTypesManager::is_of_type("", "text/*"));
        assert!(!MimeTypesManager::is_of_type("text/plain\0ignored", "text/*"));
        assert!(!MimeTypesManager::is_of_type("text/plain", "text/*\0ignored"));
        assert!(MimeTypesManager::get_file_type_from_extension("txt\0exe").is_none());
        assert!(MimeTypesManager::get_file_type_from_mime_type("text/plain\0").is_none());
    }

    #[test]
    fn changing_string_length_does_not_return_a_truncated_path() {
        assert_eq!(read_string(|_, _| -1), None);
        assert_eq!(read_string(|_, _| 0), Some(String::new()));
        assert_eq!(read_string(|buffer, _| if buffer.is_null() { 2 } else { 8 }), None);
    }
}
