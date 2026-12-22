#include "viewsetup.hh"

#include <cmath>

#include "core/offsets.hh"

void CViewSetup::gather(volk::dma::Gather& g, uint64_t address) {
    g.read(address + Offsets::CViewSetup::fov, &fov);
    g.read(address + Offsets::CViewSetup::fovViewmodel, &fovViewmodel);
    g.read(address + Offsets::CViewSetup::origin, &origin);
    g.read(address + Offsets::CViewSetup::angles, &angles);
    g.read(address + Offsets::CViewSetup::m_flAspectRatio, &m_flAspectRatio);
}

ViewAxes CViewSetup::axes() const noexcept {
    using volk::math::angle::deg_to_rad;

    const float sp = std::sin(deg_to_rad(angles.x));
    const float cp = std::cos(deg_to_rad(angles.x));
    const float sy = std::sin(deg_to_rad(angles.y));
    const float cy = std::cos(deg_to_rad(angles.y));
    const float sr = std::sin(deg_to_rad(angles.z));
    const float cr = std::cos(deg_to_rad(angles.z));

    return {
        .forward = { cp * cy, cp * sy, -sp },
        .right = { cr * sy - sr * sp * cy, -sr * sp * sy - cr * cy, -sr * cp },
        .up = { cr * sp * cy + sr * sy, cr * sp * sy - sr * cy, cr * cp },
    };
}

volk::math::Mat4x4f CViewSetup::world_to_screen_matrix() const noexcept {
    if (fov <= 0.0f) return {};

    const auto [forward, right, up] = axes();
    return volk::math::projection::view_projection(origin, forward, right, up, fov, m_flAspectRatio);
}
