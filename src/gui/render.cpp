#include "app/recoil.hh"
#include "app/session.hh"
#include "VolkHIDComms/hidcomms.hh"
#include "config.hh"
#include "draw.hh"
#include <algorithm>
#include <format>
#include <optional>
#include <ranges>
#include <imgui.h>
#include "VolkDMAOverlay/draw.hh"
#include "VolkDMAOverlay/menu.hh"
#include "VolkDMAOverlay/overlay.hh"
#include "VolkDMAOverlay/widgets.hh"

namespace {
    void render_esp(Config::Esp& esp) {
        using namespace volk::overlay;

        widgets::toggle("Enemies", esp.enemies, { .color = &esp.enemy_color });
        widgets::toggle("Visible enemies", esp.visibility, { .color = &esp.visible_color });
        widgets::toggle("Teammates", esp.teammates, { .color = &esp.teammate_color });

        ImGui::Separator();
        widgets::toggle("Box", esp.box);
        ImGui::BeginDisabled(!esp.box);
        ImGui::SameLine();
        widgets::radio("2D", esp.box_style, BoxStyle::Box2D);
        ImGui::SameLine();
        widgets::radio("3D", esp.box_style, BoxStyle::Box3D);
        ImGui::EndDisabled();
        widgets::toggle("Skeleton", esp.skeleton);
        widgets::toggle("Health bar", esp.health_bar);
        widgets::toggle("Name", esp.name);
        widgets::toggle("Distance", esp.distance);
        widgets::toggle("Weapon", esp.weapon);
        widgets::toggle("FOV arrows", esp.fov_arrows);
        widgets::toggle("Draw inside scopes", esp.scope);

        ImGui::Separator();
        widgets::toggle("Grenades", esp.grenades, { .color = &esp.grenade_color });
    }

    void render_mouse(volk::hid::Mouse& mouse, Config::Recoil& recoil) {
        if (mouse.is_connecting()) {
            ImGui::TextUnformatted("Mouse: connecting...");
        }
        else if (mouse.device().empty()) {
            ImGui::TextUnformatted("Mouse: not connected");
            ImGui::SameLine();
            if (ImGui::Button("Connect")) mouse.connect();
        }
        else {
            ImGui::Text("Mouse: %s", mouse.device().c_str());
            ImGui::SameLine();
            if (ImGui::Button("Test")) mouse.move(100, 0);
        }

        volk::overlay::widgets::toggle("Recoil control", recoil.enabled);
    }

    float distance_in_meters(const Vector& from, const Vector& to) {
        constexpr float meters_per_unit = 0.0254f;
        return from.distance(to) * meters_per_unit;
    }

    void render_players(const Snapshot& snapshot) {
        if (!snapshot.local_player) {
            ImGui::TextUnformatted("Not in a game.");
            return;
        }

        const C_INSPlayer& local = *snapshot.local_player;
        ImGui::Text("Health: %d", local.m_iHealth);
        ImGui::Text("Team: %d", local.m_iTeamNum);
        ImGui::Text("Position: %.1f, %.1f, %.1f", local.m_vecOrigin.x, local.m_vecOrigin.y, local.m_vecOrigin.z);

        if (snapshot.scope) ImGui::Text("Scope FOV: %.0f", snapshot.scope->fov);

        ImGui::SeparatorText("Players");
        for (const C_INSPlayer& player : snapshot.players) {
            const char* side = player.m_iTeamNum == local.m_iTeamNum ? "Friendly" : "Enemy";
            ImGui::Text("%s: %s, %d health, %.0f m", side, player.name.c_str(), player.m_iHealth, distance_in_meters(local.m_vecOrigin, player.m_vecOrigin));
        }
    }

    using Bounds2D = volk::math::geometry::Bounds2D<float>;

    bool in_lens(const Bounds2D& lens, const volk::math::Vec2f& point) {
        const auto center = (lens.min + lens.max) * 0.5f;
        const auto radius = (lens.max - lens.min) * 0.5f;
        const float x = (point.x - center.x) / radius.x;
        const float y = (point.y - center.y) / radius.y;
        return x * x + y * y < 1.0f;
    }

    bool touches_lens(const Bounds2D& lens, const Bounds2D& bounds) {
        const auto center = (lens.min + lens.max) * 0.5f;
        return in_lens(lens, { std::clamp(center.x, bounds.min.x, bounds.max.x), std::clamp(center.y, bounds.min.y, bounds.max.y) });
    }

    void draw_labels(ImDrawList* draw_list, const Bounds2D& bounds, const C_INSPlayer& player, float distance, const Config::Esp& esp, ImU32 color) {
        constexpr float gap = 4.0f;

        ImVec2 anchor{ (bounds.min.x + bounds.max.x) * 0.5f, bounds.min.y - gap };
        if (esp.distance) anchor.y = volk::overlay::draw::label(draw_list, anchor, std::format("{:.0f}m", distance), color);
        if (esp.name && !player.name.empty()) volk::overlay::draw::label(draw_list, anchor, player.name, color);
    }

    void draw_weapon(ImDrawList* draw_list, const Bounds2D& bounds, const C_INSPlayer& player, ImU32 color) {
        constexpr float gap = 4.0f;

        if (player.weapon.empty()) return;
        const ImVec2 anchor{ (bounds.min.x + bounds.max.x) * 0.5f, bounds.max.y + gap };
        volk::overlay::draw::label(draw_list, anchor, player.weapon, color, volk::overlay::draw::Side::Below);
    }

