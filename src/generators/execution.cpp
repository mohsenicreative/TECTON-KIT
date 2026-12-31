// SPDX-FileCopyrightText: 2026 Mohammadreza Mohseni
// SPDX-License-Identifier: Apache-2.0
// TECTON KIT | Original author: Mohammadreza Mohseni
// https://github.com/mohsenicreative/TECTON-KIT

#include "jobs.hpp"
#include <algorithm>
#include <atomic>
#include <cmath>
#include <map>
#include <system_error>
#include <thread>
#include <tuple>

namespace tectonkit {
namespace {
struct Piece {
    detail::Job job;
    Floor floor;
    std::size_t cost = 0, work = 0;
};
template <class T> std::size_t storage(const std::vector<T>& v) { return v.capacity() * sizeof(T); }
std::size_t bytes(const Mesh& m) { return storage(m.vertices) + storage(m.triangles); }
std::size_t bytes(const SurfaceData& s) {
    auto n = storage(s.materials);
    for (int i = 0; i < SurfaceSettings::channels; ++i)
        n += bytes(s.map(i));
    return n;
}
std::size_t bytes(const Floor& f) {
    auto n = bytes(f.mesh) + storage(f.surfaces) + storage(f.visible) + storage(f.rim_chart) +
             storage(f.normals) + storage(f.smoothing);
    for (auto& s : f.surfaces)
        n += bytes(s);
    return n;
}
template <class T> void append(std::vector<T>& dst, const std::vector<T>& src) {
    dst.insert(dst.end(), src.begin(), src.end());
}
void append(Floor& dst, const Floor& src) {
    auto vertex = static_cast<unsigned>(dst.mesh.vertices.size());
    auto first = dst.mesh.triangles.size();
    append(dst.mesh.vertices, src.mesh.vertices);
    for (auto tri : src.mesh.triangles) {
        for (auto& v : tri)
            v += vertex;
        dst.mesh.triangles.push_back(tri);
    }
    for (auto& s : src.surfaces) {
        dst.surfaces.push_back(s);
        dst.surfaces.back().first_face += first;
    }
    append(dst.normals, src.normals);
    append(dst.visible, src.visible);
    append(dst.smoothing, src.smoothing);
    append(dst.rim_chart, src.rim_chart);
    dst.occupied_tiles += src.occupied_tiles;
    dst.discarded_pieces += src.discarded_pieces;
    dst.hard_edges += src.hard_edges;
    dst.reduced_edges += src.reduced_edges;
}
} // namespace
class PanelCache {
  public:
    planar::Boundary boundary, mask;
    SurfaceSettings surface;
    EdgeSettings edges;
    Motif motif;
    int seed;
    bool clip, transform;
    double minimum;
    std::vector<std::array<double, 2>> bands;
    std::vector<std::shared_ptr<const Piece>> pieces;
    PanelCache(const PanelPattern& g, const planar::Boundary& b)
        : boundary(b), mask(g.projection_mask), surface(g.surface), edges(g.edges), motif(g.motif),
          seed(g.distribution.seed), clip(g.clip_after), transform(!g.stack.rows.empty()),
          minimum(g.minimum_cut_mm) {
        if (g.stack.route)
            bands = g.stack.route->joints;
    }
    bool matches(const PanelPattern& g, const planar::Boundary& b) const {
        return clip == g.clip_after && transform == !g.stack.rows.empty() &&
               minimum == g.minimum_cut_mm && seed == g.distribution.seed && surface == g.surface &&
               edges == g.edges && boundary == b && mask == g.projection_mask && motif == g.motif &&
               (g.stack.route ? bands == g.stack.route->joints : bands.empty());
    }
    std::size_t footprint() const {
        auto n = sizeof(*this) + storage(boundary) + storage(mask) + storage(pieces) +
                 storage(bands) + storage(motif.elements);
        for (auto& ring : boundary)
            n += storage(ring);
        for (auto& ring : mask)
            n += storage(ring);
        auto add = [&](const MeshChoice& e) { n += bytes(e) + bytes(e.mesh) + storage(e.visible); };
        for (auto& e : motif.elements) {
            add(e);
            n += storage(e.alternatives);
            for (auto& v : e.alternatives)
                add(v);
        }
        return n;
    }
};
FloorResult detail::run_jobs(const PanelPattern& g, const planar::Boundary& b,
                             std::vector<Job>& jobs, std::size_t budget, Inspection& trace,
                             const Build& build) try {
    auto& run = *trace.execution;
    run.stats = {};
    if (run.cancelled())
        return FloorError::cancelled;
    if (jobs.empty())
        return FloorError::empty;
    if (jobs.size() > 65536 || run.workers > 8)
        return FloorError::work_limit;
    if (trace.capture && jobs.size() != trace.probes.size())
        return FloorError::invalid_mesh;
    auto old = run.cache;
    if (!run.cache_limit || (old && !old->matches(g, b)))
        old.reset();
    std::vector<std::shared_ptr<const Piece>> results(jobs.size());
    std::vector<std::size_t> todo;
    for (std::size_t i = 0; i < jobs.size(); ++i) {
        if (!jobs[i].active)
            continue;
        if (old && i < old->pieces.size() && old->pieces[i] && old->pieces[i]->job == jobs[i]) {
            results[i] = old->pieces[i];
            ++run.stats.reused;
        } else
            todo.push_back(i);
    }
    constexpr std::size_t maxWork = 16000000;
    std::atomic<std::size_t> cursor = 0, cost = 0, work = 0;
    std::atomic<int> error = -1;
    auto fail = [&](FloorError reason) {
        int none = -1;
        error.compare_exchange_strong(none, int(reason));
    };
    auto worker = [&](bool owner) noexcept {
        try {
            while (error.load() < 0) {
                if (run.stop.stop_requested() || (owner && run.cancelled())) {
                    fail(FloorError::cancelled);
                    break;
                }
                auto base = cursor.fetch_add(8);
                if (base >= todo.size())
                    break;
                for (auto j = base; j < std::min(todo.size(), base + 8); ++j) {
                    if (error.load() >= 0)
                        return;
                    auto i = todo[j];
                    auto piece = std::make_shared<Piece>();
                    piece->job = std::move(jobs[i]);
                    auto bytesLeft = budget, workLeft = maxWork;
                    auto reason = FloorError::work_limit;
                    if (!build(piece->job, piece->floor, bytesLeft, workLeft, reason)) {
                        fail(reason);
                        return;
                    }
                    piece->cost = budget - bytesLeft;
                    piece->work = maxWork - workLeft;
                    if (cost.fetch_add(piece->cost) > bytesLeft) {
                        fail(FloorError::budget);
                        return;
                    }
                    if (work.fetch_add(piece->work) > workLeft) {
                        fail(FloorError::work_limit);
                        return;
                    }
                    results[i] = std::move(piece);
                }
            }
        } catch (const std::bad_alloc&) {
            fail(FloorError::allocation);
        } catch (...) {
            fail(FloorError::invalid_mesh);
        }
    };
    auto threads =
        run.workers ? run.workers : std::clamp(std::thread::hardware_concurrency(), 1u, 8u);
    if (todo.size() < 128)
        threads = 1;
    std::vector<std::jthread> pool;
    for (unsigned i = 1; i < threads; ++i) {
        try {
            pool.emplace_back(worker, false);
        } catch (const std::system_error&) {
            break;
        }
    }
    run.stats.workers = todo.empty() ? 0 : 1 + pool.size();
    worker(true);
    pool.clear();
    if (error.load() >= 0)
        return FloorError(error.load());
    run.stats.generated = todo.size();
    auto remaining = maxWork;
    Floor out;
    std::shared_ptr<PanelCache> next;
    if (run.cache_limit) {
        next = std::make_shared<PanelCache>(g, b);
        next->pieces.resize(results.size());
        auto n = next->footprint();
        if (n > run.cache_limit)
            next.reset();
        else
            run.stats.retained = n;
    }
    for (std::size_t i = 0; i < results.size(); ++i) {
        if (i % 64 == 0 && run.cancelled())
            return FloorError::cancelled;
        auto first = out.mesh.triangles.size();
        if (auto& item = results[i]) {
            if (item->cost > budget)
                return FloorError::budget;
            if (item->work > remaining)
                return FloorError::work_limit;
            budget -= item->cost;
            remaining -= item->work;
            append(out, item->floor);
            if (next) {
                auto n = sizeof(Piece) + storage(item->job.ring) + bytes(item->floor) + 32;
                if (n <= run.cache_limit - run.stats.retained) {
                    next->pieces[i] = item;
                    run.stats.retained += n;
                }
            }
        }
        if (trace.capture) {
            trace.probes[i].first = first;
            trace.probes[i].end = out.mesh.triangles.size();
        }
    }
    if (!out.occupied_tiles)
        return FloorError::empty;
    if (!valid_triangles(out.mesh))
        return FloorError::invalid_mesh;
    if (run.cancelled())
        return FloorError::cancelled;
    run.cache = std::move(next);
    return out;
} catch (const std::bad_alloc&) {
    return FloorError::allocation;
}

namespace {
bool identical(const Floor& a, const Floor& b) {
    return a.mesh == b.mesh && a.visible == b.visible && a.smoothing == b.smoothing &&
           a.normals == b.normals && a.surfaces.size() == b.surfaces.size() &&
           (a.surfaces.empty() || static_cast<const SurfaceData&>(a.surfaces[0]) ==
                                      static_cast<const SurfaceData&>(b.surfaces[0]));
}
std::size_t signature(const Floor& f) {
    std::size_t code = 0;
    auto mix = [&](auto v) {
        code ^= std::hash<decltype(v)>{}(v) + std::size_t(0x9e3779b9) + (code << 6) + (code >> 2);
    };
    auto mesh = [&](const Mesh& m) {
        for (auto p : m.vertices) {
            mix(p.x);
            mix(p.y);
            mix(p.z);
        }
        for (auto t : m.triangles)
            for (auto i : t)
                mix(i);
    };
    mesh(f.mesh);
    for (auto& side : f.surfaces) {
        for (auto m : side.materials)
            mix(m);
        for (int i = 0; i < SurfaceSettings::channels; ++i)
            mesh(side.map(i));
    }
    for (auto v : f.visible)
        mix(v);
    for (auto v : f.smoothing)
        mix(v);
    for (auto face : f.normals)
        for (auto n : face) {
            mix(n.x);
            mix(n.y);
            mix(n.z);
        }
    return code;
}
} // namespace
std::variant<Instances, FloorError> instances(const Floor& f, const Inspection& trace,
                                              std::size_t limit) try {
    Instances out;
    auto count = f.mesh.triangles.size();
    if (!valid_triangles(f.mesh) || count != f.visible.size() ||
        (!f.normals.empty() && f.normals.size() != count) ||
        (!f.smoothing.empty() && f.smoothing.size() != count))
        return FloorError::invalid_mesh;
    std::map<std::size_t, std::vector<std::size_t>> buckets;
    std::size_t face = 0, surface = 0;
    for (auto& probe : trace.probes) {
        if (probe.first == probe.end)
            continue;
        if (probe.first != face || probe.end > count || probe.end < face)
            return FloorError::invalid_mesh;
        if (out.placements.size() >= std::min<std::size_t>(limit, 65536))
            return FloorError::work_limit;
        auto origin = f.mesh.vertices[f.mesh.triangles[face][0]];
        Floor part;
        part.occupied_tiles = 1;
        if (surface < f.surfaces.size() && f.surfaces[surface].first_face == face) {
            part.surfaces.push_back(f.surfaces[surface++]);
            part.surfaces.back().first_face = 0;
        }
        std::map<unsigned, unsigned> ids;
        for (; face < probe.end; ++face) {
            auto tri = f.mesh.triangles[face];
            for (auto& i : tri) {
                auto [it, added] = ids.emplace(i, unsigned(ids.size()));
                if (added) {
                    auto v = f.mesh.vertices[i];
                    part.mesh.vertices.push_back({v.x - origin.x, v.y - origin.y, v.z - origin.z});
                }
                i = it->second;
            }
            part.mesh.triangles.push_back(tri);
            part.visible.push_back(f.visible[face]);
            if (!f.smoothing.empty())
                part.smoothing.push_back(f.smoothing[face]);
            if (!f.normals.empty())
                part.normals.push_back(f.normals[face]);
        }
        auto& candidates = buckets[signature(part)];
        auto id = out.prototypes.size();
        for (auto k : candidates)
            if (identical(part, out.prototypes[k])) {
                id = k;
                break;
            }
        if (id == out.prototypes.size()) {
            candidates.push_back(id);
            out.prototypes.push_back(std::move(part));
        }
        out.placements.push_back({id, origin});
    }
    if (face != count || surface != f.surfaces.size())
        return FloorError::invalid_mesh;
    return out;
} catch (const std::bad_alloc&) {
    return FloorError::allocation;
}
std::variant<Floor, FloorError> proxies(const Floor& f, const Inspection& trace,
                                        std::size_t cap) try {
    if (!cap || cap > 65536 || !valid_triangles(f.mesh))
        return FloorError::invalid_dimensions;
    Floor out;
    auto n = std::count_if(trace.probes.begin(), trace.probes.end(),
                           [](auto& p) { return p.end > p.first; });
    if (!n)
        return FloorError::empty;
    auto step = (std::size_t(n) + cap - 1) / cap;
    std::size_t left = std::size_t(n), group = 0, cursor = 0;
    Point low{}, high{};
    for (auto& p : trace.probes) {
        if (p.first == p.end)
            continue;
        if (p.first != cursor || p.end < p.first || p.end > f.mesh.triangles.size())
            return FloorError::invalid_mesh;
        if (!group)
            low = high = f.mesh.vertices[f.mesh.triangles[p.first][0]];
        for (; cursor < p.end; ++cursor)
            for (auto i : f.mesh.triangles[cursor]) {
                auto v = f.mesh.vertices[i];
                low = {std::min(low.x, v.x), std::min(low.y, v.y), std::min(low.z, v.z)};
                high = {std::max(high.x, v.x), std::max(high.y, v.y), std::max(high.z, v.z)};
            }
        --left;
        if (++group < step && left)
            continue;
        group = 0;
        auto start = unsigned(out.mesh.vertices.size());
        high.x = std::max(low.x + .001, high.x);
        high.y = std::max(low.y + .001, high.y);
        high.z = std::max(low.z + .001, high.z);
        for (int i = 0; i < 8; i++)
            out.mesh.vertices.push_back(
                {i & 1 ? high.x : low.x, i & 2 ? high.y : low.y, i & 4 ? high.z : low.z});
        auto quad = [&](unsigned a, unsigned b, unsigned c, unsigned d) {
            out.mesh.triangles.push_back({start + a, start + b, start + c});
            out.mesh.triangles.push_back({start + a, start + c, start + d});
            out.visible.insert(out.visible.end(), {3, 6});
        };
        quad(0, 2, 3, 1);
        quad(4, 5, 7, 6);
        quad(0, 1, 5, 4);
        quad(2, 6, 7, 3);
        quad(0, 4, 6, 2);
        quad(1, 3, 7, 5);
        ++out.occupied_tiles;
    }
    if (cursor != f.mesh.triangles.size() || !valid_triangles(out.mesh))
        return FloorError::invalid_mesh;
    return out;
} catch (const std::bad_alloc&) {
    return FloorError::allocation;
}
} // namespace tectonkit
