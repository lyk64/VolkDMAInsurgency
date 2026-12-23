#include "insplayer.hh"

#include "core/offsets.hh"

void C_INSPlayer::gather(volk::dma::Gather& g) {
    g.read(address + Offsets::C_BaseEntity::m_bDormant, &m_bDormant);
    g.read(address + Offsets::C_BaseEntity::m_iTeamNum, &m_iTeamNum);
    g.read(address + Offsets::C_BaseEntity::m_iHealth, &m_iHealth);
    g.read(address + Offsets::C_INSPlayer::m_iMaxHealth, &m_iMaxHealth);
    g.read(address + Offsets::C_INSPlayer::m_iPlayerFlags, &m_iPlayerFlags);
    g.read(address + Offsets::C_BasePlayer::m_iObserverMode, &m_iObserverMode);
    g.read(address + Offsets::C_BasePlayer::m_hObserverTarget, &m_hObserverTarget);
    g.read(address + Offsets::C_BaseCombatCharacter::m_hActiveWeapon, &m_hActiveWeapon);
    g.read(address + Offsets::C_BaseEntity::m_vecViewOffset, &m_vecViewOffset);
    g.read(address + Offsets::C_BaseEntity::m_vecOrigin, &m_vecOrigin);
    g.read(address + Offsets::C_BaseEntity::m_lifeState, &m_lifeState);
    g.read(address + Offsets::C_BaseAnimating::m_BoneAccessor + Offsets::CBoneAccessor::m_pBones, &m_pBones);
}

void C_INSPlayer::gather_bones(volk::dma::Gather& g) {
    if (m_pBones) g.read(m_pBones, &body_bones);
}

bool C_INSPlayer::has_current_bones() const noexcept {
    constexpr float max_distance = 64.0f;
    return bone_position(Bones::Pelvis).distance(m_vecOrigin) < max_distance;
}
