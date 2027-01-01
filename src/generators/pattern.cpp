// SPDX-FileCopyrightText: 2026 Mohammadreza Mohseni
// SPDX-License-Identifier: Apache-2.0
// TECTON KIT | Original author: Mohammadreza Mohseni
// https://github.com/mohsenicreative/TECTON-KIT

#include <algorithm>
#include <cmath>
#include <limits>
#include <new>
#include <tectonkit/generators/execution.hpp>
#include <tectonkit/generators/inspection.hpp>
#include <tectonkit/generators/pattern.hpp>
#include <tectonkit/generators/polygon.hpp>

namespace tectonkit {
namespace {
using planar::Tick;
using Index = std::uint32_t;
constexpr std::size_t max_candidates = panel_candidate_limit, max_cells = 250000;
constexpr auto bytes_per_cell = 8 * sizeof(Point) + 12 * (sizeof(Triangle) + sizeof(std::uint8_t));
struct Tile {
    Tick left, bottom, right, top, height;
    planar::Range x, y;
    PanelKey key;
};

// Count and emit from the same traversal. Integer pitches avoid cumulative drift.
template <class Visit>
bool traverse(const planar::Region& r, Tick w, Tick d, Tick gap, const PanelPattern& options,
              Tick u, Tick v, Tick thickness, Visit visit) {
    std::size_t candidates = 0, cells = 0;
    const auto& distribution = options.distribution;
    const auto pattern = distribution.resolve(options.stagger);
    const Lattice grid{pattern, distribution.seed, w, d, gap, u, v};
    return place_panels(grid, r.x.back() - r.x.front(), r.y.back() - r.y.front(),
                        [&](Placement panel) {
                            if (++candidates > max_candidates)
                                return false;
                            if (!panel.occupied)
                                return true;
                            const Tick x = panel.x + r.x.front(), y = panel.y + r.y.front();
                            const auto yr = planar::overlap(r.y, y, y + panel.depth);
                            const auto sample = sample_panel(distribution, panel.key, thickness);
                            if (!sample.present)
                                return true;
                            const auto xr = planar::overlap(r.x, x, x + panel.width);
                            cells += (xr.end - xr.first) * (yr.end - yr.first);
                            if (cells > max_cells)
                                return false;
                            if (xr.end > xr.first && yr.end > yr.first)
                                visit(Tile{x, y, x + panel.width, y + panel.depth, sample.height,
                                           xr, yr, panel.key});
                            return true;
                        });
}

// Classify edge-connected islands within each clipped panel. A hole can
// split one panel into several independent cuts. Grid subdivisions alone
// must never turn a wide piece into slivers.
class CutFilter {
    planar::Region filtered;
    std::vector<std::pair<std::size_t, std::size_t>> queue;

