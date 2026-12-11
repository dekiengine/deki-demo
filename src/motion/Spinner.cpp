#include "motion/Spinner.h"

#include "common/Units.h"

void Spinner::Awake()
{
    if (Deki::Object* owner = GetOwner())
    {
        m_AngleDeg = owner->GetLocalRotation() * Units::kDegreesPerRadian;
    }
}

void Spinner::Update()
{
    Deki::Object* owner = GetOwner();
    if (!owner)
    {
        return;
    }

    m_AngleDeg += degreesPerSecond * Units::FrameSeconds();

    // Keep the accumulator bounded so a long-running scene does not lose
    // precision in the float.
    if (m_AngleDeg >= 360.0f)
    {
        m_AngleDeg -= 360.0f;
    }
    if (m_AngleDeg <= -360.0f)
    {
        m_AngleDeg += 360.0f;
    }

    owner->SetRotation(m_AngleDeg * Units::kRadiansPerDegree);
}
