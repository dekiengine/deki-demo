#include "menu/MenuLayout.h"

#include "common/CameraSearch.h"
#include "layout/GlassSize.h"
#include "layout/SharpText.h"

#include "CameraComponent.h"
#include "ClipComponent.h"
#include "InputCollider.h"
#include "ScrollComponent.h"
#include "ScrollElement.h"
#include "SpriteComponent.h"
#include "TextComponent.h"

#include <algorithm>

namespace
{
// How many times bigger the tiles are drawn in the row, or 0 for the grid:
// the whole multiple that brings a `tileSize` meter tile to `minSize` on
// glass with `glassPerMeter` meters of glass to a world meter, as long as it
// fits `room` meters of height.
int StripScale(float tileSize, float glassPerMeter, float minSize, float room)
{
    // A screen of unknown size keeps the grid.
    if (tileSize <= 0.0f || glassPerMeter <= 0.0f || minSize <= 0.0f)
    {
        return 0;
    }
    const float onGlass = tileSize * glassPerMeter;
    if (onGlass >= minSize)
    {
        return 0;
    }
    // As big as reaches the size, but never taller than the room left.
    int k = GlassSize::WholeScale(onGlass, minSize);
    while (k > 1 && tileSize * static_cast<float>(k) > room)
    {
        --k;
    }
    return k >= 2 ? k : 0;
}
}

void MenuLayout::Start()
{
    const auto& tiles = GetOwner()->GetChildren();
    m_Tiles.assign(tiles.begin(), tiles.end());
    for (Deki::Object* tile : m_Tiles)
    {
        SaveTree(*tile, true);
    }
    // Every tile is the same size; the first one's sprite says it.
    if (!m_Tiles.empty())
    {
        if (auto* sprite = m_Tiles.front()->GetComponent<Deki2D::SpriteComponent>())
        {
            m_TileW = sprite->width;
            m_TileH = sprite->height;
        }
    }
    // Strip stays active until the first Update, which hides it for the
    // grid: an object switched on later never gets Start, and the scroll's
    // Start is what hooks up its drag.
}

void MenuLayout::Update()
{
    Deki::Engine& engine = Deki::Engine::GetInstance();
    DekiRendering::CameraComponent* camera = CameraSearch::SceneCamera(*GetOwner());
    const int32_t w = engine.GetScreenWidth();
    const int32_t h = engine.GetScreenHeight();
    if (!camera || w <= 0 || h <= 0 || !strip.Get())
    {
        return;
    }
    const float glassPerMeter = GlassSize::PerWorldMeter(*camera);
    // Only when the screen changes: the editor's Play view can switch it
    // while playing.
    if (w == m_ScreenW && h == m_ScreenH && glassPerMeter == m_GlassPerMeter)
    {
        return;
    }
    m_ScreenW = w;
    m_ScreenH = h;
    m_GlassPerMeter = glassPerMeter;

    const float visibleW = camera->GetVisibleWidth(w, h);
    const float visibleH = camera->GetVisibleHeight(w, h);
    const float room = visibleH - topMargin - bottomMargin;
    const int k = StripScale(std::min(m_TileW, m_TileH), glassPerMeter, minTileSize, room);

    if (k == 0)
    {
        ShowGrid();
        return;
    }
    const float centerY = camera->GetPositionY() + visibleH * 0.5f - topMargin - room * 0.5f;
    ShowStrip(k, visibleW, camera->GetPositionX(), centerY);
}

