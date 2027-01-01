// SPDX-FileCopyrightText: 2026 Mohammadreza Mohseni
// SPDX-License-Identifier: Apache-2.0
// TECTON KIT | Original author: Mohammadreza Mohseni
// https://github.com/mohsenicreative/TECTON-KIT

#include "jobs.hpp"
#include <algorithm>
#include <atomic>
#include <chrono>
#include <cmath>
#include <condition_variable>
#include <map>
#include <mutex>
#include <system_error>
#include <thread>
#include <tuple>

namespace tectonkit {
namespace {
// One shared set of helper threads. A ticket stays on the caller's stack until
// its final helper has released it. Workers never invoke Max, Qt or the caller poll.
struct Ticket {
    const std::function<void()>& run;
    unsigned unclaimed = 0, outstanding = 0;
    Ticket* next = nullptr;
};
class WorkerPool {
    std::mutex mutex;
    std::condition_variable ready, done;
    std::vector<std::jthread> threads;
    Ticket* head = nullptr;
    unsigned active = 0;
    bool stopping = false, stopped = false;
    void serve() {
        std::unique_lock lock(mutex);
        for (;;) {
            ready.wait(lock, [&] { return stopping || head; });
            if (!head)
                return;
            Ticket* ticket = head;
            if (!--ticket->unclaimed)
                head = ticket->next;
            lock.unlock();
            ticket->run();
            lock.lock();
            if (!--ticket->outstanding)
                done.notify_all();
        }
    }

