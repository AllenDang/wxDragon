#ifndef WXD_MIMETYPE_H
#define WXD_MIMETYPE_H

#include "wxd_types.h"

#ifdef __cplusplus
extern "C" {
#endif

// Read-only access to wxTheMimeTypesManager. Call on the initialized GUI thread.
// Lookup results are owned: release with wxd_FileType_Destroy.
WXD_EXPORTED wxd_FileType_t*
wxd_MimeTypesManager_GetFileTypeFromExtension(const char* extension);
WXD_EXPORTED wxd_FileType_t*
wxd_MimeTypesManager_GetFileTypeFromMimeType(const char* mime_type);
// Owned array: release with wxd_ArrayString_Free. Null means unavailable.
WXD_EXPORTED wxd_ArrayString_t*
wxd_MimeTypesManager_EnumAllFileTypes(void);
WXD_EXPORTED bool
wxd_MimeTypesManager_IsOfType(const char* mime_type, const char* wildcard);

WXD_EXPORTED void
wxd_FileType_Destroy(wxd_FileType_t* file_type);
// String queries return the UTF-8 byte length excluding NUL, or -1 on failure.
// A null/zero buffer queries length; other buffers are truncated and terminated.
WXD_EXPORTED int
wxd_FileType_GetMimeType(const wxd_FileType_t* file_type, char* buffer, size_t buffer_len);
WXD_EXPORTED int
wxd_FileType_GetDescription(const wxd_FileType_t* file_type, char* buffer, size_t buffer_len);
// Owned arrays, or null when the information is unavailable.
WXD_EXPORTED wxd_ArrayString_t*
wxd_FileType_GetMimeTypes(const wxd_FileType_t* file_type);
WXD_EXPORTED wxd_ArrayString_t*
wxd_FileType_GetExtensions(wxd_FileType_t* file_type);
// These expand commands but do not execute them. mime_type may be null.
WXD_EXPORTED int
wxd_FileType_GetOpenCommand(const wxd_FileType_t* file_type, const char* filename,
                            const char* mime_type, char* buffer, size_t buffer_len);
WXD_EXPORTED int
wxd_FileType_GetPrintCommand(const wxd_FileType_t* file_type, const char* filename,
                             const char* mime_type, char* buffer, size_t buffer_len);
// Owned location, independent of file_type, or null if no valid location exists.
WXD_EXPORTED wxd_IconLocation_t*
wxd_FileType_GetIcon(const wxd_FileType_t* file_type);
// Owned bitmap, including Windows Shell fallback for packaged-app associations.
// Same size/ownership contract as wxd_IconLocation_LoadBitmap below.
WXD_EXPORTED wxd_Bitmap_t*
wxd_FileType_GetIconBitmap(wxd_FileType_t* file_type, wxd_Size size);

WXD_EXPORTED void
wxd_IconLocation_Destroy(wxd_IconLocation_t* location);
WXD_EXPORTED int
wxd_IconLocation_GetFileName(const wxd_IconLocation_t* location, char* buffer, size_t buffer_len);
// Resource index on Windows; zero elsewhere.
WXD_EXPORTED int
wxd_IconLocation_GetIndex(const wxd_IconLocation_t* location);
// (-1, -1) keeps the loaded size; positive dimensions resample to physical pixels.
// Owned bitmap: release with wxd_Bitmap_Destroy. Null on failure.
WXD_EXPORTED wxd_Bitmap_t*
wxd_IconLocation_LoadBitmap(const wxd_IconLocation_t* location, wxd_Size size);

#ifdef __cplusplus
}
#endif
#endif // WXD_MIMETYPE_H
