#include "layout/BackBar.h"

#include "GradientComponent.h"
#include "InputCollider.h"

#include <deki/Object.h>

#include <algorithm>

namespace
{
// How much bigger the button is drawn in the bar.
constexpr float kBarScale = 2.0f;
}

void BackBar::Save(DekiInput::InputCollider& collider)
{
    Deki::Object* back = collider.GetOwner();
    if (auto* anchor = back->GetComponent<Deki::ScreenAnchor>())
    {
        m_Anchor = SavedAnchor::Of(*anchor);
    }
    m_Width = collider.width;
    m_Height = collider.height;
    m_Padding = { collider.paddingLeft, collider.paddingRight, collider.paddingTop, collider.paddingBottom };
    m_ScaleX = back->GetScaleX();
    m_ScaleY = back->GetScaleY();
}

float BackBar::Layout(DekiInput::InputCollider& collider, bool shortScreen, float glassPerMeter, float visibleH,
                      float minTouchSize, float gap) const
{
    // The bar is for a short screen, where there is room at the side but
    // little above and below.
    if (!shortScreen)
    {
        KeepInPlace(collider, glassPerMeter, minTouchSize);
        return 0.0f;
    }
    return MakeBar(collider, visibleH, gap);
}

void BackBar::KeepInPlace(DekiInput::InputCollider& collider, float glassPerMeter, float minTouchSize) const
{
    // As authored, the touch area grown to minTouchSize where it falls short.
    const float minWorld = glassPerMeter > 0.0f ? minTouchSize / glassPerMeter : 0.0f;
    auto pad = [minWorld](float size, float authored) { return std::max(authored, (minWorld - size) * 0.5f); };
    collider.width = m_Width;
    collider.height = m_Height;
    collider.paddingLeft = pad(m_Width, m_Padding.left);
    collider.paddingRight = pad(m_Width, m_Padding.right);
    collider.paddingTop = pad(m_Height, m_Padding.top);
    collider.paddingBottom = pad(m_Height, m_Padding.bottom);

    Deki::Object* back = collider.GetOwner();
    back->SetScale(m_ScaleX, m_ScaleY);
    if (m_Anchor.anchor)
    {
        m_Anchor.anchor->anchor = m_Anchor.point;
        m_Anchor.anchor->offsetX = m_Anchor.offsetX;
        m_Anchor.anchor->offsetY = m_Anchor.offsetY;
    }
    if (Deki::Object* bar = back->FindChildByName("Bar"))
    {
        bar->SetActive(false);
    }
}

float BackBar::MakeBar(DekiInput::InputCollider& collider, float visibleH, float gap) const
{
    const float barW = m_Width * kBarScale;
    Deki::Object* back = collider.GetOwner();
    back->SetScale(m_ScaleX * kBarScale, m_ScaleY * kBarScale);
    if (m_Anchor.anchor)
    {
        m_Anchor.anchor->anchor = Deki::ScreenPoint::Left;
        m_Anchor.anchor->offsetX = barW * 0.5f;
        m_Anchor.anchor->offsetY = 0.0f;
    }
    // The whole bar takes the tap; the screen's edge stops a finger that
    // overshoots, so it needs no padding.
    collider.width = barW;
    collider.height = visibleH;
    collider.paddingLeft = 0.0f;
    collider.paddingRight = 0.0f;
    collider.paddingTop = 0.0f;
    collider.paddingBottom = 0.0f;
    if (Deki::Object* bar = back->FindChildByName("Bar"))
    {
        // Bar sits under Back, so Back's scale applies to it too.
        if (auto* fill = bar->GetComponent<Deki2D::GradientComponent>())
        {
            fill->width = barW / kBarScale;
            fill->height = visibleH / kBarScale;
        }
        bar->SetActive(true);
    }

    // What was to the right of Back moves right of the bar.
    const float backRight = m_Anchor.offsetX + m_Width * 0.5f;
    return std::max(0.0f, barW + gap - backRight);
}
