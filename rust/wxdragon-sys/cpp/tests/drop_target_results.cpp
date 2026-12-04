// Exercise the production native targets, including their private classes,
// without adding test-only entry points to the public C ABI.
#include "../src/droptarget.cpp"
#include <iostream>
#include <stdexcept>
#include <string>

class DropResultTestApp : public wxApp {
public:
    bool OnInit() override { return true; }
};
wxIMPLEMENT_APP_NO_MAIN(DropResultTestApp);

// This standalone target has no Rust logger.
extern "C" void wxd_log_printf(int, const char*, ...) {}

static void Check(bool condition, const std::string& message)
{
    if (!condition)
        throw std::runtime_error(message);
}

struct ResultPair {
    wxDragResult native;
    wxd_DragResult abi;
    const char* name;
};

// Independent named expectations: do not derive these by casting or by calling
// the conversion helpers under test. The enums deliberately have different order.
static const ResultPair results[] = {
    {wxDragNone, WXD_DRAG_NONE, "None"},
    {wxDragCopy, WXD_DRAG_COPY, "Copy"},
    {wxDragMove, WXD_DRAG_MOVE, "Move"},
    {wxDragLink, WXD_DRAG_LINK, "Link"},
    {wxDragCancel, WXD_DRAG_CANCEL, "Cancel"},
    {wxDragError, WXD_DRAG_ERROR, "Error"},
};

struct Probe {
    wxd_DragResult incoming = WXD_DRAG_ERROR;
    wxd_DragResult outgoing = WXD_DRAG_ERROR;
    int calls = 0;
    int payloads = 0;
    bool coordinates = true;
    bool payloadCorrect = true;
    bool accept = true;
    bool fetch = true;
};

static wxd_DragResult Feedback(int x, int y, wxd_DragResult result, void* userdata)
{
    auto& p = *static_cast<Probe*>(userdata);
    p.incoming = result;
    p.coordinates &= x == 17 && y == 29;
    ++p.calls;
    return p.outgoing;
}

static bool Text(const char* text, int x, int y, void* userdata)
{
    auto& p = *static_cast<Probe*>(userdata);
    ++p.payloads;
    p.coordinates &= x == 17 && y == 29;
    p.payloadCorrect &= std::string(text) == "native text payload";
    return p.accept;
}

static bool Files(const wxd_ArrayString_t* files, int x, int y, void* userdata)
{
    auto& p = *static_cast<Probe*>(userdata);
    const auto& names = *reinterpret_cast<const wxArrayString*>(files);
    ++p.payloads;
    p.coordinates &= x == 17 && y == 29;
    p.payloadCorrect &= names.size() == 1 && names[0] == "native-file.txt";
    return p.accept;
}

// Only replace the platform data fetch. The actual wxText/FileDropTarget::OnData,
// payload dispatch, and production callback conversions remain under test.
// No filesystem operations, clipboard access, or mouse automation are needed.
class TextTarget : public WxdTextDropTargetFull {
public:
    explicit TextTarget(Probe& p)
        : WxdTextDropTargetFull(Feedback, Feedback, nullptr, nullptr, Feedback,
                               Text, &p, nullptr), probe(p) {}
    bool GetData() override
    {
        static_cast<wxTextDataObject*>(GetDataObject())->SetText("native text payload");
        return probe.fetch;
    }
private:
    Probe& probe;
};

class FileTarget : public WxdFileDropTargetFull {
public:
    explicit FileTarget(Probe& p)
        : WxdFileDropTargetFull(Feedback, Feedback, nullptr, nullptr, Feedback,
                               Files, &p, nullptr), probe(p)
    {
        static_cast<wxFileDataObject*>(GetDataObject())->AddFile("native-file.txt");
    }
    bool GetData() override { return probe.fetch; }
private:
    Probe& probe;
};

template<typename Target>
static void Run(const char* kind)
{
    Probe probe;
    Target target(probe);
    for (const auto& input : results) {
        for (const auto& output : results) {
            for (int event = 0; event < 3; ++event) {
                // wxWidgets only calls OnData for an accepted action.
                if (event == 2 && !wxIsDragResultOk(input.native))
                    continue;
                probe = Probe{};
                probe.outgoing = output.abi;
                const auto actual = event == 0 ? target.OnEnter(17, 29, input.native)
                                  : event == 1 ? target.OnDragOver(17, 29, input.native)
                                               : target.OnData(17, 29, input.native);
                const std::string label = std::string(kind) + " " +
                    (event == 0 ? "OnEnter" : event == 1 ? "OnDragOver" : "OnData") +
                    " input=" + input.name + " output=" + output.name;
                Check(probe.calls == 1, label + ": callback count");
                Check(probe.incoming == input.abi, label + ": wrong incoming result");
                Check(actual == output.native, label + ": wrong outgoing result");
                Check(probe.coordinates, label + ": wrong coordinates");
                Check(probe.payloads == (event == 2 ? 1 : 0) && probe.payloadCorrect,
                      label + ": wrong payload dispatch");
            }
        }
    }
    // Rejected or unavailable data must not be promoted to success by OnData.
    for (bool fetch : {false, true}) {
        probe = Probe{};
        probe.fetch = fetch;
        probe.accept = false;
        probe.outgoing = WXD_DRAG_COPY;
        Check(target.OnData(17, 29, wxDragCopy) == wxDragNone,
              std::string(kind) + ": rejected data reported success");
        Check(probe.calls == 0, std::string(kind) + ": OnData callback after rejection");
        Check(probe.payloads == (fetch ? 1 : 0), std::string(kind) + ": rejected payload count");
    }
    std::cout << "ok: " << kind << " incoming/outgoing results and rejected data\n";
}

int main(int argc, char** argv)
{
    if (!wxEntryStart(argc, argv))
        return 1;
    if (!wxTheApp->CallOnInit()) {
        wxEntryCleanup();
        return 1;
    }
    int result = 0;
    try {
        Run<TextTarget>("text");
        Run<FileTarget>("file");
    }
    catch (const std::exception& error) {
        std::cerr << "FAILED: " << error.what() << '\n';
        result = 1;
    }
    wxTheApp->OnExit();
    wxEntryCleanup();
    return result;
}
