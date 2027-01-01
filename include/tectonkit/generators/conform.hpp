// SPDX-FileCopyrightText: 2026 Mohammadreza Mohseni
// SPDX-License-Identifier: Apache-2.0
// TECTON KIT | Original author: Mohammadreza Mohseni
// https://github.com/mohsenicreative/TECTON-KIT

#pragma once
#include <tectonkit/generators/inspection.hpp>

namespace tectonkit {
struct ConformSettings {
    bool operator==(const ConformSettings&) const = default;
    bool deform = false, align = true, smooth = true, selected = false;
    int subdivisions = 1;
    bool exact = false, adaptive = false, preserve = false, diagnostics = false;
    double tolerance = 1;
    double distance = 1000, offset = 0;
};
struct TargetMesh {
    bool operator==(const TargetMesh&) const = default;
    Mesh mesh;
    std::vector<std::uint8_t> selected;
};
class ProjectionCache;
enum class Coverage { placed, missed, distant, multiple };
struct ProjectionMark {
    Point base, hit;
    Coverage state;
};
struct ProjectionReport {
    std::size_t corner_samples = 0, corner_fallbacks = 0;
    double max_corner_error_mm = 0;
    std::vector<ProjectionMark> marks;
    std::vector<Point> problem_folds;
    std::size_t refined = 0;
    bool reused = false;
    // One-based source face IDs. Zero means no chart collision was found.
    std::size_t overlap_a = 0, overlap_b = 0;
    std::size_t faces = 0, ignored = 0, placed = 0, missed = 0, distant = 0, multiple = 0;
};
[[nodiscard]] PatternResult conform(const planar::Boundary&, const PanelPattern&, const TargetMesh&,
                                    const ConformSettings&, ProjectionReport&,
                                    std::size_t budget = 64 * 1024 * 1024,
                                    Inspection* inspection = nullptr,
                                    std::shared_ptr<ProjectionCache>* cache = nullptr);
} // namespace tectonkit
