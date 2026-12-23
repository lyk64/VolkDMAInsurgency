#include "entitylist.hh"

#include "core/offsets.hh"

volk::dma::ValueTask<uint32_t> read_entity(uint64_t client, uint32_t handle) {
    if (handle == invalid_handle) co_return 0;
    const auto info = co_await volk::dma::read<CEntInfo>(client + Offsets::Client::s_EntityList + Offsets::CBaseEntityList::m_EntPtrArray + handle_index(handle) * sizeof(CEntInfo));
    co_return info.m_SerialNumber == handle_serial(handle) ? info.m_pEntity : 0;
}
