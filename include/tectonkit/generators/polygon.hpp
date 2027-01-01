// SPDX-FileCopyrightText: 2026 Mohammadreza Mohseni
// SPDX-License-Identifier: Apache-2.0
// TECTON KIT | Original author: Mohammadreza Mohseni
// https://github.com/mohsenicreative/TECTON-KIT

#pragma once
#include <functional>
#include <tectonkit/generators/pattern.hpp>
#include <tectonkit/generators/placement.hpp>
namespace tectonkit {
struct Bounds {
    planar::Point2 low, high;
};
using PanelVisitor = std::function<bool(const planar::Ring&, PanelKey)>;
// Shared by the gallery and generation. Bounds and output are in millimetres.
bool polygon_layout(const Lattice& grid, Bounds bounds, double degrees, const PanelVisitor& visitor,
                    const Repeat& repeat = {}, double margin = 0);
using MotifVisitor = std::function<bool(const planar::Ring&, PanelKey, const Element&, Point size,
                                        double elevation)>;
bool motif_layout(const Motif&, const Lattice&, Bounds, double degrees, const Repeat&,
                  double margin, const MotifVisitor&);
PatternResult polygon_pattern(const planar::Boundary&, const PanelPattern&, std::size_t budget,
                              Inspection* inspection = nullptr);
} // namespace tectonkit
