// Native regression for #278. The test shim uses a small reference count limit.
#include <wx/wx.h>
#include <wx/dataview.h>
#include <csignal>
#include <cstdlib>
#include <cstring>
#include <iostream>
#include <memory>
#include <stdexcept>
#include "wxdragon.h"

wxIMPLEMENT_APP_NO_MAIN(wxApp);

// No Rust callbacks are linked into this native executable.
extern "C" void
wxd_rust_log(int, const char*)
{
}

extern "C" void
drop_rust_custom_renderer_callbacks(void*)
{ std::abort(); }

static void
Check(bool condition, const char* message)
{
    if (!condition)
        throw std::runtime_error(message);
}

static wxd_DataViewModel_t*
Handle(wxDataViewModel* model)
{ return reinterpret_cast<wxd_DataViewModel_t*>(model); }

static void
FillRefCount(wxd_DataViewModel_t* model)
{
    for (int i = wxd_DataViewModel_GetRefCount(model); i < WXD_TEST_DATAVIEW_REFCOUNT_MAX; ++i)
        wxd_DataViewModel_AddRef(model);
}

static void
TestAddRef(bool expectAbort)
{
    auto* model = Handle(new wxDataViewListStore);
    wxd_DataViewModel_AddRef(nullptr);
    Check(wxd_DataViewModel_GetRefCount(model) == 1, "new model must have one reference");
    FillRefCount(model);
    Check(wxd_DataViewModel_GetRefCount(model) == WXD_TEST_DATAVIEW_REFCOUNT_MAX,
          "the last available reference must be acquired");
    if (expectAbort) {
        // CTest runs this case in its own process. Only an abort during the next
        // AddRef passes, not a setup failure or a normal return from AddRef.
        Check(std::signal(SIGABRT, [](int) { std::_Exit(0); }) != SIG_ERR,
              "could not install abort handler");
        wxd_DataViewModel_AddRef(model);
        std::_Exit(1);
    }
    for (int i = WXD_TEST_DATAVIEW_REFCOUNT_MAX; i > 1; --i)
        wxd_DataViewModel_Release(model);
    Check(wxd_DataViewModel_GetRefCount(model) == 1, "acquires and releases must balance");
    wxd_DataViewModel_Release(model);
}

// A custom model can run Rust userdata destructors on its final release.
class RetainReplacementOnDestroy : public wxDataViewListStore {
public:
    explicit RetainReplacementOnDestroy(wxd_DataViewModel_t* replacement)
        : m_replacement(replacement)
    {
    }

    ~RetainReplacementOnDestroy() override
    { FillRefCount(m_replacement); }

private:
    wxd_DataViewModel_t* m_replacement;
};

static void
TestAssociate()
{
    auto* replacement = new wxDataViewListStore;
    std::unique_ptr<wxd_DataViewModel_t, decltype(&wxd_DataViewModel_Release)> model(
        Handle(replacement), wxd_DataViewModel_Release);
    auto frame = std::make_unique<wxFrame>(nullptr, wxID_ANY, "DataView refcount test");
    auto* ctrl = new wxDataViewCtrl(frame.get(), wxID_ANY);
    auto* window = reinterpret_cast<wxd_Window_t*>(ctrl);
    auto* old = new RetainReplacementOnDestroy(model.get());
    Check(wxd_DataViewCtrl_AssociateModel(window, Handle(old)), "initial association failed");
    wxd_DataViewModel_Release(Handle(old)); // Only the control owns the old model now.

    FillRefCount(model.get());
    Check(!wxd_DataViewCtrl_AssociateModel(window, model.get()),
          "association must reject a saturated model");
    Check(ctrl->GetModel() == old, "failed association must preserve the old model");
    Check(replacement->GetRefCount() == WXD_TEST_DATAVIEW_REFCOUNT_MAX,
          "failed association must not change the replacement count");

    wxd_DataViewModel_Release(model.get());
    wxd_DataViewModel_Release(model.get());
    Check(wxd_DataViewCtrl_AssociateModel(window, model.get()), "replacement association failed");
    Check(ctrl->GetModel() == replacement, "replacement model was not installed");
    Check(replacement->GetRefCount() == WXD_TEST_DATAVIEW_REFCOUNT_MAX,
          "old model destructor must not fill the count before wxWidgets retains the replacement");

    for (int i = WXD_TEST_DATAVIEW_REFCOUNT_MAX; i > 2; --i)
        wxd_DataViewModel_Release(model.get());
    frame.reset();
    Check(replacement->GetRefCount() == 1, "control must release its model");
}

int
main(int argc, char** argv)
{
    const bool associate = argc == 2 && std::strcmp(argv[1], "--associate") == 0;
    const bool expectAbort = argc == 2 && std::strcmp(argv[1], "--expect-abort") == 0;
    if (associate) {
        argc = 1;
        argv[1] = nullptr;
        if (!wxEntryStart(argc, argv))
            return 1;
        if (!wxTheApp->CallOnInit()) {
            wxEntryCleanup();
            return 1;
        }
    }

    int result = 0;
    try {
        if (associate)
            TestAssociate();
        else
            TestAddRef(expectAbort);
    }
    catch (const std::exception& error) {
        std::cerr << error.what() << '\n';
        result = 1;
    }

    if (associate) {
        wxTheApp->OnExit();
        wxEntryCleanup();
    }
    return result;
}
