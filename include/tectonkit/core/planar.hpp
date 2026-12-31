// SPDX-FileCopyrightText: 2026 Mohammadreza Mohseni
// SPDX-License-Identifier: Apache-2.0
// TECTON KIT | Original author: Mohammadreza Mohseni
// https://github.com/mohsenicreative/TECTON-KIT

#pragma once
#include <cstdint>
#include <variant>
#include <vector>

namespace tectonkit::planar {
struct Point2 {
    bool operator==(const Point2&) const = default;
    double x, y;
};
using Ring = std::vector<Point2>;
using Boundary = std::vector<Ring>;
enum class Error { invalid_ring, non_orthogonal, intersection, containment, limit, allocation };

// Coordinates in tenths of a millimetre. Each cell covers a half-open interval
// on each axis. Row zero starts at the minimum Y.
using Tick = std::int64_t;
inline constexpr Tick ticks_per_mm = 10;
inline constexpr std::size_t max_points = 128;
struct Region {
    std::vector<Tick> x, y;
    std::vector<std::uint8_t> inside;
    [[nodiscard]] bool filled(std::size_t i, std::size_t j) const {
        return inside[j * (x.size() - 1) + i] != 0;
    }
};

// Snap to the input lattice and validate arbitrary straight rings.
[[nodiscard]] std::variant<Boundary, Error> normalize(const Boundary& boundary);

// One simple outer ring and disjoint, strictly interior holes, in any order.
[[nodiscard]] std::variant<Region, Error> decompose(const Boundary& boundary);

// Index range of cells with positive overlap against [low,high).
struct Range {
    std::size_t first, end;
};
[[nodiscard]] Range overlap(const std::vector<Tick>& axis, Tick low, Tick high);
} // namespace tectonkit::planar
