#pragma once

#include "layout/BackBar.h"
#include "layout/SavedAnchor.h"
#include "layout/ScalableText.h"

#include <deki/Engine.h>
#include <deki/reflection/ObjectRef.h>

#include <cstdint>
#include <vector>

namespace DekiInput
{
class InputCollider;
}

// Lays a demo scene out for a physically small screen, such as the 1.91"
// T-Display S3 AMOLED. Put it on the scene's root. On a screen where the
// scene comes out big enough (the T-Deck, a desktop) it leaves everything as
// authored.
//
// On small glass:
// - On a screen shorter than Small Screen Height, Back becomes a bar down the
//   whole left edge (BackBar). Everything else anchored to the left moves
//   right to make room.
// - Text whose capital letters would be smaller than Min Cap Height on the
//   glass is drawn twice the size, where it still fits its box: in the same
//   font baked twice as big, when the font lists that size (and the project
//   force-includes it, as no scene uses it), else pixel-doubled. Texts with
//   the same parent and font change together, so neighbours stay alike.
//   A roller's rows and the menu's tiles keep their own sizes.
// - On a screen shorter than Small Screen Height, the title and subtitle at
//   the top left grow together: the title twice the size, the lines under it
//   half again, stacked so the title stays the bigger one. The frame rate at
//   the top right keeps its size.
//
// Elsewhere Back keeps its place, and its touch area grows to Min Touch Size
// where it falls short.
//
// The size on the glass comes from the board's screen diagonal; on a screen
// of unknown size nothing changes.
DEKI_CATEGORY("Demo")
DEKI_DESCRIPTION("Lays the scene out for a physically small screen: Back as a side bar, and bigger text.")
class SmallScreenLayout : public Deki::Component
{
public:
    DEKI_EXPORT
    DEKI_TOOLTIP("The Back button. On a small screen it becomes a bar down the left edge.")
    Deki::ObjectRef<DekiInput::InputCollider> back;

    DEKI_EXPORT
    DEKI_TOOLTIP("A screen shorter than this on the glass, in meters, gets Back as a bar down its left edge (0.03 "
                 "is 30 mm: the 1.91-inch AMOLED is 20 mm tall, the 2.8-inch T-Deck 43 mm).")
    float smallScreenHeight = 0.03f;

    DEKI_EXPORT
    DEKI_TOOLTIP("The smallest Back's touch area may be on the glass, in meters (0.009 is 9 mm, a comfortable finger).")
    float minTouchSize = 0.009f;

    DEKI_EXPORT
    DEKI_TOOLTIP("The smallest capital letters may be on the glass, in meters (0.001 is 1 mm). Smaller text is "
                 "drawn bigger.")
    float minCapHeight = 0.001f;

    DEKI_EXPORT
    DEKI_TOOLTIP("Room between the bar and the text anchored to the left of the screen.")
    DEKI_UNIT(Distance)
    float gap = 0.5f;

    SmallScreenLayout() = default;

    void Start() override;
    void Update() override;

private:
    std::vector<ScalableText> m_Texts;
    // The title and subtitle at the top left.
    std::vector<ScalableText> m_Header;
    // Every anchor but Back's.
    std::vector<SavedAnchor> m_Anchors;
    BackBar m_Back;

    int32_t m_ScreenW = -1;
    int32_t m_ScreenH = -1;
    float m_GlassPerMeter = -1.0f;

    void Save(Deki::Object& object, bool skipText);
    bool TextChanged() const;
    void Layout(float glassPerMeter, float visibleH);
    void LayoutTexts(float glassPerMeter, float shift);
    void LayoutHeader(bool shortScreen, float shift);
    void MoveOtherAnchors(float shift);
    const SavedAnchor* FindAnchor(const Deki::ScreenAnchor* anchor) const;
};
