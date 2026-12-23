#pragma once

#include <cstdint>
#include <vector>

#include "VolkDMA/coroutine.hh"
#include "triangletree.hh"

[[nodiscard]] volk::dma::ValueTask<std::vector<Triangle>> read_terrain(uint64_t engine);
