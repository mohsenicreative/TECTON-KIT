// SPDX-FileCopyrightText: 2026 Mohammadreza Mohseni
// SPDX-License-Identifier: Apache-2.0
// TECTON KIT | Original author: Mohammadreza Mohseni
// https://github.com/mohsenicreative/TECTON-KIT

#include <tectonkit/generators/distribution.hpp>

namespace tectonkit {
namespace {
using planar::Tick;
// Independent channels keep surviving panels stable under density changes.
// Unsigned wraparound and fixed-width arithmetic are intentional.
std::uint32_t mix(std::uint32_t x) noexcept {
    x ^= x >> 16;
    x *= 0x7feb352dU;
    x ^= x >> 15;
    x *= 0x846ca68bU;
    return x ^ (x >> 16);
}
Tick draw(int seed, PanelKey key, std::uint32_t channel, Tick range) noexcept {
    auto x = mix(static_cast<std::uint32_t>(seed) ^ channel);
    x = mix(x ^ static_cast<std::uint32_t>(key.row));
    x = mix(x ^ static_cast<std::uint32_t>(key.column));
    return static_cast<Tick>((static_cast<std::uint64_t>(x) * static_cast<std::uint64_t>(range)) >>
                             32);
}
} // namespace
bool Distribution::valid() const noexcept {
    return pattern >= PatternId::legacy && pattern <= PatternId::alternating && seed >= 0 &&
           seed <= 1000000 && density_percent >= 0 && density_percent <= 100 &&
           height_variation_percent >= 0 && height_variation_percent <= 100;
}
PatternId Distribution::resolve(bool stagger) const noexcept {
    return pattern == PatternId::legacy ? (stagger ? PatternId::half : PatternId::aligned)
                                        : pattern;
}
Tick row_shift(PatternId pattern, int seed, Tick row, Tick pitch) noexcept {
    switch (pattern) {
    case PatternId::half:
        return row % 2 != 0 ? pitch / 2 : 0;
    case PatternId::fifth:
        return ((row % 5 + 5) % 5) * pitch / 5;
    case PatternId::paired:
        return (row % 4 + 4) % 4 >= 2 ? pitch / 2 : 0;
    case PatternId::wave: {
        constexpr Tick shifts[] = {0, 1, 3, 4, 3, 1};
        return shifts[(row % 6 + 6) % 6] * pitch / 5;
    }
    case PatternId::third:
        return ((row % 3 + 3) % 3) * pitch / 3;
    case PatternId::quarter:
        return ((row % 4 + 4) % 4) * pitch / 4;
    case PatternId::zigzag: {
        const Tick step = (row % 4 + 4) % 4;
        return (step == 3 ? 1 : step) * pitch / 3;
    }
    case PatternId::random_rows:
        return draw(seed, {row, 0}, 1, pitch);
    default:
        return 0;
    }
}
PanelSample sample_panel(const Distribution& d, PanelKey key, Tick thickness) noexcept {
    const bool present = d.density_percent == 100 || draw(d.seed, key, 2, 100) < d.density_percent;
    const Tick reduction = (thickness - 1) * d.height_variation_percent / 100;
    return {present, thickness - (reduction ? draw(d.seed, key, 3, reduction + 1) : 0)};
}
} // namespace tectonkit
