#pragma once

#include <cstdint>

inline constexpr uint32_t CONTENTS_SOLID = 0x1;
inline constexpr uint32_t CONTENTS_OPAQUE = 0x80;

[[nodiscard]] constexpr bool blocks_sight(uint32_t contents) noexcept { return (contents & (CONTENTS_SOLID | CONTENTS_OPAQUE)) != 0; }
