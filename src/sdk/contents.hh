#pragma once

#include <cstdint>

inline constexpr uint32_t CONTENTS_SOLID = 0x1;
inline constexpr uint32_t CONTENTS_OPAQUE = 0x80;

inline constexpr uint16_t SURF_SKY = 0x4;
inline constexpr uint16_t SURF_TRIGGER = 0x40;
inline constexpr uint16_t SURF_NODRAW = 0x80;
inline constexpr uint16_t SURF_HINT = 0x100;
inline constexpr uint16_t SURF_SKIP = 0x200;

[[nodiscard]] constexpr bool blocks_sight(uint32_t contents) noexcept { return (contents & (CONTENTS_SOLID | CONTENTS_OPAQUE)) != 0; }
