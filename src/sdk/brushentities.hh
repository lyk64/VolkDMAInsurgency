#pragma once

#include <cstdint>
#include <span>
#include <unordered_map>
#include <vector>

#include "VolkDMA/coroutine.hh"
#include "core/math_aliases.hh"
#include "entitylist.hh"
#include "worldcollision.hh"

class BrushEntities {
public:
    [[nodiscard]] volk::dma::Task update(std::span<const CEntInfo> slots);
    [[nodiscard]] bool blocks(const WorldCollision& world, const Vector& from, const Vector& to) const;

private:
    struct Entity {
        uint32_t address{};
        size_t model{};
        uint32_t m_fEffects{};
        matrix3x4_t m_rgflCoordinateFrame;

        [[nodiscard]] bool is_drawn() const noexcept;
    };

    std::unordered_map<uint32_t, size_t> known_models;
    std::vector<Entity> entities;
};
