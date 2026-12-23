#include "worldcollision.hh"

#include <algorithm>
#include <ranges>
#include <span>

#include "contents.hh"
#include "core/offsets.hh"
#include "staticprops.hh"
#include "terrain.hh"

namespace {
    struct Table {
        int32_t count{};
        uint32_t address{};
    };

    struct Interval {
        float enter{ 0.0f };
        float leave{ 1.0f };

        [[nodiscard]] bool clip(float from, float to) noexcept {
            if (from > 0.0f && to > 0.0f) return false;
            if (from <= 0.0f && to <= 0.0f) return true;
            const float crossing = from / (from - to);
            if (from > to)
                enter = std::max(enter, crossing);
            else
                leave = std::min(leave, crossing);
            return enter < leave;
        }
    };

    [[nodiscard]] float distance_to(const cplane_t& plane, const Vector& point) noexcept { return plane.normal.dot(point) - plane.dist; }

    [[nodiscard]] bool box_blocks(const Vector& mins, const Vector& maxs, const Vector& from, const Vector& to) {
        Interval inside;
        for (size_t axis = 0; axis < 3; ++axis) {
            if (!inside.clip(from[axis] - maxs[axis], to[axis] - maxs[axis])) return false;
            if (!inside.clip(mins[axis] - from[axis], mins[axis] - to[axis])) return false;
        }
        return true;
    }

    class Tracer {
    public:
        Tracer(const WorldCollision& world, const Vector& from, const Vector& to) : world(world), from(from), to(to) {}

        [[nodiscard]] bool blocked(int32_t index, const Vector& start, const Vector& end) const {
            if (index < 0) return leaf_blocks(world.leafs[static_cast<size_t>(-1 - index)]);

            const cnode_t& node = world.nodes[static_cast<size_t>(index)];
            const cplane_t& plane = plane_at(node.plane);
            const float start_distance = distance_to(plane, start);
            const float end_distance = distance_to(plane, end);
            if (start_distance > 0.0f && end_distance > 0.0f) return blocked(node.children[0], start, end);
            if (start_distance < 0.0f && end_distance < 0.0f) return blocked(node.children[1], start, end);
            if (start_distance == end_distance) return blocked(node.children[0], start, end) || blocked(node.children[1], start, end);

            const Vector middle = start + (end - start) * (start_distance / (start_distance - end_distance));
            const size_t near_side = start_distance > end_distance ? 0 : 1;
            return blocked(node.children[near_side], start, middle) || blocked(node.children[1 - near_side], middle, end);
        }

    private:
        [[nodiscard]] const cplane_t& plane_at(uint32_t address) const { return world.planes[(address - world.planes_address) / sizeof(cplane_t)]; }

        [[nodiscard]] bool leaf_blocks(const cleaf_t& leaf) const {
            return std::ranges::any_of(std::span{ world.leafbrushes }.subspan(leaf.firstleafbrush, leaf.numleafbrushes), [&](uint16_t index) { return brush_blocks(world.brushes[index]); });
        }

        [[nodiscard]] bool brush_blocks(const cbrush_t& brush) const {
            if (!blocks_sight(brush.contents)) return false;
            if (brush.numsides == cbrush_t::box) {
                const cboxbrush_t& box = world.boxbrushes[brush.firstbrushside];
                return box_blocks(box.mins, box.maxs, from, to);
            }

            Interval inside;
            return std::ranges::all_of(std::span{ world.brushsides }.subspan(brush.firstbrushside, brush.numsides), [&](const cbrushside_t& side) {
                const cplane_t& plane = plane_at(side.plane);
                return inside.clip(distance_to(plane, from), distance_to(plane, to));
            });
        }

        const WorldCollision& world;
        Vector from;
        Vector to;
    };

    template <class T>
    [[nodiscard]] volk::dma::ValueTask<std::vector<T>> read_table(Table table) {
        constexpr int32_t max_count = 0x10001;
        if (!table.address || table.count < 1 || table.count > max_count) co_return std::vector<T>{};
        co_return co_await volk::dma::read_array<T>(table.address, static_cast<size_t>(table.count));
    }
}

