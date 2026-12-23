#include "staticprops.hh"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstring>
#include <span>
#include <string_view>
#include <unordered_map>

#include "core/offsets.hh"

namespace {
    enum class SolidType : uint8_t {
        None = 0,
        VPhysics = 6,
    };

    struct CStaticProp {
        std::array<uint8_t, 0x28> pad1{};
        uint32_t m_pModel{};
        std::array<uint8_t, 0x5> pad2{};
        SolidType m_nSolidType{};
        std::array<uint8_t, 0x32> pad3{};
        matrix3x4_t m_ModelToWorld;
        std::array<uint8_t, 0x38> pad4{};
    };
    static_assert(sizeof(CStaticProp) == 0xCC);

    struct IVP_Compact_Ledgetree_Node {
        int32_t offset_right_node{};
        int32_t offset_compact_ledge{};
        std::array<uint8_t, 0x14> bounds{};
    };
    static_assert(sizeof(IVP_Compact_Ledgetree_Node) == 0x1C);

    struct IVP_Compact_Ledge {
        int32_t c_point_offset{};
        int32_t client_data{};
        uint32_t flags_and_size{};
        int16_t n_triangles{};
        int16_t for_future_use{};
    };
    static_assert(sizeof(IVP_Compact_Ledge) == 0x10);

    struct IVP_Compact_Edge {
        uint16_t start_point_index{};
        uint16_t opposite_index{};
    };

    struct IVP_Compact_Triangle {
        uint32_t flags{};
        std::array<IVP_Compact_Edge, 3> c_three_edges{};
    };
    static_assert(sizeof(IVP_Compact_Triangle) == 0x10);

    struct IVP_Compact_Poly_Point {
        Vector position;
        float hesse{};
    };
    static_assert(sizeof(IVP_Compact_Poly_Point) == 0x10);

    struct PropModel {
        uint32_t address{};
        std::array<char, 64> path{};
        uint16_t studio{};
        uint32_t cache_entry{};
        uint32_t studio_data{};
        uint32_t vcollide{};
        uint32_t solids{};
        uint32_t collide{};
        uint32_t surface{};
        uint32_t surface_size{};
        std::vector<uint8_t> shape;
        std::vector<Triangle> triangles;

        [[nodiscard]] bool is_see_through() const {
            const std::string_view name{ path.data(), strnlen(path.data(), path.size()) };
            return name.contains("chain_link") || name.contains("barbed_wire");
        }
    };

    template <class T>
    [[nodiscard]] volk::dma::Task read_field(std::vector<PropModel>& models, uint32_t PropModel::* base, uint32_t offset, T PropModel::* field) {
        volk::dma::Gather g;
        for (PropModel& model : models) {
            if (model.*base) g.read(model.*base + offset, &(model.*field));
        }
        co_await g;
    }

    template <class T>
    [[nodiscard]] T value_at(std::span<const uint8_t> shape, int64_t offset) {
        T value{};
        if (offset >= 0 && offset + static_cast<int64_t>(sizeof(T)) <= static_cast<int64_t>(shape.size())) std::memcpy(&value, shape.data() + offset, sizeof(T));
        return value;
    }

    [[nodiscard]] Vector to_game_units(const Vector& position) noexcept {
        constexpr float meters_per_unit = 0.0254f;
        return Vector{ position.x, position.z, -position.y } / meters_per_unit;
    }

    [[nodiscard]] std::vector<Triangle> read_shape(std::span<const uint8_t> shape) {
        std::vector<Triangle> result;
        if (shape.empty()) return result;

        std::vector<int64_t> pending{ value_at<int32_t>(shape, Offsets::IVP_Compact_Surface::offset_ledgetree_root) };
        size_t nodes_left = shape.size() / sizeof(IVP_Compact_Ledgetree_Node);
        while (!pending.empty() && nodes_left-- > 0) {
            const int64_t node_offset = pending.back();
            pending.pop_back();

            const auto node = value_at<IVP_Compact_Ledgetree_Node>(shape, node_offset);
            if (node.offset_right_node) {
                pending.push_back(node_offset + node.offset_right_node);
                pending.push_back(node_offset + static_cast<int64_t>(sizeof(node)));
                continue;
            }

            const int64_t ledge_offset = node_offset + node.offset_compact_ledge;
            const auto ledge = value_at<IVP_Compact_Ledge>(shape, ledge_offset);
            const int64_t points = ledge_offset + ledge.c_point_offset;
            for (int64_t i = 0; i < ledge.n_triangles; ++i) {
                const auto source = value_at<IVP_Compact_Triangle>(shape, ledge_offset + static_cast<int64_t>(sizeof(ledge)) + i * static_cast<int64_t>(sizeof(IVP_Compact_Triangle)));
                Triangle triangle;
                for (size_t corner = 0; corner < triangle.size(); ++corner) {
                    const int64_t point = source.c_three_edges[corner].start_point_index;
                    triangle[corner] = to_game_units(value_at<IVP_Compact_Poly_Point>(shape, points + point * static_cast<int64_t>(sizeof(IVP_Compact_Poly_Point))).position);
                }
                result.push_back(triangle);
            }
        }
        return result;
    }

