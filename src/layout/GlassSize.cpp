#include "layout/GlassSize.h"

#include "CameraComponent.h"

#include <deki/Engine.h>
#include <deki/ScreenScale.h>

#include <cmath>

namespace GlassSize
{

float PerWorldMeter(const DekiRendering::CameraComponent& camera)
{
    Deki::Engine& engine = Deki::Engine::GetInstance();
    const float ppi = engine.GetScreenPixelsPerInch();
    const float ppm = camera.GetPixelsPerMeter(engine.GetScreenWidth(), engine.GetScreenHeight());
    return ppi > 0.0f && ppm > 0.0f ? ppm / ppi * Deki::kMetersPerInch : 0.0f;
}

bool IsShorterThan(float height)
{
    const float screenH = Deki::Engine::GetInstance().GetScreenHeightMeters();
    return screenH > 0.0f && screenH < height;
}

int WholeScale(float size, float minimum)
{
    if (size <= 0.0f || size >= minimum)
    {
        return 1;
    }
    // The small bias keeps an exact fit (2.0000001) at 2.
    return static_cast<int>(std::ceil(minimum / size - 1e-4f));
}

}
