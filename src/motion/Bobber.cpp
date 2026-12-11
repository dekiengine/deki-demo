#include "motion/Bobber.h"

#include "common/Units.h"

#include <cmath>

void Bobber::Awake()
{
    if (Deki::Object* owner = GetOwner())
    {
        m_BaseY = owner->GetY();
    }
}

void Bobber::Update()
{
    Deki::Object* owner = GetOwner();
    if (!owner)
    {
        return;
    }

    m_ElapsedS += Units::FrameSeconds();

    // Positions are in meters; the exported amplitude is in pixels so the
    // inspector value matches what you see on a 320x240 panel.
    const float ppm = Deki::EngineSettings::Global().pixelsPerMeter;
    const float wave = std::sin((m_ElapsedS * speedHz + phase) * Units::kTau);

    owner->SetY(m_BaseY + (amplitudePx / ppm) * wave);
}
