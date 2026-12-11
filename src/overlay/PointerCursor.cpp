#include "overlay/PointerCursor.h"

#include "common/CameraSearch.h"

#include "CameraComponent.h"

void PointerCursor::Start()
{
    // Where the pointer already is: it carries over from the last scene.
    if (DekiInput::IDekiInput* input = DekiInput::DekiInput::GetInput(source))
    {
        m_Have = input->GetPointerPosition(&m_X, &m_Y);
    }
    m_Listener = InputListener(
        [this](const DekiInput::InputEvent& event)
        {
            using enum DekiInput::InputEventType;
            const bool pointer = event.type == MouseMove || event.type == MouseButtonDown || event.type == MouseButtonUp;
            if (pointer && event.source && source == event.source)
            {
                m_X = event.x;
                m_Y = event.y;
                m_Have = true;
            }
        });
    Show(m_Have);
}

void PointerCursor::Update()
{
    Show(m_Have);
    if (!m_Have)
    {
        return;
    }
    DekiRendering::CameraComponent* camera = CameraSearch::RootSceneCamera();
    if (!camera)
    {
        return;
    }
    Deki::Engine& engine = Deki::Engine::GetInstance();
    float x = 0.0f;
    float y = 0.0f;
    camera->ScreenToWorld(static_cast<float>(m_X), static_cast<float>(m_Y), engine.GetScreenWidth(),
                          engine.GetScreenHeight(), x, y);
    GetOwner()->SetWorldPosition(x, y);
}

void PointerCursor::Show(bool visible)
{
    for (Deki::Object* child : GetOwner()->GetChildren())
    {
        if (child->IsActive() != visible)
        {
            child->SetActive(visible);
        }
    }
}
