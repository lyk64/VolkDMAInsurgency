#include "mouse.hh"

void Mouse::connect() {
    connecting = true;
    connect_thread = std::jthread([this] {
        connection.auto_connect();
        connecting = false;
    });
}
