#pragma once

#include <deki/ScreenAnchor.h>

// A screen anchor's placement as authored, so a layout can move it and still
// put it back.
struct SavedAnchor
{
    Deki::ScreenAnchor* anchor = nullptr;
    Deki::ScreenPoint point = Deki::ScreenPoint::TopLeft;
    float offsetX = 0.0f;
    float offsetY = 0.0f;

    static SavedAnchor Of(Deki::ScreenAnchor& anchor)
    {
        return { &anchor, anchor.anchor, anchor.offsetX, anchor.offsetY };
    }
};
