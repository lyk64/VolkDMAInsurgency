#include "session.hh"

#include <ranges>

#include "core/offsets.hh"
#include "sdk/clientstate.hh"
#include "sdk/entitylist.hh"

Session::Session(const volk::dma::Process& process, uint64_t client, uint64_t engine)
    : client(client), engine(engine), io_context(process) {}

void Session::update() {
    const volk::dma::IoContext::Binding binding(io_context);
    const volk::dma::Task task = read_players();
    io_context.pump();
}

volk::dma::Task Session::read_players() {
    constexpr int32_t max_players = 49;

    local_player.reset();
    players.clear();

    const auto client_state = co_await volk::dma::read<uint32_t>(engine + Offsets::Engine::ClientState);
    if (!client_state) co_return;

    SignonState signon_state{};
    int32_t player_slot{};
    int32_t max_clients{};
    {
        volk::dma::Gather g;
        g.read(client_state + Offsets::CClientState::m_nSignonState, &signon_state);
        g.read(client_state + Offsets::CClientState::m_nPlayerSlot, &player_slot);
        g.read(client_state + Offsets::CClientState::m_nMaxClients, &max_clients);
        co_await g;
    }
    if (signon_state != SignonState::Full || max_clients < 1 || max_clients > max_players) co_return;

    const uint64_t first_player = client + Offsets::Client::s_EntityList + Offsets::CBaseEntityList::m_EntPtrArray + sizeof(CEntInfo);
    const auto slots = co_await volk::dma::read_array<CEntInfo>(first_player, static_cast<size_t>(max_clients));

    uint32_t local_address{};
    std::vector<C_INSPlayer> connected;
    for (const auto& [slot, info] : std::views::enumerate(slots)) {
        if (!info.m_pEntity) continue;
        if (slot == player_slot) local_address = info.m_pEntity;
        connected.push_back({ .address = info.m_pEntity });
    }

    volk::dma::Gather g;
    for (auto& player : connected) player.gather(g);
    co_await g;

    for (const auto& player : connected) {
        if (player.address == local_address)
            local_player = player;
        else if (player.is_alive() && !player.m_bDormant)
            players.push_back(player);
    }
}
