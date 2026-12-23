#pragma once

#include <cstdint>
#include <vector>

#include "VolkDMA/coroutine.hh"

struct CEntInfo {
    uint32_t m_pEntity{};
    int32_t m_SerialNumber{};
    uint32_t m_pPrev{};
    uint32_t m_pNext{};
};
static_assert(sizeof(CEntInfo) == 0x10);

inline constexpr uint32_t invalid_handle = 0xFFFFFFFF;

[[nodiscard]] constexpr uint32_t make_handle(uint32_t index, int32_t serial) noexcept { return static_cast<uint32_t>(serial) << 16 | index; }
[[nodiscard]] constexpr uint32_t handle_index(uint32_t handle) noexcept { return handle & 0xFFFF; }
[[nodiscard]] constexpr int32_t handle_serial(uint32_t handle) noexcept { return static_cast<int32_t>(handle >> 16); }

[[nodiscard]] volk::dma::ValueTask<std::vector<CEntInfo>> read_entity_list(uint64_t client);
[[nodiscard]] volk::dma::ValueTask<uint32_t> read_entity(uint64_t client, uint32_t handle);
