#pragma once

#include <array>
#include <cstdint>
#include <optional>
#include <vector>

#include "VolkDMA/coroutine.hh"
#include "core/math_aliases.hh"
#include "triangletree.hh"

struct cplane_t {
    Vector normal;
    float dist{};
    uint8_t type{};
    uint8_t signbits{};
    uint16_t pad{};
};
static_assert(sizeof(cplane_t) == 0x14);

struct cnode_t {
    uint32_t plane{};
    std::array<int32_t, 2> children{};
};
static_assert(sizeof(cnode_t) == 0xC);

struct cleaf_t {
    int32_t contents{};
    int16_t cluster{};
    uint16_t area_flags{};
    uint16_t firstleafbrush{};
    uint16_t numleafbrushes{};
    uint16_t dispListStart{};
    uint16_t dispCount{};
};
static_assert(sizeof(cleaf_t) == 0x10);

struct cbrush_t {
    static constexpr uint16_t box = 0xFFFF;

    uint32_t contents{};
    uint16_t numsides{};
    uint16_t firstbrushside{};
};
static_assert(sizeof(cbrush_t) == 0x8);

struct cbrushside_t {
    uint32_t plane{};
    uint16_t surfaceIndex{};
    uint16_t flags{};
};
static_assert(sizeof(cbrushside_t) == 0x8);

struct cboxbrush_t {
    Vector mins;
    float mins_pad{};
    Vector maxs;
    float maxs_pad{};
    std::array<uint16_t, 6> surfaceIndex{};
    std::array<uint16_t, 2> thinMask{};
};
static_assert(sizeof(cboxbrush_t) == 0x30);

struct cmodel_t {
    Vector mins;
    Vector maxs;
    Vector origin;
    int32_t headnode{};
    std::array<uint32_t, 4> vcollisionData{};
};
static_assert(sizeof(cmodel_t) == 0x38);

struct csurface_t {
    uint32_t name{};
    uint16_t surfaceProps{};
    uint16_t flags{};
};
static_assert(sizeof(csurface_t) == 0x8);

struct WorldCollision {
    uint32_t planes_address{};
    std::vector<cplane_t> planes;
    std::vector<cnode_t> nodes;
    std::vector<cleaf_t> leafs;
    std::vector<uint16_t> leafbrushes;
    std::vector<cbrush_t> brushes;
    std::vector<cbrushside_t> brushsides;
    std::vector<cboxbrush_t> boxbrushes;
    std::vector<cmodel_t> models;
    std::vector<csurface_t> surfaces;
    TriangleTree terrain;
    TriangleTree props;

    [[nodiscard]] bool is_valid() const;
    [[nodiscard]] bool blocks(const Vector& from, const Vector& to) const;
    [[nodiscard]] bool model_blocks(size_t index, const Vector& from, const Vector& to) const;
    void ignore_undrawn_brushes();
};

[[nodiscard]] volk::dma::ValueTask<std::optional<WorldCollision>> read_world_collision(uint64_t engine, uint64_t datacache);
