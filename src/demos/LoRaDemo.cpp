#include "demos/LoRaDemo.h"

#include "DekiInput.h"
#include "DekiLoRa.h"
#include "Keys.h"

#include <deki/Time.h>

#include <format>
#include <string_view>
#include <vector>

namespace
{
// How many packets the list keeps, newest first.
constexpr size_t kHeardLines = 4;
// The longest a heard packet is shown, before "..".
constexpr size_t kHeardChars = 14;
// How often the status line refreshes.
constexpr float kRefreshMs = 200.0f;

// A heard packet as text: printable characters only, as another radio's
// packet can be anything.
std::string Printable(const std::vector<uint8_t>& data)
{
    std::string text;
    for (uint8_t c : data)
    {
        if (text.size() >= kHeardChars)
        {
            text += "..";
            break;
        }
        text += (c >= 32 && c < 127) ? static_cast<char>(c) : '.';
    }
    return text;
}

// The radio's settings, its counts and when the next ping may go.
std::string StatusLines(const DekiLora::ILoRaRadio& radio)
{
    std::string next;
    const uint32_t waitMs = radio.MillisecondsUntilCanSend();
    if (radio.IsSending())
    {
        next = "Sending...";
    }
    else if (waitMs > 0)
    {
        next = std::format("Next ping in {:.1f} s", waitMs / 1000.0f);
    }
    else
    {
        next = "Ready: press Ping or Enter";
    }
    const DekiLora::LoRaSettings s = radio.Settings();
    return std::format("{:.1f} MHz  SF{}  {} kHz  {} dBm\nSent {}  Heard {}  Bad {}\n{}", s.frequencyHz / 1e6,
                       s.spreadingFactor, s.bandwidthHz / 1000, s.txPowerDbm, radio.PacketsSent(),
                       radio.PacketsReceived(), radio.PacketsCorrupt(), next);
}
}

void LoRaDemo::Start()
{
    if (auto* button = pingButton.Get())
    {
        button->AddOnClickCallback([this]() { Ping(); });
    }
    // Enter on the keyboard, or a trackball click (which arrives as Enter).
    m_Listener = InputListener(
        [this](const DekiInput::InputEvent& event)
        {
            if (event.type == DekiInput::InputEventType::KeyDown && event.key == DekiInput::Keys::Enter)
            {
                Ping();
            }
        });
    Refresh();
}

void LoRaDemo::Ping()
{
    auto* radio = DekiLora::DekiLoRa::GetCurrent();
    if (!radio)
    {
        return;
    }
    // Too soon: the status line says how long is left.
    if (radio->IsSending() || radio->MillisecondsUntilCanSend() > 0)
    {
        return;
    }
    const std::string payload = std::format("{} {}", message, m_Pings + 1);
    const std::vector<uint8_t> bytes(payload.begin(), payload.end());
    if (radio->Send(bytes.data(), bytes.size()))
    {
        ++m_Pings;
    }
    Refresh();
}

void LoRaDemo::Update()
{
    if (auto* radio = DekiLora::DekiLoRa::GetCurrent())
    {
        Receive(*radio);
    }

    m_SinceRefreshMs += Deki::Time::GetDeltaTimeF();
    if (m_SinceRefreshMs >= kRefreshMs)
    {
        m_SinceRefreshMs = 0.0f;
        Refresh();
    }
}

void LoRaDemo::Receive(DekiLora::ILoRaRadio& radio)
{
    DekiLora::LoRaPacket packet;
    while (radio.Receive(packet))
    {
        // One line each, so four fit: text, signal strength, SNR.
        m_Heard.push_front(std::format("'{}' {:.0f} dBm {:.1f} dB", Printable(packet.data), packet.rssi, packet.snr));
        if (m_Heard.size() > kHeardLines)
        {
            m_Heard.pop_back();
        }
    }
}

void LoRaDemo::Refresh()
{
    auto* radio = DekiLora::DekiLoRa::GetCurrent();
    if (auto* text = status.Get())
    {
        text->SetText(radio ? StatusLines(*radio) : "No LoRa radio on this board");
    }
    if (auto* text = heard.Get())
    {
        if (m_Heard.empty())
        {
            text->SetText(radio ? "Listening... nothing heard yet" : "");
        }
        else
        {
            std::string all;
            for (const std::string& line : m_Heard)
            {
                all += line + "\n";
            }
            text->SetText(all);
        }
    }
}
