#include <wx/wxprec.h>
#include <wx/wx.h>
#include "../include/wxdragon.h"
#include <wx/clrpicker.h> // wxColourPickerEvent

// The wxColourPickerCtrl functions are generated from cpp/spec/colourpicker.wxd.

extern "C" {

// Event Data Accessor
WXD_EXPORTED wxd_Colour_t
wxd_ColourPickerEvent_GetColour(wxd_Event_t* event_ptr)
{
    if (!event_ptr) {
        return { 0, 0, 0, 0 }; // Default/invalid
    }
    // Cast the opaque wxd_Event_t* (which is like void* here) to wxEvent* using reinterpret_cast,
    // then static_cast to wxColourPickerEvent*.
    wxEvent* base_event = reinterpret_cast<wxEvent*>(event_ptr);
    wxColourPickerEvent* colour_event = static_cast<wxColourPickerEvent*>(base_event);

    if (!colour_event) {
        // This could happen if base_event was not actually a wxColourPickerEvent.
        // Proper error handling or logging would be good here.
        return { 0, 0, 0, 0 };
    }
    wxColour colour = colour_event->GetColour();
    return { colour.Red(), colour.Green(), colour.Blue(), colour.Alpha() };
}

} // extern "C"
