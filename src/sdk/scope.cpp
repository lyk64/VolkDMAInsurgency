#include "scope.hh"

#include <algorithm>
#include <cmath>
#include <ranges>
#include <string_view>
#include <utility>

#include "core/offsets.hh"
#include "entitylist.hh"

namespace {
    constexpr int32_t optic_slot = 0;

    constexpr auto lenses = std::to_array<std::pair<std::string_view, ScopeLens>>({
        { "a_optic_aimp2x", { 5, 7, { -6.2565f, 0.0022f, -0.0017f }, 0.3404f, 0.3352f } },
        { "a_optic_aimp2x_l", { 5, 7, { -7.8207f, 0.0028f, -0.0021f }, 0.4255f, 0.4191f } },
        { "a_optic_aimp2x_m", { 5, 7, { -5.3181f, 0.0019f, -0.0014f }, 0.2894f, 0.2850f } },
        { "a_optic_elcan", { 2, 7, { -3.7979f, -0.0049f, 0.0f }, 0.6062f, 0.5970f } },
        { "a_optic_elcan_l", { 2, 7, { -4.5575f, -0.0058f, 0.0f }, 0.7275f, 0.7163f } },
        { "a_optic_elcan_m", { 2, 7, { -3.2282f, -0.0041f, 0.0f }, 0.5153f, 0.5074f } },
        { "a_optic_m40", { 3, 2, { -10.4462f, 0.0032f, 0.0101f }, 0.8950f, 0.8950f } },
        { "a_optic_m40_l", { 5, 4, { -11.0130f, -0.0824f, 0.0110f }, 0.8845f, 0.8845f } },
        { "a_optic_mosin", { 5, 6, { -7.5080f, 0.0012f, -0.0241f }, 0.6633f, 0.6633f } },
        { "a_optic_mosin_l", { 5, 6, { -7.1866f, 0.0012f, -0.0240f }, 0.6762f, 0.6762f } },
        { "a_optic_mosin_m", { 5, 6, { -7.5080f, 0.0012f, -0.0216f }, 0.6633f, 0.6633f } },
        { "a_optic_po4x24", { 5, 6, { -5.3304f, -0.0098f, 0.0030f }, 0.4244f, 0.4179f } },
        { "a_optic_po4x24_l", { 5, 6, { -6.3965f, -0.0118f, 0.0036f }, 0.5093f, 0.5015f } },
        { "a_optic_po4x24_m", { 5, 6, { -4.5309f, -0.0083f, 0.0025f }, 0.3607f, 0.3552f } },
    });

    struct AttachmentNode {
        uint16_t m_Left{};
        uint16_t m_Right{};
        uint16_t m_Parent{};
        uint16_t m_Tag{};
        int32_t slot{};
        uint32_t entity{};
    };
    static_assert(sizeof(AttachmentNode) == 0x10);

    [[nodiscard]] std::optional<ScopeLens> find_lens(std::string_view model) {
        model.remove_prefix(model.rfind('/') + 1);
        model = model.substr(0, model.find('.'));
        const auto lens = std::ranges::find(lenses, model, &std::pair<std::string_view, ScopeLens>::first);
        return lens != lenses.end() ? std::optional{ lens->second } : std::nullopt;
    }

    [[nodiscard]] volk::dma::ValueTask<uint32_t> read_entity(uint64_t client, uint32_t handle) {
        if (handle == invalid_handle) co_return 0;
        const auto info = co_await volk::dma::read<CEntInfo>(client + Offsets::Client::s_EntityList + Offsets::CBaseEntityList::m_EntPtrArray + handle_index(handle) * sizeof(CEntInfo));
        co_return info.m_SerialNumber == handle_serial(handle) ? info.m_pEntity : 0;
    }

    [[nodiscard]] volk::dma::ValueTask<float> read_fov(uint32_t weapon) {
        int32_t upgrade{};
        int32_t upgrade_fov{};
        int32_t weapon_fov{};
        {
            volk::dma::Gather g;
            g.read(weapon + Offsets::C_INSWeapon::m_upgradeSlots, &upgrade);
            g.read(weapon + Offsets::C_INSWeapon::optic_upgrade + Offsets::WeaponUpgrade::fov_wpn_scope, &upgrade_fov);
            g.read(weapon + Offsets::C_INSWeapon::fov_wpn_scope, &weapon_fov);
            co_await g;
        }
        co_return static_cast<float>(upgrade >= 0 && upgrade_fov > 0 ? upgrade_fov : weapon_fov);
    }

    [[nodiscard]] volk::dma::ValueTask<uint32_t> read_optic(uint64_t client, uint32_t view_model) {
        constexpr int32_t max_attachments = 32;

        uint32_t nodes{};
        int32_t count{};
        {
            volk::dma::Gather g;
            g.read(view_model + Offsets::C_INSViewModel::attachments, &nodes);
            g.read(view_model + Offsets::C_INSViewModel::attachment_count, &count);
            co_await g;
        }
        if (!nodes || count < 1 || count > max_attachments) co_return 0;

        const auto attachments = co_await volk::dma::read_array<AttachmentNode>(nodes, static_cast<size_t>(count));
        for (const auto& [index, node] : std::views::enumerate(attachments)) {
            const bool in_use = node.m_Left != index;
            if (in_use && node.slot == optic_slot) co_return co_await read_entity(client, node.entity);
        }
        co_return 0;
    }

