#pragma once

#include <cstdint>
#include <string>

#include "VolkDMA/coroutine.hh"

[[nodiscard]] volk::dma::ValueTask<std::string> read_model_name(uint32_t model);
