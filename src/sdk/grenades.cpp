#include "grenades.hh"

#include <algorithm>
#include <array>
#include <string>
#include <utility>

#include "core/offsets.hh"
#include "model.hh"

void Grenade::gather(volk::dma::Gather& g) {
    g.read(address, &current_type);
    g.read(address + Offsets::C_BaseEntity::m_bDormant, &m_bDormant);
    g.read(address + Offsets::C_BaseEntity::m_vecOrigin, &m_vecOrigin);
    if (is_smoke) g.read(address + Offsets::C_SmokeGrenade::m_flSmokeSpawnTime, &m_flSmokeSpawnTime);
}

std::string_view grenade_name(std::string_view model) {
    static constexpr auto names = std::to_array<std::pair<std::string_view, std::string_view>>({
        { "w_m67", "Frag" },
        { "w_f1", "Frag" },
        { "w_m18", "Smoke" },
        { "w_m84", "Flash" },
        { "w_anm14", "Incendiary" },
        { "w_molotov", "Molotov" },
        { "w_flare_projectile", "Flare" },
    });
    const auto found = std::ranges::find(names, model, &std::pair<std::string_view, std::string_view>::first);
    return found != names.end() ? found->second : std::string_view{};
}

volk::dma::Task GrenadeTracker::update(uint64_t client, std::span<const CEntInfo> slots) {
    const auto thrown_type = static_cast<uint32_t>(client + Offsets::Client::C_GrenadeThrownBase_vtable);
    const auto smoke_type = static_cast<uint32_t>(client + Offsets::Client::C_SmokeGrenade_vtable);

    std::unordered_set<uint32_t> present;
    std::vector<Grenade> added;
    for (size_t index = 0; index < slots.size(); ++index) {
        if (!slots[index].m_pEntity) continue;
        const uint32_t handle = make_handle(static_cast<uint32_t>(index), slots[index].m_SerialNumber);
        present.insert(handle);
        if (!known.contains(handle)) added.push_back({ .address = slots[index].m_pEntity, .handle = handle });
    }
    std::erase_if(known, [&](uint32_t handle) { return !present.contains(handle); });
    std::erase_if(grenades, [&](const Grenade& grenade) { return !present.contains(grenade.handle); });

    {
        volk::dma::Gather g;
        for (Grenade& entity : added) g.read(entity.address, &entity.type);
        co_await g;
    }
    for (Grenade& entity : added) {
        if (!entity.type) continue;
        entity.is_smoke = entity.type == smoke_type;
        if (entity.is_smoke || entity.type == thrown_type) {
            const auto model = co_await volk::dma::read<uint32_t>(entity.address + Offsets::C_BaseEntity::m_pModel);
            if (!model) continue;
            const std::string model_name = co_await read_model_name(model);
            if (model_name.empty()) continue;
            entity.name = grenade_name(model_name);
            if (!entity.name.empty()) grenades.push_back(entity);
        }
        known.insert(entity.handle);
    }
}
