// SPDX-FileCopyrightText: 2026 Mohammadreza Mohseni
// SPDX-License-Identifier: Apache-2.0
// TECTON KIT | Original author: Mohammadreza Mohseni
// https://github.com/mohsenicreative/TECTON-KIT

#include <algorithm>
#include <cmath>
#include <condition_variable>
#include <deque>
#include <map>
#include <mutex>
#include <tectonkit/generators/viewport.hpp>
#include <thread>

namespace tectonkit {
bool use_bounds(double span, double width, int pixels, int threshold, bool previous) noexcept {
    return std::isfinite(span) && std::isfinite(width) && span > 0 && width > 0 && pixels > 0 &&
           threshold > 0 && span / width * pixels < threshold * (previous ? 1.2 : 1.);
}
bool outside(const PreviewBox& box, const std::array<ClipPlane, 4>& planes) noexcept {
    for (auto [n, d] : planes) {
        auto x = n.x * (n.x >= 0 ? box.high.x : box.low.x);
        auto y = n.y * (n.y >= 0 ? box.high.y : box.low.y);
        auto z = n.z * (n.z >= 0 ? box.high.z : box.low.z);
        double margin = 1e-5 * (1 + std::abs(x) + std::abs(y) + std::abs(z) + std::abs(d));
        if (x + y + z + d < -margin)
            return true;
    }
    return false;
}
std::vector<Cluster> partition_preview(Cluster boxes) {
    if (boxes.empty() || boxes.size() > 20000)
        return {};
    for (auto b : boxes)
        if (!(b.high.x > b.low.x && b.high.y > b.low.y && b.high.z > b.low.z &&
              std::isfinite(b.high.x - b.low.x) && std::isfinite(b.high.y - b.low.y) &&
              std::isfinite(b.high.z - b.low.z)))
            return {};
    std::vector<Cluster> out;
    // Bound submissions for large views while keeping small edits local.
    const auto capacity = std::max<std::ptrdiff_t>(64, (boxes.size() + 31) / 32);
    auto split = [&](auto& self, auto first, auto last) -> void {
        if (last - first <= capacity) {
            out.emplace_back(first, last);
            return;
        }
        auto center = [](const PreviewBox& b) {
            return std::array{b.low.x * .5 + b.high.x * .5, b.low.y * .5 + b.high.y * .5,
                              b.low.z * .5 + b.high.z * .5};
        };
        auto lo = center(*first), hi = lo;
        for (auto it = first; it != last; ++it) {
            auto v = center(*it);
            for (int j = 0; j < 3; ++j) {
                lo[j] = std::min(lo[j], v[j]);
                hi[j] = std::max(hi[j], v[j]);
            }
        }
        int axis = 0;
        for (int j = 1; j < 3; ++j)
            if (hi[j] - lo[j] > hi[axis] - lo[axis])
                axis = j;
        std::stable_sort(first, last,
                         [&](auto& a, auto& b) { return center(a)[axis] < center(b)[axis]; });
        auto mid = first + (last - first) / 2;
        self(self, first, mid);
        self(self, mid, last);
    };
    split(split, boxes.begin(), boxes.end());
    return out;
}
DetailPlan plan_detail(const PatternGeometry& geometryResult, const Inspection& trace,
                       std::size_t budget) noexcept try {
    constexpr std::size_t placement_bytes = 128,
                          corner_bytes = 6 * 3 * sizeof(float) + sizeof(unsigned);
    if (!budget || geometryResult.mesh.triangles.size() > 2500000)
        return {};
    // Packed geometry also needs at least one triangle per nonempty probe,
    // which costs more than a placement. Skip grouping if neither mode fits.
    if (trace.probes.size() > budget / placement_bytes) {
        size_t remaining = budget / placement_bytes;
        for (const auto& probe : trace.probes)
            if (probe.first != probe.end) {
                if (!remaining)
                    return {};
                --remaining;
            }
    }
    auto grouped = instances(geometryResult, trace, panel_candidate_limit, 128);
    auto* data = std::get_if<Instances>(&grouped);
    DetailPlan out;
    auto material = [](const SurfaceData& surface) -> int {
        if (surface.materials.empty())
            return 0;
        auto id = surface.materials.front();
        for (auto v : surface.materials)
            if (v != id)
                return -1;
        return id;
    };
    if (data && data->placements.size() > data->prototypes.size()) {
        out.count = data->placements.size();
        for (auto& part : data->prototypes) {
            auto id = part.surfaces.empty() ? 0 : material(part.surfaces.front());
            out.groups.push_back({part.mesh.triangles.size(), {}, {}, id});
        }
        if (out.groups.size() == 1)
            out.groups.front().first_faces.reserve(out.count);
        std::size_t first = 0;
        for (auto p : data->placements) {
            auto& group = out.groups[p.prototype];
            group.first_faces.push_back(first);
            first += group.triangles;
        }
    } else {
        // An SDK instance UV override is constant over a mesh. Preserve unique UV
        // transforms by packing corner streams into bounded batches per material.
        if (!data && std::get<PatternError>(grouped) != PatternError::work_limit)
            return {};
        if (!valid_triangles(geometryResult.mesh) ||
            geometryResult.mesh.triangles.size() > budget / (3 * corner_bytes))
            return {};
        std::map<int, std::size_t> slots;
        size_t face = 0, surface = 0;
        for (auto& p : trace.probes) {
            if (p.first == p.end)
                continue;
            if (p.first != face || p.end <= face || p.end > geometryResult.mesh.triangles.size() ||
                ++out.count > panel_candidate_limit)
                return {};
            int id = 0;
            if (surface < geometryResult.surfaces.size() &&
                geometryResult.surfaces[surface].first_face == face) {
                auto& range = geometryResult.surfaces[surface++];
                if (!range.materials.empty() && range.materials.size() != p.end - face)
                    return {};
                id = material(range);
            }
            auto slot = slots.find(id);
            if (slot == slots.end() || out.groups[slot->second].triangles + p.end - face > 8192) {
                if (out.groups.size() >= 128)
                    return {};
                slots[id] = out.groups.size();
                out.groups.push_back({0, {face}, {}, id});
            }
            auto& group = out.groups[slots[id]];
            group.triangles += p.end - face;
            while (face < p.end)
                group.packed_faces.push_back(face++);
        }
        if (face != geometryResult.mesh.triangles.size() ||
            surface != geometryResult.surfaces.size() || out.count <= out.groups.size())
            return {};
    }
    for (auto& group : out.groups) {
        auto bytes = group.first_faces.size() * placement_bytes;
        if (bytes > budget - out.bytes)
            return {};
        out.bytes += bytes;
        if (group.triangles > (budget - out.bytes) / (3 * corner_bytes))
            return {};
        out.bytes += group.triangles * 3 * corner_bytes;
    }
    return out;
} catch (...) {
    return {};
}

Refinement::Refinement(PreviewStamp id, const planar::Boundary& rings, const PanelPattern& options,
                       const Execution& source, const TargetMesh* mesh, const ConformSettings& cfg,
                       std::shared_ptr<ProjectionCache> prepared)
    : pattern(options), projecting(mesh != nullptr), target(mesh ? *mesh : TargetMesh{}),
      settings(cfg), projection(source.cache_limit ? std::move(prepared) : nullptr), stamp(id),
      input(rings) {
    run.workers = source.workers;
    run.maximum = source.maximum;
    run.cache_limit = source.cache_limit;
    run.cache = source.cache;
    run.sweeps = source.sweeps;
    run.stop = stop.get_token();
}
Refinement::Refinement(PreviewStamp id, std::shared_ptr<CollisionFrame> data,
                       std::shared_ptr<const CollisionFrame> previous)
    : scan(std::move(data)), prior(std::move(previous)), projecting(false), stamp(id) {
    run.stop = stop.get_token();
}
std::shared_ptr<const CollisionFrame> Refinement::take_scan(PreviewStamp expected) {
    if (!ready() || stamp != expected || stop.stop_requested() || consumed.exchange(true))
        return {};
    return std::move(scan);
}
void Refinement::compute() noexcept {
    if (scan) {
        try {
            scan->scan(run, prior.get());
        } catch (...) {
            scan->trace.execution = nullptr;
            scan->trace.incomplete = true;
        }
        prior.reset();
        finished.store(true);
        return;
    }
    try {
        Inspection trace;
        trace.capture = false;
        trace.execution = &run;
        if (projecting) {
            // Only share the read-only index. A mismatch builds a private replacement.
            auto index = std::move(projection);
            result = conform(input, pattern, target, settings, report, 64u << 20, &trace,
                             run.cache_limit ? &index : nullptr);
        } else
            result = generate_pattern(input, pattern, 64u << 20, &trace);
    } catch (...) {
        result = PatternError::allocation;
    }
    finished.store(true);
}
bool Refinement::take(PreviewStamp expected, const planar::Boundary& rings, Execution& dest,
                      PatternResult& output, ProjectionReport* details) {
    if (projecting != (details != nullptr) || !ready() || stop.stop_requested() ||
        stamp != expected || input != rings || consumed.exchange(true) ||
        !std::holds_alternative<PatternGeometry>(result))
        return false;
    if (details)
        *details = std::move(report);
    dest.stats = run.stats;
    if (!dest.stats.retained || dest.stats.retained > dest.cache_limit) {
        run.cache.reset();
        run.sweeps.reset();
        dest.stats.retained = dest.stats.last_retained_slot = 0;
    }
    dest.sweeps = run.cache ? std::move(run.sweeps) : nullptr;
    dest.cache = std::move(run.cache);
    output = std::move(result);
    return true;
}
class RefinementQueue {
    std::mutex mutex;
    std::condition_variable changed;
    std::deque<std::shared_ptr<Refinement>> pending;
    std::shared_ptr<Refinement> active;
    bool closed = false;
    std::jthread coordinator;
    void loop() {
        std::unique_lock lock(mutex);
        for (;;) {
            changed.wait(lock, [&] { return closed || !pending.empty(); });
            if (closed)
                return;
            active = std::move(pending.front());
            pending.pop_front();
            lock.unlock();
            active->compute();
            lock.lock();
            active.reset();
        }
    }

