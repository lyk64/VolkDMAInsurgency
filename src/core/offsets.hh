#pragma once

#include <cstdint>

// insurgency.exe (32-bit), PatchVersion 2.4.2.4
namespace Offsets {
    namespace Client {
        inline constexpr uint32_t C_SmokeGrenade_vtable = 0x58BD44;
        inline constexpr uint32_t C_BaseDetonator_vtable = 0x58C270;
        inline constexpr uint32_t C_GrenadeRemoteBase_vtable = 0x58C81C;
        inline constexpr uint32_t C_GrenadeThrownBase_vtable = 0x58CD68;
        inline constexpr uint32_t g_PR = 0x6CD628;
        inline constexpr uint32_t s_EntityList = 0x6D73A0;
        inline constexpr uint32_t g_iModelBoneCounter = 0x6B7470;
        inline constexpr uint32_t gHUD = 0x70CD70;
        inline constexpr uint32_t sensitivity = 0x7128A0;
        inline constexpr uint32_t g_VisibilityBlockers = 0x7253D0;
        inline constexpr uint32_t g_ViewRender = 0x7355A8;
        inline constexpr uint32_t cl_zoom_sensitivity = 0x748268;
        inline constexpr uint32_t cl_zoom_sensitivity_scope = 0x7482C0;
    }

    namespace Engine {
        inline constexpr uint32_t ClientState = 0x3C2BD0;
        inline constexpr uint32_t g_BSPData = 0x6625E8;
        inline constexpr uint32_t g_DispCollTreeCount = 0x664890;
        inline constexpr uint32_t g_pDispCollTrees = 0x664894;
        inline constexpr uint32_t s_StaticPropMgr = 0x698154;
    }

    namespace DataCache {
        inline constexpr uint32_t g_MDLCache = 0x43CF0;
    }

    namespace CVisibilityBlockers {
        inline constexpr uint32_t m_Blockers = 0x18;
        inline constexpr uint32_t m_Blockers_count = 0x24;
    }

    namespace CStaticPropMgr {
        inline constexpr uint32_t m_StaticProps = 0x20;
        inline constexpr uint32_t m_StaticProps_count = 0x2C;
    }

    namespace CMDLCache {
        inline constexpr uint32_t m_MDLDict = 0x28;
        inline constexpr uint32_t entry_size = 0x10;
        inline constexpr uint32_t entry_studio_data = 0xC;
    }

    namespace studiodata_t {
        inline constexpr uint32_t m_pVCollide = 0xC;
    }

    namespace vcollide_t {
        inline constexpr uint32_t solids = 0xC;
    }

    namespace CPhysCollide {
        inline constexpr uint32_t m_pCompactSurface = 0x4;
    }

    namespace IVP_Compact_Surface {
        inline constexpr uint32_t byte_size = 0x1C;
        inline constexpr uint32_t offset_ledgetree_root = 0x20;
    }

    namespace CCollisionBSPData {
        inline constexpr uint32_t map_brushsides = 0x64;
        inline constexpr uint32_t map_boxbrushes = 0x6C;
        inline constexpr uint32_t map_planes = 0x74;
        inline constexpr uint32_t map_nodes = 0x7C;
        inline constexpr uint32_t map_leafs = 0x84;
        inline constexpr uint32_t map_leafbrushes = 0x94;
        inline constexpr uint32_t map_cmodels = 0x9C;
        inline constexpr uint32_t map_brushes = 0xA4;
        inline constexpr uint32_t numtextures = 0x210;
        inline constexpr uint32_t map_surfaces = 0x218;
    }

    namespace ConVar {
        inline constexpr uint32_t m_fValue = 0x2C;
    }

    namespace CHud {
        inline constexpr uint32_t m_flMouseSensitivity = 0x4;
    }

    namespace CViewRender {
        inline constexpr uint32_t m_View = 0x4;
        inline constexpr uint32_t m_CurrentView = 0x164;
    }

    namespace CViewSetup {
        inline constexpr uint32_t fov = 0xA0;
        inline constexpr uint32_t fovViewmodel = 0xA4;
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

    namespace model_t {
        inline constexpr uint32_t name = 0x4;
        inline constexpr uint32_t studio = 0x138;
    }

    namespace C_BaseEntity {
        inline constexpr uint32_t m_pModel = 0x64;
        inline constexpr uint32_t m_bDormant = 0xE1;
        inline constexpr uint32_t m_fEffects = 0xE4;
        inline constexpr uint32_t m_iTeamNum = 0xE8;
        inline constexpr uint32_t m_iHealth = 0xF4;
        inline constexpr uint32_t m_vecViewOffset = 0xFC;
        inline constexpr uint32_t m_vecOrigin = 0x12C;
        inline constexpr uint32_t m_lifeState = 0x253;
        inline constexpr uint32_t m_rgflCoordinateFrame = 0x464;
    }

    namespace C_SmokeGrenade {
        inline constexpr uint32_t m_flSmokeSpawnTime = 0xD38;
    }

    namespace C_BaseAnimating {
        inline constexpr uint32_t m_iMostRecentModelBoneCounter = 0xA40;
        inline constexpr uint32_t m_BoneAccessor = 0xA54;
    }

    namespace C_BaseCombatCharacter {
        inline constexpr uint32_t m_hActiveWeapon = 0x15B8;
    }

    namespace C_BasePlayer {
        inline constexpr uint32_t m_aimPunchAngle = 0x16E0;
        inline constexpr uint32_t m_hViewModel = 0x1A28;
        inline constexpr uint32_t m_iDefaultFOV = 0x1A40;
        inline constexpr uint32_t m_iObserverMode = 0x1A74;
        inline constexpr uint32_t m_hObserverTarget = 0x1A78;
    }

    namespace C_PlayerResource {
        inline constexpr uint32_t m_szName = 0x9B8;
    }

    namespace C_INSViewModel {
        inline constexpr uint32_t attachments = 0xEB4;
        inline constexpr uint32_t attachment_count = 0xEB8;
    }

    namespace C_INSWeapon {
        inline constexpr uint32_t m_WeaponDefinition = 0xDB0;
        inline constexpr uint32_t fov_wpn_scope = 0x1E1C;
        inline constexpr uint32_t optic_upgrade = 0x2068;
        inline constexpr uint32_t m_upgradeSlots = 0x4BB8;
    }

    namespace weaponDefinition_t {
        inline constexpr uint32_t print_name = 0x34;
    }

    namespace WeaponUpgrade {
        inline constexpr uint32_t fov_wpn_scope = 0x2D0;
    }

    namespace C_INSPlayer {
        inline constexpr uint32_t m_iPlayerFlags = 0x2500;
        inline constexpr uint32_t recoil_kick_time = 0x2628;
        inline constexpr uint32_t recoil_kick = 0x262C;
        inline constexpr uint32_t m_iMaxHealth = 0x29AC;
    }

    namespace CBoneAccessor {
        inline constexpr uint32_t m_pBones = 0x4;
    }
}
