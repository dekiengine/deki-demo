#include "layout/ScalableText.h"

#include "layout/GlassSize.h"
#include "layout/SharpText.h"

#include "BitmapFont.h"
#include "TextComponent.h"

#include <algorithm>
#include <ranges>
#include <string_view>

namespace
{
// The widest of the lines of `s`, in `font`'s pixels.
int32_t WidestLine(const Deki2D::BitmapFont& font, const std::string& s)
{
    int32_t widest = 0;
    for (auto piece : std::views::split(s, '\n'))
    {
        const std::string_view line(piece.begin(), piece.end());
        widest = std::max(widest, font.MeasureWidth(line.data(), line.size()));
    }
    return widest;
}
}

ScalableText ScalableText::Save(Deki::Object& object, Deki2D::TextComponent& text)
{
    return ScalableText{
        .object = &object,
        .width = text.width,
        .height = text.height,
        .pixelScale = text.pixelScale,
        .x = object.GetX(),
        .y = object.GetY(),
        .laidOut = {},
        .fontGuid = text.font.guid,
        .font = text.GetFont(),
    };
}

Deki2D::TextComponent& ScalableText::Text() const
{
    return *object->GetComponent<Deki2D::TextComponent>();
}

int ScalableText::FitScale(float glassPerMeter, float minCapHeight) const
{
    const float artPpm = Deki::EngineSettings::Global().pixelsPerMeter;
    if (!font || glassPerMeter <= 0.0f || artPpm <= 0.0f)
    {
        return 1;
    }
    const float cap =
        static_cast<float>(font->GetCapHeight()) / artPpm * static_cast<float>(pixelScale) * glassPerMeter;
    if (GlassSize::WholeScale(cap, minCapHeight) < 2)
    {
        return 1;
    }
    // Twice the size, if the widest line still fits the box.
    const int32_t widest = WidestLine(*font, Text().GetText());
    return static_cast<float>(widest * pixelScale * 2) <= width * artPpm ? 2 : 1;
}

float ScalableText::CapHeight() const
{
    const float artPpm = Deki::EngineSettings::Global().pixelsPerMeter;
    if (!font || artPpm <= 0.0f)
    {
        return 0.0f;
    }
    return static_cast<float>(font->GetCapHeight() * pixelScale) / artPpm;
}

void ScalableText::SetScale(int k)
{
    const int size = FontSize();
    SharpText::Scale(Text(), fontGuid, size, pixelScale, k);
}

bool ScalableText::ScaleTo(int target)
{
    const int size = FontSize();
    return SharpText::ScaleTo(Text(), fontGuid, size, pixelScale, target);
}

int ScalableText::FontSize()
{
    if (fontSize < 0)
    {
        fontSize = SharpText::VariantSize(Text(), fontGuid);
    }
    return fontSize;
}
