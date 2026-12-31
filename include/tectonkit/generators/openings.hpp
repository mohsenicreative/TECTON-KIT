// SPDX-FileCopyrightText: 2026 Mohammadreza Mohseni
// SPDX-License-Identifier: Apache-2.0
// TECTON KIT | Original author: Mohammadreza Mohseni
// https://github.com/mohsenicreative/TECTON-KIT

#pragma once
#include <tectonkit/core/planar.hpp>
namespace tectonkit {
enum class CutKind : int { door = 1, window, spline };
struct Opening {
    bool operator==(const Opening&) const = default;
    CutKind kind = CutKind::door;
    double u = 0, v = 0, width = 900, height = 2100;
    planar::Ring profile;
};
struct Openings {
    bool operator==(const Openings&) const = default;
    static constexpr int capacity = 16;
    double border = 0, clearance = 0;
    std::vector<Opening> cuts;
    bool active() const noexcept { return border != 0 || clearance != 0 || !cuts.empty(); }
};
// Distances from the untrimmed lower left of the developed surface.
[[nodiscard]] std::variant<planar::Boundary, planar::Error> cut_openings(const planar::Boundary&,
                                                                         const Openings&);
} // namespace tectonkit
