#include "core/offsets.hh"
#include "sdk/clientstate.hh"
#include "sdk/entitylist.hh"
#include <cstdint>
#include <imgui.h>
#include "VolkDMA/process.hh"
#include "VolkDMAOverlay/menu.hh"
#include "VolkDMAOverlay/overlay.hh"
#include "VolkMath/math.hh"

namespace {
    void render_local_player(const volk::dma::Process& insurgency, uint64_t client, uint64_t engine) {
        const auto client_state = insurgency.read<uint32_t>(engine + Offsets::Engine::ClientState);
        if (!client_state || insurgency.read<SignonState>(client_state + Offsets::CClientState::m_nSignonState) != SignonState::Full) {
            ImGui::TextUnformatted("Not in a game.");
            return;
        }

        const int32_t index = insurgency.read<int32_t>(client_state + Offsets::CClientState::m_nPlayerSlot) + 1;
        const uint64_t entity_array = client + Offsets::Client::s_EntityList + Offsets::CBaseEntityList::m_EntPtrArray;
        const uint32_t player = insurgency.read<CEntInfo>(entity_array + index * sizeof(CEntInfo)).m_pEntity;
        if (!player) {
            ImGui::TextUnformatted("No local player.");
            return;
        }

        const auto position = insurgency.read<volk::math::Vec3f>(player + Offsets::C_BaseEntity::m_vecOrigin);
        ImGui::Text("Health: %d", insurgency.read<int32_t>(player + Offsets::C_BaseEntity::m_iHealth));
        ImGui::Text("Team: %d", insurgency.read<int32_t>(player + Offsets::C_BaseEntity::m_iTeamNum));
        ImGui::Text("Position: %.1f, %.1f, %.1f", position.x, position.y, position.z);
    }
}

int render(const char* app_name, const volk::dma::Process& insurgency, uint64_t client, uint64_t engine) {
    volk::overlay::Overlay overlay;
    if (!overlay.init(app_name))
        return 1;

    volk::overlay::Menu menu{ app_name };

    while (auto frame = overlay.next_frame()) {
        if (auto window = menu.begin())
            render_local_player(insurgency, client, engine);
    }

    return 0;
}
