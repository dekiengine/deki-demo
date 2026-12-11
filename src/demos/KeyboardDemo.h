#pragma once

#include "common/InputListener.h"

#include <deki/Engine.h>
#include <deki/reflection/ObjectRef.h>

#include "ButtonComponent.h"
#include "TextComponent.h"

#include <cstdint>
#include <string>
#include <string_view>

// Shows what is typed on the keyboard: the T-Deck's, or a desktop's. Two
// buttons dim and brighten the keyboard's backlight, where it has one.
DEKI_CATEGORY("Demo")
DEKI_DESCRIPTION("Shows what is typed on the keyboard, and the last key pressed.")
class KeyboardDemo : public Deki::Component
{
public:
    DEKI_EXPORT
    DEKI_TOOLTIP("Where the typed text goes.")
    Deki::ObjectRef<Deki2D::TextComponent> typed;

    DEKI_EXPORT
    DEKI_TOOLTIP("Where the last key is described.")
    Deki::ObjectRef<Deki2D::TextComponent> lastKey;

    DEKI_EXPORT DEKI_SLIDER(20, 300)
    int32_t maxCharacters = 120;

    DEKI_EXPORT
    DEKI_TOOLTIP("Dims the keyboard's backlight a step.")
    Deki::ObjectRef<Deki2D::ButtonComponent> lightDown;

    DEKI_EXPORT
    DEKI_TOOLTIP("Brightens the keyboard's backlight a step.")
    Deki::ObjectRef<Deki2D::ButtonComponent> lightUp;

    DEKI_EXPORT
    DEKI_TOOLTIP("Shows the backlight level.")
    Deki::ObjectRef<Deki2D::TextComponent> lightLevel;

    KeyboardDemo() = default;

    void Start() override;
    void Update() override;

private:
    InputListener m_Listener;
    std::string m_Text;
    float m_BlinkMs = 0.0f;
    bool m_CaretOn = true;

    void OnKey(uint32_t key, uint32_t character, std::string_view source);
    void StepLight(int direction);
    void RefreshLight();
    void Refresh();
};
