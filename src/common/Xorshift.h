#pragma once

#include <cstdint>

// xorshift32: a tiny random sequence that comes out the same on every chip
// and compiler, so a seed always gives the same result.
class Xorshift32
{
public:
    explicit Xorshift32(uint32_t seed = 1) : m_State(seed) {}

    uint32_t Next()
    {
        m_State ^= m_State << 13;
        m_State ^= m_State >> 17;
        m_State ^= m_State << 5;
        return m_State;
    }

    // From 0 up to, but not including, 1.
    float Next01() { return static_cast<float>(Next() >> 8) * (1.0f / 16777216.0f); }

private:
    uint32_t m_State;
};
