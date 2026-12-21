#include "app/session.hh"
#include <imgui.h>
#include "VolkDMAOverlay/menu.hh"
#include "VolkDMAOverlay/overlay.hh"

namespace {
    void render_players(const Session& session) {
        constexpr float meters_per_unit = 0.0254f;

        const auto players = session.players.load();
        if (!players || !players->local) {
            ImGui::TextUnformatted("Not in a game.");
            return;
        }

        const C_INSPlayer& local = *players->local;
        ImGui::Text("Health: %d", local.m_iHealth);
        ImGui::Text("Team: %d", local.m_iTeamNum);
        ImGui::Text("Position: %.1f, %.1f, %.1f", local.m_vecOrigin.x, local.m_vecOrigin.y, local.m_vecOrigin.z);

        ImGui::SeparatorText("Players");
        for (const C_INSPlayer& player : players->others) {
            const char* side = player.m_iTeamNum == local.m_iTeamNum ? "Friendly" : "Enemy";
            ImGui::Text("%s, %d health, %.0f m", side, player.m_iHealth, player.m_vecOrigin.distance(local.m_vecOrigin) * meters_per_unit);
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

        if (auto window = menu.begin()) {
            if (session)
                render_players(*session);
            else
                ImGui::TextUnformatted("Waiting for Insurgency...");
        }
    }

    return 0;
}
