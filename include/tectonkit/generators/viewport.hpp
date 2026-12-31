// SPDX-FileCopyrightText: 2026 Mohammadreza Mohseni
// SPDX-License-Identifier: Apache-2.0
// TECTON KIT | Original author: Mohammadreza Mohseni
// https://github.com/mohsenicreative/TECTON-KIT

#pragma once
#include <atomic>
#include <tectonkit/generators/execution.hpp>

namespace tectonkit {
// Projected object diameter in pixels. Invalid view information always uses full detail.
bool use_bounds(double world_span, double view_width, int pixels, int threshold,
                bool previous = false) noexcept;
struct PreviewBox {
    Point low, high;
    bool operator==(const PreviewBox&) const = default;
};
struct ClipPlane {
    Point normal;
    double offset;
};
bool outside(const PreviewBox&, const std::array<ClipPlane, 4>&) noexcept;
using Cluster = std::vector<PreviewBox>;
std::vector<Cluster> partition_preview(Cluster boxes);

struct PreviewStamp {
    unsigned long long revision;
    unsigned owner;
    int time;
    bool operator==(const PreviewStamp&) const = default;
};
// The caller owns a ticket. The queue retains only CPU values and never a host poll.
class Refinement {
    std::stop_source stop;
    std::atomic<bool> finished{false};
    std::atomic<bool> consumed{false};
    PanelPattern pattern;
    Execution run;
    FloorResult result = FloorError::cancelled;
    friend class RefinementQueue;
    void compute() noexcept;

  public:
    const PreviewStamp stamp;
    const planar::Boundary input;
    Refinement(PreviewStamp, const planar::Boundary&, const PanelPattern&, const Execution&);
    bool matches(const PanelPattern& other) const {
        return pattern.stack == other.stack && pattern.openings == other.openings;
    }
    void cancel() noexcept { stop.request_stop(); }
    bool ready() const noexcept { return finished.load(); }
    bool take(PreviewStamp expected, const planar::Boundary&, Execution&, FloorResult&);
};
std::shared_ptr<Refinement> start_refinement(PreviewStamp, const planar::Boundary&,
                                             const PanelPattern&, const Execution&) noexcept;
void shutdown_refinements();
} // namespace tectonkit
