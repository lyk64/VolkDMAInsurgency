#define WIN32_LEAN_AND_MEAN
#include "VolkDMA/device.hh"
#include "VolkDMA/session.hh"
#include "app/session.hh"
#include "VolkHIDComms/hidcomms.hh"
#include <format>
#include <stop_token>
#include <thread>
#include <windows.h>
#include <VolkLog/log.hh>

int render(const char* app_name, volk::hid::Mouse& mouse);

static constexpr volk::log::Logger logger{ "insurgency.main" };

static void track_game(std::stop_token st, const volk::dma::Device& device, volk::hid::Mouse& mouse) {
    const auto session = [&mouse](const volk::dma::Process& process, std::stop_token session_st) { run_session(process, session_st, mouse); };
    volk::dma::run_sessions(st, device, "insurgency.exe", session, { .required_module = "client.dll" });
}

int main() {
    constexpr const char* app_name = "VolkDMAInsurgency";

#ifdef _DEBUG
    volk::log::set_level(volk::log::Level::Debug);
#else
    volk::log::set_level(volk::log::Level::Warning);
#endif
    volk::log::set_sink(std::format("{}.log", app_name));
    volk::log::install_crash_handler();

    SetConsoleTitleA(app_name);

    const auto device = volk::dma::Device::open();
    if (!device) {
        logger.error("Could not open the device ({}).", volk::dma::to_string(device.error()));
        return 1;
    }

    volk::hid::Mouse mouse;
    mouse.connect();

    std::jthread data_thread([&](std::stop_token st) {
        volk::log::make_logged_callable("insurgency.data", track_game)(st, *device, mouse);
    });

    return render(app_name, mouse);
}