void MenuLayout::SaveTree(Deki::Object& object, bool isTile)
{
    Saved saved{
        .object = &object,
        .isTile = isTile,
        .x = object.GetX(),
        .y = object.GetY(),
        .scaleX = object.GetScaleX(),
        .scaleY = object.GetScaleY(),
    };
    if (auto* sprite = object.GetComponent<Deki2D::SpriteComponent>())
    {
        saved.spriteW = sprite->width;
        saved.spriteH = sprite->height;
    }
    if (auto* text = object.GetComponent<Deki2D::TextComponent>())
    {
        saved.textW = text->width;
        saved.textH = text->height;
        saved.pixelScale = text->pixelScale;
        saved.fontGuid = text->font.guid;
        saved.fontSize = SharpText::VariantSize(*text, saved.fontGuid);
    }
    if (auto* collider = object.GetComponent<DekiInput::InputCollider>())
    {
        saved.colliderW = collider->width;
        saved.colliderH = collider->height;
    }
    m_Saved.push_back(std::move(saved));
    for (Deki::Object* child : object.GetChildren())
    {
        SaveTree(*child, false);
    }
}

// Every size and offset k times the authored one; 1 is the grid's.
void MenuLayout::Scale(int k)
{
    const float f = static_cast<float>(k);
    for (const Saved& s : m_Saved)
    {
        // A tile's own position belongs to whichever layout holds it.
        if (!s.isTile)
        {
            s.object->SetLocalPosition(s.x * f, s.y * f);
        }
        if (auto* sprite = s.object->GetComponent<Deki2D::SpriteComponent>())
        {
            if (sprite->renderMode == Deki2D::SpriteRenderMode::Normal)
            {
                // A plain sprite draws its own pixels, scaled with its object.
                s.object->SetScale(s.scaleX * f, s.scaleY * f);
            }
            else
            {
                // A nine-slice grows by its middle, keeping its corners.
                sprite->width = s.spriteW * f;
                sprite->height = s.spriteH * f;
            }
        }
        if (auto* text = s.object->GetComponent<Deki2D::TextComponent>())
        {
            text->width = s.textW * f;
            text->height = s.textH * f;
            SharpText::Scale(*text, s.fontGuid, s.fontSize, s.pixelScale, k);
        }
        if (auto* collider = s.object->GetComponent<DekiInput::InputCollider>())
        {
            collider->width = s.colliderW * f;
            collider->height = s.colliderH * f;
        }
        if (auto* element = s.object->GetComponent<Deki2D::ScrollElement>())
        {
            element->width = s.spriteW * f;
            element->height = s.spriteH * f;
        }
    }
}

void MenuLayout::Restore()
{
    Scale(1);
    for (const Saved& s : m_Saved)
    {
        if (s.isTile)
        {
            s.object->SetLocalPosition(s.x, s.y);
        }
    }
}

void MenuLayout::ShowGrid()
{
    if (m_Shown == Shown::Grid)
    {
        return;
    }
    m_Shown = Shown::Grid;
    for (Deki::Object* tile : m_Tiles)
    {
        tile->SetParent(GetOwner());
        // The scroll hides the tiles out of its view.
        tile->SetActive(true);
    }
    Restore();
    strip.Get()->GetOwner()->SetActive(false);
}

void MenuLayout::ShowStrip(int k, float visibleW, float centerX, float centerY)
{
    Deki2D::ScrollComponent* scroll = strip.Get();
    Deki::Object* stripObject = scroll->GetOwner();
    Deki::Object* clipObject = stripObject->FindChildByName("Clip");
    if (!clipObject)
    {
        return;
    }
    m_Shown = Shown::Strip;
    const float tileH = m_TileH * static_cast<float>(k);

    stripObject->SetActive(true);
    stripObject->SetWorldPosition(centerX, centerY);
    if (auto* clip = clipObject->GetComponent<Deki2D::ClipComponent>())
    {
        clip->width = visibleW;
        clip->height = tileH;
    }
    if (DekiInput::InputCollider* collider = scroll->inputCollider.Get())
    {
        collider->width = visibleW;
        collider->height = tileH;
    }
    scroll->itemSpacing = gap;
    scroll->paddingLeft = gap;
    scroll->paddingRight = gap;

    Scale(k);
    for (Deki::Object* tile : m_Tiles)
    {
        tile->SetParent(clipObject);
    }
    // The tiles' sizes changed as well as their number, which the scroll
    // alone would not notice.
    scroll->EnsureChildObjects(stripObject);
    scroll->ScrollTo(0.0f, false);
}