  public:
    explicit CutFilter(const planar::Region& r) : filtered(r) {}
    const planar::Region& apply(const planar::Region& r, const Tile& tile, Tick minimum,
                                std::size_t& discarded) {
        if (!minimum)
            return r;
        const auto [x0, x1] = tile.x;
        const auto [y0, y1] = tile.y;
        auto mark = [&](std::size_t i, std::size_t j) -> std::uint8_t& {
            return filtered.inside[j * (r.x.size() - 1) + i];
        };
        for (auto j = y0; j < y1; ++j)
            for (auto i = x0; i < x1; ++i)
                mark(i, j) = r.filled(i, j) ? 2 : 0;
        auto enqueue = [&](std::size_t i, std::size_t j) {
            if (mark(i, j) == 2) {
                mark(i, j) = 1;
                queue.emplace_back(i, j);
            }
        };
        for (auto j = y0; j < y1; ++j)
            for (auto i = x0; i < x1; ++i) {
                if (mark(i, j) != 2)
                    continue;
                queue.clear();
                enqueue(i, j);
                Tick left = r.x[i], right = r.x[i + 1], bottom = r.y[j], top = r.y[j + 1];
                for (std::size_t k = 0; k < queue.size(); ++k) {
                    const auto [x, y] = queue[k];
                    left = std::min(left, r.x[x]);
                    right = std::max(right, r.x[x + 1]);
                    bottom = std::min(bottom, r.y[y]);
                    top = std::max(top, r.y[y + 1]);
                    if (x > x0)
                        enqueue(x - 1, y);
                    if (x + 1 < x1)
                        enqueue(x + 1, y);
                    if (y > y0)
                        enqueue(x, y - 1);
                    if (y + 1 < y1)
                        enqueue(x, y + 1);
                }
                if (std::min(right, tile.right) - std::max(left, tile.left) < minimum ||
                    std::min(top, tile.top) - std::max(bottom, tile.bottom) < minimum) {
                    ++discarded;
                    for (const auto& [x, y] : queue)
                        mark(x, y) = 0;
                }
            }
        return filtered;
    }
};

void emit(PatternGeometry& out, const planar::Region& r, const Tile& tile, double h,
          std::vector<Index>& cache) {
    const auto [x0, x1] = tile.x;
    const auto [y0, y1] = tile.y;
    const auto stride = x1 - x0 + 1;
    constexpr auto missing = std::numeric_limits<Index>::max();
    cache.assign(stride * (y1 - y0 + 1), missing);
    // Bottom/top pairs are shared only inside this tile. Overlapping cells
    // therefore meet without T-junctions or coincident internal walls.
    auto vertex = [&](std::size_t i, std::size_t j) {
        auto& idx = cache[(j - y0) * stride + i - x0];
        if (idx == missing) {
            idx = static_cast<Index>(out.mesh.vertices.size());
            const double x = static_cast<double>(std::clamp(r.x[i], tile.left, tile.right)) /
                             planar::ticks_per_mm;
            const double y = static_cast<double>(std::clamp(r.y[j], tile.bottom, tile.top)) /
                             planar::ticks_per_mm;
            out.mesh.vertices.push_back({x, y, 0});
            out.mesh.vertices.push_back({x, y, h});
        }
        return idx;
    };
    auto quad = [&](Index a, Index b, Index c, Index d, bool ab, bool bc, bool cd, bool da) {
        out.mesh.triangles.push_back({a, b, c});
        out.mesh.triangles.push_back({a, c, d});
        out.visible.push_back(static_cast<std::uint8_t>(ab + 2 * bc));
        out.visible.push_back(static_cast<std::uint8_t>(2 * cd + 4 * da));
    };
    const auto before = out.mesh.vertices.size();
    for (auto j = y0; j < y1; ++j) {
        for (auto i = x0; i < x1; ++i) {
            if (!r.filled(i, j))
                continue;
            const auto a = vertex(i, j), b = vertex(i + 1, j), c = vertex(i + 1, j + 1),
                       d = vertex(i, j + 1);
            const bool s = j == y0 || !r.filled(i, j - 1);
            const bool e = i + 1 == x1 || !r.filled(i + 1, j);
            const bool n = j + 1 == y1 || !r.filled(i, j + 1);
            const bool w = i == x0 || !r.filled(i - 1, j);
            quad(a, d, c, b, w, n, e, s);
            quad(a + 1, b + 1, c + 1, d + 1, s, e, n, w);
            // Vertical edges are visible at convex and re-entrant corners.
            auto corner = [&](std::size_t u, std::size_t v) {
                int adjacent = 0;
                for (auto x = std::max(u, x0 + 1) - 1; x <= u && x < x1; ++x)
                    for (auto y = std::max(v, y0 + 1) - 1; y <= v && y < y1; ++y)
                        adjacent += r.filled(x, y);
                return adjacent % 2 != 0;
            };
            if (s)
                quad(a, b, b + 1, a + 1, true, corner(i + 1, j), true, corner(i, j));
            if (e)
                quad(b, c, c + 1, b + 1, true, corner(i + 1, j + 1), true, corner(i + 1, j));
            if (n)
                quad(c, d, d + 1, c + 1, true, corner(i, j + 1), true, corner(i + 1, j + 1));
            if (w)
                quad(d, a, a + 1, d + 1, true, corner(i, j), true, corner(i, j + 1));
        }
    }
    if (out.mesh.vertices.size() != before)
        ++out.occupied_tiles;
}
} // namespace

PatternResult generate_pattern(const planar::Boundary& input, const PanelPattern& g,
                               std::size_t budget, Inspection* inspect) try {
    if (inspect && inspect->execution) {
        inspect->execution->stats = {};
        if (!g.path.enabled || !inspect->execution->cache_limit)
            inspect->execution->sweeps.reset();
        if (!inspect->execution->cache_limit)
            inspect->execution->cache.reset();
    }
    if (cancelled(inspect))
        return PatternError::cancelled;
    if (inspect)
        inspect->reset();
    for (double mm : {g.width_mm, g.depth_mm, g.thickness_mm, g.gap_mm})
        if (!(mm >= 0.1 && mm <= 10000))
            return PatternError::invalid_dimensions;
    if (!g.surface.valid() || !g.repeat.valid() || !g.stack.valid() || !g.edges.valid() ||
        !g.distribution.valid() ||
        !(std::abs(g.origin_u_mm) <= 100000 && std::abs(g.origin_v_mm) <= 100000 &&
          g.minimum_cut_mm >= 0 && g.minimum_cut_mm <= 10000))
        return PatternError::invalid_dimensions;
    const auto ticks = [](double mm) { return std::llround(mm * planar::ticks_per_mm); };
    const auto w = ticks(g.width_mm), d = ticks(g.depth_mm), gap = ticks(g.gap_mm);
    const Tick h = ticks(g.thickness_mm);
    if (!(std::abs(g.angle_degrees) <= 360000))
        return PatternError::invalid_dimensions;
    if (g.path.enabled)
        return generate_path(input, g, budget, inspect);
    planar::Boundary trimmed;
    if (g.openings.active()) {
        auto result =
            cut_openings(input, g.openings,
                         g.stack.route && g.stack.route->closed ? g.stack.route->seam_gap : 0);
        if (auto* err = std::get_if<planar::Error>(&result))
            return *err == planar::Error::allocation ? PatternError::allocation
                                                     : PatternError::invalid_openings;
        trimmed = std::get<planar::Boundary>(std::move(result));
    }
    const auto& boundary = g.openings.active() ? trimmed : input;
    if (!g.projection_mask.empty() || (g.stack.route && !g.stack.route->joints.empty()) ||
        g.edges.profile != EdgeProfile::off || g.edges.smooth || g.edges.explicit_normals ||
        g.repeat.count || g.repeat.spaced() || g.stack.active() ||
        g.distribution.pattern >= PatternId::diagonal || std::remainder(g.angle_degrees, 360.) != 0)
        return polygon_pattern(boundary, g, budget, inspect);
    for (const auto& ring : boundary)
        if (ring.size() == 3)
            return polygon_pattern(boundary, g, budget, inspect);
    const auto region = planar::decompose(boundary);
    if (auto* e = std::get_if<planar::Error>(&region); e && *e == planar::Error::non_orthogonal)
        return polygon_pattern(boundary, g, budget, inspect);
    if (auto* error = std::get_if<planar::Error>(&region))
        return *error;
    const auto& r = std::get<planar::Region>(region);
    const Tick u = ticks(g.origin_u_mm), v = ticks(g.origin_v_mm),
               minimum = ticks(g.minimum_cut_mm);
    CutFilter filter(r);
    std::size_t count = 0, discarded = 0, tiles = 0;
    auto preview = inspect && inspect->execution ? inspect->execution->preview_limit : 0;
    if (!traverse(r, w, d, gap, g, u, v, h, [&](const Tile& tile) {
            ++tiles;
            const auto& kept = filter.apply(r, tile, minimum, discarded);
            for (auto j = tile.y.first; j < tile.y.end; ++j)
                for (auto i = tile.x.first; i < tile.x.end; ++i)
                    if (kept.filled(i, j))
                        ++count;
        }))
        return PatternError::work_limit;
    if (!count)
        return PatternError::empty;
    std::size_t stride = preview && tiles ? 1 + (tiles - 1) / preview : 1, index = 0;
    if (stride > 1) {
        inspect->execution->stats.sampled = true;
        count = 0;
        traverse(r, w, d, gap, g, u, v, h, [&](const Tile& tile) {
            if (index++ % stride)
                return;
            const auto& kept = filter.apply(r, tile, minimum, discarded);
            for (auto j = tile.y.first; j < tile.y.end; ++j)
                for (auto i = tile.x.first; i < tile.x.end; ++i)
                    if (kept.filled(i, j))
                        ++count;
        });
        if (!count)
            return PatternError::empty;
        index = 0;
    }
    if (count > budget / bytes_per_cell)
        return PatternError::budget;
    PatternGeometry out;
    out.mesh.vertices.reserve(8 * count);
    out.mesh.triangles.reserve(12 * count);
    out.visible.reserve(12 * count);
    std::vector<Index> cache;
    budget -= count * bytes_per_cell;
    PatternError failure = PatternError::budget;
    bool ok = true;
    traverse(r, w, d, gap, g, u, v, h, [&](const Tile& tile) {
        if (!ok)
            return;
        if (cancelled(inspect)) {
            ok = false;
            failure = PatternError::cancelled;
            return;
        }
        if (index++ % stride)
            return;
        auto first = out.mesh.triangles.size(), start = out.mesh.vertices.size();
        const auto& kept = filter.apply(r, tile, minimum, out.discarded_pieces);
        emit(out, kept, tile, static_cast<double>(tile.height) / planar::ticks_per_mm, cache);
        if (inspect && inspect->capture)
            inspect->probes.push_back(
                {{double(tile.left + tile.right) / 20, double(tile.bottom + tile.top) / 20, 0},
                 {inspect->layer},
                 first,
                 out.mesh.triangles.size()});
        if (g.surface.active()) {
            Point center{double(tile.left + tile.right) / (2 * planar::ticks_per_mm),
                         double(tile.bottom + tile.top) / (2 * planar::ticks_per_mm), 0};
            ok = finish_surface(out, g.surface, tile.key, first, start, center, {1, 0, 0},
                                {0, 1, 0}, nullptr, budget, failure);
        }
    });
    if (!ok)
        return failure;
    if (!valid_triangles(out.mesh))
        return PatternError::invalid_mesh;
    return out;
} catch (const std::bad_alloc&) {
    return PatternError::allocation;
}
} // namespace tectonkit
