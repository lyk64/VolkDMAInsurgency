#pragma once

#include <array>
#include <cstdint>
#include <utility>

#include "VolkDMA/coroutine.hh"
#include "bones.hh"
#include "core/math_aliases.hh"
#include "matrix3x4.hh"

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
    int32_t m_iMaxHealth{};
    Vector m_vecViewOffset;
    Vector m_vecOrigin;
    LifeState m_lifeState{};
    uint32_t m_pBones{};
    std::array<matrix3x4_t, body_bone_count> body_bones;

    void gather(volk::dma::Gather& g);
    void gather_bones(volk::dma::Gather& g);

    [[nodiscard]] bool is_alive() const noexcept { return m_lifeState == LifeState::Alive && m_iHealth > 0; }
    [[nodiscard]] float health_fraction() const noexcept { return static_cast<float>(m_iHealth) / static_cast<float>(m_iMaxHealth); }
    [[nodiscard]] bool has_current_bones() const noexcept;
    [[nodiscard]] Vector bone_position(Bones bone) const noexcept { return body_bones[std::to_underlying(bone)].origin(); }
};
