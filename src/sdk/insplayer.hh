#pragma once

#include <cstdint>

#include "VolkDMA/coroutine.hh"
#include "core/math_aliases.hh"

enum class LifeState : uint8_t {
    Alive = 0,
    Dying = 1,
    Dead = 2,
    Respawnable = 3,
    DiscardBody = 4,
};

struct C_INSPlayer {
    uint32_t address{};

    bool m_bDormant{};
    int32_t m_iTeamNum{};
    int32_t m_iHealth{};
    Vector m_vecOrigin;
    LifeState m_lifeState{};

    void gather(volk::dma::Gather& g);

    [[nodiscard]] bool is_alive() const noexcept { return m_lifeState == LifeState::Alive && m_iHealth > 0; }
};