    struct PlayerColors {
        ImU32 hidden{};
        ImU32 visible{};
    };

    [[nodiscard]] PlayerColors colors_for(bool teammate, const Config::Esp& esp) {
        const ImU32 hidden = ImGui::ColorConvertFloat4ToU32(teammate ? esp.teammate_color : esp.enemy_color);
        const bool shows_visibility = !teammate && esp.visibility;
        return { .hidden = hidden, .visible = shows_visibility ? ImGui::ColorConvertFloat4ToU32(esp.visible_color) : hidden };
    }

    [[nodiscard]] ImU32 color_of(const C_INSPlayer& player, const PlayerColors& colors) {
        return player.is_visible() ? colors.visible : colors.hidden;
    }

    void draw_player(ImDrawList* draw_list, const volk::math::Mat4x4f& view_matrix, const C_INSPlayer& player, const std::optional<Bounds2D>& bounds, float distance, const Config::Esp& esp, const PlayerColors& colors) {
        const ImU32 color = color_of(player, colors);
        if (esp.box && esp.box_style == BoxStyle::Box3D) {
            if (const auto corners = draw::player_corners(view_matrix, player)) {
                Bounds2D bottom_face;
                for (const auto& corner : *corners | std::views::take(4)) bottom_face.expand(corner);
                Bounds2D top_face;
                for (const auto& corner : *corners | std::views::drop(4)) top_face.expand(corner);
                volk::overlay::draw::box_3d(draw_list, *corners, color);
                if (esp.health_bar) draw::player_health_bar_3d(draw_list, *corners, player);
                draw_labels(draw_list, top_face, player, distance, esp, color);
                if (esp.weapon) draw_weapon(draw_list, bottom_face, player, color);
            }
        }
        else if (bounds) {
            if (esp.box) volk::overlay::draw::box(draw_list, *bounds, color);
            if (esp.health_bar) draw::player_health_bar(draw_list, *bounds, player);
            draw_labels(draw_list, *bounds, player, distance, esp, color);
            if (esp.weapon) draw_weapon(draw_list, *bounds, player, color);
        }
        if (esp.skeleton) draw::player_skeleton(draw_list, view_matrix, player, colors.hidden, colors.visible);
    }

    void draw_players(const Snapshot& snapshot, const Config::Esp& esp) {
        if (!snapshot.local_player) return;

        const C_INSPlayer& local = *snapshot.local_player;
        ImDrawList* draw_list = ImGui::GetForegroundDrawList();
        const auto lens = esp.scope && snapshot.scope ? draw::lens_bounds(snapshot.view_matrix, *snapshot.scope) : std::nullopt;
        for (const C_INSPlayer& player : snapshot.players) {
            const bool teammate = player.m_iTeamNum == local.m_iTeamNum;
            if (!(teammate ? esp.teammates : esp.enemies)) continue;

            const PlayerColors colors = colors_for(teammate, esp);
            const float distance = distance_in_meters(local.m_vecOrigin, player.m_vecOrigin);
            const auto bounds = draw::player_bounds(snapshot.view_matrix, player);
            const bool behind_lens = lens && bounds && in_lens(*lens, (bounds->min + bounds->max) * 0.5f);
            if (!behind_lens)
                draw_player(draw_list, snapshot.view_matrix, player, bounds, distance, esp, colors);

            if (lens) {
                const auto zoomed = draw::player_bounds(snapshot.scope->view_matrix, player);
                if (zoomed && touches_lens(*lens, *zoomed)) {
                    draw_list->PushClipRect({ lens->min.x, lens->min.y }, { lens->max.x, lens->max.y }, true);
                    draw_player(draw_list, snapshot.scope->view_matrix, player, zoomed, distance, esp, colors);
                    draw_list->PopClipRect();
                }
            }
            if (esp.fov_arrows) draw::player_fov_arrow(draw_list, snapshot.view, snapshot.view_matrix, player, color_of(player, colors));
        }
    }

    void draw_grenades(const Snapshot& snapshot, const Config::Esp& esp) {
        if (!esp.grenades || !snapshot.local_player) return;

        const ImU32 color = ImGui::ColorConvertFloat4ToU32(esp.grenade_color);
        for (const Grenade& grenade : snapshot.grenades) {
            const float distance = distance_in_meters(snapshot.local_player->m_vecOrigin, grenade.m_vecOrigin);
            draw::grenade(ImGui::GetForegroundDrawList(), snapshot.view_matrix, grenade, distance, color);
        }
    }
}

int render(const char* app_name, volk::hid::Mouse& mouse) {
    Config config;
    volk::overlay::Overlay overlay;
    if (!overlay.init(app_name))
        return 1;

    register_config(overlay, config);

    volk::overlay::Menu menu{ app_name };

    while (auto frame = overlay.next_frame()) {
        const auto session = current_session.load();
        const auto snapshot = session ? session->snapshot.load() : nullptr;

        if (auto window = menu.begin()) {
            if (auto bar = window.tabs()) {
                if (auto tab = bar.tab("ESP")) render_esp(config.esp);
                if (auto tab = bar.tab("Mouse")) render_mouse(mouse, config.recoil);
                if (auto tab = bar.tab("Players")) {
                    if (snapshot)
                        render_players(*snapshot);
                    else
                        ImGui::TextUnformatted("Waiting for Insurgency...");
                }
            }
        }

        recoil_control = config.recoil.enabled;
        if (snapshot) {
            draw_players(*snapshot, config.esp);
            draw_grenades(*snapshot, config.esp);
        }
    }

    return 0;
}
