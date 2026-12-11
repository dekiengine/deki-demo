#include "runner/RunnerJumper.h"

#include "runner/RunnerLevel.h"

namespace
{
// The player's half width, for touching things.
constexpr float kBodyHalfWidthPx = 8.0f;
// How far before an obstacle, and before a platform starts, the player jumps.
constexpr float kObstacleLeadPx = 24.0f;
constexpr float kPlatformLeadPx = 40.0f;
}

void RunnerJumper::Begin(float ppm, float tileM, float groundY)
{
    m_Ppm = ppm;
    m_TileM = tileM;
    m_GroundY = groundY;
    m_Y = groundY;
    m_VelocityY = 0.0f;
    m_Standing = true;
    m_OnPlatform.reset();
}

RunnerJumper::Change RunnerJumper::Step(const RunnerLevel& level, float x, float dtS, float jumpSpeedPx,
                                        float gravityPx)
{
    Change change = Change::None;
    if (m_Standing)
    {
        if (m_OnPlatform)
        {
            if (RanOffPlatform(level, x))
            {
                m_Standing = false;
                m_OnPlatform.reset();
                m_VelocityY = 0.0f;
            }
        }
        else if (ShouldJump(level, x))
        {
            m_Standing = false;
            m_VelocityY = jumpSpeedPx / m_Ppm;
            change = Change::TookOff;
        }
    }
    if (m_Standing)
    {
        return change;
    }
    return Fall(level, x, dtS, gravityPx) ? Change::Landed : change;
}

bool RunnerJumper::ShouldJump(const RunnerLevel& level, float x) const
{
    const float halfTile = m_TileM * 0.5f;
    const float body = kBodyHalfWidthPx / m_Ppm;
    bool jump = false;
    for (const Deki::Object* obstacle : level.Obstacles())
    {
        const float gap = (obstacle->GetX() - halfTile) - (x + body);
        jump = jump || (obstacle->IsActive() && gap > 0.0f && gap <= kObstacleLeadPx / m_Ppm);
    }
    for (const RunnerLevel::Platform& platform : level.Platforms())
    {
        const float gap = (platform.object->GetX() - halfTile) - x;
        jump = jump || (platform.object->IsActive() && gap > 0.0f && gap <= kPlatformLeadPx / m_Ppm);
    }
    return jump;
}

bool RunnerJumper::RanOffPlatform(const RunnerLevel& level, float x) const
{
    const float halfTile = m_TileM * 0.5f;
    const float body = kBodyHalfWidthPx / m_Ppm;
    const RunnerLevel::Platform& platform = level.Platforms()[*m_OnPlatform];
    const float right = platform.object->GetX() - halfTile + platform.widthM;
    return x - body > right;
}

// Falls, or rises, by `dtS`, and says whether it landed.
bool RunnerJumper::Fall(const RunnerLevel& level, float x, float dtS, float gravityPx)
{
    const float previousY = m_Y;
    m_VelocityY -= (gravityPx / m_Ppm) * dtS;
    m_Y += m_VelocityY * dtS;
    if (m_VelocityY > 0.0f)
    {
        return false;
    }

    // Platforms are landed on from above and passed through from below.
    const float halfTile = m_TileM * 0.5f;
    const float body = kBodyHalfWidthPx / m_Ppm;
    const float standAbove = m_GroundY - level.GroundTop();
    float landY = m_GroundY;
    std::optional<size_t> landOn;
    const auto& platforms = level.Platforms();
    for (size_t i = 0; i < platforms.size(); ++i)
    {
        const RunnerLevel::Platform& platform = platforms[i];
        const float left = platform.object->GetX() - halfTile;
        const float standY = platform.object->GetY() + halfTile + standAbove;
        if (platform.object->IsActive() && x + body >= left && x - body <= left + platform.widthM &&
            previousY >= standY && m_Y <= standY && standY > landY)
        {
            landY = standY;
            landOn = i;
        }
    }
    if (m_Y > landY)
    {
        return false;
    }
    m_Y = landY;
    m_VelocityY = 0.0f;
    m_Standing = true;
    m_OnPlatform = landOn;
    return true;
}
