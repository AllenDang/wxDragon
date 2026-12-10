// Deterministic file-type and icon tests. Synthetic wxFileTypeInfo objects and
// AddFallbacks do not write registry entries or desktop association files.
#include <wx/wx.h>
#include <wx/mimetype.h>
#include <wx/iconloc.h>
#include <wx/filename.h>
#include <functional>
#include <iostream>
#include <memory>
#include <stdexcept>
#include <string>
#include <thread>
#include <vector>
#include "wxdragon.h"

// Standalone native tests do not link the Rust logger.
extern "C" void
wxd_rust_log(int level, const char* message)
{
    if (level <= 2 && message)
        std::cerr << message << '\n';
}

class MimeTestApp : public wxApp {
public:
    bool
    OnInit() override
    {
        return true;
    }
};
wxIMPLEMENT_APP_NO_MAIN(MimeTestApp);

static void
Check(bool condition, const char* message)
{
    if (!condition)
        throw std::runtime_error(message);
}

static std::string
Read(const std::function<int(char*, size_t)>& getter)
{
    const int length = getter(nullptr, 0);
    Check(length >= 0, "string query failed");
    std::vector<char> buffer(length + 1, '\0');
    Check(getter(buffer.data(), buffer.size()) == length, "string length changed");
    Check(buffer.back() == '\0', "string is not terminated");
    return { buffer.data(), static_cast<size_t>(length) };
}

static std::vector<std::string>
TakeArray(wxd_ArrayString_t* value)
{
    Check(value != nullptr, "missing array");
    std::unique_ptr<wxd_ArrayString_t, decltype(&wxd_ArrayString_Free)> array(value,
                                                                              wxd_ArrayString_Free);
    std::vector<std::string> result;
    for (int i = 0; i < wxd_ArrayString_GetCount(value); ++i)
        result.push_back(
            Read([&](char* b, size_t n) { return wxd_ArrayString_GetString(value, i, b, n); }));
    return result;
}

static void
TestQueries()
{
    const char* mime = "application/x-wxdragon-mime-regression";
    const char* extension = "wxdragon-mime-regression";
    const char* description = "Document \xE2\x98\x83 \xD1\x82\xD0\xB5\xD1\x81\xD1\x82";
    wxFileTypeInfo info(wxString::FromUTF8(mime), "viewer %s", "printer %s",
                        wxString::FromUTF8(description), extension);
    const wxFileTypeInfo fallbacks[] = { info, wxFileTypeInfo() };
    wxTheMimeTypesManager->AddFallbacks(fallbacks);

    const auto checkType = [&](wxd_FileType_t* value) {
        std::unique_ptr<wxd_FileType_t, decltype(&wxd_FileType_Destroy)> type(value,
                                                                              wxd_FileType_Destroy);
        Check(Read([&](char* b, size_t n) { return wxd_FileType_GetMimeType(value, b, n); }) ==
                  mime,
              "wrong MIME type");
        Check(Read([&](char* b, size_t n) { return wxd_FileType_GetDescription(value, b, n); }) ==
                  description,
              "UTF-8 description changed");
        char tiny[2] = { '?', '?' };
        Check(wxd_FileType_GetDescription(value, tiny, sizeof(tiny)) ==
                  static_cast<int>(std::string(description).size()),
              "wrong UTF-8 byte count");
        Check(tiny[0] == 'D' && tiny[1] == '\0', "short buffer is not terminated");
        char untouched = '?';
        wxd_FileType_GetDescription(value, &untouched, 0);
        Check(untouched == '?', "zero-length buffer written");
        Check(TakeArray(wxd_FileType_GetMimeTypes(value)) == std::vector<std::string>{ mime },
              "wrong MIME types");
        Check(TakeArray(wxd_FileType_GetExtensions(value)) == std::vector<std::string>{ extension },
              "wrong extensions");
        Check(wxd_FileType_GetIcon(value) == nullptr, "empty icon location should be unavailable");
        const auto open = Read([&](char* b, size_t n) {
            return wxd_FileType_GetOpenCommand(value, "a b.txt", nullptr, b, n);
        });
        const auto print = Read([&](char* b, size_t n) {
            return wxd_FileType_GetPrintCommand(value, "a b.txt", mime, b, n);
        });
        Check(open.find("viewer") == 0 && open.find("a b.txt") != std::string::npos,
              "open command not expanded");
        Check(print.find("printer") == 0 && print.find("a b.txt") != std::string::npos,
              "print command not expanded");
        Check(wxd_FileType_GetOpenCommand(value, nullptr, nullptr, nullptr, 0) == -1,
              "null filename accepted");
    };
    // macOS returns dynamic UTIs for unknown extensions, so its native lookup
    // never reaches AddFallbacks. Exercise synthetic metadata on every platform.
    checkType(reinterpret_cast<wxd_FileType_t*>(new wxFileType(info)));
    for (const char* ext : { extension, ".wxdragon-mime-regression" }) {
        auto* value = wxd_MimeTypesManager_GetFileTypeFromExtension(ext);
        Check(value != nullptr, "extension lookup failed");
#ifdef __WXOSX__
        wxd_FileType_Destroy(value);
#else
        checkType(value);
#endif
    }
    auto* byMime = wxd_MimeTypesManager_GetFileTypeFromMimeType(mime);
    Check(byMime != nullptr, "MIME lookup failed");
    wxd_FileType_Destroy(byMime);
    TakeArray(wxd_MimeTypesManager_EnumAllFileTypes());
    Check(wxd_MimeTypesManager_GetFileTypeFromExtension("") == nullptr, "empty extension accepted");
    Check(wxd_MimeTypesManager_GetFileTypeFromExtension(".") == nullptr, "dot extension accepted");
    Check(wxd_MimeTypesManager_GetFileTypeFromMimeType("") == nullptr, "empty MIME type accepted");
    auto* unknown = wxd_MimeTypesManager_GetFileTypeFromMimeType(
        "application/x-wxdragon-not-registered-917813");
    std::unique_ptr<wxd_FileType_t, decltype(&wxd_FileType_Destroy)> unknownType(
        unknown, wxd_FileType_Destroy);
#ifdef __WXOSX__
    Check(unknown != nullptr, "missing dynamic file type");
    Check(wxd_FileType_GetMimeType(unknown, nullptr, 0) == -1,
          "dynamic type unexpectedly has MIME metadata");
    Check(!wxd_FileType_GetMimeTypes(unknown), "dynamic type unexpectedly has MIME types");
#else
    Check(unknown == nullptr, "unknown type found");
#endif

    bool workerRejected = false;
    std::thread worker([&] {
        workerRejected = !wxd_MimeTypesManager_GetFileTypeFromExtension(extension) &&
                         !wxd_MimeTypesManager_EnumAllFileTypes();
    });
    worker.join();
    Check(workerRejected, "worker accessed global MIME manager");
}

