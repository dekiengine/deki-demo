#include "motion/Walker.h"

#include "common/Units.h"

#include "AnimationComponent.h"

void Walker::Awake()
{
    if (Deki::Object* owner = GetOwner())
    {
        m_BaseX = owner->GetX();
    }

    m_Leftwards = startLeftwards;
    Face(m_Leftwards);
}

void Walker::Update()
{
    Deki::Object* owner = GetOwner();
    if (!owner)
    {
        return;
    }

    // Positions are in meters; the exported speed and distance are in pixels
    // so the inspector values match the 320x240 panel.
    const float ppm = Deki::EngineSettings::Global().pixelsPerMeter;
    const float reach = patrolPx / ppm;
    const float step = (speedPx / ppm) * Units::FrameSeconds();

    float x = owner->GetX() + (m_Leftwards ? -step : step);
    if (x >= m_BaseX + reach)
    {
        x = m_BaseX + reach;
        m_Leftwards = true;
        Face(true);
    }
    else if (x <= m_BaseX - reach)
    {
        x = m_BaseX - reach;
        m_Leftwards = false;
        Face(false);
    }

    owner->SetX(x);
}

void Walker::Face(bool leftwards)
{
    const std::string& name = leftwards ? walkLeftAnimation : walkRightAnimation;
    Deki::Object* owner = GetOwner();
    if (name.empty() || !owner)
    {
        return;
    }
    if (auto* animation = owner->GetComponent<Deki2D::AnimationComponent>())
    {
        animation->PlayAnimation(name.c_str());
    }
}
