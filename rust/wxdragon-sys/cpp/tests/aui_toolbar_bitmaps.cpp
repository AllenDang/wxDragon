#include <wx/wx.h>
#include <wx/aui/auibar.h>
#include <iostream>
#include <stdexcept>
#include "wxdragon.h"

class AuiToolBarBitmapTestApp : public wxApp {};
wxIMPLEMENT_APP_NO_MAIN(AuiToolBarBitmapTestApp);

extern "C" void
wxd_rust_log(int, const char*)
{
}

static void
Check(bool condition, const char* message)
{
    if (!condition)
        throw std::runtime_error(message);
}

static void
TestBitmapSetters(wxFrame* frame)
{
    wxAuiToolBar toolbar(frame, wxID_ANY);
    auto* handle = reinterpret_cast<wxd_AuiToolBar_t*>(&toolbar);
    constexpr int id = wxID_HIGHEST + 1;
    wxd_AuiToolBar_AddTool(handle, id, "Test", "Test tool", WXD_ITEM_NORMAL);
    auto* tool = toolbar.FindTool(id);
    Check(tool && !tool->GetBitmapBundle().IsOk(), "expected a tool without a bitmap");

    {
        const wxBitmap normal(16, 16);
        const wxBitmap disabled(12, 12);
        wxd_AuiToolBar_SetToolBitmap(handle, id, reinterpret_cast<const wxd_Bitmap_t*>(&normal));
        wxd_AuiToolBar_SetToolDisabledBitmap(handle, id,
                                             reinterpret_cast<const wxd_Bitmap_t*>(&disabled));
    }
    Check(tool->GetBitmapBundle().GetDefaultSize() == wxSize(16, 16),
          "normal bitmap was not retained");
    Check(tool->GetDisabledBitmapBundle().GetDefaultSize() == wxSize(12, 12),
          "disabled bitmap was not retained");
    wxd_AuiToolBar_Realize(handle);

    const auto* empty = reinterpret_cast<const wxd_Bitmap_t*>(&wxNullBitmap);
    wxd_AuiToolBar_SetToolBitmap(handle, id + 1, empty);
    wxd_AuiToolBar_SetToolDisabledBitmap(handle, id + 1, empty);
    Check(toolbar.GetToolCount() == 1 && tool->GetBitmapBundle().IsOk() &&
              tool->GetDisabledBitmapBundle().IsOk(),
          "an unknown ID changed the toolbar");
    wxd_AuiToolBar_SetToolDisabledBitmap(handle, id, empty);
    Check(!tool->GetDisabledBitmapBundle().IsOk() && tool->GetBitmapBundle().IsOk(),
          "clearing the disabled bitmap changed the normal bitmap");
    wxd_AuiToolBar_SetToolBitmap(handle, id, empty);
    Check(!tool->GetBitmapBundle().IsOk(), "normal bitmap was not cleared");
    wxd_AuiToolBar_SetToolBitmap(nullptr, id, empty);
    wxd_AuiToolBar_SetToolDisabledBitmap(nullptr, id, empty);
}

int
main(int argc, char** argv)
{
    if (!wxEntryStart(argc, argv))
        return 1;
    int result = 1;
    if (wxTheApp->CallOnInit()) {
        try {
            wxFrame frame(nullptr, wxID_ANY, "AUI toolbar bitmap regression");
            TestBitmapSetters(&frame);
            result = 0;
        }
        catch (const std::exception& error) {
            std::cerr << error.what() << '\n';
        }
        wxTheApp->OnExit();
    }
    wxEntryCleanup();
    return result;
}
