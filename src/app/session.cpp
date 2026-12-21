#include "session.hh"

#include <chrono>
#include <ranges>
#include <thread>
#include <utility>

#include <VolkLog/log.hh>

#include "core/offsets.hh"
#include "sdk/clientstate.hh"
#include "sdk/entitylist.hh"

static constexpr volk::log::Logger logger{ "insurgency.session" };

namespace {
    class Publication {
    public:
        [[nodiscard]] explicit Publication(std::shared_ptr<Session> session) { current_session.store(std::move(session)); }
        ~Publication() { current_session.store(nullptr); }

        Publication(const Publication&) = delete;
        Publication& operator=(const Publication&) = delete;
    };
}

void run_session(const volk::dma::Process& process, std::stop_token st) {
    const uint64_t client = process.get_base_address("client.dll");
    const uint64_t engine = process.get_base_address("engine.dll");
    if (!client || !engine) return;

    logger.info("client.dll is at {:#x}, engine.dll at {:#x}.", client, engine);

    const auto session = std::make_shared<Session>(process, client, engine);
    const Publication publication(session);
    session->run(st);
}

Session::Session(const volk::dma::Process& process, uint64_t client, uint64_t engine)
    : client(client), engine(engine), io_context(process) {}

void Session::run(std::stop_token st) {
    const volk::dma::IoContext::Binding binding(io_context);

    while (!st.stop_requested()) {
        const volk::dma::Task task = update_players();
        io_context.pump();

        std::this_thread::sleep_for(std::chrono::milliseconds{ 1 });
    }
}

volk::dma::Task Session::update_players() {
    players.store(std::make_shared<const Players>(co_await read_players()));
}

volk::dma::ValueTask<Players> Session::read_players() const {
    constexpr int32_t max_players = 49;

    const auto client_state = co_await volk::dma::read<uint32_t>(engine + Offsets::Engine::ClientState);
    if (!client_state) co_return Players{};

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
    if (signon_state != SignonState::Full || max_clients < 1 || max_clients > max_players) co_return Players{};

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

    Players result;
    for (const auto& player : connected) {
        if (player.address == local_address)
            result.local = player;
        else if (player.is_alive() && !player.m_bDormant)
            result.others.push_back(player);
    }
    co_return result;
}