bool WorldCollision::is_valid() const {
    const auto has_plane = [&](uint32_t address) {
        const uint32_t offset = address - planes_address;
        return offset % sizeof(cplane_t) == 0 && offset / sizeof(cplane_t) < planes.size();
    };
    const auto exists = [&](int32_t index) {
        return index < 0 ? static_cast<size_t>(-1 - index) < leafs.size() : static_cast<size_t>(index) < nodes.size();
    };
    const auto has_node = [&](int64_t parent) {
        return [&, parent](int32_t child) { return exists(child) && (child < 0 || child > parent); };
    };

    return !nodes.empty() && !surfaces.empty() &&
           std::ranges::all_of(models, exists, &cmodel_t::headnode) &&
           std::ranges::all_of(std::views::enumerate(nodes), [&](const auto& entry) {
               const auto& [index, node] = entry;
               return has_plane(node.plane) && std::ranges::all_of(node.children, has_node(index));
           }) &&
           std::ranges::all_of(leafs, [&](const cleaf_t& leaf) { return size_t{ leaf.firstleafbrush } + leaf.numleafbrushes <= leafbrushes.size(); }) && std::ranges::all_of(leafbrushes, [&](uint16_t brush) { return brush < brushes.size(); }) && std::ranges::all_of(brushes, [&](const cbrush_t& brush) {
               return brush.numsides == cbrush_t::box ? brush.firstbrushside < boxbrushes.size() : size_t{ brush.firstbrushside } + brush.numsides <= brushsides.size();
           }) &&
           std::ranges::all_of(brushsides, [&](const cbrushside_t& side) { return has_plane(side.plane); });
}

bool WorldCollision::blocks(const Vector& from, const Vector& to) const {
    return Tracer{ *this, from, to }.blocked(0, from, to) || terrain.blocks(from, to) || props.blocks(from, to);
}

bool WorldCollision::model_blocks(size_t index, const Vector& from, const Vector& to) const {
    if (index >= models.size()) return false;
    const cmodel_t& model = models[index];
    return box_blocks(model.mins, model.maxs, from, to) && Tracer{ *this, from, to }.blocked(model.headnode, from, to);
}

void WorldCollision::ignore_undrawn_brushes() {
    constexpr uint16_t undrawn = SURF_SKY | SURF_NODRAW | SURF_HINT | SURF_SKIP;
    const auto flags_of = [&](uint16_t surface) { return surface < surfaces.size() ? surfaces[surface].flags : undrawn; };
    const auto is_trigger = [&](uint16_t surface) { return (flags_of(surface) & SURF_TRIGGER) != 0; };
    const auto is_drawn = [&](uint16_t surface) { return (flags_of(surface) & undrawn) == 0; };
    const auto is_visible = [&](auto&& sides) { return std::ranges::none_of(sides, is_trigger) && std::ranges::any_of(sides, is_drawn); };

    for (cbrush_t& brush : brushes) {
        const bool visible = brush.numsides == cbrush_t::box ? is_visible(boxbrushes[brush.firstbrushside].surfaceIndex) : is_visible(std::span{ brushsides }.subspan(brush.firstbrushside, brush.numsides) | std::views::transform(&cbrushside_t::surfaceIndex));
        if (!visible) brush.contents = 0;
    }
}

volk::dma::ValueTask<std::optional<WorldCollision>> read_world_collision(uint64_t engine, uint64_t datacache) {
    const uint64_t data = engine + Offsets::Engine::g_BSPData;
    Table brushsides, boxbrushes, planes, nodes, leafs, leafbrushes, models, brushes, surfaces;
    {
        volk::dma::Gather g;
        g.read(data + Offsets::CCollisionBSPData::map_brushsides, &brushsides);
        g.read(data + Offsets::CCollisionBSPData::map_boxbrushes, &boxbrushes);
        g.read(data + Offsets::CCollisionBSPData::map_planes, &planes);
        g.read(data + Offsets::CCollisionBSPData::map_nodes, &nodes);
        g.read(data + Offsets::CCollisionBSPData::map_leafs, &leafs);
        g.read(data + Offsets::CCollisionBSPData::map_leafbrushes, &leafbrushes);
        g.read(data + Offsets::CCollisionBSPData::map_brushes, &brushes);
        g.read(data + Offsets::CCollisionBSPData::map_cmodels, &models);
        g.read(data + Offsets::CCollisionBSPData::numtextures, &surfaces.count);
        g.read(data + Offsets::CCollisionBSPData::map_surfaces, &surfaces.address);
        co_await g;
    }

    WorldCollision world{ .planes_address = planes.address };
    world.planes = co_await read_table<cplane_t>(planes);
    world.nodes = co_await read_table<cnode_t>(nodes);
    world.leafs = co_await read_table<cleaf_t>(leafs);
    world.leafbrushes = co_await read_table<uint16_t>(leafbrushes);
    world.brushes = co_await read_table<cbrush_t>(brushes);
    world.brushsides = co_await read_table<cbrushside_t>(brushsides);
    world.boxbrushes = co_await read_table<cboxbrush_t>(boxbrushes);
    world.models = co_await read_table<cmodel_t>(models);
    world.surfaces = co_await read_table<csurface_t>(surfaces);
    if (!world.is_valid()) co_return std::nullopt;

    world.ignore_undrawn_brushes();
    world.terrain = TriangleTree{ co_await read_terrain(engine) };
    world.props = TriangleTree{ co_await read_static_props(engine, datacache) };
    co_return world;
}
