#pragma once

#include <atomic>
#include <string>
#include <thread>

#include "VolkHIDComms/hidcomms.hh"

class Mouse {
public:
    void connect();
    void move(int x, int y) { connection.move(x, y); }

    [[nodiscard]] bool is_connecting() const noexcept { return connecting; }
    [[nodiscard]] const std::string& device() const { return connection.get_device(); }

private:
    volk::hid::Connection connection;
    std::atomic<bool> connecting;
    std::jthread connect_thread;
};
