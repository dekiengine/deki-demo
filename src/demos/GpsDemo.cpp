#include "demos/GpsDemo.h"

#include "common/Palette.h"

#include "DekiGPS.h"

#include <deki/Time.h>

#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstdint>
#include <format>
#include <string>

namespace
{
// How often the readout refreshes.
constexpr float kRefreshMs = 500.0f;

std::string Position(const DekiGps::DekiGPSLocation& at)
{
    return std::format("{:.5f} {}  {:.5f} {}\n", std::fabs(at.latitude), at.latitude >= 0 ? 'N' : 'S',
                       std::fabs(at.longitude), at.longitude >= 0 ? 'E' : 'W');
}

// "UTC 2026-12-11 20:57:06" for seconds since 1970-01-01.
std::string UtcTime(int64_t epochSeconds)
{
    using namespace std::chrono;
    const year_month_day date{ sys_days{ days{ epochSeconds / 86400 } } };
    const int64_t secondOfDay = epochSeconds % 86400;
    return std::format("UTC {:04}-{:02}-{:02} {:02}:{:02}:{:02}\n", static_cast<int>(date.year()),
                       static_cast<unsigned>(date.month()), static_cast<unsigned>(date.day()), secondOfDay / 3600,
                       secondOfDay / 60 % 60, secondOfDay % 60);
}

// Everything but the position: satellites, altitude, time, receiver.
std::string Details(const DekiGps::IDekiGPS& gps, const DekiGps::DekiGPSStatus& s)
{
    std::string text;
    if (s.satellitesUsed >= 0 || s.satellitesInView >= 0)
    {
        text += std::format("Satellites: {} used, {} seen\n", std::max(s.satellitesUsed, 0),
                            std::max(s.satellitesInView, 0));
    }
    if (s.hasAltitude)
    {
        text += std::format("Altitude: {:.0f} m\n", s.altitudeMeters);
    }
    if (gps.HasUTC())
    {
        text += UtcTime(gps.CurrentUTCEpochSeconds());
    }
    if (s.sentences > 0)
    {
        text += std::format("NMEA: {} at {} baud", s.sentences, s.baudRate);
    }
    else
    {
        text += std::format("No NMEA yet ({} bytes read)", s.bytes);
    }
    return text;
}
}

void GpsDemo::Start()
{
    Refresh();
}

void GpsDemo::Update()
{
    m_SinceRefreshMs += Deki::Time::GetDeltaTimeF();
    if (m_SinceRefreshMs >= kRefreshMs)
    {
        m_SinceRefreshMs = 0.0f;
        Refresh();
    }
}

void GpsDemo::Refresh()
{
    auto* gps = DekiGps::DekiGPS::GetCurrent();
    if (!gps)
    {
        ShowStatus("No GPS on this board", Palette::kRose);
        return;
    }

    const DekiGps::DekiGPSStatus s = gps->Status();
    const bool fix = gps->HasLiveFix();
    if (fix)
    {
        ShowStatus("Fix", Palette::kGreen);
    }
    else if (s.sentences == 0)
    {
        ShowStatus("Waiting for the receiver...", Palette::kRose);
    }
    else
    {
        ShowStatus("Searching for satellites...", Palette::kAmber);
    }

    if (auto* text = details.Get())
    {
        const std::string position = fix ? Position(gps->Current()) : "No position yet: go outside,\nsky in view\n";
        text->SetText(position + Details(*gps, s));
    }
}

void GpsDemo::ShowStatus(const std::string& line, const Deki::Color& colour)
{
    if (auto* text = status.Get())
    {
        text->SetText(line);
        text->SetColor(colour);
    }
}
