// SPDX-FileCopyrightText: 2026 Mohammadreza Mohseni
// SPDX-License-Identifier: Apache-2.0
// TECTON KIT | Original author: Mohammadreza Mohseni
// https://github.com/mohsenicreative/TECTON-KIT

#pragma once
#include <span>
#include <tectonkit/core/mesh.hpp>
#include <tectonkit/core/planar.hpp>
namespace tectonkit::planar {
// A CCW cap, with one bit for each perimeter edge AB, BC and CA.
struct Cap {
    Ring vertices;
    std::vector<Triangle> triangles;
    std::vector<std::uint8_t> perimeter;
    std::vector<unsigned> component;
    unsigned components = 0;
    // Populated only by clip_prism. Entries coincide at silhouette vertices.
    std::vector<std::array<double, 2>> heights;
    // At most eight supporting planes. Bit sets identify real creases on each side.
    std::vector<std::array<unsigned, 2>> supports;
};
// Requires a normalized boundary and a convex CCW panel with 3..6 corners.
[[nodiscard]] std::variant<Cap, Error> clip_panel(const Boundary&, const Ring&, std::size_t& work);
// Positive oriented extrusion of a convex 3..6 sided base, after an affine pose.
[[nodiscard]] std::variant<Cap, Error>
clip_prism(const Boundary&, const std::vector<Point>& base, Point rise, std::size_t& work,
           std::span<const std::array<double, 2>> excluded = {}, const Boundary& mask = {});
} // namespace tectonkit::planar
