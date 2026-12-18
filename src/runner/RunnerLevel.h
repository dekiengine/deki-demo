#pragma once

#include "common/Xorshift.h"

#include <deki/Engine.h>

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <optional>
#include <vector>

// The level of the endless run: pools of obstacles, decorations, floating
// platforms, coins and flyers, laid out ahead of the camera as it gets there
// and parked again once they fall behind it. The same seed lays out the same
// level every time.
//
// Positions are in meters; sizes in pixels are at the project's pixels per
// meter.
class RunnerLevel
{
public:
    // A floating platform: its leftmost tile, with the other tiles as
    // children to its right.
    struct Platform
    {
        Deki::Object* object = nullptr;
        float widthM = 0.0f;
    };

    struct Pools
    {
        std::vector<Deki::Object*> obstacles{};
        std::vector<Deki::Object*> decorations{};
        std::vector<Platform> platforms{};
        std::vector<Deki::Object*> coins{};
        std::vector<Deki::Object*> flyers{};
    };

    // Takes the pools, all parked. The player stands at `groundY`; the first
    // thing comes at `firstX`.
    void Begin(Pools pools, float ppm, float tileM, float groundY, float firstX, uint32_t seed);

    // Lays out what comes before `rightM`.
    void LayOutAhead(float rightM);
    // Parks what is all left of `leftM`.
    void ParkBehind(float leftM);
    // Moves the flyers left, `elapsedS` into the run, parking those past
    // `leftM`.
    void MoveFlyers(float leftM, float dtS, float elapsedS);
    // Bobs the coins up and down, `elapsedS` into the run.
    void BobCoins(float elapsedS);
    // Parks the coins the player at (x, y) reaches, and says how many.
    int Collect(float x, float y);
    // Moves everything left by `shift`.
    void ShiftBack(float shift);

    const std::vector<Deki::Object*>& Obstacles() const { return m_Pools.obstacles; }
    const std::vector<Platform>& Platforms() const { return m_Pools.platforms; }
    // The top of the ground, where the things on it stand.
    float GroundTop() const { return m_GroundTop; }

private:
    Pools m_Pools;
    std::vector<float> m_CoinBaseY;
    std::vector<float> m_FlyerBaseY;
    std::vector<size_t> m_FreeScratch;
    Xorshift32 m_Random;

    float m_Ppm = 16.0f;
    float m_TileM = 1.125f;
    float m_GroundY = 0.0f;
    float m_GroundTop = 0.0f;
    float m_NextX = 0.0f;

    void PlaceObstacle(float x);
    void PlacePlatform(float x);
    void PlaceDecoration(float x);
    void PlaceCoin(float x, float y);
    void LaunchFlyer(float x);

    // A random one of `count` pool items that `isActive` says are free.
    template <typename IsActive>
    std::optional<size_t> PickFree(size_t count, IsActive isActive)
    {
        m_FreeScratch.clear();
        for (size_t i = 0; i < count; ++i)
        {
            if (!isActive(i))
            {
                m_FreeScratch.push_back(i);
            }
        }
        if (m_FreeScratch.empty())
        {
            return std::nullopt;
        }
        const auto pick = static_cast<size_t>(m_Random.Next01() * static_cast<float>(m_FreeScratch.size()));
        return m_FreeScratch[std::min(pick, m_FreeScratch.size() - 1)];
    }
};
