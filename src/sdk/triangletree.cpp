#include "triangletree.hh"

#include <algorithm>
#include <cmath>
#include <utility>

namespace {
    [[nodiscard]] bool crosses_box(const volk::math::geometry::AABB<float>& box, const Vector& from, const Vector& direction) {
        float enter = 0.0f;
        float leave = 1.0f;
        for (size_t axis = 0; axis < 3; ++axis) {
            if (direction[axis] == 0.0f) {
                if (from[axis] < box.min[axis] || from[axis] > box.max[axis]) return false;
                continue;
            }
            const auto [near_side, far_side] = std::minmax({ (box.min[axis] - from[axis]) / direction[axis], (box.max[axis] - from[axis]) / direction[axis] });
            enter = std::max(enter, near_side);
            leave = std::min(leave, far_side);
        }
        return enter <= leave;
    }

    [[nodiscard]] bool crosses_triangle(const Triangle& triangle, const Vector& from, const Vector& direction) {
        const Vector edge1 = triangle[1] - triangle[0];
        const Vector edge2 = triangle[2] - triangle[0];
        const Vector p = direction.cross(edge2);
        const float determinant = edge1.dot(p);
        if (determinant == 0.0f) return false;

        const Vector offset = from - triangle[0];
        const float u = offset.dot(p) / determinant;
        if (u < 0.0f || u > 1.0f) return false;

        const Vector q = offset.cross(edge1);
        const float v = direction.dot(q) / determinant;
        if (v < 0.0f || u + v > 1.0f) return false;

        const float distance = edge2.dot(q) / determinant;
        return distance >= 0.0f && distance <= 1.0f;
    }
}

TriangleTree::TriangleTree(std::vector<Triangle> source) : triangles(std::move(source)) {
    if (!triangles.empty()) build(0, static_cast<uint32_t>(triangles.size()));
}

void TriangleTree::build(uint32_t first, uint32_t count) {
    constexpr uint32_t max_leaf_size = 4;
    const std::span range = std::span{ triangles }.subspan(first, count);

    Node node;
    for (const Triangle& triangle : range) {
        for (const Vector& point : triangle) node.bounds.expand(point);
    }

    const size_t index = nodes.size();
    if (count <= max_leaf_size) {
        node.first = first;
        node.count = count;
        nodes.push_back(node);
        return;
    }
    nodes.push_back(node);

    const Vector size = node.bounds.extent();
    const size_t axis = size.x >= size.y && size.x >= size.z ? 0 : size.y >= size.z ? 1
                                                                                    : 2;
    const uint32_t half = count / 2;
    std::ranges::nth_element(range, range.begin() + half, {}, [axis](const Triangle& triangle) { return triangle[0][axis] + triangle[1][axis] + triangle[2][axis]; });

    build(first, half);
    nodes[index].right = static_cast<uint32_t>(nodes.size());
    build(first + half, count - half);
}

bool TriangleTree::blocks(const Vector& from, const Vector& to) const {
    if (nodes.empty()) return false;

    const Vector direction = to - from;
    std::array<uint32_t, 64> pending{ 0 };
    size_t pending_count = 1;
    while (pending_count > 0) {
        const uint32_t index = pending[--pending_count];
        const Node& node = nodes[index];
        if (!crosses_box(node.bounds, from, direction)) continue;

        if (node.count > 0) {
            const std::span leaf = std::span{ triangles }.subspan(node.first, node.count);
            if (std::ranges::any_of(leaf, [&](const Triangle& triangle) { return crosses_triangle(triangle, from, direction); })) return true;
        }
        else {
            pending[pending_count++] = node.right;
            pending[pending_count++] = index + 1;
        }
    }
    return false;
}
