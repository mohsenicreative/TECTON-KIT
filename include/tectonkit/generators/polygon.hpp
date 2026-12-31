// SPDX-FileCopyrightText: 2026 Mohammadreza Mohseni
// SPDX-License-Identifier: Apache-2.0
// TECTON KIT | Original author: Mohammadreza Mohseni
// https://github.com/mohsenicreative/TECTON-KIT

#pragma once
#include <functional>
#include <tectonkit/generators/floor.hpp>
#include <tectonkit/generators/placement.hpp>
namespace tectonkit {
struct Bounds {
    planar::Point2 low, high;
};
using PanelVisitor = std::function<bool(const planar::Ring&, PanelKey)>;
// Shared by the gallery and generation. Bounds and output are in millimetres.
bool polygon_layout(const Lattice& grid, Bounds bounds, double degrees, const PanelVisitor& visitor,
                    const Repeat& repeat = {}, double margin = 0);
FloorResult polygon_floor(const planar::Boundary&, const PanelPattern&, std::size_t budget);
} // namespace tectonkit
