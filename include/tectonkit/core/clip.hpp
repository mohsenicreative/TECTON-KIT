// SPDX-FileCopyrightText: 2026 Mohammadreza Mohseni
// SPDX-License-Identifier: Apache-2.0
// TECTON KIT | Original author: Mohammadreza Mohseni
// https://github.com/mohsenicreative/TECTON-KIT

#pragma once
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
};
// Requires a normalized boundary and a convex CCW panel with 3..6 corners.
[[nodiscard]] std::variant<Cap, Error> clip_panel(const Boundary&, const Ring&, std::size_t& work);
} // namespace tectonkit::planar
