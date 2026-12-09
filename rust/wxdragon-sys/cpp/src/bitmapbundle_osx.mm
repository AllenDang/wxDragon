#import <AppKit/AppKit.h>
#include "../include/wxdragon.h"
#include <wx/bmpbndl.h>
#include <wx/private/bmpbndl.h>

wxd_BitmapBundle_t*
wxd_BitmapBundle_FromSystemSymbol(const char* name)
{
    if (!name) return nullptr;
    if (@available(macOS 11.0, *)) {
        NSString* symbol = [NSString stringWithUTF8String:name];
        NSImage* image = symbol ? [NSImage imageWithSystemSymbolName:symbol accessibilityDescription:nil] : nil;
        if (!image) return nullptr;
        // As wxStockPreferencesPage does for its gear icons: the bundle keeps the NSImage, which draws sharp at any size.
        return reinterpret_cast<wxd_BitmapBundle_t*>(new wxBitmapBundle(wxOSXMakeBundleFromImage(image)));
    }
    return nullptr;
}
