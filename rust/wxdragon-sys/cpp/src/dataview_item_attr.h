#ifndef WXD_DATAVIEW_ITEM_ATTR_H
#define WXD_DATAVIEW_ITEM_ATTR_H

#include "../include/widgets/wxd_dataview.h"
#include <wx/dataview.h>

namespace wxd_cpp_utils {

inline void
apply_dataview_item_attr(const wxd_DataViewItemAttr_t& source, wxDataViewItemAttr& attr)
{
    if (source.has_text_colour) {
        attr.SetColour(wxColour(source.text_colour_red, source.text_colour_green,
                                source.text_colour_blue, source.text_colour_alpha));
    }
    if (source.has_bg_colour) {
        attr.SetBackgroundColour(wxColour(source.bg_colour_red, source.bg_colour_green,
                                          source.bg_colour_blue, source.bg_colour_alpha));
    }
    if (source.bold) {
        attr.SetBold(true);
    }
    if (source.italic) {
        attr.SetItalic(true);
    }
}

} // namespace wxd_cpp_utils

#endif // WXD_DATAVIEW_ITEM_ATTR_H
