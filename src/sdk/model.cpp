#include "model.hh"

#include <array>
#include <string_view>

#include "core/offsets.hh"

volk::dma::ValueTask<std::string> read_model_name(uint32_t model) {
    auto path = co_await volk::dma::read<std::array<char, 64>>(model + Offsets::model_t::name);
    path.back() = 0;

    std::string_view name = path.data();
    name.remove_prefix(name.rfind('/') + 1);
    co_return std::string{ name.substr(0, name.find('.')) };
}
