#include "config.hh"

#include <string_view>
#include <tuple>

#include "VolkDMAOverlay/overlay.hh"
#include "VolkDMAOverlay/settings.hh"

namespace {
    constexpr auto esp_group = volk::config::Group{ "Esp", &Config::esp, std::tuple{
        volk::config::Field{ "Enemies", &Config::Esp::enemies },
        volk::config::Field{ "EnemyColor", &Config::Esp::enemy_color },
        volk::config::Field{ "Visibility", &Config::Esp::visibility },
        volk::config::Field{ "VisibleColor", &Config::Esp::visible_color },
        volk::config::Field{ "Teammates", &Config::Esp::teammates },
        volk::config::Field{ "TeammateColor", &Config::Esp::teammate_color },
        volk::config::Field{ "Box", &Config::Esp::box },
        volk::config::Field{ "BoxStyle", &Config::Esp::box_style },
        volk::config::Field{ "Skeleton", &Config::Esp::skeleton },
        volk::config::Field{ "HealthBar", &Config::Esp::health_bar },
        volk::config::Field{ "Name", &Config::Esp::name },
        volk::config::Field{ "Distance", &Config::Esp::distance },
        volk::config::Field{ "Weapon", &Config::Esp::weapon },
        volk::config::Field{ "FovArrows", &Config::Esp::fov_arrows },
        volk::config::Field{ "Scope", &Config::Esp::scope },
        volk::config::Field{ "Grenades", &Config::Esp::grenades },
        volk::config::Field{ "GrenadeColor", &Config::Esp::grenade_color },
    } };

    constexpr auto recoil_group = volk::config::Group{ "Recoil", &Config::recoil, std::tuple{
        volk::config::Field{ "Enabled", &Config::Recoil::enabled },
    } };
}

void register_config(volk::overlay::Overlay& overlay, Config& config) {
    overlay.add_settings(
        [&config](std::string_view group, std::string_view line) { volk::config::read_grouped(group, line, config, esp_group, recoil_group); },
        [&config](volk::config::DocumentWriter& out) { volk::config::write_grouped(out, config, esp_group, recoil_group); });
}