  public:
    ~WorkerPool() { shutdown(); }
    void shutdown() {
        std::unique_lock lock(mutex);
        if (stopping) {
            done.wait(lock, [&] { return stopped; });
            return;
        }
        stopping = true;
        ready.notify_all();
        done.wait(lock, [&] { return active == 0; });
        lock.unlock();
        for (auto& thread : threads)
            thread.join();
        lock.lock();
        threads.clear();
        stopped = true;
        done.notify_all();
    }
    unsigned size() {
        std::lock_guard lock(mutex);
        return unsigned(threads.size());
    }
    bool dispatch(unsigned requested, unsigned ceiling, Execution& run,
                  const std::function<void()>& caller, const std::function<void()>& helper) {
        std::unique_lock lock(mutex);
        // Reserve capacity across simultaneous evaluations, including their callers.
        auto& stats = run.stats;
        while (!stopping && active >= ceiling) {
            done.wait_for(lock, std::chrono::milliseconds(8));
            lock.unlock();
            if (run.cancelled())
                return false;
            lock.lock();
        }
        unsigned want = std::min(requested, ceiling > active ? ceiling - active : 1u);
        if (stopping) {
            lock.unlock();
            stats.workers = 1;
            caller();
            return true;
        }
        while (threads.size() + 1 < want) {
            try {
                threads.emplace_back([this] { serve(); });
            } catch (const std::system_error&) {
                break;
            } catch (const std::bad_alloc&) {
                break;
            }
        }
        unsigned helpers = std::min(want - 1, unsigned(threads.size()));
        Ticket ticket{helper, helpers, helpers, head};
        stats.workers = helpers + 1;
        active += helpers + 1;
        if (helpers) {
            head = &ticket;
            if (helpers * 2 >= threads.size())
                ready.notify_all();
            else
                for (unsigned i = 0; i < helpers; i++)
                    ready.notify_one();
        }
        lock.unlock();
        caller();
        lock.lock();
        done.wait(lock, [&] { return ticket.outstanding == 0; });
        active -= helpers + 1;
        done.notify_all();
        return true;
    }
};
WorkerPool& pool() {
    static WorkerPool shared;
    return shared;
}
struct Piece {
    detail::Job job;
    PatternGeometry geometryResult;
    std::size_t cost = 0, work = 0, footprint = 0;
};
template <class T> std::size_t storage(const std::vector<T>& v) { return v.capacity() * sizeof(T); }
std::size_t bytes(const Mesh& m) { return storage(m.vertices) + storage(m.triangles); }
std::size_t bytes(const SurfaceData& s) {
    auto n = storage(s.materials);
    for (int i = 0; i < SurfaceSettings::channels; ++i)
        n += bytes(s.map(i));
    return n;
}
std::size_t bytes(const PatternGeometry& f) {
    auto n = bytes(f.mesh) + storage(f.surfaces) + storage(f.visible) + storage(f.rim_chart) +
             storage(f.normals) + storage(f.smoothing);
    for (auto& s : f.surfaces)
        n += bytes(s);
    return n;
}
template <class T> void append(std::vector<T>& dst, const std::vector<T>& src) {
    dst.insert(dst.end(), src.begin(), src.end());
}
void accumulate_counts(PatternGeometry& dst, const PatternGeometry& src) {
    dst.occupied_tiles += src.occupied_tiles;
    dst.discarded_pieces += src.discarded_pieces;
    dst.hard_edges += src.hard_edges;
    dst.reduced_edges += src.reduced_edges;
}
void append_surfaces(PatternGeometry& dst, const PatternGeometry& src, size_t first) {
    for (const auto& range : src.surfaces) {
        dst.surfaces.push_back(range);
        dst.surfaces.back().first_face += first;
    }
}
void append(PatternGeometry& dst, const PatternGeometry& src) {
    auto vertex = static_cast<unsigned>(dst.mesh.vertices.size());
    auto first = dst.mesh.triangles.size();
    append(dst.mesh.vertices, src.mesh.vertices);
    for (auto tri : src.mesh.triangles) {
        for (auto& v : tri)
            v += vertex;
        dst.mesh.triangles.push_back(tri);
    }
    append_surfaces(dst, src, first);
    append(dst.normals, src.normals);
    append(dst.visible, src.visible);
    append(dst.smoothing, src.smoothing);
    append(dst.rim_chart, src.rim_chart);
    accumulate_counts(dst, src);
}
} // namespace
unsigned worker_limit(unsigned logical, unsigned requested, bool maximum, std::size_t pending,
                      std::size_t scratch) noexcept {
    if (!pending)
        return 0;
    auto ceiling = maximum ? std::max(1u, logical) : logical > 1 ? logical - 1 : 1u;
    if (!maximum && requested)
        ceiling = std::min(ceiling, requested);
    // Keep at least two eight-panel batches per participant. Large captured
    // meshes also share a conservative transient scratch allowance.
    auto useful = pending < 128 ? std::size_t(1) : pending / 16;
    if (scratch)
        useful = std::min(useful, std::max<std::size_t>(1, (128u << 20) / scratch));
    return unsigned(std::min<std::size_t>(ceiling, useful));
}
unsigned pool_size() { return pool().size(); }
void shutdown_workers() { pool().shutdown(); }
struct LayoutKey {
    double width, depth, height, gap, u, v, angle;
    bool stagger;
    Distribution distribution;
    Repeat repeat;
    explicit LayoutKey(const PanelPattern& g)
        : width(g.width_mm), depth(g.depth_mm), height(g.thickness_mm), gap(g.gap_mm),
          u(g.origin_u_mm), v(g.origin_v_mm), angle(g.angle_degrees), stagger(g.stagger),
          distribution(g.distribution), repeat(g.repeat) {}
    bool operator==(const LayoutKey&) const = default;
};
// Pages hold already rebased geometry. Only reuse at the same vertex offset.
constexpr size_t page_size = 256;
struct AssemblyPage {
    size_t vertex;
    Mesh mesh;
    std::vector<std::uint8_t> visible;
    std::vector<std::uint32_t> smoothing;
    std::vector<std::array<Point, 3>> normals;
    std::vector<std::int8_t> rim;
    size_t footprint() const {
        return sizeof(*this) + 32 + bytes(mesh) + storage(visible) + storage(smoothing) +
               storage(normals) + storage(rim);
    }
};
class PanelCache {
  public:
    std::vector<std::shared_ptr<const AssemblyPage>> pages;
    size_t exploration = 0;
    LayoutKey layout;
    LayerStack fields;
    planar::Boundary boundary, mask;
    SurfaceSettings surface;
    EdgeSettings edges;
    Motif motif;
    int seed;
    bool clip, transform;
    double minimum;
    std::vector<std::array<double, 2>> bands;
    std::vector<std::shared_ptr<const Piece>> pieces;
    PanelCache(const PanelPattern& g, const planar::Boundary& b, size_t allowance)
        : layout(g), boundary(b), mask(g.projection_mask), surface(g.surface), edges(g.edges),
          motif(g.motif), seed(g.distribution.seed), clip(g.clip_after),
          transform(!g.stack.rows.empty()), minimum(g.minimum_cut_mm) {
        if (g.stack.route)
            bands = g.stack.route->joints;
        if (!g.stack.rows.empty()) {
            size_t bytes = 0;
            bool spatial = false;
            for (const auto& l : g.stack.rows) {
                if (!l.enabled())
                    return;
                spatial |= l.kind == SourceKind::pivot || l.kind == SourceKind::spline ||
                           l.kind == SourceKind::image;
                bytes += storage(l.guides) + storage(l.image.pixels);
            }
            if (spatial && bytes <= allowance / 4)
                fields = g.stack;
        }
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
        if (fields.route)
            n += sizeof(Route) + 32 + storage(fields.route->stations) +
                 storage(fields.route->joints);
        n += storage(fields.rows);
        for (auto& l : fields.rows)
            n += storage(l.guides) + storage(l.image.pixels);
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
std::shared_ptr<const void> detail::panel_token(const Execution& run, size_t slot) {
    return run.cache && slot < run.cache->pieces.size() ? run.cache->pieces[slot] : nullptr;
}
void detail::merge_panel(PatternGeometry& dst, const PatternGeometry& src) { append(dst, src); }
size_t detail::panel_bytes(const PatternGeometry& geometryResult) { return bytes(geometryResult); }
// When only part of the cache fits, enumerate the lattice normally and
// check the exact position and ring before borrowing an archived panel.
bool detail::borrow_job(const Inspection& trace, const std::vector<FieldRegion>& dirty,
                        const Frame& surface, size_t slot, PanelKey key, Point anchor,
                        const planar::Ring& ring) {
    const auto& pieces = trace.execution->cache->pieces;
    if (slot >= pieces.size() || !pieces[slot])
        return false;
    const auto& job = pieces[slot]->job;
    return job.key == key && job.anchor == anchor && job.ring == ring &&
           std::none_of(dirty.begin(), dirty.end(),
                        [&](auto& box) { return box.contains(anchor, surface); });
}
// A complete cache is an ordered spatial layout. Empty rings in replay mode
// borrow the corresponding immutable piece without allocating another ring.
std::optional<PatternResult> detail::replay_layout(const PanelPattern& g, const planar::Boundary& b,
                                                   planar::Point2 lo, planar::Point2 hi,
                                                   std::size_t budget, Inspection& trace,
                                                   const Build& build,
                                                   std::vector<FieldRegion>& partial) {
    auto& run = *trace.execution;
    const auto* old = run.cache.get();
    if (!old || !run.cache_limit || run.preview_limit || trace.layer || old->fields.rows.empty() ||
        old->layout != LayoutKey(g) || !old->matches(g, b) ||
        g.stack.cost() > 8388608 / std::max<size_t>(1, old->pieces.size()))
        return {};
    auto dirty = changed_regions(old->fields, g.stack, lo, hi);
    if (!dirty || dirty->empty())
        return {};
    if (std::any_of(old->pieces.begin(), old->pieces.end(), [](auto& p) { return !p; })) {
        partial = std::move(*dirty);
        return {};
    }
    std::vector<Job> jobs(old->pieces.size());
    if (trace.capture)
        trace.probes.reserve(jobs.size());
    for (size_t i = 0; i < jobs.size(); ++i) {
        if (i % 128 == 0 && run.cancelled())
            return PatternResult{PatternError::cancelled};
        const auto& prior = old->pieces[i]->job;
        if (trace.capture)
            trace.probes.push_back({prior.anchor, {}});
        if (std::any_of(dirty->begin(), dirty->end(),
                        [&](auto& box) { return box.contains(prior.anchor, g.stack.surface); })) {
            jobs[i] = prior;
            jobs[i].active = g.stack.evaluate(prior.key, prior.anchor, lo, hi, jobs[i].pose,
                                              nullptr, &trace.cache);
        } else
            jobs[i].active = true;
    }
    return run_jobs(g, b, jobs, budget, trace, build, true);
}
PatternResult detail::run_jobs(const PanelPattern& g, const planar::Boundary& b,
                               std::vector<Job>& jobs, std::size_t budget, Inspection& trace,
                               const Build& build, bool replay) try {
    auto& run = *trace.execution;
    run.stats = {};
    if (run.cancelled())
        return PatternError::cancelled;
    if (jobs.empty())
        return PatternError::empty;
    if (jobs.size() > panel_candidate_limit)
        return PatternError::work_limit;
    if (trace.capture && jobs.size() != trace.probes.size())
        return PatternError::invalid_mesh;
    auto old = run.cache;
    if (!run.cache_limit || (old && !old->matches(g, b)))
        old.reset();
    std::vector<std::shared_ptr<const Piece>> results(jobs.size());
    std::vector<std::size_t> todo;
    std::size_t stride = 1, activeIndex = 0;
    if (run.preview_limit && jobs.size() > run.preview_limit) {
        auto active = std::size_t(
            std::count_if(jobs.begin(), jobs.end(), [](auto& job) { return job.active; }));
        if (active)
            stride = 1 + (active - 1) / run.preview_limit;
    }
    run.stats.sampled = stride > 1;
    for (std::size_t i = 0; i < jobs.size(); ++i) {
        if (i % 256 == 0 && run.cancelled())
            return PatternError::cancelled;
        if (!jobs[i].active || (activeIndex++ % stride) != 0)
            continue;
        if (replay && jobs[i].ring.empty()) {
            results[i] = old->pieces[i];
            ++run.stats.field_reused;
            ++run.stats.reused;
        } else if (old && i < old->pieces.size() && old->pieces[i] &&
                   old->pieces[i]->job == jobs[i]) {
            results[i] = old->pieces[i];
            ++run.stats.reused;
        } else
            todo.push_back(i);
    }
    constexpr std::size_t maxWork = 16000000;
    std::atomic<std::size_t> cursor = 0, cost = 0, work = 0;
    std::atomic<int> error = -1;
    auto fail = [&](PatternError reason) {
        int none = -1;
        error.compare_exchange_strong(none, int(reason));
    };
    auto worker = [&](bool owner) noexcept {
        try {
            const std::function<bool()> stop = [&] {
                return error.load() >= 0 || (owner ? run.cancelled() : run.stop.stop_requested());
            };
            while (error.load() < 0) {
                if (run.stop.stop_requested() || (owner && run.cancelled())) {
                    fail(PatternError::cancelled);
                    break;
                }
                auto base = cursor.fetch_add(8);
                if (base >= todo.size())
                    break;
                for (auto j = base; j < std::min(todo.size(), base + 8); ++j) {
                    if (error.load() >= 0)
                        return;
                    if (run.stop.stop_requested()) {
                        fail(PatternError::cancelled);
                        return;
                    }
                    auto i = todo[j];
                    auto piece = std::make_shared<Piece>();
                    piece->job = std::move(jobs[i]);
                    auto bytesLeft = budget, workLeft = maxWork;
                    auto reason = PatternError::work_limit;
                    if (!build(piece->job, piece->geometryResult, bytesLeft, workLeft, reason,
                               stop)) {
                        fail(reason);
                        return;
                    }
                    piece->footprint = sizeof(Piece) + storage(piece->job.ring) +
                                       bytes(piece->geometryResult) + 32;
                    piece->cost = budget - bytesLeft;
                    piece->work = maxWork - workLeft;
                    if (cost.fetch_add(piece->cost) > bytesLeft) {
                        fail(PatternError::budget);
                        return;
                    }
                    if (work.fetch_add(piece->work) > workLeft) {
                        fail(PatternError::work_limit);
                        return;
                    }
                    results[i] = std::move(piece);
                }
            }
        } catch (const std::bad_alloc&) {
            fail(PatternError::allocation);
        } catch (...) {
            fail(PatternError::invalid_mesh);
        }
    };
    if (!todo.empty()) {
        auto logical = std::max(1u, std::thread::hardware_concurrency());
        auto ceiling = run.maximum ? logical : std::max(1u, logical - 1);
        std::size_t scratch = 0;
        for (auto& e : g.motif.elements) {
            auto estimate = [&](const MeshChoice& shape) {
                scratch = std::max(scratch,
                                   4 * (bytes(shape.mesh) + bytes(shape) + storage(shape.visible)));
            };
            estimate(e);
            for (auto& a : e.alternatives)
                estimate(a);
        }
        auto count = worker_limit(logical, run.workers, run.maximum, todo.size(), scratch);
        if (!pool().dispatch(count, ceiling, run, [&] { worker(true); }, [&] { worker(false); }))
            return PatternError::cancelled;
    }
    if (error.load() >= 0)
        return PatternError(error.load());
    run.stats.generated = todo.size();
    // Dispatch has joined every helper. Only sampled previews still need
    // unshown jobs for cache matching during assembly.
    decltype(todo){}.swap(todo);
    if (stride == 1)
        std::vector<Job>{}.swap(jobs);
    size_t demand = 0, smallest = SIZE_MAX, largest = 0;
    auto remaining = maxWork;
    // Validate the aggregate (including hits) before allocating the merged mesh.
    // Each piece already owns its arrays. Their combined sizes fit the address space.
    std::size_t vertices = 0, faces = 0, normals = 0, smoothing = 0, surfaces = 0, rim = 0;
    for (std::size_t i = 0; i < results.size(); ++i) {
        if (i % 256 == 0 && run.cancelled())
            return PatternError::cancelled;
        if (const auto& item = results[i]) {
            if (item->cost > budget)
                return PatternError::budget;
            if (item->work > remaining)
                return PatternError::work_limit;
            budget -= item->cost;
            remaining -= item->work;
            demand += item->footprint;
            smallest = std::min(smallest, item->footprint);
            largest = std::max(largest, item->footprint);
            const auto& f = item->geometryResult;
            vertices += f.mesh.vertices.size();
            faces += f.mesh.triangles.size();
            normals += f.normals.size();
            smoothing += f.smoothing.size();
            surfaces += f.surfaces.size();
            rim += f.rim_chart.size();
        }
    }
    if (vertices > UINT32_MAX)
        return PatternError::work_limit;
    PatternGeometry out;
    out.mesh.vertices.reserve(vertices);
    out.mesh.triangles.reserve(faces);
    out.visible.reserve(faces);
    out.surfaces.reserve(surfaces);
    out.normals.reserve(normals);
    out.smoothing.reserve(smoothing);
    out.rim_chart.reserve(rim);
    std::shared_ptr<PanelCache> next;
    if (run.cache_limit / sizeof(results[0]) >= results.size() && run.cache_limit) {
        next = std::make_shared<PanelCache>(g, b, run.cache_limit);
        next->pieces.resize(results.size());
        auto n = next->footprint();
        if (n > run.cache_limit)
            next.reset();
        else
            run.stats.retained = n;
    }
    // Repeated edits teach a partial cache which pieces stay stable. Keep verified
    // hits first, then explore uncached slots before readmitting changed pieces.
    // Preserve regional coverage within each pass and never reorder assembly.
    if (next && stride == 1 && demand > run.cache_limit - run.stats.retained) {
        const auto width = (results.size() + 63) / 64;
        const bool history = old && old->pieces.size() == results.size();
        // Rotate the starting offset so churn cannot cycle between the same
        // two sets of changing pieces when a stable candidate is farther away.
        const auto start = history ? old->exploration % width : 0;
        next->exploration = (start + 1) % width;
        // Keep room for both light and heavy panels. When footprints differ
        // substantially, spend up to half the available bytes on small pieces
        // in history order. Return all unused space to the normal selection.
        const auto available = run.cache_limit - run.stats.retained;
        const auto compactLimit = run.stats.retained + available / 2;
        const bool mixed = smallest <= largest / 2;
        auto select = [&](int pass, bool compact) {
            const auto limit = compact ? compactLimit : run.cache_limit;
            for (size_t offset = 0; offset < width; ++offset) {
                if (run.cancelled())
                    return false;
                if (limit - run.stats.retained < sizeof(Piece))
                    break;
                const auto slot = pass == 1 ? (offset + start) % width : offset;
                for (size_t i = slot; i < results.size(); i += width) {
                    const auto& item = results[i];
                    if (!item || next->pieces[i] || item->footprint > limit - run.stats.retained ||
                        (compact && item->footprint > smallest + smallest / 2))
                        continue;
                    const auto priority = !history || !old->pieces[i] ? 1
                                          : item == old->pieces[i]    ? 0
                                                                      : 2;
                    if (pass != priority)
                        continue;
                    next->pieces[i] = item;
                    run.stats.retained += item->footprint;
                }
            }
            return true;
        };
        for (int round = mixed ? 0 : 1; round < 2; ++round)
            for (int pass = history ? 0 : 1; pass <= (history ? 2 : 1); ++pass)
                if (!select(pass, round == 0))
                    return PatternError::cancelled;
    }
    // A page can slice face-aligned channels. Surface maps stay panel-local.
    const bool pageable = stride == 1 && (!normals || normals == faces) &&
                          (!smoothing || smoothing == faces) && (!rim || rim == faces);
    size_t copiedUntil = 0, faceCursor = 0;
    std::vector<std::shared_ptr<const AssemblyPage>> reused;
    if (pageable && old)
        reused.resize(std::min(old->pages.size(), results.size() / page_size));
    for (std::size_t i = 0; i < results.size(); ++i) {
        if (i % 64 == 0 && run.cancelled())
            return PatternError::cancelled;
        auto page = i / page_size;
        if (i % page_size == 0 && page < reused.size()) {
            auto& block = old->pages[page];
            if (block && block->vertex == out.mesh.vertices.size() &&
                std::equal(results.begin() + i, results.begin() + i + page_size,
                           old->pieces.begin() + i)) {
                reused[page] = block;
                append(out.mesh.vertices, block->mesh.vertices);
                append(out.mesh.triangles, block->mesh.triangles);
                append(out.visible, block->visible);
                append(out.smoothing, block->smoothing);
                append(out.normals, block->normals);
                append(out.rim_chart, block->rim);
                copiedUntil = i + page_size;
                ++run.stats.merged_pages;
            }
        }
        auto first = faceCursor;
        if (auto& item = results[i]) {
            faceCursor += item->geometryResult.mesh.triangles.size();
            if (i < copiedUntil) {
                append_surfaces(out, item->geometryResult, first);
                accumulate_counts(out, item->geometryResult);
            } else
                append(out, item->geometryResult);
            if (next && !next->pieces[i] &&
                item->footprint <= run.cache_limit - run.stats.retained) {
                next->pieces[i] = item;
                run.stats.retained += item->footprint;
            }
        }
        // Preserve matching, unshown panels so a coarse pass cannot evict an
        // otherwise reusable layout. Never include these in the preview mesh.
        if (!results[i] && next && stride > 1 && old && i < old->pieces.size() && old->pieces[i] &&
            old->pieces[i]->job == jobs[i]) {
            auto& saved = old->pieces[i];
            auto n = saved->footprint;
            if (n <= run.cache_limit - run.stats.retained) {
                next->pieces[i] = saved;
                run.stats.retained += n;
            }
        }
        if (trace.capture) {
            trace.probes[i].first = first;
            trace.probes[i].end = faceCursor;
        }
        if (next && next->pieces[i])
            run.stats.last_retained_slot = i + 1;
        results[i].reset();
    }
    if (run.cancelled())
        return PatternError::cancelled;
    if (!out.occupied_tiles)
        return PatternError::empty;
    if (!valid_triangles(out.mesh))
        return PatternError::invalid_mesh;
    if (run.cancelled())
        return PatternError::cancelled;
    // Retain pieces first. Spare budget can accelerate assembly of dense layouts.
    if (next && pageable && results.size() >= page_size &&
        (!next->fields.rows.empty() || surfaces || normals || smoothing || rim) &&
        run.cache_limit - run.stats.retained >=
            (results.size() / page_size) * sizeof(std::shared_ptr<const AssemblyPage>)) {
        const auto pieceBytes = run.stats.retained;
        try {
            next->pages.resize(results.size() / page_size);
            if (storage(next->pages) > run.cache_limit - pieceBytes) {
                decltype(next->pages){}.swap(next->pages);
            }
            run.stats.retained += storage(next->pages);
            size_t v = 0, t = 0;
            for (size_t j = 0; j < next->pages.size(); ++j) {
                if (run.cancelled())
                    return PatternError::cancelled;
                const auto base = v, first = t;
                bool complete = true;
                for (size_t k = j * page_size; k < (j + 1) * page_size; ++k) {
                    if (!next->pieces[k]) {
                        complete = false;
                        break;
                    }
                    v += next->pieces[k]->geometryResult.mesh.vertices.size();
                    t += next->pieces[k]->geometryResult.mesh.triangles.size();
                }
                if (!complete)
                    break;
                auto available = run.cache_limit - run.stats.retained;
                if ((v - base) * sizeof(Point) +
                        (t - first) *
                            (sizeof(Triangle) + 1 + (smoothing ? sizeof(uint32_t) : 0) +
                             (normals ? sizeof(std::array<Point, 3>) : 0) + (rim ? 1 : 0)) +
                        sizeof(AssemblyPage) + 32 >
                    available)
                    break;
                if (j < reused.size() && reused[j])
                    next->pages[j] = reused[j];
                else {
                    auto page = std::make_shared<AssemblyPage>();
                    page->vertex = base;
                    if (smoothing)
                        page->smoothing.assign(out.smoothing.begin() + first,
                                               out.smoothing.begin() + t);
                    if (normals)
                        page->normals.assign(out.normals.begin() + first, out.normals.begin() + t);
                    if (rim)
                        page->rim.assign(out.rim_chart.begin() + first, out.rim_chart.begin() + t);
                    page->mesh.vertices.assign(out.mesh.vertices.begin() + base,
                                               out.mesh.vertices.begin() + v);
                    page->mesh.triangles.assign(out.mesh.triangles.begin() + first,
                                                out.mesh.triangles.begin() + t);
                    page->visible.assign(out.visible.begin() + first, out.visible.begin() + t);
                    next->pages[j] = std::move(page);
                }
                auto bytesUsed = next->pages[j]->footprint();
                if (bytesUsed > available) {
                    next->pages[j].reset();
                    break;
                }
                run.stats.retained += bytesUsed;
            }
        } catch (const std::bad_alloc&) {
            // The validated output and ordinary panel cache are still usable.
            decltype(next->pages){}.swap(next->pages);
            run.stats.retained = pieceBytes;
        }
    }
    run.cache = std::move(next);
    return out;
} catch (const std::bad_alloc&) {
    return PatternError::allocation;
}

namespace {
bool identical(const PatternGeometry& a, const PatternGeometry& b) {
    return a.mesh == b.mesh && a.visible == b.visible && a.smoothing == b.smoothing &&
           a.normals == b.normals && a.surfaces.size() == b.surfaces.size() &&
           (a.surfaces.empty() || static_cast<const SurfaceData&>(a.surfaces[0]) ==
                                      static_cast<const SurfaceData&>(b.surfaces[0]));
}
std::size_t signature(const PatternGeometry& f) {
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
std::variant<Instances, PatternError> instances(const PatternGeometry& f, const Inspection& trace,
                                                std::size_t limit,
                                                std::size_t prototype_limit) try {
    Instances out;
    auto count = f.mesh.triangles.size();
    if (!valid_triangles(f.mesh) || count != f.visible.size() ||
        (!f.normals.empty() && f.normals.size() != count) ||
        (!f.smoothing.empty() && f.smoothing.size() != count))
        return PatternError::invalid_mesh;
    out.placements.reserve(std::min({trace.probes.size(), limit, size_t(panel_candidate_limit)}));
    std::map<std::size_t, std::vector<std::size_t>> buckets;
    std::size_t face = 0, surface = 0, previous = 0;
    for (auto& probe : trace.probes) {
        if (probe.first == probe.end)
            continue;
        if (probe.first != face || probe.end > count || probe.end < face)
            return PatternError::invalid_mesh;
        if (out.placements.size() >= std::min<std::size_t>(limit, panel_candidate_limit))
            return PatternError::work_limit;
        auto origin = f.mesh.vertices[f.mesh.triangles[face][0]];
        // Consecutive translated panels usually have the same source index order.
        // Verify every corner and attribute before bypassing remapping and hashing.
        auto prior = previous;
        previous = face;
        bool mapped = surface < f.surfaces.size() && f.surfaces[surface].first_face == face;
        auto repeats = [&] {
            if (out.placements.empty() || face - prior != probe.end - face)
                return false;
            auto& prototype = out.prototypes[out.placements.back().prototype];
            if (mapped != !prototype.surfaces.empty())
                return false;
            if (mapped && static_cast<const SurfaceData&>(f.surfaces[surface]) !=
                              static_cast<const SurfaceData&>(prototype.surfaces.front()))
                return false;
            auto offset = std::int64_t(f.mesh.triangles[face][0]) - f.mesh.triangles[prior][0];
            for (size_t i = 0; i < probe.end - face; ++i) {
                const auto a = prior + i, b = face + i;
                if (f.visible[a] != f.visible[b] ||
                    (!f.smoothing.empty() && f.smoothing[a] != f.smoothing[b]) ||
                    (!f.normals.empty() && f.normals[a] != f.normals[b]))
                    return false;
                for (int j = 0; j < 3; ++j) {
                    auto ia = f.mesh.triangles[a][j], ib = f.mesh.triangles[b][j];
                    if (std::int64_t(ib) - ia != offset)
                        return false;
                    auto v = f.mesh.vertices[ib];
                    if (Point{v.x - origin.x, v.y - origin.y, v.z - origin.z} !=
                        prototype.mesh.vertices[prototype.mesh.triangles[i][j]])
                        return false;
                }
            }
            return true;
        };
        if (repeats()) {
            out.placements.push_back({out.placements.back().prototype, origin});
            face = probe.end;
            if (mapped)
                ++surface;
            continue;
        }
        PatternGeometry part;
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
            if (id >= prototype_limit)
                return PatternError::work_limit;
            candidates.push_back(id);
            out.prototypes.push_back(std::move(part));
        }
        out.placements.push_back({id, origin});
    }
    if (face != count || surface != f.surfaces.size())
        return PatternError::invalid_mesh;
    return out;
} catch (const std::bad_alloc&) {
    return PatternError::allocation;
}
std::variant<PatternGeometry, PatternError> proxies(const PatternGeometry& f,
                                                    const Inspection& trace, std::size_t cap) try {
    if (!cap || cap > 65536 || !valid_triangles(f.mesh))
        return PatternError::invalid_dimensions;
    PatternGeometry out;
    auto n = std::count_if(trace.probes.begin(), trace.probes.end(),
                           [](auto& p) { return p.end > p.first; });
    if (!n)
        return PatternError::empty;
    auto step = (std::size_t(n) + cap - 1) / cap;
    const auto boxes = (std::size_t(n) + step - 1) / step;
    out.mesh.vertices.reserve(boxes * 8);
    out.mesh.triangles.reserve(boxes * 12);
    out.visible.reserve(boxes * 12);
    std::size_t left = std::size_t(n), group = 0, cursor = 0;
    Point low{}, high{};
    for (auto& p : trace.probes) {
        if (p.first == p.end)
            continue;
        if (p.first != cursor || p.end < p.first || p.end > f.mesh.triangles.size())
            return PatternError::invalid_mesh;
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
        return PatternError::invalid_mesh;
    return out;
} catch (const std::bad_alloc&) {
    return PatternError::allocation;
}
} // namespace tectonkit
