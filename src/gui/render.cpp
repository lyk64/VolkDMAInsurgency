#include "app/recoil.hh"
#include "app/session.hh"
#include "VolkHIDComms/hidcomms.hh"
#include "draw.hh"
#include <algorithm>
#include <optional>
#include <ranges>
#include <imgui.h>
#include "VolkDMAOverlay/draw.hh"
#include "VolkDMAOverlay/menu.hh"
#include "VolkDMAOverlay/overlay.hh"

namespace {
    enum class BoxStyle {
        Box2D,
        Box3D,
    };

    void render_box_style(BoxStyle& style) {
        if (ImGui::RadioButton("2D box", style == BoxStyle::Box2D)) style = BoxStyle::Box2D;
        ImGui::SameLine();
        if (ImGui::RadioButton("3D box", style == BoxStyle::Box3D)) style = BoxStyle::Box3D;
    }

    void render_mouse(volk::hid::Mouse& mouse) {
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

        bool enabled = recoil_control;
        if (ImGui::Checkbox("Recoil control", &enabled)) recoil_control = enabled;
    }

    float distance_in_meters(const C_INSPlayer& from, const C_INSPlayer& to) {
        constexpr float meters_per_unit = 0.0254f;
        return from.m_vecOrigin.distance(to.m_vecOrigin) * meters_per_unit;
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
            ImGui::Text("%s, %d health, %.0f m", side, player.m_iHealth, distance_in_meters(local, player));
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

    void draw_player(ImDrawList* draw_list, const volk::math::Mat4x4f& view_matrix, const C_INSPlayer& player, const std::optional<Bounds2D>& bounds, float distance, BoxStyle box_style, ImU32 color) {
        if (box_style == BoxStyle::Box3D) {
            if (const auto corners = draw::player_corners(view_matrix, player)) {
                Bounds2D top_face;
                for (const auto& corner : *corners | std::views::drop(4)) top_face.expand(corner);
                volk::overlay::draw::box_3d(draw_list, *corners, color);
                draw::player_health_bar_3d(draw_list, *corners, player);
                draw::player_distance(draw_list, top_face, distance, color);
            }
        }
        else if (bounds) {
            volk::overlay::draw::box(draw_list, *bounds, color);
            draw::player_health_bar(draw_list, *bounds, player);
            draw::player_distance(draw_list, *bounds, distance, color);
        }
        draw::player_skeleton(draw_list, view_matrix, player, color);
    }

    void draw_players(const Snapshot& snapshot, BoxStyle box_style) {
        if (!snapshot.local_player) return;

        const C_INSPlayer& local = *snapshot.local_player;
        ImDrawList* draw_list = ImGui::GetForegroundDrawList();
        const auto lens = snapshot.scope ? draw::lens_bounds(snapshot.view_matrix, *snapshot.scope) : std::nullopt;
        for (const C_INSPlayer& player : snapshot.players) {
            const bool friendly = player.m_iTeamNum == local.m_iTeamNum;
            const ImU32 color = friendly ? IM_COL32(0, 255, 0, 255) : IM_COL32(255, 0, 0, 255);
            const float distance = distance_in_meters(local, player);
            const auto bounds = draw::player_bounds(snapshot.view_matrix, player);
            const bool behind_lens = lens && bounds && in_lens(*lens, (bounds->min + bounds->max) * 0.5f);
            if (!behind_lens)
                draw_player(draw_list, snapshot.view_matrix, player, bounds, distance, box_style, color);

            if (lens) {
                const auto zoomed = draw::player_bounds(snapshot.scope->view_matrix, player);
                if (zoomed && touches_lens(*lens, *zoomed)) {
                    draw_list->PushClipRect({ lens->min.x, lens->min.y }, { lens->max.x, lens->max.y }, true);
                    draw_player(draw_list, snapshot.scope->view_matrix, player, zoomed, distance, box_style, color);
                    draw_list->PopClipRect();
                }
            }
            draw::player_fov_arrow(draw_list, snapshot.view, snapshot.view_matrix, player, color);
        }
    }
}

int render(const char* app_name, volk::hid::Mouse& mouse) {
    volk::overlay::Overlay overlay;
    if (!overlay.init(app_name))
        return 1;

    volk::overlay::Menu menu{ app_name };
    BoxStyle box_style{};

    while (auto frame = overlay.next_frame()) {
        const auto session = current_session.load();
        const auto snapshot = session ? session->snapshot.load() : nullptr;

        if (auto window = menu.begin()) {
            render_box_style(box_style);
            render_mouse(mouse);
            if (snapshot)
                render_players(*snapshot);
            else
                ImGui::TextUnformatted("Waiting for Insurgency...");
        }

        if (snapshot)
            draw_players(*snapshot, box_style);
    }

    return 0;
}
