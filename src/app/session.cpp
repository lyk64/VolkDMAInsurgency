#include "session.hh"

#include <algorithm>
#include <array>
#include <chrono>
#include <ranges>
#include <thread>
#include <utility>

#include <VolkLog/log.hh>

#include "core/offsets.hh"
#include "sdk/clientstate.hh"
#include "sdk/entitylist.hh"
#include "sdk/viewsetup.hh"
#include "sdk/weapon.hh"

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

void run_session(const volk::dma::Process& process, std::stop_token st, volk::hid::Mouse& mouse) {
    const uint64_t client = process.get_base_address("client.dll");
    const uint64_t engine = process.get_base_address("engine.dll");
    const uint64_t datacache = process.get_base_address("datacache.dll");
    if (!client || !engine || !datacache) return;

    logger.info("client.dll is at {:#x}, engine.dll at {:#x}.", client, engine);

    const auto session = std::make_shared<Session>(process, client, engine, datacache, mouse);
    const Publication publication(session);
    session->run(st);
}

Session::Session(const volk::dma::Process& process, uint64_t client, uint64_t engine, uint64_t datacache, volk::hid::Mouse& mouse)
    : client(client), engine(engine), datacache(datacache), mouse(mouse), recoil(client), io_context(process) {}

void Session::run(std::stop_token st) {
    const volk::dma::IoContext::Binding binding(io_context);

    while (!st.stop_requested()) {
        const volk::dma::Task task = update_snapshot();
        io_context.pump();

        if (!snapshot.load()->local_player)
            std::this_thread::sleep_for(std::chrono::milliseconds{ 1 });
    }
}

volk::dma::Task Session::update_snapshot() {
    snapshot.store(std::make_shared<const Snapshot>(co_await read_snapshot()));
}

volk::dma::ValueTask<std::string> Session::name_at(uint32_t address) {
    if (!address) co_return std::string{};
    if (const auto known = names.find(address); known != names.end()) co_return known->second;

    auto text = co_await volk::dma::read<std::array<char, 32>>(address);
    text.back() = 0;
    std::string name{ text.data() };
    if (!name.empty()) names[address] = name;
    co_return name;
}

volk::dma::ValueTask<std::string> Session::weapon_for(uint32_t handle) {
    if (handle == invalid_handle) co_return std::string{};
    if (const auto known = weapons.find(handle); known != weapons.end()) co_return known->second;

    const std::string name = co_await read_weapon_name(client, handle);
    if (!name.empty()) weapons[handle] = name;
    co_return name;
}

volk::dma::Task Session::load_world() {
    const auto now = std::chrono::steady_clock::now();
    if (world || now < next_world_read) co_return;
    next_world_read = now + std::chrono::seconds{ 1 };

    world = co_await read_world_collision(engine, datacache);
    if (world) logger.info("Loaded the map ({} brushes, {} terrain and {} prop triangles).", world->brushes.size(), world->terrain.size(), world->props.size());
}

volk::dma::Task Session::update_entities() {
    const auto now = std::chrono::steady_clock::now();
    if (now < next_entity_update) co_return;
    next_entity_update = now + std::chrono::milliseconds{ 100 };

    const auto slots = co_await read_entity_list(client);
    co_await brush_entities.update(slots);
    co_await grenades.update(client, slots);
    visibility_blockers = co_await read_visibility_blockers(client);
}

bool Session::can_see(const Vector& eye, const Vector& target) const {
    const bool is_hidden = std::ranges::any_of(visibility_blockers, [&](const VisibilityBlocker& blocker) { return blocker.blocks(eye, target); });
    return !is_hidden && !world->blocks(eye, target) && !brush_entities.blocks(*world, eye, target);
}

BoneSet Session::visible_bones(const Vector& eye, const C_INSPlayer& player) const {
    BoneSet result;
    if (!world || !player.has_current_bones()) return result;

    for (size_t bone = std::to_underlying(Bones::Pelvis); bone < body_bone_count; ++bone) result[bone] = can_see(eye, player.body_bones[bone].origin());
    return result;
}

