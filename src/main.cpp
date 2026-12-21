#define WIN32_LEAN_AND_MEAN
#include "VolkDMA/device.hh"
#include "VolkDMA/process.hh"
#include "VolkDMAOverlay/menu.hh"
#include "VolkDMAOverlay/overlay.hh"
#include <format>
#include <imgui.h>
#include <windows.h>
#include <VolkLog/log.hh>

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

    logger.info("client.dll is at {:#x}, engine.dll at {:#x}.", insurgency->get_base_address("client.dll"), insurgency->get_base_address("engine.dll"));

    volk::overlay::Overlay overlay;
    if (!overlay.init(app_name))
        return 1;

    volk::overlay::Menu menu{ app_name };

    while (auto frame = overlay.next_frame()) {
        if (auto window = menu.begin())
            ImGui::TextUnformatted("Attached to insurgency.exe.");
    }

    return 0;
}
