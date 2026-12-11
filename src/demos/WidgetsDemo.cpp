#include "demos/WidgetsDemo.h"

#include <deki/Time.h>

#include <cmath>
#include <format>

void WidgetsDemo::Start()
{
    ConnectSlider();
    ConnectLight();
    ConnectDialog();
}

void WidgetsDemo::Update()
{
    auto* plot = chart.Get();
    if (!plot)
    {
        return;
    }
    // Hidden behind another tab, the chart still keeps time, so it shows a
    // full trace when its tab opens.
    m_SinceChart += Deki::Time::GetDeltaTimeF() / 1000.0f;
    while (m_SinceChart >= chartInterval && chartInterval > 0.0f)
    {
        m_SinceChart -= chartInterval;
        m_Wave += 0.35f;
        plot->AddPoint(50.0f + 30.0f * std::sin(m_Wave) + 12.0f * std::sin(m_Wave * 2.7f));
    }
}

void WidgetsDemo::ConnectSlider()
{
    auto* source = slider.Get();
    if (!source)
    {
        return;
    }
    source->AddOnValueChangedCallback(
        [this](float value)
        {
            if (auto* target = bar.Get())
            {
                target->SetValue(value);
            }
        });
    if (auto* target = bar.Get())
    {
        target->SetValue(source->value);
    }
}

void WidgetsDemo::ConnectLight()
{
    if (auto* toggle = lightSwitch.Get())
    {
        toggle->AddOnToggledCallback(
            [this](bool on)
            {
                if (auto* light = led.Get())
                {
                    light->SetOn(on);
                }
            });
        if (auto* light = led.Get())
        {
            light->SetOn(toggle->isOn);
        }
    }
    if (auto* dial = arc.Get())
    {
        dial->AddOnValueChangedCallback(
            [this](float value)
            {
                if (auto* light = led.Get())
                {
                    light->SetBrightness(value / 100.0f);
                }
            });
    }
}

void WidgetsDemo::ConnectDialog()
{
    if (auto* button = dialogButton.Get())
    {
        button->AddOnClickCallback(
            [this]()
            {
                if (auto* box = dialog.Get())
                {
                    box->Open();
                }
            });
    }
    if (auto* box = dialog.Get())
    {
        box->AddOnClosedCallback([this](int32_t index) { ShowAnswer(index); });
    }
}

void WidgetsDemo::ShowAnswer(int32_t index)
{
    auto* text = status.Get();
    auto* box = dialog.Get();
    if (!text || !box)
    {
        return;
    }
    if (index >= 0 && index < static_cast<int32_t>(box->buttons.size()))
    {
        text->SetText(std::format("You chose {}", box->buttons[static_cast<size_t>(index)]));
    }
    else
    {
        text->SetText("Cancelled");
    }
}
