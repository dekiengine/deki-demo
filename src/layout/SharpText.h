#pragma once

#include <cstdint>
#include <string>

namespace Deki2D
{
class TextComponent;
}

// Text drawn bigger without blocky pixels: in the same font baked at the
// bigger size. A font is baked once per size its .data file lists, each size
// a variant whose GUID the editor hashes from the font's GUID and the size, so
// the variant for any size can be found here. A build carries only the
// variants a scene uses or the project force-includes; without the bigger one
// the text repeats pixels instead.
namespace SharpText
{

// The size `guid`, a variant of the text's font, was baked at; 0 when unknown.
int VariantSize(const Deki2D::TextComponent& text, const std::string& guid);

// Draws `text` at `k` times the size it was authored at (`guid`, a variant of
// `size` px, at `pixelScale`).
void Scale(Deki2D::TextComponent& text, const std::string& guid, int size, int32_t pixelScale, int k);

// Draws `text` in the variant of `target` px when the build has it, else as
// authored, and says whether it did. For sizes that are no whole multiple,
// which repeated pixels cannot make.
bool ScaleTo(Deki2D::TextComponent& text, const std::string& guid, int size, int32_t pixelScale, int target);

}
