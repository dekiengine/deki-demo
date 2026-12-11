#pragma once

namespace DekiRendering
{
class CameraComponent;
}

// How big things come out on the glass, for laying out on a physically small
// screen. Shared by the demo's layout components. Sizes on the glass are in
// meters, and come from the board's screen diagonal.
namespace GlassSize
{

// Meters of glass one meter of world covers through `camera`, or 0 when the
// screen's size is unknown (a desktop window, a board that does not say).
float PerWorldMeter(const DekiRendering::CameraComponent& camera);

// Whether the screen is known and shorter than `height` meters.
bool IsShorterThan(float height);

// The whole multiple (at least 1) that brings `size` to `minimum`. Whole
// multiples keep art and text crisp.
int WholeScale(float size, float minimum);

}
