#pragma once

#include "core/math_aliases.hh"

struct matrix3x4_t {
    float m_flMatVal[3][4]{};

    [[nodiscard]] constexpr Vector axis(int column) const noexcept { return { m_flMatVal[0][column], m_flMatVal[1][column], m_flMatVal[2][column] }; }
    [[nodiscard]] constexpr Vector origin() const noexcept { return { m_flMatVal[0][3], m_flMatVal[1][3], m_flMatVal[2][3] }; }
};
static_assert(sizeof(matrix3x4_t) == 0x30);
