// SPDX-FileCopyrightText: 2026 Mohammadreza Mohseni
// SPDX-License-Identifier: Apache-2.0
// TECTON KIT | Original author: Mohammadreza Mohseni
// https://github.com/mohsenicreative/TECTON-KIT

#pragma once
#include <optional>
#include <tectonkit/generators/execution.hpp>
namespace tectonkit::detail {
struct Job {
    planar::Ring ring;
    PanelKey key;
    Frame pose;
    Point anchor;
    double height;
    int element;
    bool active;
    bool operator==(const Job&) const = default;
};
using Build = std::function<bool(const Job&, Floor&, std::size_t&, std::size_t&, FloorError&)>;
FloorResult run_jobs(const PanelPattern&, const planar::Boundary&, std::vector<Job>&, std::size_t,
                     Inspection&, const Build&, bool replay = false);
struct FieldRegion {
    Point low, high;
    Projection axes;
    bool world;
    bool contains(Point, const Frame&) const;
};
std::optional<std::vector<FieldRegion>> changed_regions(const LayerStack&, const LayerStack&);
std::optional<FloorResult> replay_layout(const PanelPattern&, const planar::Boundary&,
                                         planar::Point2, planar::Point2, std::size_t, Inspection&,
                                         const Build&);
} // namespace tectonkit::detail
