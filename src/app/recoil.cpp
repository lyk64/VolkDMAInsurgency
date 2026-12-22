#include "recoil.hh"

#include <algorithm>
#include <cmath>

#include "core/offsets.hh"

Recoil::Recoil(uint64_t client)
    : client(client),
      sensitivity(client + Offsets::Client::sensitivity),
      zoom_sensitivity(client + Offsets::Client::cl_zoom_sensitivity),
      scope_sensitivity(client + Offsets::Client::cl_zoom_sensitivity_scope) {}

void Recoil::gather(volk::dma::Gather& g, uint64_t player) {
    sensitivity.gather(g);
    zoom_sensitivity.gather(g);
    scope_sensitivity.gather(g);
    g.read(client + Offsets::Client::gHUD + Offsets::CHud::m_flMouseSensitivity, &zoomed_sensitivity);
    g.read(player + Offsets::C_BasePlayer::m_iDefaultFOV, &default_fov);
    g.read(player + Offsets::C_INSPlayer::recoil_kick_time, &kick_time);
    g.read(player + Offsets::C_INSPlayer::recoil_kick, &kick);
    g.read(player + Offsets::C_BasePlayer::m_aimPunchAngle, &aim_punch);
}

void Recoil::update(const C_INSPlayer& player, const CViewSetup& view, const std::optional<Scope>& scope, volk::hid::Mouse& mouse) {
    constexpr float kick_duration = 0.1f;
    constexpr float kick_scale = 1.9f;

    const float time_left = std::max(kick_time, 0.0f);
    const bool new_shot = time_left > last_kick_time;
    const float elapsed = (new_shot ? kick_duration : last_kick_time) - time_left;
    last_kick_time = time_left;

    const volk::math::Vec2f moved = aim_punch - last_aim_punch - kick * (elapsed / kick_duration * kick_scale);
    last_aim_punch = aim_punch;

    const float degrees = degrees_per_count(player, view, scope);
    if (!recoil_control || !(degrees > 0.0f)) return;

    pending += volk::math::Vec2f{ moved.y, -moved.x } / degrees;

    const volk::math::Vec2f whole{ std::round(pending.x), std::round(pending.y) };
    if (whole.x == 0.0f && whole.y == 0.0f) return;
    mouse.move(static_cast<int>(whole.x), static_cast<int>(whole.y));
    pending -= whole;
}

float Recoil::degrees_per_count(const C_INSPlayer& player, const CViewSetup& view, const std::optional<Scope>& scope) const {
    using namespace volk::math::angle;
    constexpr float m_yaw = 0.022f;

    const float degrees = m_yaw * (zoomed_sensitivity > 0.0f ? zoomed_sensitivity : sensitivity.value());
    if (!player.has_flag(PlayerFlags::Aiming) || default_fov <= 0) return degrees;
    if (scope) return degrees * scope->fov / static_cast<float>(default_fov) * scope_sensitivity.value();

    constexpr float base_aspect = 4.0f / 3.0f;
    const float fov = rad_to_deg(2.0f * std::atan(std::tan(deg_to_rad(view.fov * 0.5f)) * base_aspect / view.m_flAspectRatio));
    return degrees * fov / static_cast<float>(default_fov) * zoom_sensitivity.value();
}