  public:
    ~RefinementQueue() { shutdown(); }
    void shutdown() {
        {
            std::lock_guard lock(mutex);
            if (closed)
                return;
            closed = true;
            if (active)
                active->cancel();
            for (auto& ticket : pending) {
                ticket->cancel();
                ticket->finished = true;
            }
            pending.clear();
            changed.notify_all();
        }
        if (coordinator.joinable())
            coordinator.join();
    }
    bool submit(const std::shared_ptr<Refinement>& job) {
        std::lock_guard lock(mutex);
        std::erase_if(pending, [](auto& item) {
            if (!item->stop.stop_requested())
                return false;
            item->finished = true;
            return true;
        });
        if (closed || pending.size() >= 2)
            return false;
        if (!coordinator.joinable())
            coordinator = std::jthread([this] { loop(); });
        pending.push_back(job);
        changed.notify_one();
        return true;
    }
};
static RefinementQueue& queue() {
    // The coordinator must be destroyed before the pool that serves it.
    static RefinementQueue jobs;
    return jobs;
}
std::shared_ptr<Refinement> start_refinement(PreviewStamp stamp, const planar::Boundary& input,
                                             const PanelPattern& pattern, const Execution& source,
                                             const TargetMesh* mesh, const ConformSettings& cfg,
                                             std::shared_ptr<ProjectionCache> prepared) noexcept
    try {
    if (mesh && (mesh->mesh.vertices.size() > 500000 || mesh->mesh.triangles.size() > 250000 ||
                 mesh->selected.size() > 250000 || pattern.path.enabled))
        return {};
    if (source.cancelled() || !pattern.stack.valid() || pattern.stack.route ||
        !pattern.projection_mask.empty())
        return {};
    (void)pool_size();
    auto job =
        std::make_shared<Refinement>(stamp, input, pattern, source, mesh, cfg, std::move(prepared));
    return queue().submit(job) ? job : nullptr;
} catch (...) {
    return {};
}
std::shared_ptr<Refinement> start_scan(PreviewStamp stamp, CollisionFrame&& data,
                                       std::shared_ptr<const CollisionFrame> prior) noexcept try {
    data.trace.execution = nullptr;
    auto job = std::make_shared<Refinement>(
        stamp, std::make_shared<CollisionFrame>(std::move(data)), std::move(prior));
    return queue().submit(job) ? job : nullptr;
} catch (...) {
    return {};
}
void shutdown_refinements() { queue().shutdown(); }
} // namespace tectonkit
