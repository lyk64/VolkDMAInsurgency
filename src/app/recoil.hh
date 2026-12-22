#pragma once

#include <atomic>
#include <cstdint>
#include <optional>

#include "VolkDMA/coroutine.hh"
#include "VolkMath/math.hh"
#include "VolkHIDComms/hidcomms.hh"
#include "sdk/convar.hh"
#include "sdk/insplayer.hh"
#include "sdk/scope.hh"
#include "sdk/viewsetup.hh"

inline std::atomic<bool> recoil_control;

class Recoil {
public:
    explicit Recoil(uint64_t client);

    void gather(volk::dma::Gather& g, uint64_t player);
    void update(const C_INSPlayer& player, const CViewSetup& view, const std::optional<Scope>& scope, volk::hid::Mouse& mouse);

private:
    [[nodiscard]] float degrees_per_count(const C_INSPlayer& player, const CViewSetup& view, const std::optional<Scope>& scope) const;

    uint64_t client;
    ConVar sensitivity;
    ConVar zoom_sensitivity;
    ConVar scope_sensitivity;
    float zoomed_sensitivity{};
    int32_t default_fov{};
    float kick_time{};
    float last_kick_time{};
    volk::math::Vec2f kick;
    volk::math::Vec2f aim_punch;
    volk::math::Vec2f last_aim_punch;
    volk::math::Vec2f pending;
};
