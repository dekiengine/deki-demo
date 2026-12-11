#include "layout/SharpText.h"

#include "TextComponent.h"

#include <deki/Guid.h>

namespace
{
// The GUID of the text's font baked at `size` px.
std::string VariantGuid(const Deki2D::TextComponent& text, int size)
{
    return Deki::GenerateDeterministicGuid(text.font.source + ":" + std::to_string(size));
}

void UseVariant(Deki2D::TextComponent& text, const std::string& guid, [[maybe_unused]] int size)
{
    if (text.font.guid == guid)
    {
        return;
    }
    text.font.guid = guid;
    text.font.ptr = nullptr;
    text.font.loadAttempted = false;
#ifdef DEKI_EDITOR
    // The editor draws the variant of fontSize.
    if (size > 0)
    {
        text.fontSize = size;
    }
#endif
}
}

namespace SharpText
{

int VariantSize(const Deki2D::TextComponent& text, const std::string& guid)
{
    if (text.font.source.empty())
    {
        return 0;
    }
    for (int size = 4; size <= 96; ++size)
    {
        if (VariantGuid(text, size) == guid)
        {
            return size;
        }
    }
    return 0;
}

void Scale(Deki2D::TextComponent& text, const std::string& guid, int size, int32_t pixelScale, int k)
{
    UseVariant(text, guid, size);
    text.pixelScale = pixelScale * k;
    if (k == 1 || size == 0)
    {
        return;
    }
    UseVariant(text, VariantGuid(text, size * k), size * k);
    if (text.GetFont())
    {
        text.pixelScale = pixelScale;
        return;
    }
    // Not in this build: repeated pixels instead.
    UseVariant(text, guid, size);
}

bool ScaleTo(Deki2D::TextComponent& text, const std::string& guid, int size, int32_t pixelScale, int target)
{
    UseVariant(text, guid, size);
    text.pixelScale = pixelScale;
    if (size == 0 || target == size)
    {
        return target == size;
    }
    UseVariant(text, VariantGuid(text, target), target);
    if (text.GetFont())
    {
        return true;
    }
    // Not in this build: as authored.
    UseVariant(text, guid, size);
    return false;
}

}
