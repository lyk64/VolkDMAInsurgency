#include "draw.hh"

#include <algorithm>
#include <limits>

#include "VolkDMAOverlay/screen.hh"
#include "sdk/insplayer.hh"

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
