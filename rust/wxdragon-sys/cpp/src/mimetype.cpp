#include <wx/wx.h>
#include <wx/mimetype.h>
#include <wx/iconloc.h>
#include <wx/thread.h>
#include <limits>
#include <memory>
#include "../include/wxdragon.h"
#ifdef __WINDOWS__
#include <wx/msw/wrapwin.h>
#include <shellapi.h>
#endif

namespace {
// MIME lookup can access GTK's icon theme and the global manager is not thread-safe.
bool
Ready()
{
    return wxIsMainThread() && wxTheApp;
}

int
CopyString(const wxString& value, char* buffer, size_t length)
{
    const auto bytes = value.utf8_str();
    if (bytes.length() > static_cast<size_t>(std::numeric_limits<int>::max()))
        return -1;
    return static_cast<int>(wxd_cpp_utils::copy_wxstring_to_buffer(value, buffer, length));
}
bool
ValidBitmapSize(wxd_Size size)
{
    return (size.width == -1 && size.height == -1) || (size.width > 0 && size.height > 0);
}

wxd_Bitmap_t*
BitmapFromIcon(const wxIcon& icon, wxd_Size size)
{
    if (!icon.IsOk())
        return nullptr;
    wxBitmap bitmap(icon);
    if (size.width > 0 && (bitmap.GetWidth() != size.width || bitmap.GetHeight() != size.height)) {
        wxImage image = bitmap.ConvertToImage();
        if (!image.IsOk())
            return nullptr;
        bitmap = wxBitmap(image.Scale(size.width, size.height, wxIMAGE_QUALITY_HIGH));
    }
    if (!bitmap.IsOk())
        return nullptr;
    return reinterpret_cast<wxd_Bitmap_t*>(new wxBitmap(bitmap));
}
} // namespace

