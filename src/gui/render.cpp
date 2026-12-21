#include <imgui.h>
#include <windows.h>
#include "VolkDMAOverlay/menu.hh"
#include "VolkDMAOverlay/overlay.hh"

int render(const char* app_name) {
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
