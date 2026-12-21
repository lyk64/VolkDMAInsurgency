#pragma once

#include <optional>

#include <imgui.h>
#include "VolkMath/math.hh"

struct CViewSetup;
struct C_INSPlayer;

namespace draw {
    struct ScreenBounds {
        ImVec2 top_left;
        ImVec2 bottom_right;
    };

    [[nodiscard]] std::optional<ScreenBounds> player_bounds(const volk::math::Mat4x4f& view_matrix, const C_INSPlayer& player);
    void player_box(ImDrawList* draw_list, const ScreenBounds& bounds, ImU32 color);
    void player_health_bar(ImDrawList* draw_list, const ScreenBounds& bounds, const C_INSPlayer& player);
    void player_distance(ImDrawList* draw_list, const ScreenBounds& bounds, float meters, ImU32 color);
    void player_skeleton(ImDrawList* draw_list, const volk::math::Mat4x4f& view_matrix, const C_INSPlayer& player, ImU32 color);
    void player_fov_arrow(ImDrawList* draw_list, const CViewSetup& view, const volk::math::Mat4x4f& view_matrix, const C_INSPlayer& player, ImU32 color);
}
