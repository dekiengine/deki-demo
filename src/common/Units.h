#pragma once

#include <deki/Time.h>

#include <numbers>

// Conversions the demo's components share. The engine's clock is in
// milliseconds; the components work in seconds and radians.
namespace Units
{

inline constexpr float kTau = static_cast<float>(2.0 * std::numbers::pi);
inline constexpr float kDegreesPerRadian = static_cast<float>(180.0 / std::numbers::pi);
inline constexpr float kRadiansPerDegree = static_cast<float>(std::numbers::pi / 180.0);

// How long the last frame took, in seconds.
inline float FrameSeconds()
{
    return Deki::Time::GetDeltaTimeF() * 0.001f;
}

}
