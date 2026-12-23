#include "brushentities.hh"

#include <algorithm>
#include <array>
#include <charconv>
#include <ranges>

#include "core/offsets.hh"
#include "entitylist.hh"

namespace {
    constexpr size_t no_brush_model = 0;

    [[nodiscard]] size_t brush_model_index(const std::array<char, 8>& name) {
        size_t index = no_brush_model;
        if (name.front() == '*') std::from_chars(name.data() + 1, name.data() + name.size(), index);
        return index;
    }

    [[nodiscard]] Vector to_local(const matrix3x4_t& frame, const Vector& point) noexcept {
        const Vector offset = point - frame.origin();
        return { offset.dot(frame.x_axis()), offset.dot(frame.y_axis()), offset.dot(frame.z_axis()) };
    }
}

bool BrushEntities::Entity::is_drawn() const noexcept {
    constexpr uint32_t EF_NODRAW = 0x20;
    const Vector x_axis = m_rgflCoordinateFrame.x_axis();
    const bool is_placed = x_axis.dot(x_axis) > 0.5f;
    return is_placed && !(m_fEffects & EF_NODRAW);
}

volk::dma::Task BrushEntities::update(uint64_t client) {
    constexpr size_t max_entities = 2048;

    struct NewEntity {
        uint32_t address{};
        uint32_t handle{};
        uint32_t m_pModel{};
        std::array<char, 8> model_name{};
    };

    const auto slots = co_await volk::dma::read_array<CEntInfo>(client + Offsets::Client::s_EntityList + Offsets::CBaseEntityList::m_EntPtrArray, max_entities);
    const auto handle_at = [&](size_t index) { return make_handle(static_cast<uint32_t>(index), slots[index].m_SerialNumber); };

    std::vector<NewEntity> new_entities;
    for (size_t index = 0; index < slots.size(); ++index) {
        if (slots[index].m_pEntity && !known_models.contains(handle_at(index))) new_entities.push_back({ .address = slots[index].m_pEntity, .handle = handle_at(index) });
    }
    {
        volk::dma::Gather g;
        for (NewEntity& entity : new_entities) g.read(entity.address + Offsets::C_BaseEntity::m_pModel, &entity.m_pModel);
        co_await g;
    }
    std::erase_if(new_entities, [](const NewEntity& entity) { return !entity.m_pModel; });
    {
        volk::dma::Gather g;
        for (NewEntity& entity : new_entities) g.read(entity.m_pModel + Offsets::model_t::name, &entity.model_name);
        co_await g;
    }
    std::erase_if(new_entities, [](const NewEntity& entity) { return !entity.model_name.front(); });
    for (const NewEntity& entity : new_entities) known_models[entity.handle] = brush_model_index(entity.model_name);

    std::vector<Entity> current;
    for (size_t index = 0; index < slots.size(); ++index) {
        if (!slots[index].m_pEntity) continue;
        const auto known = known_models.find(handle_at(index));
        if (known != known_models.end() && known->second != no_brush_model) current.push_back({ .address = slots[index].m_pEntity, .model = known->second });
    }
    {
        volk::dma::Gather g;
        for (Entity& entity : current) {
            g.read(entity.address + Offsets::C_BaseEntity::m_fEffects, &entity.m_fEffects);
            g.read(entity.address + Offsets::C_BaseEntity::m_rgflCoordinateFrame, &entity.m_rgflCoordinateFrame);
        }
        co_await g;
    }
    std::erase_if(current, [](const Entity& entity) { return !entity.is_drawn(); });
    entities = std::move(current);
}

bool BrushEntities::blocks(const WorldCollision& world, const Vector& from, const Vector& to) const {
    return std::ranges::any_of(entities, [&](const Entity& entity) {
        return world.model_blocks(entity.model, to_local(entity.m_rgflCoordinateFrame, from), to_local(entity.m_rgflCoordinateFrame, to));
    });
}