extern "C" {

wxd_FileType_t*
wxd_MimeTypesManager_GetFileTypeFromExtension(const char* extension)
{
    if (!Ready() || !extension || !*extension)
        return nullptr;
    wxString ext = wxString::FromUTF8(extension);
    if (ext.StartsWith("."))
        ext.Remove(0, 1);
    if (ext.empty())
        return nullptr;
    return reinterpret_cast<wxd_FileType_t*>(wxTheMimeTypesManager->GetFileTypeFromExtension(ext));
}

wxd_FileType_t*
wxd_MimeTypesManager_GetFileTypeFromMimeType(const char* mime_type)
{
    if (!Ready() || !mime_type || !*mime_type)
        return nullptr;
    const wxString mime = wxString::FromUTF8(mime_type);
    if (mime.empty())
        return nullptr;
    return reinterpret_cast<wxd_FileType_t*>(wxTheMimeTypesManager->GetFileTypeFromMimeType(mime));
}

wxd_ArrayString_t*
wxd_MimeTypesManager_EnumAllFileTypes(void)
{
    if (!Ready())
        return nullptr;
    auto types = std::make_unique<wxArrayString>();
    wxTheMimeTypesManager->EnumAllFileTypes(*types);
    return reinterpret_cast<wxd_ArrayString_t*>(types.release());
}

bool
wxd_MimeTypesManager_IsOfType(const char* mime_type, const char* wildcard)
{
    if (!mime_type || !*mime_type || !wildcard || !*wildcard)
        return false;
    const wxString mime = wxString::FromUTF8(mime_type);
    const wxString pattern = wxString::FromUTF8(wildcard);
    // wxWidgets asserts if the concrete MIME type contains a wildcard.
    if (mime.empty() || pattern.empty() || mime.Contains("*"))
        return false;
    return wxMimeTypesManager::IsOfType(mime, pattern);
}

void
wxd_FileType_Destroy(wxd_FileType_t* file_type)
{
    delete reinterpret_cast<wxFileType*>(file_type);
}

int
wxd_FileType_GetMimeType(const wxd_FileType_t* file_type, char* buffer, size_t buffer_len)
{
    wxString value;
    if (!Ready() || !file_type ||
        !reinterpret_cast<const wxFileType*>(file_type)->GetMimeType(&value))
        return -1;
    return CopyString(value, buffer, buffer_len);
}

int
wxd_FileType_GetDescription(const wxd_FileType_t* file_type, char* buffer, size_t buffer_len)
{
    wxString value;
    if (!Ready() || !file_type ||
        !reinterpret_cast<const wxFileType*>(file_type)->GetDescription(&value))
        return -1;
    return CopyString(value, buffer, buffer_len);
}

wxd_ArrayString_t*
wxd_FileType_GetMimeTypes(const wxd_FileType_t* file_type)
{
    if (!Ready() || !file_type)
        return nullptr;
    auto values = std::make_unique<wxArrayString>();
    if (!reinterpret_cast<const wxFileType*>(file_type)->GetMimeTypes(*values))
        return nullptr;
    return reinterpret_cast<wxd_ArrayString_t*>(values.release());
}

wxd_ArrayString_t*
wxd_FileType_GetExtensions(wxd_FileType_t* file_type)
{
    if (!Ready() || !file_type)
        return nullptr;
    auto values = std::make_unique<wxArrayString>();
    if (!reinterpret_cast<wxFileType*>(file_type)->GetExtensions(*values))
        return nullptr;
    return reinterpret_cast<wxd_ArrayString_t*>(values.release());
}

int
wxd_FileType_GetOpenCommand(const wxd_FileType_t* file_type, const char* filename,
                            const char* mime_type, char* buffer, size_t buffer_len)
{
    if (!Ready() || !file_type || !filename)
        return -1;
    wxString value;
    const wxFileType::MessageParameters params(wxString::FromUTF8(filename),
                                               WXD_STR_TO_WX_STRING_UTF8_NULL_OK(mime_type));
    if (!reinterpret_cast<const wxFileType*>(file_type)->GetOpenCommand(&value, params))
        return -1;
    return CopyString(value, buffer, buffer_len);
}

int
wxd_FileType_GetPrintCommand(const wxd_FileType_t* file_type, const char* filename,
                             const char* mime_type, char* buffer, size_t buffer_len)
{
    if (!Ready() || !file_type || !filename)
        return -1;
    wxString value;
    const wxFileType::MessageParameters params(wxString::FromUTF8(filename),
                                               WXD_STR_TO_WX_STRING_UTF8_NULL_OK(mime_type));
    if (!reinterpret_cast<const wxFileType*>(file_type)->GetPrintCommand(&value, params))
        return -1;
    return CopyString(value, buffer, buffer_len);
}

wxd_IconLocation_t*
wxd_FileType_GetIcon(const wxd_FileType_t* file_type)
{
    if (!Ready() || !file_type)
        return nullptr;
    auto location = std::make_unique<wxIconLocation>();
    if (!reinterpret_cast<const wxFileType*>(file_type)->GetIcon(location.get()) ||
        !location->IsOk())
        return nullptr;
    return reinterpret_cast<wxd_IconLocation_t*>(location.release());
}

wxd_Bitmap_t*
wxd_FileType_GetIconBitmap(wxd_FileType_t* file_type, wxd_Size size)
{
    if (!Ready() || !file_type || !ValidBitmapSize(size))
        return nullptr;
    wxLogNull quiet;
    auto* type = reinterpret_cast<wxFileType*>(file_type);
    wxIconLocation location;
    if (type->GetIcon(&location) && location.IsOk()) {
        if (auto* bitmap = BitmapFromIcon(wxIcon(location), size))
            return bitmap;
    }
#ifdef __WINDOWS__
    // Packaged applications can return @{...ms-resource://...} instead of an
    // icon filename. Ask the Shell for the type icon without opening a real file.
    wxArrayString extensions;
    if (type->GetExtensions(extensions)) {
        for (wxString extension : extensions) {
            if (extension.empty())
                continue;
            if (!extension.StartsWith("."))
                extension.Prepend(".");
            const wxString name = "wxdragon-icon" + extension;
            const bool useSmallIcon = size.width == -1 ||
                (size.width <= GetSystemMetrics(SM_CXSMICON) &&
                 size.height <= GetSystemMetrics(SM_CYSMICON));
            SHFILEINFOW info = {};
            if (!SHGetFileInfoW(name.wc_str(), FILE_ATTRIBUTE_NORMAL, &info, sizeof(info),
                                SHGFI_USEFILEATTRIBUTES | SHGFI_ICON |
                                (useSmallIcon ? SHGFI_SMALLICON : SHGFI_LARGEICON)) || !info.hIcon)
                continue;
            wxIcon icon;
            // wxIcon owns and destroys the HICON returned by SHGetFileInfoW.
            icon.CreateFromHICON(reinterpret_cast<WXHICON>(info.hIcon));
            if (auto* bitmap = BitmapFromIcon(icon, size))
                return bitmap;
        }
    }
#endif
    return nullptr;
}

void
wxd_IconLocation_Destroy(wxd_IconLocation_t* location)
{
    delete reinterpret_cast<wxIconLocation*>(location);
}

int
wxd_IconLocation_GetFileName(const wxd_IconLocation_t* location, char* buffer, size_t buffer_len)
{
    if (!location)
        return -1;
    return CopyString(reinterpret_cast<const wxIconLocation*>(location)->GetFileName(), buffer,
                      buffer_len);
}

int
wxd_IconLocation_GetIndex(const wxd_IconLocation_t* location)
{
#ifdef __WINDOWS__
    if (location)
        return reinterpret_cast<const wxIconLocation*>(location)->GetIndex();
#endif
    return 0;
}

wxd_Bitmap_t*
wxd_IconLocation_LoadBitmap(const wxd_IconLocation_t* location, wxd_Size size)
{
    if (!Ready() || !location || !ValidBitmapSize(size))
        return nullptr;
    // Missing files and unsupported formats are normal lookup failures. Do not show
    // modal error dialogs when an application is trying a sequence of fallbacks.
    wxLogNull quiet;
    return BitmapFromIcon(wxIcon(*reinterpret_cast<const wxIconLocation*>(location)), size);
}

} // extern "C"
