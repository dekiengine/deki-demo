#include "demos/TrackballDemo.h"

#include "common/Palette.h"

#include "ButtonComponent.h"
#include "DekiInput.h"

#include <deki/Time.h>

#include <algorithm>
#include <array>
#include <format>

namespace
{
// The colours a hit steps through.
const std::array<Deki::Color, 5> kColours = { Palette::kSky, Palette::kAmber, Palette::kGreen, Palette::kRose,
                                              Palette::kViolet };

// Where the scattering of targets starts, mixed with the clock.
constexpr uint32_t kSeed = 0x2545F491u;
}

void TrackballDemo::Start()
{
    m_HomeX = GetOwner()->GetX();
    m_HomeY = GetOwner()->GetY();
    m_Random = Xorshift32(kSeed ^ Deki::Time::GetTime());

    if (auto* button = GetOwner()->GetComponent<Deki2D::ButtonComponent>())
    {
        button->AddOnClickCallback([this]() { OnHit(); });
    }
    // Every press of the pointer, hit or not, and where the pointer is.
    m_Listener = InputListener(
        [this](const DekiInput::InputEvent& event)
        {
            using enum DekiInput::InputEventType;
            if (event.type == MouseMove || event.type == MouseButtonDown)
            {
                m_PointerX = event.x;
                m_PointerY = event.y;
            }
            if (event.type == MouseButtonDown || event.type == TouchDown)
            {
                ++m_Presses;
            }
            if (event.type != KeyDown && event.type != KeyUp)
            {
                Refresh();
            }
        });
    if (auto* s = sprite.Get())
    {
        s->SetTint(kColours[0]);
    }
    Refresh();
}

float TrackballDemo::NextRandom()
{
    return static_cast<float>(m_Random.Next() % 2001u) / 1000.0f - 1.0f;
}

void TrackballDemo::OnHit()
{
    ++m_Hits;
    if (auto* s = sprite.Get())
    {
        s->SetTint(kColours[static_cast<size_t>(m_Hits) % kColours.size()]);
    }
    GetOwner()->SetLocalPosition(m_HomeX + NextRandom() * halfWidth, m_HomeY + NextRandom() * halfHeight);
    Refresh();
}

void TrackballDemo::Refresh()
{
    auto* text = readout.Get();
    if (!text)
    {
        return;
    }
    const int misses = std::max(m_Presses - m_Hits, 0);
    if (m_PointerX >= 0)
    {
        text->SetText(std::format("Hits {}  Misses {}\nPointer {}, {}", m_Hits, misses, m_PointerX, m_PointerY));
    }
    else
    {
        text->SetText(std::format("Hits {}  Misses {}\nRoll the ball to move the pointer", m_Hits, misses));
    }
}
