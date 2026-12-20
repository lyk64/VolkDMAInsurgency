#define WIN32_LEAN_AND_MEAN
#include <VolkLog/log.hh>
#include <format>
#include <windows.h>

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

    return 0;
}