static void
TestIcons()
{
    struct TempIcon {
        wxString path = wxFileName::CreateTempFileName("wxdragon-mime-");
        ~TempIcon()
        {
            wxRemoveFile(path);
        }
    } file;
    const wxString iconPath = file.path + ".ico";
    Check(wxRenameFile(file.path, iconPath), "could not rename temporary icon");
    file.path = iconPath;
    wxImage image(16, 16);
    image.SetRGB(wxRect(0, 0, 16, 16), 33, 100, 220);
    Check(image.SaveFile(file.path, wxBITMAP_TYPE_ICO), "could not save fixture icon");

    wxFileTypeInfo info("application/x-wxdragon-icon-fixture");
    info.SetIcon(file.path);
    auto* type = reinterpret_cast<wxd_FileType_t*>(new wxFileType(info));
    auto* location = wxd_FileType_GetIcon(type);
    Check(location != nullptr, "missing icon location");
    auto* direct = wxd_FileType_GetIconBitmap(type, { 24, 20 });
    Check(direct && wxd_Bitmap_IsOk(direct), "file type bitmap failed");
    Check(wxd_Bitmap_GetWidth(direct) == 24 && wxd_Bitmap_GetHeight(direct) == 20,
          "file type bitmap dimensions changed");
    Check(!wxd_FileType_GetIconBitmap(type, { 0, 16 }), "invalid file type bitmap size accepted");
    wxd_FileType_Destroy(type);
    std::unique_ptr<wxd_IconLocation_t, decltype(&wxd_IconLocation_Destroy)> owned(
        location, wxd_IconLocation_Destroy);
    Check(Read([&](char* b, size_t n) { return wxd_IconLocation_GetFileName(location, b, n); }) ==
              file.path.ToStdString(wxConvUTF8),
          "icon path changed after dropping file type");
    Check(wxd_Bitmap_IsOk(direct), "file type bitmap did not outlive its file type");
    wxd_Bitmap_Destroy(direct);
    Check(wxd_IconLocation_GetIndex(location) == 0, "incorrect icon index");
    Check(wxd_IconLocation_LoadBitmap(location, { 0, 16 }) == nullptr, "invalid size accepted");
    Check(wxd_IconLocation_LoadBitmap(location, { -1, 16 }) == nullptr,
          "partial default size accepted");
    for (wxd_Size size : { wxd_Size{ -1, -1 }, wxd_Size{ 16, 16 }, wxd_Size{ 24, 20 } }) {
        auto* bitmap = wxd_IconLocation_LoadBitmap(location, size);
        Check(bitmap && wxd_Bitmap_IsOk(bitmap), "failed to load fixture icon");
        if (size.width > 0) {
            Check(wxd_Bitmap_GetWidth(bitmap) == size.width, "incorrect bitmap width");
            Check(wxd_Bitmap_GetHeight(bitmap) == size.height, "incorrect bitmap height");
        }
        wxd_Bitmap_Destroy(bitmap);
    }
    auto* retained = wxd_IconLocation_LoadBitmap(location, { 16, 16 });
    Check(retained != nullptr, "failed to retain bitmap");
    owned.reset();
    Check(wxd_Bitmap_IsOk(retained), "bitmap did not outlive its location");
    wxd_Bitmap_Destroy(retained);

    info.SetIcon(file.path + ".missing");
    type = reinterpret_cast<wxd_FileType_t*>(new wxFileType(info));
    location = wxd_FileType_GetIcon(type);
    wxd_FileType_Destroy(type);
    owned.reset(location);
    Check(location && !wxd_IconLocation_LoadBitmap(location, { 16, 16 }),
          "missing file did not fail cleanly");
    info.SetIcon(file.path, -7);
    type = reinterpret_cast<wxd_FileType_t*>(new wxFileType(info));
    owned.reset(wxd_FileType_GetIcon(type));
    wxd_FileType_Destroy(type);
#ifdef __WINDOWS__
    Check(wxd_IconLocation_GetIndex(owned.get()) == -7, "resource index lost");
#else
    Check(wxd_IconLocation_GetIndex(owned.get()) == 0, "non-Windows index must be zero");
#endif
}

