#include "viewsetup.hh"

#include <cmath>

#include "core/offsets.hh"

void CViewSetup::gather(volk::dma::Gather& g, uint64_t address) {
    g.read(address + Offsets::CViewSetup::fov, &fov);
    g.read(address + Offsets::CViewSetup::origin, &origin);
    g.read(address + Offsets::CViewSetup::angles, &angles);
    g.read(address + Offsets::CViewSetup::m_flAspectRatio, &m_flAspectRatio);
}

volk::math::Mat4x4f CViewSetup::world_to_screen_matrix() const noexcept {
    using volk::math::angle::deg_to_rad;

    if (fov <= 0.0f) return {};

    const float sp = std::sin(deg_to_rad(angles.x));
    const float cp = std::cos(deg_to_rad(angles.x));
    const float sy = std::sin(deg_to_rad(angles.y));
    const float cy = std::cos(deg_to_rad(angles.y));
    const float sr = std::sin(deg_to_rad(angles.z));
    const float cr = std::cos(deg_to_rad(angles.z));

    const float scale = 1.0f / std::tan(deg_to_rad(fov * 0.5f));
    const Vector forward{ cp * cy, cp * sy, -sp };
    const Vector right = Vector{ cr * sy - sr * sp * cy, -sr * sp * sy - cr * cy, -sr * cp } * scale;
    const Vector up = Vector{ cr * sp * cy + sr * sy, cr * sp * sy - sr * cy, cr * cp } * (scale * m_flAspectRatio);

    return {
        { right.x, up.x, 0.0f, forward.x },
        { right.y, up.y, 0.0f, forward.y },
        { right.z, up.z, 0.0f, forward.z },
        { -right.dot(origin), -up.dot(origin), 0.0f, -forward.dot(origin) },
    };
}
