#pragma once

#include <array>
#include <cstdint>
#include <vector>

#include "VolkDMA/coroutine.hh"
#include "core/math_aliases.hh"

struct VisibilityBlocker {
    int32_t entindex{};
    Vector origin;
    float radius{};
    std::array<uint8_t, 0x14> pad1{};
    bool is_active{};
    std::array<uint8_t, 0xF> pad2{};

    [[nodiscard]] bool blocks(const Vector& from, const Vector& to) const noexcept;
};
static_assert(sizeof(VisibilityBlocker) == 0x38);

[[nodiscard]] volk::dma::ValueTask<std::vector<VisibilityBlocker>> read_visibility_blockers(uint64_t client);
