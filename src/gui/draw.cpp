#include "draw.hh"

#include <algorithm>
#include <array>
#include <cmath>
#include <format>
#include <limits>
#include <utility>

#include "VolkDMAOverlay/draw.hh"
#include "VolkDMAOverlay/screen.hh"
#include "sdk/bones.hh"
#include "sdk/insplayer.hh"
#include "sdk/viewsetup.hh"

namespace {
    [[nodiscard]] bool add_box(draw::ScreenBounds& bounds, const volk::math::Mat4x4f& view_matrix, const Vector& mins, const Vector& maxs) {
        for (const float x : { mins.x, maxs.x }) {
            for (const float y : { mins.y, maxs.y }) {
                for (const float z : { mins.z, maxs.z }) {
                    const auto corner = volk::math::projection::world_to_screen(view_matrix, Vector{ x, y, z }, volk::overlay::screen_size());
                    if (!corner) return false;

                    bounds.top_left = { std::min(bounds.top_left.x, corner->x), std::min(bounds.top_left.y, corner->y) };
                    bounds.bottom_right = { std::max(bounds.bottom_right.x, corner->x), std::max(bounds.bottom_right.y, corner->y) };
                }
            }
        }
        return true;
    }
}

std::optional<draw::ScreenBounds> draw::player_bounds(const volk::math::Mat4x4f& view_matrix, const C_INSPlayer& player) {
    constexpr float infinity = std::numeric_limits<float>::infinity();
    constexpr float padding = 6.0f;
    constexpr float half_width = 16.0f;

    ScreenBounds bounds{ .top_left = { infinity, infinity }, .bottom_right = { -infinity, -infinity } };
    if (player.has_current_bones()) {
        constexpr Vector around_bone{ padding, padding, padding };
        for (const matrix3x4_t& bone : player.body_bones) {
            if (!add_box(bounds, view_matrix, bone.origin() - around_bone, bone.origin() + around_bone)) return std::nullopt;
        }
    }
    else {
        const Vector mins{ -half_width, -half_width, 0.0f };
        const Vector maxs{ half_width, half_width, player.m_vecViewOffset.z + padding };
        if (!add_box(bounds, view_matrix, player.m_vecOrigin + mins, player.m_vecOrigin + maxs)) return std::nullopt;
    }
    return bounds;
}

void draw::player_box(ImDrawList* draw_list, const ScreenBounds& bounds, ImU32 color) {
    draw_list->AddRect(bounds.top_left, bounds.bottom_right, color);
}

void draw::player_health_bar(ImDrawList* draw_list, const ScreenBounds& bounds, const C_INSPlayer& player) {
    constexpr float gap = 3.0f;
    constexpr float width = 3.0f;

    const float right = bounds.top_left.x - gap;
    const float fraction = static_cast<float>(player.m_iHealth) / static_cast<float>(player.m_iMaxHealth);
    volk::overlay::draw::fill_bar(draw_list, { right - width, bounds.top_left.y }, { right, bounds.bottom_right.y }, fraction, IM_COL32(0, 255, 0, 255), IM_COL32(40, 40, 40, 200));
}

void draw::player_distance(ImDrawList* draw_list, const ScreenBounds& bounds, float meters, ImU32 color) {
    constexpr float gap = 4.0f;

    const float center_x = (bounds.top_left.x + bounds.bottom_right.x) * 0.5f;
    volk::overlay::draw::label(draw_list, { center_x, bounds.top_left.y - gap }, std::format("{:.0f}m", meters), color);
}

void draw::player_skeleton(ImDrawList* draw_list, const volk::math::Mat4x4f& view_matrix, const C_INSPlayer& player, ImU32 color) {
    static constexpr auto bone_connections = std::to_array<std::pair<Bones, Bones>>({
        { Bones::Pelvis, Bones::Spine },
        { Bones::Spine, Bones::Spine1 },
        { Bones::Spine1, Bones::Spine2 },
        { Bones::Spine2, Bones::Spine3 },
        { Bones::Spine3, Bones::Neck },
        { Bones::Neck, Bones::Head },
        { Bones::Neck, Bones::L_Clavicle },
        { Bones::L_Clavicle, Bones::L_UpperArm },
        { Bones::L_UpperArm, Bones::L_Forearm },
        { Bones::L_Forearm, Bones::L_Hand },
        { Bones::Neck, Bones::R_Clavicle },
        { Bones::R_Clavicle, Bones::R_UpperArm },
        { Bones::R_UpperArm, Bones::R_Forearm },
        { Bones::R_Forearm, Bones::R_Hand },
        { Bones::Spine, Bones::L_Thigh },
        { Bones::L_Thigh, Bones::L_Calf },
        { Bones::L_Calf, Bones::L_Foot },
        { Bones::Spine, Bones::R_Thigh },
        { Bones::R_Thigh, Bones::R_Calf },
        { Bones::R_Calf, Bones::R_Foot },
    });

    if (!player.has_current_bones()) return;

    const auto screen = volk::overlay::screen_size();
    for (const auto& [from, to] : bone_connections) {
        const auto start = volk::math::projection::world_to_screen(view_matrix, player.bone_position(from), screen);
        const auto end = volk::math::projection::world_to_screen(view_matrix, player.bone_position(to), screen);
        if (start && end) draw_list->AddLine({ start->x, start->y }, { end->x, end->y }, color);
    }
}

void draw::player_fov_arrow(ImDrawList* draw_list, const CViewSetup& view, const volk::math::Mat4x4f& view_matrix, const C_INSPlayer& player, ImU32 color) {
    const auto screen = volk::overlay::screen_size();
    for (const Vector& point : { player.m_vecOrigin, player.m_vecOrigin + player.m_vecViewOffset }) {
        const auto on_screen = volk::math::projection::world_to_screen(view_matrix, point, screen);
        if (on_screen && volk::math::projection::in_viewport(*on_screen, screen)) return;
    }

    const Vector offset = player.m_vecOrigin - view.origin;
    const float bearing = volk::math::angle::deg_to_rad(view.angles.y) - std::atan2(offset.y, offset.x);
    volk::overlay::draw::direction_arrow(draw_list, volk::overlay::screen_center(), bearing, {}, color);
}
