#pragma once

#include <cstdint>
#include <optional>
#include <vector>

#include "VolkDMA/coroutine.hh"
#include "VolkDMA/iocontext.hh"
#include "VolkDMA/process.hh"
#include "sdk/insplayer.hh"

class Session {
public:
    Session(const volk::dma::Process& process, uint64_t client, uint64_t engine);

    void update();

    std::optional<C_INSPlayer> local_player;
    std::vector<C_INSPlayer> players;

private:
    [[nodiscard]] volk::dma::Task read_players();

    uint64_t client;
    uint64_t engine;
    volk::dma::IoContext io_context;
};
