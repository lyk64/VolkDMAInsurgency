#include "mouse.hh"

void Mouse::connect() {
    connecting = true;
    connect_thread = std::jthread([this] {
        {
            const std::scoped_lock lock{ mutex };
            connection.auto_connect();
        }
        connecting = false;
    });
}

void Mouse::move(int x, int y) {
    const std::unique_lock lock{ mutex, std::try_to_lock };
    if (lock) connection.move(x, y);
}

std::string Mouse::device() const {
    const std::scoped_lock lock{ mutex };
    return connection.get_device();
}
