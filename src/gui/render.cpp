#include "app/session.hh"
#include "draw.hh"
#include <imgui.h>
#include "VolkDMAOverlay/menu.hh"
#include "VolkDMAOverlay/overlay.hh"

namespace {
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

        ImGui::SeparatorText("Players");
        for (const C_INSPlayer& player : snapshot.players) {
            const char* side = player.m_iTeamNum == local.m_iTeamNum ? "Friendly" : "Enemy";
            ImGui::Text("%s, %d health, %.0f m", side, player.m_iHealth, distance_in_meters(local, player));
        }
    }

    void draw_players(const Snapshot& snapshot) {
        if (!snapshot.local_player) return;

        const C_INSPlayer& local = *snapshot.local_player;
        ImDrawList* draw_list = ImGui::GetForegroundDrawList();
        for (const C_INSPlayer& player : snapshot.players) {
            const bool friendly = player.m_iTeamNum == local.m_iTeamNum;
            const ImU32 color = friendly ? IM_COL32(0, 255, 0, 255) : IM_COL32(255, 0, 0, 255);
            if (const auto bounds = draw::player_bounds(snapshot.view_matrix, player)) {
                draw::player_box(draw_list, *bounds, color);
                draw::player_health_bar(draw_list, *bounds, player);
                draw::player_distance(draw_list, *bounds, distance_in_meters(local, player), color);
            }
            draw::player_skeleton(draw_list, snapshot.view_matrix, player, color);
            draw::player_fov_arrow(draw_list, snapshot.view, snapshot.view_matrix, player, color);
        }
    }
}

int render(const char* app_name) {
    volk::overlay::Overlay overlay;
    if (!overlay.init(app_name))
        return 1;

    volk::overlay::Menu menu{ app_name };

    while (auto frame = overlay.next_frame()) {
        const auto session = current_session.load();
        const auto snapshot = session ? session->snapshot.load() : nullptr;

        if (auto window = menu.begin()) {
            if (snapshot)
                render_players(*snapshot);
            else
                ImGui::TextUnformatted("Waiting for Insurgency...");
        }

        if (snapshot)
            draw_players(*snapshot);
    }

    return 0;
}
