#include "runner/RunnerLevel.h"

#include "common/Units.h"

#include <algorithm>
#include <cmath>

namespace
{
// A coin this close to the player is collected.
constexpr float kCoinReachXPx = 14.0f;
constexpr float kCoinReachYPx = 18.0f;
constexpr float kCoinBobPx = 3.0f;
constexpr float kCoinBobHz = 0.6f;
// Flyers move left through the level this fast.
constexpr float kFlyerSpeedPx = 40.0f;
constexpr float kFlyerBobPx = 4.0f;
}

void RunnerLevel::Begin(Pools pools, float ppm, float tileM, float groundY, float firstX, uint32_t seed)
{
    m_Pools = std::move(pools);
    m_Ppm = ppm;
    m_TileM = tileM;
    m_GroundY = groundY;
    m_NextX = firstX;
    m_Random = Xorshift32(seed);
    m_CoinBaseY.assign(m_Pools.coins.size(), 0.0f);
    m_FlyerBaseY.assign(m_Pools.flyers.size(), 0.0f);
    m_FreeScratch.reserve(
        std::max({ m_Pools.obstacles.size(), m_Pools.decorations.size(), m_Pools.platforms.size() }));

    // Things on the ground stand on it, so the first one tells where its top is.
    m_GroundTop = m_GroundY;
    if (!m_Pools.obstacles.empty())
    {
        m_GroundTop = m_Pools.obstacles[0]->GetY() - m_TileM * 0.5f;
    }
}

void RunnerLevel::LayOutAhead(float rightM)
{
    while (m_NextX < rightM)
    {
        const float x = m_NextX;
        const float pick = m_Random.Next01();
        if (pick < 0.4f)
        {
            PlaceObstacle(x);
        }
        else if (pick < 0.7f)
        {
            PlacePlatform(x);
        }
        else if (pick < 0.9f)
        {
            PlaceDecoration(x);
        }
        else
        {
            m_NextX = x + 4.0f * m_TileM;
        }
        if (m_Random.Next01() < 0.3f)
        {
            LaunchFlyer(rightM + m_Random.Next01() * 4.0f * m_TileM);
        }
    }
}

void RunnerLevel::PlaceObstacle(float x)
{
    const auto& obstacles = m_Pools.obstacles;
    const auto index = PickFree(obstacles.size(), [&](size_t i) { return obstacles[i]->IsActive(); });
    if (!index)
    {
        m_NextX = x + 4.0f * m_TileM;
        return;
    }
    const float centerX = x + m_TileM * 0.5f;
    Deki::Object* obstacle = obstacles[*index];
    obstacle->SetX(centerX);
    obstacle->SetActive(true);

    // Coins along the top of the jump.
    PlaceCoin(centerX - 20.0f / m_Ppm, m_GroundY + 38.0f / m_Ppm);
    PlaceCoin(centerX, m_GroundY + 46.0f / m_Ppm);
    PlaceCoin(centerX + 20.0f / m_Ppm, m_GroundY + 38.0f / m_Ppm);
    m_NextX = x + (8.0f + std::floor(m_Random.Next01() * 4.0f)) * m_TileM;
}

void RunnerLevel::PlacePlatform(float x)
{
    const auto& platforms = m_Pools.platforms;
    const auto index = PickFree(platforms.size(), [&](size_t i) { return platforms[i].object->IsActive(); });
    if (!index)
    {
        m_NextX = x + 4.0f * m_TileM;
        return;
    }
    const Platform& platform = platforms[*index];

    // Its top 30, 36 or 42 pixels above the ground: high enough to stand out,
    // low enough to land on from a jump.
    const float risePx = 30.0f + 6.0f * std::floor(m_Random.Next01() * 3.0f);
    const float topY = m_GroundTop + risePx / m_Ppm;
    platform.object->SetX(x + m_TileM * 0.5f);
    platform.object->SetY(topY - m_TileM * 0.5f);
    platform.object->SetActive(true);

    // A coin over each tile, where the player runs along it.
    const float standY = topY + (m_GroundY - m_GroundTop);
    const auto tiles = std::lround(platform.widthM / m_TileM);
    for (long i = 0; i < tiles; ++i)
    {
        PlaceCoin(x + (static_cast<float>(i) + 0.5f) * m_TileM, standY);
    }
    m_NextX = x + platform.widthM + (5.0f + std::floor(m_Random.Next01() * 3.0f)) * m_TileM;
}

