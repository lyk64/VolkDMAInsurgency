#pragma once

#include <array>
#include <bitset>
#include <cstdint>
#include <string>
#include <utility>

#include "VolkDMA/coroutine.hh"
#include "bones.hh"
#include "core/math_aliases.hh"
#include "entitylist.hh"

enum class LifeState : uint8_t {
    Alive = 0,
    Dying = 1,
    Dead = 2,
    Respawnable = 3,
    DiscardBody = 4,
};

enum class PlayerFlags : uint32_t {
    Aiming = 1 << 0,
    BipodDeployed = 1 << 1,
};

enum class ObserverMode : int32_t {
    None = 0,
    Roaming = 6,
};

using BoneSet = std::bitset<body_bone_count>;

struct C_INSPlayer {
    uint32_t address{};
    uint32_t handle{};

    bool m_bDormant{};
    int32_t m_iTeamNum{};
    int32_t m_iHealth{};
    int32_t m_iMaxHealth{};
    uint32_t m_iPlayerFlags{};
    ObserverMode m_iObserverMode{};
    uint32_t m_hObserverTarget{};
    uint32_t m_hActiveWeapon{ invalid_handle };
    Vector m_vecViewOffset;
    Vector m_vecOrigin;
    LifeState m_lifeState{};
    uint32_t m_pBones{};
    std::array<matrix3x4_t, body_bone_count> body_bones;
    std::string name;
    std::string weapon;
    BoneSet visible_bones;

    void gather(volk::dma::Gather& g);
    void gather_bones(volk::dma::Gather& g);

    [[nodiscard]] bool is_alive() const noexcept { return m_lifeState == LifeState::Alive && m_iHealth > 0; }
    [[nodiscard]] bool has_flag(PlayerFlags flag) const noexcept { return (m_iPlayerFlags & std::to_underlying(flag)) != 0; }
    [[nodiscard]] bool is_aiming() const noexcept { return has_flag(PlayerFlags::Aiming) || has_flag(PlayerFlags::BipodDeployed); }
    [[nodiscard]] bool is_watching(const C_INSPlayer& other) const noexcept { return m_iObserverMode != ObserverMode::None && m_iObserverMode != ObserverMode::Roaming && m_hObserverTarget == other.handle; }
    [[nodiscard]] float health_fraction() const noexcept { return static_cast<float>(m_iHealth) / static_cast<float>(m_iMaxHealth); }
    [[nodiscard]] bool has_current_bones() const noexcept;
    [[nodiscard]] bool is_visible() const noexcept { return visible_bones.any(); }
    [[nodiscard]] bool is_visible(Bones bone) const noexcept { return visible_bones[std::to_underlying(bone)]; }
    [[nodiscard]] Vector bone_position(Bones bone) const noexcept { return body_bones[std::to_underlying(bone)].origin(); }
};
