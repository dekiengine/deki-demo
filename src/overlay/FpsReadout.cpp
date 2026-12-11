#include "overlay/FpsReadout.h"

#include "TextComponent.h"

#include <deki/Time.h>

#include <format>

void FpsReadout::Update()
{
    // The last frame's times: this runs in the next frame's update.
    const Deki::Engine::FrameTimings timings = Deki::Engine::GetInstance().GetLastFrameTimings();
    m_WindowMs += Deki::Time::GetDeltaTimeF();
    ++m_Frames;
    m_RenderMs += timings.render;
    m_PresentMs += timings.present;
    if (m_WindowMs < kWindowMs)
    {
        return;
    }

    if (auto* text = GetOwner()->GetComponent<Deki2D::TextComponent>())
    {
        const float fps = m_Frames * 1000.0f / m_WindowMs;
        if (showTimes)
        {
            text->SetText(std::format("{:.0f} fps  r{} p{}", fps, m_RenderMs / m_Frames, m_PresentMs / m_Frames));
        }
        else
        {
            text->SetText(std::format("{:.0f} fps", fps));
        }
    }
    m_WindowMs = 0.0f;
    m_Frames = 0;
    m_RenderMs = 0;
    m_PresentMs = 0;
}
