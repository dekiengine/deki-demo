#pragma once

#include "layout/SavedAnchor.h"

namespace DekiInput
{
class InputCollider;
}

// The Back button of a demo scene, laid out for the glass. On a short screen
// it becomes a bar down the whole left edge, with the button twice the size in
// its middle, so it is easy to hit; Back's Bar child draws the bar. Elsewhere
// it keeps its place, and its touch area grows to a minimum size on the glass
// where it falls short.
class BackBar
{
public:
    // Remembers Back as authored.
    void Save(DekiInput::InputCollider& collider);

    // Lays Back out, and says how far what was to its right has to move right
    // to make room for it.
    float Layout(DekiInput::InputCollider& collider, bool shortScreen, float glassPerMeter, float visibleH,
                 float minTouchSize, float gap) const;

    // Back's own anchor, which only this moves; null when it has none.
    const Deki::ScreenAnchor* Anchor() const { return m_Anchor.anchor; }

private:
    struct Padding
    {
        float left = 0.0f;
        float right = 0.0f;
        float top = 0.0f;
        float bottom = 0.0f;
    };

    SavedAnchor m_Anchor;
    float m_Width = 0.0f;
    float m_Height = 0.0f;
    Padding m_Padding;
    float m_ScaleX = 1.0f;
    float m_ScaleY = 1.0f;

    void KeepInPlace(DekiInput::InputCollider& collider, float glassPerMeter, float minTouchSize) const;
    float MakeBar(DekiInput::InputCollider& collider, float visibleH, float gap) const;
};
