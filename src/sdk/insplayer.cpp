#include "insplayer.hh"

#include "core/offsets.hh"

void C_INSPlayer::gather(volk::dma::Gather& g) {
    g.read(address + Offsets::C_BaseEntity::m_bDormant, &m_bDormant);
    g.read(address + Offsets::C_BaseEntity::m_iTeamNum, &m_iTeamNum);
    g.read(address + Offsets::C_BaseEntity::m_iHealth, &m_iHealth);
    g.read(address + Offsets::C_BaseEntity::m_vecOrigin, &m_vecOrigin);
    g.read(address + Offsets::C_BaseEntity::m_lifeState, &m_lifeState);
}
