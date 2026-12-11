#include "runner/Runner.h"

#include "common/Units.h"

#include "AnimationComponent.h"
#include "CameraComponent.h"
#include "SpriteComponent.h"
#include "TextComponent.h"
#include "TilemapComponent.h"

#include <algorithm>
#include <string>

namespace
{
// A longer frame moves things as if it took this long.
constexpr float kMaxStepS = 0.05f;
constexpr uint32_t kCoinPoints = 10;
// A short run before the first thing to jump.
constexpr float kRunUpPx = 120.0f;

// The objects behind `refs`, parked.
template <typename Refs>
std::vector<Deki::Object*> Park(const Refs& refs)
{
    std::vector<Deki::Object*> objects;
    for (const auto& ref : refs)
    {
        if (Deki::Object* object = ref.GetObject())
        {
            object->SetActive(false);
            objects.push_back(object);
        }
    }
    return objects;
}
}

void Runner::Start()
{
    m_Ppm = Deki::EngineSettings::Global().pixelsPerMeter;
    m_TileM = tilePx / m_Ppm;

    Deki::Object* cameraObject = camera.GetObject();
    Deki::Object* playerObject = player.GetObject();
    if (!cameraObject || !playerObject)
    {
        return;
    }
    m_StartCameraX = cameraObject->GetX();
    m_PlayerOffsetX = playerObject->GetX() - m_StartCameraX;
    const float groundY = playerObject->GetY();
    if (Deki::Object* hillsObject = hills.GetObject())
    {
        m_HillsBaseX = hillsObject->GetX();
    }

    const float firstX = playerObject->GetX() + kRunUpPx / m_Ppm;
    m_Level.Begin(TakePools(), m_Ppm, m_TileM, groundY, firstX, seed != 0 ? seed : 1);
    m_Jumper.Begin(m_Ppm, m_TileM, groundY);

    if (Deki2D::AnimationComponent* animation = player.Get())
    {
        animation->PlayAnimation(runAnimation.c_str());
    }
    for (const auto& ref : flyers)
    {
        if (Deki2D::AnimationComponent* animation = ref.Get())
        {
            animation->Play();
        }
    }
}

RunnerLevel::Pools Runner::TakePools()
{
    RunnerLevel::Pools pools{
        .obstacles = Park(obstacles),
        .decorations = Park(decorations),
        .coins = Park(coins),
        .flyers = Park(flyers),
    };
    for (const auto& ref : platforms)
    {
        Deki::Object* object = ref.GetObject();
        if (!object)
        {
            continue;
        }
        float right = 0.0f;
        for (Deki::Object* child : object->GetChildren())
        {
            right = std::max(right, child->GetX());
        }
        object->SetActive(false);
        pools.platforms.push_back({ object, right + m_TileM });
    }
    return pools;
}

void Runner::Update()
{
    Deki::Object* cameraObject = camera.GetObject();
    Deki::Object* playerObject = player.GetObject();
    if (!cameraObject || !playerObject)
    {
        return;
    }

    const float dtS = std::min(Units::FrameSeconds(), kMaxStepS);
    m_ElapsedS += dtS;

    const float cameraX = cameraObject->GetX() + (speedPx / m_Ppm) * dtS;
    cameraObject->SetX(cameraX);
    FollowWithHills(cameraX);

    // A tile past each edge, so things come and go off screen.
    const float half = HalfViewWidth();
    const float leftM = cameraX - half - m_TileM;
    const float rightM = cameraX + half + m_TileM;
    m_Level.ParkBehind(leftM);
    m_Level.LayOutAhead(rightM);

    const float x = cameraX + m_PlayerOffsetX;
    const RunnerJumper::Change change = m_Jumper.Step(m_Level, x, dtS, jumpSpeedPx, gravityPx);
    // The player holds still in the air.
    if (Deki2D::AnimationComponent* animation = player.Get())
    {
        if (change == RunnerJumper::Change::TookOff)
        {
            animation->Pause();
        }
        else if (change == RunnerJumper::Change::Landed)
        {
            animation->Resume();
        }
    }
    playerObject->SetX(x);
    playerObject->SetY(m_Jumper.Y());

    m_Score += static_cast<uint32_t>(m_Level.Collect(x, m_Jumper.Y())) * kCoinPoints;
    m_Level.MoveFlyers(leftM, dtS, m_ElapsedS);
    m_Level.BobCoins(m_ElapsedS);
    ShowScore();

    if (wrapEveryPx > 0.0f && cameraX - m_StartCameraX >= wrapEveryPx / m_Ppm)
    {
        WrapBack();
    }
}

void Runner::FollowWithHills(float cameraX)
{
    if (Deki::Object* hillsObject = hills.GetObject())
    {
        hillsObject->SetX(m_HillsBaseX + (cameraX - m_StartCameraX) * hillsFollow);
    }
}

void Runner::ShowScore()
{
    if (m_Score == m_ShownScore)
    {
        return;
    }
    if (Deki2D::TextComponent* text = score.Get())
    {
        text->SetText(std::to_string(m_Score));
    }
    m_ShownScore = m_Score;
}

// Every wrapEveryPx, the camera and everything on screen move back by the
// same amount, so positions stay small.
void Runner::WrapBack()
{
    const float shift = wrapEveryPx / m_Ppm;
    Deki::Object* cameraObject = camera.GetObject();
    Deki::Object* playerObject = player.GetObject();
    cameraObject->SetX(cameraObject->GetX() - shift);
    playerObject->SetX(playerObject->GetX() - shift);
    m_Level.ShiftBack(shift);
    FollowWithHills(cameraObject->GetX());
}

float Runner::HalfViewWidth() const
{
    const Deki::Engine& engine = Deki::Engine::GetInstance();
    const DekiRendering::CameraComponent* view = camera.Get();
    const int32_t w = engine.GetScreenWidth();
    const int32_t h = engine.GetScreenHeight();
    if (!view || w <= 0 || h <= 0)
    {
        return 20.0f;
    }
    return view->GetVisibleWidth(w, h) * 0.5f;
}
