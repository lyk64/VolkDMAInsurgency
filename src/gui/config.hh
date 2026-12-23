#pragma once

#include <imgui.h>

namespace volk::overlay {
    struct Overlay;
}

enum class BoxStyle {
    Box2D,
    Box3D,
};

struct Config {
    struct Esp {
        bool enemies{ true };
        ImVec4 enemy_color{ 1.0f, 0.0f, 0.0f, 1.0f };
        bool visibility{ true };
        ImVec4 visible_color{ 1.0f, 1.0f, 0.0f, 1.0f };
        bool teammates{ true };
        ImVec4 teammate_color{ 0.0f, 1.0f, 0.0f, 1.0f };
        bool box{ true };
        BoxStyle box_style{ BoxStyle::Box2D };
        bool skeleton{ true };
        bool health_bar{ true };
        bool name{ true };
        bool distance{ true };
        bool weapon{ true };
        bool fov_arrows{ true };
        bool scope{ true };
        bool grenades{ true };
        ImVec4 grenade_color{ 1.0f, 0.5f, 0.0f, 1.0f };
    } esp;

    struct Recoil {
        bool enabled{ false };
    } recoil;
};

void register_config(volk::overlay::Overlay& overlay, Config& config);
