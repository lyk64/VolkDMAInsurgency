#pragma once

#include <atomic>
#include <mutex>
#include <string>
#include <thread>

#include "VolkHIDComms/hidcomms.hh"

class Mouse {
public:
    void connect();
    void move(int x, int y);

    [[nodiscard]] bool is_connecting() const noexcept { return connecting; }
    [[nodiscard]] std::string device() const;

private:
    mutable std::mutex mutex;
    volk::hid::Connection connection;
    std::atomic<bool> connecting;
    std::jthread connect_thread;
};
