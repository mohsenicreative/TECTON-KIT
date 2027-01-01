// SPDX-FileCopyrightText: 2026 Mohammadreza Mohseni
// SPDX-License-Identifier: Apache-2.0
// TECTON KIT | Original author: Mohammadreza Mohseni
// https://github.com/mohsenicreative/TECTON-KIT

#pragma once
#include <atomic>
#include <tectonkit/generators/conform.hpp>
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

// Faces address the authoritative mesh. Translated copies use the same corner streams.
struct DetailGroup {
    std::size_t triangles = 0;
    std::vector<std::size_t> first_faces;
    // Non-empty when different corner attributes are packed into one translated mesh.
    std::vector<std::size_t> packed_faces;
    int material = 0;
};
struct DetailPlan {
    std::vector<DetailGroup> groups;
    std::size_t bytes = 0, count = 0;
};
DetailPlan plan_detail(const PatternGeometry&, const Inspection&, std::size_t budget) noexcept;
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
    std::shared_ptr<CollisionFrame> scan;
    std::shared_ptr<const CollisionFrame> prior;
    PanelPattern pattern;
    bool projecting;
    TargetMesh target;
    ConformSettings settings;
    ProjectionReport report;
    std::shared_ptr<ProjectionCache> projection;
    Execution run;
    PatternResult result = PatternError::cancelled;
    friend class RefinementQueue;
    void compute() noexcept;

  public:
    const PreviewStamp stamp;
    const planar::Boundary input;
    Refinement(PreviewStamp, const planar::Boundary&, const PanelPattern&, const Execution&,
               const TargetMesh*, const ConformSettings&, std::shared_ptr<ProjectionCache>);
    Refinement(PreviewStamp, std::shared_ptr<CollisionFrame>,
               std::shared_ptr<const CollisionFrame>);
    std::shared_ptr<const CollisionFrame> take_scan(PreviewStamp);
    bool matches(const PanelPattern& other, const TargetMesh* mesh = nullptr,
                 const ConformSettings& cfg = {}) const {
        return projecting == (mesh != nullptr) && (!mesh || (settings == cfg && target == *mesh)) &&
               pattern.stack == other.stack && pattern.openings == other.openings;
    }
    void cancel() noexcept { stop.request_stop(); }
    bool ready() const noexcept { return finished.load(); }
    bool take(PreviewStamp expected, const planar::Boundary&, Execution&, PatternResult&,
              ProjectionReport* = nullptr);
};
std::shared_ptr<Refinement> start_refinement(PreviewStamp, const planar::Boundary&,
                                             const PanelPattern&, const Execution&,
                                             const TargetMesh* = nullptr,
                                             const ConformSettings& = {},
                                             std::shared_ptr<ProjectionCache> = {}) noexcept;
std::shared_ptr<Refinement> start_scan(PreviewStamp, CollisionFrame&&,
                                       std::shared_ptr<const CollisionFrame> = {}) noexcept;
void shutdown_refinements();
} // namespace tectonkit
