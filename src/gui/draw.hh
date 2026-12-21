#pragma once

#include <imgui.h>
#include "VolkMath/math.hh"

struct C_INSPlayer;

namespace draw {
    void player_box(ImDrawList* draw_list, const volk::math::Mat4x4f& view_matrix, const C_INSPlayer& player, ImU32 color);
    void player_skeleton(ImDrawList* draw_list, const volk::math::Mat4x4f& view_matrix, const C_INSPlayer& player, ImU32 color);
}
