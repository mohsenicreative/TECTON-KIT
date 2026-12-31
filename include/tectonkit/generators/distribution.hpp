// SPDX-FileCopyrightText: 2026 Mohammadreza Mohseni
// SPDX-License-Identifier: Apache-2.0
// TECTON KIT | Original author: Mohammadreza Mohseni
// https://github.com/mohsenicreative/TECTON-KIT

#pragma once
#include <tectonkit/core/planar.hpp>

namespace tectonkit {
// Persistent IDs. Legacy delegates to the original stagger flag.
enum class PatternId : int {
    legacy = -1,
    aligned = 0,
    half = 1,
    third = 2,
    random_rows = 3,
    quarter = 4,
    zigzag = 5,
    checker = 6,
    basket = 7,
    diagonal = 8,
    herringbone = 9,
    chevron = 10,
    hexagon = 11,
    fifth = 12,
    paired = 13,
    wave = 14,
    basket3 = 15,
    basket4 = 16,
    diamond = 17,
    triangles = 18,
    alternating = 19,
    motif = 20
};
struct Distribution {
    bool operator==(const Distribution&) const = default;
    PatternId pattern = PatternId::legacy;
    int seed = 0;
    int density_percent = 100;
    int height_variation_percent = 0;
    [[nodiscard]] bool valid() const noexcept;
    [[nodiscard]] PatternId resolve(bool stagger) const noexcept;
};
struct PanelKey {
    bool operator==(const PanelKey&) const = default;
    planar::Tick row, column;
};
struct PanelSample {
    bool present;
    planar::Tick height;
};

// Dimensions in positive 0.1 mm ticks within the generator limits.
// Offsets are measured left from the lattice origin.
[[nodiscard]] planar::Tick row_shift(PatternId pattern, int seed, planar::Tick row,
                                     planar::Tick pitch) noexcept;
[[nodiscard]] PanelSample sample_panel(const Distribution& distribution, PanelKey key,
                                       planar::Tick thickness) noexcept;
} // namespace tectonkit