void RunnerLevel::PlaceDecoration(float x)
{
    const auto& decorations = m_Pools.decorations;
    const auto index = PickFree(decorations.size(), [&](size_t i) { return decorations[i]->IsActive(); });
    if (index)
    {
        Deki::Object* decoration = decorations[*index];
        decoration->SetX(x + m_TileM * 0.5f);
        decoration->SetActive(true);
    }
    for (int i = 0; i < 3; ++i)
    {
        PlaceCoin(x + (static_cast<float>(i) + 2.5f) * m_TileM, m_GroundY);
    }
    m_NextX = x + (6.0f + std::floor(m_Random.Next01() * 2.0f)) * m_TileM;
}

void RunnerLevel::PlaceCoin(float x, float y)
{
    const auto& coins = m_Pools.coins;
    const auto free = std::ranges::find_if(coins, [](const Deki::Object* coin) { return !coin->IsActive(); });
    if (free == coins.end())
    {
        return;
    }
    Deki::Object* coin = *free;
    coin->SetX(x);
    coin->SetY(y);
    coin->SetActive(true);
    m_CoinBaseY[static_cast<size_t>(free - coins.begin())] = y;
}

void RunnerLevel::LaunchFlyer(float x)
{
    const auto& flyers = m_Pools.flyers;
    const auto free = std::ranges::find_if(flyers, [](const Deki::Object* flyer) { return !flyer->IsActive(); });
    if (free == flyers.end())
    {
        return;
    }
    // Above the top of a jump, so the player never meets one.
    float& baseY = m_FlyerBaseY[static_cast<size_t>(free - flyers.begin())];
    baseY = m_GroundY + (72.0f + m_Random.Next01() * 28.0f) / m_Ppm;
    Deki::Object* flyer = *free;
    flyer->SetX(x);
    flyer->SetY(baseY);
    flyer->SetActive(true);
}

void RunnerLevel::ParkBehind(float leftM)
{
    const float halfTile = m_TileM * 0.5f;
    auto park = [&](const std::vector<Deki::Object*>& pool)
    {
        for (Deki::Object* object : pool)
        {
            if (object->IsActive() && object->GetX() + halfTile < leftM)
            {
                object->SetActive(false);
            }
        }
    };
    park(m_Pools.obstacles);
    park(m_Pools.decorations);
    park(m_Pools.coins);
    for (const Platform& platform : m_Pools.platforms)
    {
        if (platform.object->IsActive() && platform.object->GetX() - halfTile + platform.widthM < leftM)
        {
            platform.object->SetActive(false);
        }
    }
}

void RunnerLevel::MoveFlyers(float leftM, float dtS, float elapsedS)
{
    const float step = (kFlyerSpeedPx / m_Ppm) * dtS;
    for (size_t i = 0; i < m_Pools.flyers.size(); ++i)
    {
        Deki::Object* flyer = m_Pools.flyers[i];
        if (!flyer->IsActive())
        {
            continue;
        }
        const float x = flyer->GetX() - step;
        if (x + m_TileM < leftM)
        {
            flyer->SetActive(false);
            continue;
        }
        const float wave = std::sin((elapsedS * 0.8f + static_cast<float>(i) * 0.5f) * Units::kTau);
        flyer->SetX(x);
        flyer->SetY(m_FlyerBaseY[i] + (kFlyerBobPx / m_Ppm) * wave);
    }
}

void RunnerLevel::BobCoins(float elapsedS)
{
    for (size_t i = 0; i < m_Pools.coins.size(); ++i)
    {
        Deki::Object* coin = m_Pools.coins[i];
        if (coin->IsActive())
        {
            const float wave = std::sin((elapsedS * kCoinBobHz + static_cast<float>(i) * 0.11f) * Units::kTau);
            coin->SetY(m_CoinBaseY[i] + (kCoinBobPx / m_Ppm) * wave);
        }
    }
}

int RunnerLevel::Collect(float x, float y)
{
    const float reachX = kCoinReachXPx / m_Ppm;
    const float reachY = kCoinReachYPx / m_Ppm;
    int collected = 0;
    for (Deki::Object* coin : m_Pools.coins)
    {
        if (coin->IsActive() && std::fabs(coin->GetX() - x) < reachX && std::fabs(coin->GetY() - y) < reachY)
        {
            coin->SetActive(false);
            ++collected;
        }
    }
    return collected;
}

void RunnerLevel::ShiftBack(float shift)
{
    auto move = [shift](Deki::Object* object) { object->SetX(object->GetX() - shift); };
    std::ranges::for_each(m_Pools.obstacles, move);
    std::ranges::for_each(m_Pools.decorations, move);
    std::ranges::for_each(m_Pools.coins, move);
    std::ranges::for_each(m_Pools.flyers, move);
    std::ranges::for_each(m_Pools.platforms, move, &Platform::object);
    m_NextX -= shift;
}
