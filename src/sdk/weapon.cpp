#include "weapon.hh"

#include <algorithm>
#include <array>

#include "core/offsets.hh"
#include "entitylist.hh"

std::string weapon_display_name(std::string_view print_name) {
    constexpr std::string_view prefix = "#weapon_";
    if (!print_name.starts_with(prefix)) return std::string{ print_name };

    std::string name{ print_name.substr(prefix.size()) };
    std::ranges::transform(name, name.begin(), [](char c) {
        if (c == '_') return ' ';
        return c >= 'a' && c <= 'z' ? static_cast<char>(c - 'a' + 'A') : c;
    });
    return name;
}

volk::dma::ValueTask<std::string> read_weapon_name(uint64_t client, uint32_t handle) {
    const uint32_t weapon = co_await read_entity(client, handle);
    if (!weapon) co_return std::string{};

    auto print_name = co_await volk::dma::read<std::array<char, 80>>(weapon + Offsets::C_INSWeapon::m_WeaponDefinition + Offsets::weaponDefinition_t::print_name);
    print_name.back() = 0;
    co_return weapon_display_name(print_name.data());
}
