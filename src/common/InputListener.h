#pragma once

#include "DekiInput.h"

#include <cstddef>
#include <utility>

// An input event callback that stays registered for as long as this lives.
// A component keeps one as a member, so a callback that points at the
// component never outlives it.
class InputListener
{
public:
    InputListener() = default;

    explicit InputListener(const DekiInput::InputEventCallback& callback)
        : m_Id(DekiInput::DekiInput::RegisterEventCallback(callback))
    {
    }

    ~InputListener() { Reset(); }

    InputListener(const InputListener&) = delete;
    InputListener& operator=(const InputListener&) = delete;

    InputListener(InputListener&& other) noexcept : m_Id(std::exchange(other.m_Id, 0)) {}

    InputListener& operator=(InputListener&& other) noexcept
    {
        if (this != &other)
        {
            Reset();
            m_Id = std::exchange(other.m_Id, 0);
        }
        return *this;
    }

    void Reset()
    {
        if (m_Id != 0)
        {
            DekiInput::DekiInput::UnregisterEventCallback(std::exchange(m_Id, 0));
        }
    }

private:
    // RegisterEventCallback never hands out 0, so 0 means none.
    size_t m_Id = 0;
};
