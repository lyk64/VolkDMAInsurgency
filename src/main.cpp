#define WIN32_LEAN_AND_MEAN
#include "VolkDMA/device.hh"
#include "VolkDMA/process.hh"
#include "app/session.hh"
#include <cstdint>
#include <format>
#include <windows.h>
#include <VolkLog/log.hh>

int render(const char* app_name, Session& session);

static constexpr volk::log::Logger logger{ "insurgency.main" };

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

    const auto insurgency = volk::dma::Process::attach(*device, "insurgency.exe");
    if (!insurgency) {
        logger.error("Could not attach to insurgency.exe ({}).", volk::dma::to_string(insurgency.error()));
        return 1;
    }

    const uint64_t client = insurgency->get_base_address("client.dll");
    const uint64_t engine = insurgency->get_base_address("engine.dll");
    if (!client || !engine)
        return 1;

    logger.info("client.dll is at {:#x}, engine.dll at {:#x}.", client, engine);

    Session session(*insurgency, client, engine);
    return render(app_name, session);
}
