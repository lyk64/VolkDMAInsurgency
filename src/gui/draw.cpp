#include "draw.hh"

#include <algorithm>
#include <cmath>
#include <format>
#include <utility>

#include "VolkDMAOverlay/draw.hh"
#include "VolkDMAOverlay/screen.hh"
#include "sdk/bones.hh"
#include "sdk/grenades.hh"
#include "sdk/insplayer.hh"
#include "sdk/scope.hh"
#include "sdk/viewsetup.hh"

namespace {
    constexpr float body_padding = 6.0f;
    constexpr float health_bar_gap = 3.0f;
    constexpr float health_bar_width = 3.0f;
    constexpr ImU32 health_bar_color = IM_COL32(0, 255, 0, 255);
    constexpr ImU32 health_bar_background = IM_COL32(40, 40, 40, 200);

    using AABB = volk::math::geometry::AABB<float>;

    [[nodiscard]] AABB hull_box(const C_INSPlayer& player) {
        constexpr float half_width = 16.0f;
        return {
            .min = player.m_vecOrigin + Vector{ -half_width, -half_width, 0.0f },
            .max = player.m_vecOrigin + Vector{ half_width, half_width, player.m_vecViewOffset.z + body_padding },
        };
    }

    [[nodiscard]] AABB body_box(const C_INSPlayer& player) {
        if (!player.has_current_bones()) return hull_box(player);

        AABB box;
        for (const matrix3x4_t& bone : player.body_bones) box.expand(bone.origin());
        return box.padded(body_padding);
    }

    [[nodiscard]] std::optional<volk::math::projection::BoxCorners<float>> project_corners(const volk::math::Mat4x4f& view_matrix, const AABB& box) {
        return volk::math::projection::project_corners(box.corners(), [&](const Vector& corner) {
            return volk::math::projection::world_to_screen(view_matrix, corner, volk::overlay::screen_size());
        });
    }
}

std::optional<volk::math::geometry::Bounds2D<float>> draw::lens_bounds(const volk::math::Mat4x4f& view_matrix, const ScopeView& scope) {
    volk::math::geometry::Bounds2D<float> bounds;
    for (const Vector& corner : scope.lens_corners) {
        const auto screen = volk::math::projection::world_to_screen(view_matrix, corner, volk::overlay::screen_size());
        if (!screen) return std::nullopt;
        bounds.expand(*screen);
    }
    return bounds;
}

std::optional<volk::math::geometry::Bounds2D<float>> draw::player_bounds(const volk::math::Mat4x4f& view_matrix, const C_INSPlayer& player) {
    volk::math::geometry::Bounds2D<float> bounds;
    const auto expand = [&](const AABB& box) {
        const auto corners = project_corners(view_matrix, box);
        if (!corners) return false;
        for (const auto& corner : *corners) bounds.expand(corner);
        return true;
    };

    if (player.has_current_bones()) {
        for (const matrix3x4_t& bone : player.body_bones) {
            const AABB point{ .min = bone.origin(), .max = bone.origin() };
            if (!expand(point.padded(body_padding))) return std::nullopt;
        }
    }
    else if (!expand(hull_box(player))) {
        return std::nullopt;
    }
    return bounds;
}

std::optional<volk::math::projection::BoxCorners<float>> draw::player_corners(const volk::math::Mat4x4f& view_matrix, const C_INSPlayer& player) {
    return project_corners(view_matrix, body_box(player));
}

void draw::player_health_bar(ImDrawList* draw_list, const volk::math::geometry::Bounds2D<float>& bounds, const C_INSPlayer& player) {
    const float right = bounds.min.x - health_bar_gap;
    volk::overlay::draw::fill_bar(draw_list, { right - health_bar_width, bounds.min.y }, { right, bounds.max.y }, player.health_fraction(), health_bar_color, health_bar_background);
}

void draw::player_health_bar_3d(ImDrawList* draw_list, const volk::math::projection::BoxCorners<float>& corners, const C_INSPlayer& player) {
    size_t leftmost = 0;
    for (size_t i = 1; i < 4; ++i) {
        if (corners[i].x + corners[i | 4].x < corners[leftmost].x + corners[leftmost | 4].x) leftmost = i;
    }

    const auto& bottom = corners[leftmost];
    const auto edge = corners[leftmost | 4] - bottom;
    const float length = edge.length();
    if (length < 1.0f) return;

    const ImVec2 outward{ edge.y / length, -edge.x / length };
    const auto point = [&](float height, float distance) {
        return ImVec2{ bottom.x + edge.x * height + outward.x * distance, bottom.y + edge.y * height + outward.y * distance };
    };
    const auto fill = [&](float height, ImU32 color) {
        constexpr float near_side = health_bar_gap;
        constexpr float far_side = health_bar_gap + health_bar_width;
        draw_list->AddQuadFilled(point(height, far_side), point(height, near_side), point(0.0f, near_side), point(0.0f, far_side), color);
    };
    fill(1.0f, health_bar_background);
    fill(std::clamp(player.health_fraction(), 0.0f, 1.0f), health_bar_color);
}

void draw::player_skeleton(ImDrawList* draw_list, const volk::math::Mat4x4f& view_matrix, const C_INSPlayer& player, ImU32 hidden_color, ImU32 visible_color) {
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

    const auto color_of = [&](Bones bone) { return player.is_visible(bone) ? visible_color : hidden_color; };
    const auto screen = volk::overlay::screen_size();
    for (const auto& [from, to] : bone_connections) {
        const auto start = volk::math::projection::world_to_screen(view_matrix, player.bone_position(from), screen);
        const auto end = volk::math::projection::world_to_screen(view_matrix, player.bone_position(to), screen);
        if (!start || !end) continue;

        const auto middle = (*start + *end) * 0.5f;
        draw_list->AddLine({ start->x, start->y }, { middle.x, middle.y }, color_of(from));
        draw_list->AddLine({ middle.x, middle.y }, { end->x, end->y }, color_of(to));
    }
}

void draw::grenade(ImDrawList* draw_list, const volk::math::Mat4x4f& view_matrix, const Grenade& grenade, float distance, ImU32 color) {
    constexpr float radius = 3.0f;
    constexpr float gap = 6.0f;

    const auto position = volk::math::projection::world_to_screen(view_matrix, grenade.m_vecOrigin, volk::overlay::screen_size());
    if (!position) return;
    draw_list->AddCircleFilled({ position->x, position->y }, radius, color);
    volk::overlay::draw::label(draw_list, { position->x, position->y - gap }, std::format("{} {:.0f}m", grenade.name, distance), color);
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
