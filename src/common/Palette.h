#pragma once

#include <deki/Engine.h>

// The demo's accent colours, shared so the scenes stay alike.
namespace Palette
{

inline const Deki::Color kSky(0x6B, 0xD3, 0xFF);
inline const Deki::Color kAmber(0xFF, 0xC8, 0x57);
inline const Deki::Color kGreen(0x7D, 0xE0, 0x8C);
inline const Deki::Color kRose(0xFF, 0x7A, 0x8A);
inline const Deki::Color kViolet(0xC4, 0x9B, 0xFF);

// A menu entry whose demo the board cannot run.
inline const Deki::Color kDisabledText(0x56, 0x60, 0x74, 0xFF);
inline const Deki::Color kDisabledIcon(0x56, 0x60, 0x74, 0x50);

}