    [[nodiscard]] volk::dma::Task load_shapes(std::vector<PropModel>& models, uint32_t cache_entries) {
        constexpr uint16_t invalid_studio = 0xFFFF;
        constexpr uint32_t max_shape_size = 0x100000;

        co_await read_field(models, &PropModel::address, Offsets::model_t::name, &PropModel::path);
        std::erase_if(models, [](const PropModel& model) { return model.is_see_through(); });

        co_await read_field(models, &PropModel::address, Offsets::model_t::studio, &PropModel::studio);
        for (PropModel& model : models) {
            if (model.studio != invalid_studio) model.cache_entry = cache_entries + model.studio * Offsets::CMDLCache::entry_size;
        }
        co_await read_field(models, &PropModel::cache_entry, Offsets::CMDLCache::entry_studio_data, &PropModel::studio_data);
        co_await read_field(models, &PropModel::studio_data, Offsets::studiodata_t::m_pVCollide, &PropModel::vcollide);
        co_await read_field(models, &PropModel::vcollide, Offsets::vcollide_t::solids, &PropModel::solids);
        co_await read_field(models, &PropModel::solids, 0, &PropModel::collide);
        co_await read_field(models, &PropModel::collide, Offsets::CPhysCollide::m_pCompactSurface, &PropModel::surface);
        co_await read_field(models, &PropModel::surface, Offsets::IVP_Compact_Surface::byte_size, &PropModel::surface_size);

        volk::dma::Gather g;
        for (PropModel& model : models) {
            const uint32_t size = model.surface_size >> 8;
            if (size > max_shape_size) continue;
            model.shape.resize(size);
            if (size > 0) g.read(model.surface, std::span{ model.shape });
        }
        co_await g;
        for (PropModel& model : models) model.triangles = read_shape(model.shape);
    }
}

volk::dma::ValueTask<std::vector<Triangle>> read_static_props(uint64_t engine, uint64_t datacache) {
    constexpr int32_t max_props = 0x10000;

    uint32_t props_address{};
    int32_t prop_count{};
    uint32_t cache_entries{};
    {
        const uint64_t manager = engine + Offsets::Engine::s_StaticPropMgr;
        volk::dma::Gather g;
        g.read(manager + Offsets::CStaticPropMgr::m_StaticProps, &props_address);
        g.read(manager + Offsets::CStaticPropMgr::m_StaticProps_count, &prop_count);
        g.read(datacache + Offsets::DataCache::g_MDLCache + Offsets::CMDLCache::m_MDLDict, &cache_entries);
        co_await g;
    }

    std::vector<Triangle> result;
    if (!props_address || !cache_entries || prop_count < 1 || prop_count > max_props) co_return result;

    auto props = co_await volk::dma::read_array<CStaticProp>(props_address, static_cast<size_t>(prop_count));
    std::erase_if(props, [](const CStaticProp& prop) { return prop.m_nSolidType != SolidType::VPhysics || !prop.m_pModel; });

    std::unordered_map<uint32_t, std::vector<Triangle>> shapes;
    for (const CStaticProp& prop : props) shapes.try_emplace(prop.m_pModel);

    std::vector<PropModel> models;
    for (const auto& [address, triangles] : shapes) models.push_back({ .address = address });
    co_await load_shapes(models, cache_entries);
    for (PropModel& model : models) shapes[model.address] = std::move(model.triangles);

    for (const CStaticProp& prop : props) {
        for (const Triangle& triangle : shapes[prop.m_pModel]) {
            Triangle& placed = result.emplace_back();
            std::ranges::transform(triangle, placed.begin(), [&](const Vector& point) { return prop.m_ModelToWorld.transform_point(point); });
        }
    }
    std::erase_if(result, [](const Triangle& triangle) {
        return std::ranges::any_of(triangle, [](const Vector& point) { return !std::isfinite(point.x + point.y + point.z); });
    });
    co_return result;
}
