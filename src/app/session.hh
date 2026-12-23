#pragma once

#include <atomic>
#include <chrono>
#include <cstdint>
#include <memory>
#include <optional>
#include <stop_token>
#include <string>
#include <unordered_map>
#include <vector>

#include "VolkDMA/coroutine.hh"
#include "VolkDMA/iocontext.hh"
#include "VolkDMA/process.hh"
#include "VolkMath/math.hh"
#include "app/recoil.hh"
#include "VolkHIDComms/hidcomms.hh"
#include "sdk/brushentities.hh"
#include "sdk/grenades.hh"
#include "sdk/insplayer.hh"
#include "sdk/scope.hh"
#include "sdk/viewsetup.hh"
#include "sdk/visibilityblockers.hh"
#include "sdk/worldcollision.hh"

struct Snapshot {
    CViewSetup view;
    volk::math::Mat4x4f view_matrix;
    std::optional<ScopeView> scope;
    std::optional<C_INSPlayer> local_player;
    std::vector<C_INSPlayer> players;
    std::vector<Grenade> grenades;
};

class Session {
public:
    Session(const volk::dma::Process& process, uint64_t client, uint64_t engine, uint64_t datacache, volk::hid::Mouse& mouse);

    void run(std::stop_token st);

    std::atomic<std::shared_ptr<const Snapshot>> snapshot;

private:
    [[nodiscard]] volk::dma::Task update_snapshot();
    [[nodiscard]] volk::dma::ValueTask<Snapshot> read_snapshot();
    [[nodiscard]] volk::dma::ValueTask<std::string> name_at(uint32_t address);
    [[nodiscard]] volk::dma::ValueTask<std::string> weapon_for(uint32_t handle);
    [[nodiscard]] volk::dma::Task load_world();
    [[nodiscard]] volk::dma::Task update_entities();
    [[nodiscard]] bool can_see(const Vector& eye, const Vector& target) const;
    [[nodiscard]] BoneSet visible_bones(const Vector& eye, const C_INSPlayer& player) const;

    uint64_t client;
    uint64_t engine;
    uint64_t datacache;
    volk::hid::Mouse& mouse;
    Recoil recoil;
    std::optional<Scope> scope;
    std::unordered_map<uint32_t, std::string> names;
    std::unordered_map<uint32_t, std::string> weapons;
    std::optional<WorldCollision> world;
    BrushEntities brush_entities;
    std::vector<VisibilityBlocker> visibility_blockers;
    GrenadeTracker grenades;
    std::chrono::steady_clock::time_point next_world_read;
    std::chrono::steady_clock::time_point next_entity_update;
    volk::dma::IoContext io_context;
};

inline std::atomic<std::shared_ptr<Session>> current_session;

void run_session(const volk::dma::Process& process, std::stop_token st, volk::hid::Mouse& mouse);
