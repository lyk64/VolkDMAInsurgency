#pragma once

#include <bit>
#include <cstdint>

#include "VolkDMA/coroutine.hh"
#include "core/offsets.hh"

class ConVar {
public:
    explicit ConVar(uint64_t address) : address(address) {}

    void gather(volk::dma::Gather& g) { g.read(address + Offsets::ConVar::m_fValue, &encoded); }

    [[nodiscard]] float value() const noexcept { return std::bit_cast<float>(encoded ^ static_cast<uint32_t>(address)); }

private:
    uint64_t address;
    uint32_t encoded{};
};
