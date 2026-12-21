#pragma once

#include <atomic>
#include <cstdint>
#include <memory>
#include <optional>
#include <stop_token>
#include <vector>

#include "VolkDMA/coroutine.hh"
#include "VolkDMA/iocontext.hh"
#include "VolkDMA/process.hh"
#include "sdk/insplayer.hh"

struct Players {
    std::optional<C_INSPlayer> local;
    std::vector<C_INSPlayer> others;
};

class Session {
public:
    Session(const volk::dma::Process& process, uint64_t client, uint64_t engine);

    void run(std::stop_token st);

    std::atomic<std::shared_ptr<const Players>> players;

private:
    [[nodiscard]] volk::dma::Task update_players();
    [[nodiscard]] volk::dma::ValueTask<Players> read_players() const;

    uint64_t client;
    uint64_t engine;
    volk::dma::IoContext io_context;
};

inline std::atomic<std::shared_ptr<Session>> current_session;

void run_session(const volk::dma::Process& process, std::stop_token st);
