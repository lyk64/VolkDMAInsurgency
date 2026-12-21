#include "draw.hh"

#include <algorithm>
#include <array>
#include <cmath>
#include <limits>
#include <utility>

#include "VolkDMAOverlay/screen.hh"
#include "sdk/bones.hh"
#include "sdk/insplayer.hh"
#include "sdk/viewsetup.hh"

namespace {
    class ScreenBounds {
    public:
        [[nodiscard]] bool add_box(const volk::math::Mat4x4f& view_matrix, const Vector& mins, const Vector& maxs) {
            for (const float x : { mins.x, maxs.x }) {
                for (const float y : { mins.y, maxs.y }) {
                    for (const float z : { mins.z, maxs.z }) {
                        const auto corner = volk::math::projection::world_to_screen(view_matrix, Vector{ x, y, z }, volk::overlay::screen_size());
                        if (!corner) return false;

                        top_left = { std::min(top_left.x, corner->x), std::min(top_left.y, corner->y) };
                        bottom_right = { std::max(bottom_right.x, corner->x), std::max(bottom_right.y, corner->y) };
                    }
                }
            }
            return true;
        }

        void draw(ImDrawList* draw_list, ImU32 color) const { draw_list->AddRect(top_left, bottom_right, color); }

    private:
        static constexpr float infinity = std::numeric_limits<float>::infinity();
        ImVec2 top_left{ infinity, infinity };
        ImVec2 bottom_right{ -infinity, -infinity };
    };
}

void draw::player_box(ImDrawList* draw_list, const volk::math::Mat4x4f& view_matrix, const C_INSPlayer& player, ImU32 color) {
    constexpr float padding = 6.0f;
    constexpr float half_width = 16.0f;

    ScreenBounds bounds;
    if (player.has_current_bones()) {
        constexpr Vector around_bone{ padding, padding, padding };
        for (const matrix3x4_t& bone : player.body_bones) {
            if (!bounds.add_box(view_matrix, bone.origin() - around_bone, bone.origin() + around_bone)) return;
        }
    }
    else {
        const Vector mins{ -half_width, -half_width, 0.0f };
        const Vector maxs{ half_width, half_width, player.m_vecViewOffset.z + padding };
        if (!bounds.add_box(view_matrix, player.m_vecOrigin + mins, player.m_vecOrigin + maxs)) return;
    }
    bounds.draw(draw_list, color);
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
    constexpr float radius = 100.0f;
    constexpr float size = 10.0f;
    constexpr float back_offset = 0.55f;
    constexpr float half_width = 0.75f;

    const auto screen = volk::overlay::screen_size();
    for (const Vector& point : { player.m_vecOrigin, player.m_vecOrigin + player.m_vecViewOffset }) {
        const auto on_screen = volk::math::projection::world_to_screen(view_matrix, point, screen);
        if (on_screen && volk::math::projection::in_viewport(*on_screen, screen)) return;
    }

    const Vector offset = player.m_vecOrigin - view.origin;
    const float bearing = volk::math::angle::deg_to_rad(view.angles.y) - std::atan2(offset.y, offset.x);
    const Vector2D direction{ std::sin(bearing), -std::cos(bearing) };
    const Vector2D side{ -direction.y, direction.x };
    const Vector2D base = Vector2D{ volk::overlay::screen_center() } + direction * radius;
    const Vector2D tip = base + direction * size;
    const Vector2D back = base - direction * (size * back_offset);
    const Vector2D left = back + side * (size * half_width);
    const Vector2D right = back - side * (size * half_width);

    draw_list->AddTriangleFilled({ tip.x, tip.y }, { left.x, left.y }, { right.x, right.y }, color);
}
