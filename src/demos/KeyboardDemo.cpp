#include "demos/KeyboardDemo.h"

#include "DekiInput.h"
#include "I2CKeyboard.h"
#include "Keys.h"

#include <deki/Time.h>

#include <algorithm>
#include <array>
#include <format>

namespace
{
namespace Keys = DekiInput::Keys;

// The backlight's steps: off, then eight up to full.
constexpr int kLightSteps = 8;
// How often the caret blinks.
constexpr float kBlinkMs = 500.0f;

// The keyboard with a backlight, if there is one: the T-Deck's.
DekiInput::I2CKeyboard* LitKeyboard()
{
    // Only I2CKeyboardComponent registers this name, and always with an
    // I2CKeyboard.
    auto* keyboard = static_cast<DekiInput::I2CKeyboard*>(DekiInput::DekiInput::GetInput("I2CKeyboard"));
    return keyboard && keyboard->HasBacklight() ? keyboard : nullptr;
}

// What an input source is called on screen.
std::string_view SourceName(std::string_view source)
{
    if (source == "I2CKeyboard")
    {
        return "keyboard";
    }
    if (source == "SDL3")
    {
        return "PC";
    }
    if (source == "Injected")
    {
        return "editor";
    }
    return source;
}

bool IsPrintable(uint32_t c)
{
    return c >= 32 && c < 127;
}

// The character a key types, or 0. A desktop keyboard gives the key but not
// the character it types.
uint32_t TypedCharacter(uint32_t key, uint32_t character)
{
    if (character == 0 && IsPrintable(key))
    {
        return key;
    }
    return character;
}

// How a key that types nothing is described.
std::string DescribeKey(uint32_t key)
{
    constexpr std::array<std::string_view, 4> kArrows = { "Up", "Down", "Left", "Right" };
    if (key == Keys::Up || key == Keys::Down || key == Keys::Left || key == Keys::Right)
    {
        return std::string(kArrows[key - Keys::Up]);
    }
    return std::format("key {}", key);
}
}

void KeyboardDemo::Start()
{
    m_Listener = InputListener(
        [this](const DekiInput::InputEvent& event)
        {
            if (event.type == DekiInput::InputEventType::KeyDown)
            {
                OnKey(event.key, event.character, event.source ? event.source : "?");
            }
        });

    const bool lit = LitKeyboard() != nullptr;
    if (auto* button = lightDown.Get())
    {
        button->AddOnClickCallback([this]() { StepLight(-1); });
        button->SetEnabled(lit);
    }
    if (auto* button = lightUp.Get())
    {
        button->AddOnClickCallback([this]() { StepLight(+1); });
        button->SetEnabled(lit);
    }
    RefreshLight();
    Refresh();
}

void KeyboardDemo::Update()
{
    m_BlinkMs += Deki::Time::GetDeltaTimeF();
    if (m_BlinkMs >= kBlinkMs)
    {
        m_BlinkMs = 0.0f;
        m_CaretOn = !m_CaretOn;
        Refresh();
    }
}

void KeyboardDemo::OnKey(uint32_t key, uint32_t character, std::string_view source)
{
    std::string description;
    if (key == Keys::Backspace || key == Keys::Delete)
    {
        if (!m_Text.empty())
        {
            m_Text.pop_back();
        }
        description = "Backspace";
    }
    else if (key == Keys::Enter)
    {
        m_Text += '\n';
        description = "Enter";
    }
    else if (const uint32_t typed = TypedCharacter(key, character); IsPrintable(typed))
    {
        m_Text += static_cast<char>(typed);
        description = std::format("'{}'  ({})", static_cast<char>(typed), typed);
    }
    else
    {
        description = DescribeKey(key);
    }

    // Keep the end: the box shows the latest typing.
    const auto limit = static_cast<size_t>(maxCharacters);
    if (m_Text.size() > limit)
    {
        m_Text.erase(0, m_Text.size() - limit);
    }

    if (auto* text = lastKey.Get())
    {
        text->SetText(std::format("Key {} from {}", description, SourceName(source)));
    }
    m_CaretOn = true;
    m_BlinkMs = 0.0f;
    Refresh();
}

void KeyboardDemo::StepLight(int direction)
{
    DekiInput::I2CKeyboard* keyboard = LitKeyboard();
    if (!keyboard)
    {
        return;
    }
    // From the level to the nearest step, then one step on.
    const int step = (keyboard->GetBacklight() * kLightSteps + 127) / 255;
    const int next = std::clamp(step + direction, 0, kLightSteps);
    keyboard->SetBacklight(static_cast<uint8_t>(next * 255 / kLightSteps));
    RefreshLight();
}

void KeyboardDemo::RefreshLight()
{
    if (auto* text = lightLevel.Get())
    {
        const DekiInput::I2CKeyboard* keyboard = LitKeyboard();
        text->SetText(keyboard ? std::format("Light {}%", keyboard->GetBacklight() * 100 / 255) : "No key light");
    }
}

void KeyboardDemo::Refresh()
{
    if (auto* text = typed.Get())
    {
        text->SetText(m_Text + (m_CaretOn ? "_" : " "));
    }
}
