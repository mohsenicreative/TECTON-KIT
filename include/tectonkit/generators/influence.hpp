// SPDX-FileCopyrightText: 2026 Mohammadreza Mohseni
// SPDX-License-Identifier: Apache-2.0
// TECTON KIT | Original author: Mohammadreza Mohseni
// https://github.com/mohsenicreative/TECTON-KIT

#pragma once
#include <tectonkit/core/planar.hpp>
namespace tectonkit {
struct Strength {
    int density = 100, height = 0;
    bool valid() const noexcept;
    bool enabled() const noexcept { return density || height; }
};
struct Segment2 {
    planar::Point2 a, b;
};
struct DistanceField {
    // A collapsed segment represents a point.
    std::vector<Segment2> segments;
    double radius_mm = 500;
    Strength strength{};
};
struct GrayField {
    std::size_t width = 0, height = 0;
    std::vector<std::uint8_t> pixels; // Top row first, linear intensity.
    Strength strength{};
    double sample(double u, double v) const noexcept;
};
struct Factors {
    double density = 1, height = 1;
};
struct Influences {
    static constexpr std::size_t max_segments = 1024, max_side = 4096;
    DistanceField object{}, spline{};
    GrayField image{};
    [[nodiscard]] bool valid() const noexcept;
    // Prevalidated snapshot. Coordinates in mm and normalized bounds (V up).
    [[nodiscard]] Factors sample(planar::Point2 point, double u, double v) const noexcept;
};
} // namespace tectonkit
