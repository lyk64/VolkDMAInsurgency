#pragma once

#include <cstdint>

struct CEntInfo {
    uint32_t m_pEntity{};
    int32_t m_SerialNumber{};
    uint32_t m_pPrev{};
    uint32_t m_pNext{};
};
static_assert(sizeof(CEntInfo) == 0x10);
