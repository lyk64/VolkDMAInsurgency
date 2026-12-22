#pragma once

#include <array>
#include <cstdint>
#include <optional>

#include "VolkDMA/coroutine.hh"
#include "VolkMath/math.hh"
#include "core/math_aliases.hh"
#include "viewsetup.hh"

struct ScopeLens {
    uint8_t origin_index{};
    uint8_t align_index{};
    uint8_t glass_index{};
    Vector center;
    float half_width{};
    float half_height{};
};

struct ScopeView {
    float fov{};
    volk::math::Mat4x4f view_matrix;
    std::array<Vector, 4> lens_corners;
};

struct Scope {
    uint32_t address{};
    ScopeLens lens;
    float fov{};
    uint32_t m_pBones{};
    uint32_t m_iMostRecentModelBoneCounter{};
    matrix3x4_t origin_bone;
    matrix3x4_t align_bone;
    matrix3x4_t glass_bone;

    void gather_bones(volk::dma::Gather& g);

    [[nodiscard]] ScopeView view_from(const CViewSetup& view) const noexcept;
};

[[nodiscard]] volk::dma::ValueTask<std::optional<Scope>> read_scope(uint64_t client, uint32_t player);
