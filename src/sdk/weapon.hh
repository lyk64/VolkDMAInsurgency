#pragma once

#include <cstdint>
#include <string>
#include <string_view>

#include "VolkDMA/coroutine.hh"

[[nodiscard]] std::string weapon_display_name(std::string_view print_name);
[[nodiscard]] volk::dma::ValueTask<std::string> read_weapon_name(uint64_t client, uint32_t handle);
