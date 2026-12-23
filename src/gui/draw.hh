#pragma once

#include <optional>

#include <imgui.h>
#include "VolkMath/math.hh"

struct CViewSetup;
struct ScopeView;
struct C_INSPlayer;
struct Grenade;

namespace draw {
    [[nodiscard]] std::optional<volk::math::geometry::Bounds2D<float>> lens_bounds(const volk::math::Mat4x4f& view_matrix, const ScopeView& scope);
    [[nodiscard]] std::optional<volk::math::geometry::Bounds2D<float>> player_bounds(const volk::math::Mat4x4f& view_matrix, const C_INSPlayer& player);
    [[nodiscard]] std::optional<volk::math::projection::BoxCorners<float>> player_corners(const volk::math::Mat4x4f& view_matrix, const C_INSPlayer& player);
    void player_health_bar(ImDrawList* draw_list, const volk::math::geometry::Bounds2D<float>& bounds, const C_INSPlayer& player);
    void player_health_bar_3d(ImDrawList* draw_list, const volk::math::projection::BoxCorners<float>& corners, const C_INSPlayer& player);
    void player_skeleton(ImDrawList* draw_list, const volk::math::Mat4x4f& view_matrix, const C_INSPlayer& player, ImU32 hidden_color, ImU32 visible_color);
    void grenade(ImDrawList* draw_list, const volk::math::Mat4x4f& view_matrix, const Grenade& grenade, float distance, ImU32 color);
    void player_fov_arrow(ImDrawList* draw_list, const CViewSetup& view, const volk::math::Mat4x4f& view_matrix, const C_INSPlayer& player, ImU32 color);
}
