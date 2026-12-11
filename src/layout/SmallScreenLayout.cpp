#include "layout/SmallScreenLayout.h"

#include "common/CameraSearch.h"
#include "layout/GlassSize.h"
#include "menu/MenuLayout.h"

#include "CameraComponent.h"
#include "InputCollider.h"
#include "RollerComponent.h"
#include "TextComponent.h"

#include <algorithm>
#include <compare>
#include <functional>
#include <map>

namespace
{
// Text sized by something else: the menu's tiles (MenuLayout) and a roller's
// rows, which are spaced for their text.
bool SizedElsewhere(const Deki::Object& object)
{
    return object.GetComponent<MenuLayout>() != nullptr || object.GetComponent<Deki2D::RollerComponent>() != nullptr;
}

bool IsTopPoint(Deki::ScreenPoint p)
{
    using enum Deki::ScreenPoint;
    return p == TopLeft || p == Top || p == TopRight;
}

bool IsLeftPoint(Deki::ScreenPoint p)
{
    using enum Deki::ScreenPoint;
    return p == TopLeft || p == Left || p == BottomLeft;
}

// Texts that change size together: those with the same parent and font.
struct TextGroup
{
    const Deki::Object* parent = nullptr;
    const Deki2D::BitmapFont* font = nullptr;
    int32_t pixelScale = 1;

    static TextGroup Of(const ScalableText& t) { return { t.object->GetParent(), t.font, t.pixelScale }; }

    auto operator<=>(const TextGroup&) const = default;
};

bool Holds(const std::vector<ScalableText>& texts, const Deki::Object* object)
{
    return std::ranges::contains(texts, object, &ScalableText::object);
}
}

void SmallScreenLayout::Start()
{
    for (Deki::Object* child : GetOwner()->GetChildren())
    {
        Save(*child, false);
    }
    if (DekiInput::InputCollider* collider = back.Get())
    {
        m_Back.Save(*collider);
        // Only the bar moves Back.
        if (const Deki::ScreenAnchor* anchor = m_Back.Anchor())
        {
            std::erase_if(m_Anchors, [anchor](const SavedAnchor& a) { return a.anchor == anchor; });
        }
    }
}

void SmallScreenLayout::Save(Deki::Object& object, bool skipText)
{
    skipText = skipText || SizedElsewhere(object);
    auto* anchor = object.GetComponent<Deki::ScreenAnchor>();
    if (anchor)
    {
        m_Anchors.push_back(SavedAnchor::Of(*anchor));
    }
    // Text pinned to the top is the scene's header: the title and its
    // subtitle at the top left, laid out together (LayoutHeader), and the
    // frame rate at the top right, which keeps its size.
    if (auto* text = object.GetComponent<Deki2D::TextComponent>(); text && !skipText)
    {
        if (anchor && anchor->anchor == Deki::ScreenPoint::TopLeft)
        {
            m_Header.push_back(ScalableText::Save(object, *text));
        }
        else if (!anchor || !IsTopPoint(anchor->anchor))
        {
            m_Texts.push_back(ScalableText::Save(object, *text));
        }
    }
    for (Deki::Object* child : object.GetChildren())
    {
        Save(*child, skipText);
    }
}

void SmallScreenLayout::Update()
{
    Deki::Engine& engine = Deki::Engine::GetInstance();
    DekiRendering::CameraComponent* camera = CameraSearch::SceneCamera(*GetOwner());
    const int32_t w = engine.GetScreenWidth();
    const int32_t h = engine.GetScreenHeight();
    if (!camera || w <= 0 || h <= 0)
    {
        return;
    }
    const float glassPerMeter = GlassSize::PerWorldMeter(*camera);
    // When the screen changes (the editor's Play view can switch it while
    // playing), or a demo changes a text, which may then fit or not.
    if (w == m_ScreenW && h == m_ScreenH && glassPerMeter == m_GlassPerMeter && !TextChanged())
    {
        return;
    }
    m_ScreenW = w;
    m_ScreenH = h;
    m_GlassPerMeter = glassPerMeter;
    Layout(glassPerMeter, camera->GetVisibleHeight(w, h));
}

bool SmallScreenLayout::TextChanged() const
{
    return std::ranges::any_of(m_Texts, [](const ScalableText& t) { return t.Text().GetText() != t.laidOut; });
}