    struct LensPlane {
        Vector center;
        Vector half_right;
        Vector half_up;
    };

    [[nodiscard]] Vector to_main_fov(const CViewSetup& view, const Vector& offset) noexcept {
        using volk::math::angle::deg_to_rad;

        const ViewAxes axes = view.axes();
        const float fov_ratio = std::tan(deg_to_rad(view.fov * 0.5f)) / std::tan(deg_to_rad(view.fovViewmodel * 0.5f));
        return axes.forward * axes.forward.dot(offset) + (axes.right * axes.right.dot(offset) + axes.up * axes.up.dot(offset)) * fov_ratio;
    }

    [[nodiscard]] CViewSetup scope_camera(const Scope& scope, const CViewSetup& view) noexcept {
        using volk::math::angle::rad_to_deg;

        const Vector origin = to_main_fov(view, scope.origin_bone.origin() - view.origin);
        const Vector direction = to_main_fov(view, scope.align_bone.origin() - view.origin) - origin;
        const Vector bone_up = scope.origin_bone.axis(1);
        const Vector bone_right = scope.origin_bone.axis(2);
        return {
            .fov = scope.fov,
            .origin = view.origin + origin,
            .angles = {
                rad_to_deg(std::atan2(-direction.z, std::hypot(direction.x, direction.y))),
                rad_to_deg(std::atan2(direction.y, direction.x)),
                rad_to_deg(std::atan2(bone_up.z, bone_right.z)) - 90.0f,
            },
            .m_flAspectRatio = 1.0f,
        };
    }

    [[nodiscard]] LensPlane lens_plane(const Scope& scope, const CViewSetup& view) noexcept {
        const ScopeLens& lens = scope.lens;
        const Vector forward = scope.origin_bone.axis(0);
        const Vector up = scope.origin_bone.axis(1);
        const Vector right = scope.origin_bone.axis(2);
        return {
            .center = to_main_fov(view, scope.origin_bone.origin() - view.origin + forward * lens.center.x + up * lens.center.y + right * lens.center.z),
            .half_right = to_main_fov(view, right * lens.half_width),
            .half_up = to_main_fov(view, up * lens.half_height),
        };
    }

    [[nodiscard]] volk::math::Mat4x4f through_lens(const volk::math::Mat4x4f& scope_matrix, const volk::math::Mat4x4f& main_matrix, const LensPlane& lens) noexcept {
        const auto to_clip = [&](const Vector& offset) {
            return main_matrix.column0 * offset.x + main_matrix.column1 * offset.y + main_matrix.column2 * offset.z;
        };
        const auto right = to_clip(lens.half_right);
        const auto up = to_clip(lens.half_up);
        const auto center = to_clip(lens.center);
        const auto project = [&](const volk::math::Vec4f& column) { return right * column.x + up * column.y + center * column.w; };
        return { project(scope_matrix.column0), project(scope_matrix.column1), project(scope_matrix.column2), project(scope_matrix.column3) };
    }
}

volk::dma::ValueTask<std::optional<Scope>> read_scope(uint64_t client, uint32_t player) {
    uint32_t view_model_handle{};
    uint32_t weapon_handle{};
    {
        volk::dma::Gather g;
        g.read(player + Offsets::C_BasePlayer::m_hViewModel, &view_model_handle);
        g.read(player + Offsets::C_BaseCombatCharacter::m_hActiveWeapon, &weapon_handle);
        co_await g;
    }

    const auto [view_model, weapon] = co_await volk::dma::when_all(read_entity(client, view_model_handle), read_entity(client, weapon_handle));
    if (!view_model || !weapon) co_return std::nullopt;

    const auto [optic, fov] = co_await volk::dma::when_all(read_optic(client, view_model), read_fov(weapon));
    if (!optic || fov <= 0.0f) co_return std::nullopt;

    Scope scope{ .address = optic, .fov = fov };
    uint32_t model{};
    {
        volk::dma::Gather g;
        g.read(optic + Offsets::C_BaseAnimating::m_BoneAccessor + Offsets::CBoneAccessor::m_pBones, &scope.m_pBones);
        g.read(optic + Offsets::C_BaseEntity::m_pModel, &model);
        co_await g;
    }
    if (!scope.m_pBones || !model) co_return std::nullopt;

    auto name = co_await volk::dma::read<std::array<char, 64>>(model + Offsets::model_t::name);
    name.back() = 0;
    const auto lens = find_lens(name.data());
    if (!lens) co_return std::nullopt;

    scope.lens = *lens;
    co_return scope;
}

void Scope::gather_bones(volk::dma::Gather& g) {
    g.read(address + Offsets::C_BaseAnimating::m_iMostRecentModelBoneCounter, &m_iMostRecentModelBoneCounter);
    g.read(m_pBones + lens.origin_index * sizeof(matrix3x4_t), &origin_bone);
    g.read(m_pBones + lens.align_index * sizeof(matrix3x4_t), &align_bone);
}

ScopeView Scope::view_from(const CViewSetup& view) const noexcept {
    const LensPlane plane = lens_plane(*this, view);
    const Vector center = view.origin + plane.center;
    return {
        .fov = fov,
        .view_matrix = through_lens(scope_camera(*this, view).world_to_screen_matrix(), view.world_to_screen_matrix(), plane),
        .lens_corners = { center - plane.half_right - plane.half_up, center + plane.half_right - plane.half_up, center - plane.half_right + plane.half_up, center + plane.half_right + plane.half_up },
    };
}
