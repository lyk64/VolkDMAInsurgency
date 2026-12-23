#pragma once

#include <cstdint>
#include <span>
#include <string_view>
#include <unordered_set>
#include <vector>

#include "VolkDMA/coroutine.hh"
#include "core/math_aliases.hh"
#include "entitylist.hh"

struct Grenade {
    uint32_t address{};
    uint32_t handle{};
    uint32_t type{};
    bool is_smoke{};
    std::string_view name;

    uint32_t current_type{};
    bool m_bDormant{};
    Vector m_vecOrigin;
    float m_flSmokeSpawnTime{};

    void gather(volk::dma::Gather& g);

    [[nodiscard]] bool is_live() const noexcept { return current_type == type && !m_bDormant && m_flSmokeSpawnTime <= 0.0f; }
};

[[nodiscard]] std::string_view grenade_name(std::string_view model);

class GrenadeTracker {
public:
    [[nodiscard]] volk::dma::Task update(uint64_t client, std::span<const CEntInfo> slots);
    [[nodiscard]] const std::vector<Grenade>& tracked() const noexcept { return grenades; }

private:
    std::unordered_set<uint32_t> known;
    std::vector<Grenade> grenades;
};
