// SPDX-FileCopyrightText: 2026 Mohammadreza Mohseni
// SPDX-License-Identifier: Apache-2.0
// TECTON KIT | Original author: Mohammadreza Mohseni
// https://github.com/mohsenicreative/TECTON-KIT

#pragma once
#include <optional>
#include <tectonkit/generators/execution.hpp>
namespace tectonkit::detail {
std::shared_ptr<const void> panel_token(const Execution&, size_t);
void merge_panel(PatternGeometry&, const PatternGeometry&);
size_t panel_bytes(const PatternGeometry&);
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
using Build = std::function<bool(const Job&, PatternGeometry&, std::size_t&, std::size_t&,
                                 PatternError&, const std::function<bool()>&)>;
PatternResult run_jobs(const PanelPattern&, const planar::Boundary&, std::vector<Job>&, std::size_t,
                       Inspection&, const Build&, bool replay = false);
struct FieldRegion {
    Point low, high;
    Projection axes;
    bool world;
    std::size_t width = 0, height = 0;
    std::vector<bool> pixels;
    bool contains(Point, const Frame&) const;
    FieldRegion(Point a, Point b, Projection p, bool global)
        : low(a), high(b), axes(p), world(global) {}
};
std::optional<std::vector<FieldRegion>> changed_regions(const LayerStack&, const LayerStack&,
                                                        planar::Point2, planar::Point2);
bool borrow_job(const Inspection&, const std::vector<FieldRegion>&, const Frame&, std::size_t,
                PanelKey, Point, const planar::Ring&);
std::optional<PatternResult> replay_layout(const PanelPattern&, const planar::Boundary&,
                                           planar::Point2, planar::Point2, std::size_t, Inspection&,
                                           const Build&, std::vector<FieldRegion>&);
} // namespace tectonkit::detail
