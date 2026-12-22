#pragma once

#include <cstdint>

#include "VolkDMA/coroutine.hh"
#include "VolkMath/math.hh"
#include "core/math_aliases.hh"

struct ViewAxes {
    Vector forward;
    Vector right;
    Vector up;
};

struct CViewSetup {
    float fov{};
    float fovViewmodel{};
    Vector origin;
    QAngle angles;
    float m_flAspectRatio{};

    void gather(volk::dma::Gather& g, uint64_t address);

    [[nodiscard]] ViewAxes axes() const noexcept;
    [[nodiscard]] volk::math::Mat4x4f world_to_screen_matrix() const noexcept;
};
