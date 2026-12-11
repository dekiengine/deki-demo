#pragma once

#include <cstddef>
#include <optional>

class RunnerLevel;

// The runner's jumps: over the obstacles ahead, and onto the platforms, which
// are landed on from above and passed through from below. Running off a
// platform's end falls back to the ground.
//
// Heights are in meters; speeds in pixels are at the project's pixels per
// meter.
class RunnerJumper
{
public:
    // What a step did, for the player's animation.
    enum class Change
    {
        None,
        TookOff,
        Landed
    };

    // Starts standing on the ground at `groundY`.
    void Begin(float ppm, float tileM, float groundY);

    // Moves the player, now at `x`, on by `dtS` seconds.
    Change Step(const RunnerLevel& level, float x, float dtS, float jumpSpeedPx, float gravityPx);

    float Y() const { return m_Y; }

private:
    float m_Ppm = 16.0f;
    float m_TileM = 1.125f;
    float m_GroundY = 0.0f;
    float m_Y = 0.0f;
    float m_VelocityY = 0.0f;
    bool m_Standing = true;
    // The platform it stands on, if it is not on the ground.
    std::optional<size_t> m_OnPlatform;

    bool ShouldJump(const RunnerLevel& level, float x) const;
    bool RanOffPlatform(const RunnerLevel& level, float x) const;
    bool Fall(const RunnerLevel& level, float x, float dtS, float gravityPx);
};
