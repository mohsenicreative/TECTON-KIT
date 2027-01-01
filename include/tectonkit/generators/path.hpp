// SPDX-FileCopyrightText: 2026 Mohammadreza Mohseni
// SPDX-License-Identifier: Apache-2.0
// TECTON KIT | Original author: Mohammadreza Mohseni
// https://github.com/mohsenicreative/TECTON-KIT

#pragma once
#include <optional>
#include <tectonkit/core/mesh.hpp>
#include <tectonkit/core/planar.hpp>

namespace tectonkit {
enum class Alignment { center, left, right };
enum class Join { miter, bevel, round };
enum class Bend { flexible, rigid, chord };
struct PathSettings {
    bool enabled = false, closed = false, reverse = false, unwrapped = true;
    Alignment alignment{};
    Join join{};
    double height = 2400, offset = 0, seam = 0, radius = 100, tolerance = .5;
    Bend bend{};
    bool split_corners = false;
    double split_angle = 35, corner_gap = 0; // Zero inherits the panel joint, in mm.
    bool valid() const noexcept;
};
struct Route {
    bool operator==(const Route&) const = default;
    struct Station {
        bool operator==(const Station&) const = default;
        planar::Point2 p, normal;
        double u;
    };
    std::vector<Station> stations;
    // Ordered exclusion bands in developed U. Shared by all rows and patterns.
    std::vector<std::array<double, 2>> joints;
    double length = 0, width = 0, shift = 0, seam_gap = 0;
    bool closed = false, unwrapped = true;
    Point map(Point) const noexcept;
    Point project(Point) const noexcept;
    planar::Point2 tangent(double u) const noexcept;
    bool fits(double low, double high) const noexcept;
};
// A closed input does not repeat the first point. Append one cubic to a nonempty route.
bool append_cubic(planar::Ring&, planar::Point2 control1, planar::Point2 control2,
                  planar::Point2 end, double tolerance);
std::optional<Route> build_route(planar::Ring, const PathSettings&, double thickness, double joint);
} // namespace tectonkit
