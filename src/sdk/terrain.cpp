#include "terrain.hh"

#include <algorithm>
#include <array>
#include <span>

#include "contents.hh"
#include "core/offsets.hh"

namespace {
    struct CDispCollTri {
        std::array<uint16_t, 3> m_TriData{};
        uint16_t pad{};
        Vector m_vecNormal;
        float m_flDist{};

        [[nodiscard]] size_t vertex(size_t corner) const { return m_TriData[corner] & 0x1FF; }
    };
    static_assert(sizeof(CDispCollTri) == 0x18);

    struct CDispCollTree {
        uint32_t vtable{};
        Vector m_mins;
        int32_t m_iCounter{};
        Vector m_maxs;
        uint32_t m_nContents{};
        uint32_t m_hCache{};
        int32_t m_nPower{};
        std::array<uint8_t, 0x44> pad1{};
        uint32_t m_aVerts{};
        std::array<uint8_t, 0xC> pad2{};
        uint32_t m_aTris{};
        std::array<uint8_t, 0x70> pad3{};

        [[nodiscard]] bool is_valid() const noexcept { return m_aVerts && m_aTris && m_nPower >= 2 && m_nPower <= 4; }
        [[nodiscard]] size_t vertex_count() const noexcept { return ((size_t{ 1 } << m_nPower) + 1) * ((size_t{ 1 } << m_nPower) + 1); }
        [[nodiscard]] size_t triangle_count() const noexcept { return size_t{ 2 } << (2 * m_nPower); }
        [[nodiscard]] bool contains(const Vector& point) const noexcept {
            return point.x >= m_mins.x && point.y >= m_mins.y && point.z >= m_mins.z && point.x <= m_maxs.x && point.y <= m_maxs.y && point.z <= m_maxs.z;
        }
    };
    static_assert(sizeof(CDispCollTree) == 0xF4);
}

volk::dma::ValueTask<std::vector<Triangle>> read_terrain(uint64_t engine) {
    constexpr int32_t max_trees = 0x4000;

    int32_t tree_count{};
    uint32_t trees_address{};
    {
        volk::dma::Gather g;
        g.read(engine + Offsets::Engine::g_DispCollTreeCount, &tree_count);
        g.read(engine + Offsets::Engine::g_pDispCollTrees, &trees_address);
        co_await g;
    }

    std::vector<Triangle> result;
    if (!trees_address || tree_count < 1 || tree_count > max_trees) co_return result;

    auto trees = co_await volk::dma::read_array<CDispCollTree>(trees_address, static_cast<size_t>(tree_count));
    std::erase_if(trees, [](const CDispCollTree& tree) { return !tree.is_valid() || !blocks_sight(tree.m_nContents); });

    size_t vertex_count = 0;
    size_t triangle_count = 0;
    for (const CDispCollTree& tree : trees) {
        vertex_count += tree.vertex_count();
        triangle_count += tree.triangle_count();
    }

    std::vector<Vector> vertices(vertex_count);
    std::vector<CDispCollTri> triangles(triangle_count);
    {
        volk::dma::Gather g;
        std::span free_vertices{ vertices };
        std::span free_triangles{ triangles };
        for (const CDispCollTree& tree : trees) {
            g.read(tree.m_aVerts, free_vertices.first(tree.vertex_count()));
            g.read(tree.m_aTris, free_triangles.first(tree.triangle_count()));
            free_vertices = free_vertices.subspan(tree.vertex_count());
            free_triangles = free_triangles.subspan(tree.triangle_count());
        }
        co_await g;
    }

    result.reserve(triangle_count);
    std::span<const Vector> next_vertices{ vertices };
    std::span<const CDispCollTri> next_triangles{ triangles };
    for (const CDispCollTree& tree : trees) {
        const auto points = next_vertices.first(tree.vertex_count());
        const auto indices = next_triangles.first(tree.triangle_count());
        next_vertices = next_vertices.subspan(points.size());
        next_triangles = next_triangles.subspan(indices.size());

        const bool loaded = std::ranges::all_of(points, [&](const Vector& point) { return tree.contains(point); }) &&
                            std::ranges::all_of(indices, [&](const CDispCollTri& triangle) { return triangle.vertex(0) < points.size() && triangle.vertex(1) < points.size() && triangle.vertex(2) < points.size(); });
        if (!loaded) continue;
        for (const CDispCollTri& triangle : indices) result.push_back({ points[triangle.vertex(0)], points[triangle.vertex(1)], points[triangle.vertex(2)] });
    }
    co_return result;
}