volk::dma::ValueTask<Snapshot> Session::read_snapshot() {
    constexpr int32_t max_players = 49;

    const auto client_state = co_await volk::dma::read<uint32_t>(engine + Offsets::Engine::ClientState);
    if (!client_state) co_return Snapshot{};

    SignonState signon_state{};
    int32_t player_slot{};
    int32_t max_clients{};
    uint32_t player_resource{};
    {
        volk::dma::Gather g;
        g.read(client_state + Offsets::CClientState::m_nSignonState, &signon_state);
        g.read(client_state + Offsets::CClientState::m_nPlayerSlot, &player_slot);
        g.read(client_state + Offsets::CClientState::m_nMaxClients, &max_clients);
        g.read(client + Offsets::Client::g_PR, &player_resource);
        co_await g;
    }
    if (signon_state != SignonState::Full || max_clients < 1 || max_clients > max_players) {
        names.clear();
        weapons.clear();
        world.reset();
        brush_entities = {};
        visibility_blockers.clear();
        grenades = {};
        co_return Snapshot{};
    }

    const uint64_t first_player = client + Offsets::Client::s_EntityList + Offsets::CBaseEntityList::m_EntPtrArray + sizeof(CEntInfo);
    const auto slots = co_await volk::dma::read_array<CEntInfo>(first_player, static_cast<size_t>(max_clients));

    co_await load_world();
    co_await update_entities();

    uint32_t local_address{};
    std::vector<C_INSPlayer> connected;
    for (const auto& [slot, info] : std::views::enumerate(slots)) {
        if (!info.m_pEntity) continue;
        if (slot == player_slot) local_address = info.m_pEntity;
        connected.push_back({ .address = info.m_pEntity, .handle = make_handle(static_cast<uint32_t>(slot + 1), info.m_SerialNumber) });
    }

    std::array<uint32_t, max_players + 1> name_addresses{};
    {
        volk::dma::Gather g;
        for (auto& player : connected) player.gather(g);
        if (player_resource) g.read(player_resource + Offsets::C_PlayerResource::m_szName, &name_addresses);
        co_await g;
    }

    Snapshot result;
    for (const auto& player : connected) {
        if (player.address == local_address)
            result.local_player = player;
        else if (player.is_alive() && !player.m_bDormant)
            result.players.push_back(player);
    }

    if (result.local_player)
        std::erase_if(result.players, [&](const C_INSPlayer& player) { return result.local_player->is_watching(player); });

    for (auto& player : result.players) {
        player.name = co_await name_at(name_addresses[handle_index(player.handle)]);
        player.weapon = co_await weapon_for(player.m_hActiveWeapon);
    }

    if (!result.local_player || !result.local_player->is_alive() || !result.local_player->is_aiming())
        scope.reset();
    else if (!scope)
        scope = co_await read_scope(client, local_address);

    const uint64_t view_render = client + Offsets::Client::g_ViewRender;
    CViewSetup view;
    CViewSetup current_view;
    result.grenades = grenades.tracked();
    uint32_t bone_counter{};
    {
        volk::dma::Gather g;
        view.gather(g, view_render + Offsets::CViewRender::m_View);
        current_view.gather(g, view_render + Offsets::CViewRender::m_CurrentView);
        for (auto& player : result.players) player.gather_bones(g);
        for (auto& grenade : result.grenades) grenade.gather(g);
        if (scope) scope->gather_bones(g);
        if (result.local_player) recoil.gather(g, local_address);
        g.read(client + Offsets::Client::g_iModelBoneCounter, &bone_counter);
        co_await g;
    }

    std::erase_if(result.grenades, [](const Grenade& grenade) { return !grenade.is_live(); });

    const bool drawing_hud = current_view.m_flAspectRatio <= 0.0f;
    result.view = drawing_hud ? view : current_view;
    if (scope && scope->m_iMostRecentModelBoneCounter == bone_counter) {
        result.view.origin = view.origin;
        result.view.angles = view.angles;
    }
    if (result.local_player) recoil.update(*result.local_player, result.view, scope, mouse);
    for (auto& player : result.players) {
        const bool is_enemy = result.local_player && player.m_iTeamNum != result.local_player->m_iTeamNum;
        if (is_enemy) player.visible_bones = visible_bones(result.view.origin, player);
    }
    result.view_matrix = result.view.world_to_screen_matrix();
    if (scope && result.view.fov > 0.0f && result.view.fovViewmodel > 0.0f) result.scope = scope->view_from(result.view);
    co_return result;
}
