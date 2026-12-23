#include "visibilityblockers.hh"

#include <algorithm>

#include "core/offsets.hh"

bool VisibilityBlocker::blocks(const Vector& from, const Vector& to) const noexcept {
    const Vector line = to - from;
    const float along = std::clamp((origin - from).dot(line) / line.length_squared(), 0.0f, 1.0f);
    const Vector closest = from + line * along;
    return is_active && radius > 0.0f && closest.distance(origin) < radius;
}

volk::dma::ValueTask<std::vector<VisibilityBlocker>> read_visibility_blockers(uint64_t client) {
    constexpr int32_t max_blockers = 256;

    uint32_t address{};
    int32_t count{};
    {
        const uint64_t blockers = client + Offsets::Client::g_VisibilityBlockers;
        volk::dma::Gather g;
        g.read(blockers + Offsets::CVisibilityBlockers::m_Blockers, &address);
        g.read(blockers + Offsets::CVisibilityBlockers::m_Blockers_count, &count);
        co_await g;
    }
    if (!address || count < 1 || count > max_blockers) co_return std::vector<VisibilityBlocker>{};
    co_return co_await volk::dma::read_array<VisibilityBlocker>(address, static_cast<size_t>(count));
}
