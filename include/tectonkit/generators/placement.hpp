// SPDX-FileCopyrightText: 2026 Mohammadreza Mohseni
// SPDX-License-Identifier: Apache-2.0
// TECTON KIT | Original author: Mohammadreza Mohseni
// https://github.com/mohsenicreative/TECTON-KIT

#pragma once
#include <tectonkit/generators/distribution.hpp>
namespace tectonkit {
struct Placement {
    PanelKey key;
    planar::Tick x, y, width, depth;
    bool occupied;
};
struct Lattice {
    PatternId pattern;
    int seed;
    planar::Tick width, depth, gap, u, v;
};
constexpr planar::Tick strips(PatternId id) noexcept {
    return id == PatternId::basket    ? 2
           : id == PatternId::basket3 ? 3
           : id == PatternId::basket4 ? 4
                                      : 0;
}
// Inputs are validated ticks in local coordinates relative to the bounds minimum.
// Visit empty checker cells too, so a sparse layout cannot evade work limits.
template <class Visit>
bool place_panels(const Lattice& grid, planar::Tick extent_u, planar::Tick extent_v, Visit visit) {
    using planar::Tick;
    const auto [pattern, seed, w, d, gap, u, v] = grid;
    const auto weave = strips(pattern);
    const Tick du = weave ? weave * (d + gap) : w + gap;
    const Tick dv = weave ? du : d + gap;
    if (du <= 0 || dv <= 0)
        return false;
    auto phase = [](Tick delta, Tick pitch) { return (delta % pitch - pitch) % pitch; };
    const Tick first = phase(v, dv);
    Tick row = (first - v) / dv;
    for (Tick y = first; y < extent_v; y += dv, ++row) {
        const auto delta = u - row_shift(pattern, seed, row, du);
        const auto start = phase(delta, du);
        Tick column = (start - delta) / du;
        for (Tick x = start; x < extent_u; x += du, ++column) {
            const bool alternate = (row + column) % 2 != 0;
            if (weave) {
                for (Tick piece = 0; piece < weave; ++piece) {
                    const Tick offset = piece * (d + gap);
                    // Scaling a signed column and adding the strip index
                    // preserves independent keys on both sides of the origin.
                    if (!visit(Placement{{row, weave * column + piece},
                                         x + (alternate ? offset : 0),
                                         y + (alternate ? 0 : offset),
                                         alternate ? d : du - gap,
                                         alternate ? dv - gap : d,
                                         true}))
                        return false;
                }
            } else if (!visit(Placement{
                           {row, column}, x, y, w, d, pattern != PatternId::checker || !alternate}))
                return false;
        }
    }
    return true;
}
} // namespace tectonkit