static void
TestShellTypeIcons()
{
#ifdef __WINDOWS__
    // Exercise installed packaged-app associations as well as DLL/EXE resources.
    for (const char* extension : { "txt", "png", "pdf", "zip", "exe" }) {
        auto* value = wxd_MimeTypesManager_GetFileTypeFromExtension(extension);
        if (!value)
            continue;
        std::unique_ptr<wxd_FileType_t, decltype(&wxd_FileType_Destroy)> type(value,
                                                                              wxd_FileType_Destroy);
        for (wxd_Size size : { wxd_Size{ 16, 16 }, wxd_Size{ 24, 20 }, wxd_Size{ 32, 32 } }) {
            auto* bitmap = wxd_FileType_GetIconBitmap(value, size);
            Check(bitmap && wxd_Bitmap_IsOk(bitmap), "Windows file type icon unavailable");
            Check(wxd_Bitmap_GetWidth(bitmap) == size.width &&
                      wxd_Bitmap_GetHeight(bitmap) == size.height, "wrong Windows icon dimensions");
            wxd_Bitmap_Destroy(bitmap);
        }
    }
#endif
}

int
main(int argc, char** argv)
{
    if (!wxEntryStart(argc, argv))
        return 1;
    if (!wxTheApp->CallOnInit()) {
        wxEntryCleanup();
        return 1;
    }
    wxInitAllImageHandlers();
    int result = 0;
    try {
        wxd_FileType_Destroy(nullptr);
        wxd_IconLocation_Destroy(nullptr);
        Check(wxd_FileType_GetMimeType(nullptr, nullptr, 0) == -1, "null file type accepted");
        Check(!wxd_FileType_GetIcon(nullptr), "null file type has an icon");
        Check(!wxd_FileType_GetIconBitmap(nullptr, { 16, 16 }), "null file type loaded a bitmap");
        Check(!wxd_FileType_GetMimeTypes(nullptr), "null file type has MIME types");
        Check(!wxd_FileType_GetExtensions(nullptr), "null file type has extensions");
        Check(wxd_IconLocation_GetFileName(nullptr, nullptr, 0) == -1, "null icon has a path");
        Check(!wxd_IconLocation_LoadBitmap(nullptr, { 16, 16 }), "null icon loaded");
        TestQueries();
        TestIcons();
        TestShellTypeIcons();
        std::cout << "MIME bindings regressions passed\n";
    }
    catch (const std::exception& error) {
        std::cerr << error.what() << '\n';
        result = 1;
    }
    wxTheApp->OnExit();
    wxEntryCleanup();
    return result;
}
