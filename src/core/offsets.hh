#pragma once

#include <cstdint>

// insurgency.exe (32-bit), PatchVersion 2.4.2.4
namespace Offsets {
    namespace Client {
        inline constexpr uint32_t s_EntityList = 0x6D73A0;
        inline constexpr uint32_t g_ViewRender = 0x7355A8;
    }

    namespace Engine {
        inline constexpr uint32_t ClientState = 0x3C2BD0;
    }

    namespace CViewRender {
        inline constexpr uint32_t m_View = 0x4;
        inline constexpr uint32_t m_CurrentView = 0x164;
    }

    namespace CViewSetup {
        inline constexpr uint32_t fov = 0xA0;
        inline constexpr uint32_t origin = 0xA8;
        inline constexpr uint32_t angles = 0xB4;
        inline constexpr uint32_t m_flAspectRatio = 0xD0;
    }

    namespace CClientState {
        inline constexpr uint32_t m_nSignonState = 0x70;
        inline constexpr uint32_t m_nPlayerSlot = 0xE0;
        inline constexpr uint32_t m_nMaxClients = 0x1B0;
    }

    namespace CBaseEntityList {
        inline constexpr uint32_t m_EntPtrArray = 0x4;
    }

    namespace C_BaseEntity {
        inline constexpr uint32_t m_bDormant = 0xE1;
        inline constexpr uint32_t m_iTeamNum = 0xE8;
        inline constexpr uint32_t m_iHealth = 0xF4;
        inline constexpr uint32_t m_vecViewOffset = 0xFC;
        inline constexpr uint32_t m_vecOrigin = 0x12C;
        inline constexpr uint32_t m_lifeState = 0x253;
    }

    namespace C_BaseAnimating {
        inline constexpr uint32_t m_BoneAccessor = 0xA54;
    }

    namespace C_INSPlayer {
        inline constexpr uint32_t m_iMaxHealth = 0x29AC;
    }

    namespace CBoneAccessor {
        inline constexpr uint32_t m_pBones = 0x4;
    }
}
