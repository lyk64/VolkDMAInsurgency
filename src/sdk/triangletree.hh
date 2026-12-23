#pragma once

#include <array>
#include <cstdint>
#include <span>
#include <vector>

#include "core/math_aliases.hh"

using Triangle = std::array<Vector, 3>;

class TriangleTree {
public:
    TriangleTree() = default;
    explicit TriangleTree(std::vector<Triangle> source);

    [[nodiscard]] bool blocks(const Vector& from, const Vector& to) const;
    [[nodiscard]] size_t size() const noexcept { return triangles.size(); }

private:
    struct Node {
        volk::math::geometry::AABB<float> bounds;
        uint32_t first{};
        uint32_t count{};
        uint32_t right{};
    };

    void build(uint32_t first, uint32_t count);

    std::vector<Triangle> triangles;
    std::vector<Node> nodes;
};