void SmallScreenLayout::Layout(float glassPerMeter, float visibleH)
{
    const bool shortScreen = GlassSize::IsShorterThan(smallScreenHeight);

    // `shift` is how far what was to the right of Back moves.
    float shift = 0.0f;
    if (DekiInput::InputCollider* collider = back.Get())
    {
        shift = m_Back.Layout(*collider, shortScreen, glassPerMeter, visibleH, minTouchSize, gap);
    }
    LayoutTexts(glassPerMeter, shift);
    LayoutHeader(shortScreen, shift);
    MoveOtherAnchors(shift);
}

void SmallScreenLayout::LayoutTexts(float glassPerMeter, float shift)
{
    // Twice the size where the capital letters would be under minCapHeight on
    // the glass and the text fits, the same for every text in a group.
    std::map<TextGroup, int> groupScale;
    for (const ScalableText& t : m_Texts)
    {
        const int k = t.FitScale(glassPerMeter, minCapHeight);
        auto [it, added] = groupScale.emplace(TextGroup::Of(t), k);
        if (!added)
        {
            it->second = std::min(it->second, k);
        }
    }

    for (ScalableText& t : m_Texts)
    {
        Deki2D::TextComponent& text = t.Text();
        t.laidOut = text.GetText();
        const int k = groupScale[TextGroup::Of(t)];
        const float f = static_cast<float>(k);
        t.SetScale(k);
        text.width = t.width * f;
        text.height = t.height * f;

        // It grows from the side it is aligned to.
        const float grow = t.width * (f - 1.0f) * 0.5f;
        float dx = 0.0f;
        if (text.align == Deki2D::TextAlign::Left)
        {
            dx = grow;
        }
        else if (text.align == Deki2D::TextAlign::Right)
        {
            dx = -grow;
        }

        auto* anchor = t.object->GetComponent<Deki::ScreenAnchor>();
        if (!anchor)
        {
            t.object->SetLocalPosition(t.x + dx, t.y);
        }
        else if (const SavedAnchor* saved = FindAnchor(anchor))
        {
            anchor->offsetX = saved->offsetX + (IsLeftPoint(saved->point) ? shift : 0.0f) + dx;
        }
    }
}

void SmallScreenLayout::LayoutHeader(bool shortScreen, float shift)
{
    // On a short screen the title is drawn twice the size and the lines under
    // it half again as big, so the title stays the bigger one and the header
    // still clears what is below it. Each keeps its left edge, the topmost its
    // top edge, and every line moves down by what the lines above it grew.
    std::vector<ScalableText*> lines;
    for (ScalableText& t : m_Header)
    {
        lines.push_back(&t);
    }
    auto offsetY = [this](const ScalableText* t)
    {
        const SavedAnchor* saved = FindAnchor(t->object->GetComponent<Deki::ScreenAnchor>());
        return saved ? saved->offsetY : 0.0f;
    };
    std::ranges::sort(lines, std::ranges::greater{}, offsetY);

    // How far the lines above have pushed this one down.
    float below = 0.0f;
    for (ScalableText* t : lines)
    {
        Deki2D::TextComponent& text = t->Text();
        float f = 1.0f;
        if (t == lines.front())
        {
            t->SetScale(shortScreen ? 2 : 1);
            f = shortScreen ? 2.0f : 1.0f;
        }
        else
        {
            const int size = t->FontSize();
            const int target = shortScreen ? (size * 3) / 2 : size;
            if (t->ScaleTo(target) && size > 0)
            {
                f = static_cast<float>(target) / static_cast<float>(size);
            }
        }
        text.width = t->width * f;
        text.height = t->height * f;
        const float grow = t->CapHeight() * (f - 1.0f);

        auto* anchor = t->object->GetComponent<Deki::ScreenAnchor>();
        if (const SavedAnchor* saved = FindAnchor(anchor))
        {
            const float dx = text.align == Deki2D::TextAlign::Left ? t->width * (f - 1.0f) * 0.5f : 0.0f;
            anchor->offsetX = saved->offsetX + shift + dx;
            anchor->offsetY = saved->offsetY - below - grow * 0.5f;
        }
        below += grow;
    }
}

void SmallScreenLayout::MoveOtherAnchors(float shift)
{
    // Every other anchored object moves with the bar alone.
    for (const SavedAnchor& a : m_Anchors)
    {
        const Deki::Object* object = a.anchor->GetOwner();
        if (!Holds(m_Texts, object) && !Holds(m_Header, object))
        {
            a.anchor->offsetX = a.offsetX + (IsLeftPoint(a.point) ? shift : 0.0f);
        }
    }
}

const SavedAnchor* SmallScreenLayout::FindAnchor(const Deki::ScreenAnchor* anchor) const
{
    const auto found = std::ranges::find(m_Anchors, anchor, &SavedAnchor::anchor);
    return found != m_Anchors.end() ? &*found : nullptr;
}
