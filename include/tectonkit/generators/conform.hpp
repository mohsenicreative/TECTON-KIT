// SPDX-FileCopyrightText: 2026 Mohammadreza Mohseni
// SPDX-License-Identifier: Apache-2.0
// TECTON KIT | Original author: Mohammadreza Mohseni
// https://github.com/mohsenicreative/TECTON-KIT

#pragma once
#include <tectonkit/generators/inspection.hpp>

namespace tectonkit {
struct ConformSettings {
    bool deform = false, align = true, smooth = true, selected = false;
    int subdivisions = 1;
    double distance = 1000, offset = 0;
};
struct TargetMesh {
    Mesh mesh;
    std::vector<std::uint8_t> selected;
};
struct ProjectionReport {
    std::size_t faces = 0, ignored = 0, placed = 0, missed = 0, distant = 0, multiple = 0;
};
[[nodiscard]] FloorResult conform(const planar::Boundary&, const PanelPattern&, const TargetMesh&,
                                  const ConformSettings&, ProjectionReport&,
                                  std::size_t budget = 64 * 1024 * 1024,
                                  Inspection* inspection = nullptr);
} // namespace tectonkit
