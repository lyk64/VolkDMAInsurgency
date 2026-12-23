#pragma once

#include <cstdint>
#include <vector>

#include "VolkDMA/coroutine.hh"
#include "triangletree.hh"

[[nodiscard]] volk::dma::ValueTask<std::vector<Triangle>> read_static_props(uint64_t engine, uint64_t datacache);
