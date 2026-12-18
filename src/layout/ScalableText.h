#pragma once

#include <deki/Engine.h>

#include <cstdint>
#include <string>

namespace Deki2D
{
class BitmapFont;
class TextComponent;
}

// A text as authored, which the small-screen layout draws bigger and puts
// back.
struct ScalableText
{
    Deki::Object* object = nullptr;
    float width = 0.0f;
    float height = 0.0f;
    int32_t pixelScale = 1;
    // Its local position.
    float x = 0.0f;
    float y = 0.0f;
    // The text it was last laid out for.
    std::string laidOut{};
    // The font size variant it was authored with, whatever is drawn now.
    std::string fontGuid{};
    const Deki2D::BitmapFont* font = nullptr;
    // That variant's size: -1 until looked up, 0 when unknown.
    int fontSize = -1;

    static ScalableText Save(Deki::Object& object, Deki2D::TextComponent& text);

    Deki2D::TextComponent& Text() const;

    // How many times bigger it may be drawn, alone: twice where its capital
    // letters come out under `minCapHeight` on the glass and its widest line
    // still fits its box, else once.
    int FitScale(float glassPerMeter, float minCapHeight) const;

    // The height of its capital letters as authored, in meters.
    float CapHeight() const;

    // Draws it at `k` times its size, sharp where the build has the font at
    // that size (SharpText).
    void SetScale(int k);

    // Draws it in the variant of `target` px when the build has it, else as
    // authored, and says whether it did.
    bool ScaleTo(int target);

    // The authored variant's size, looked up the first time.
    int FontSize();
};
