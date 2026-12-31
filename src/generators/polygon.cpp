// SPDX-FileCopyrightText: 2026 Mohammadreza Mohseni
// SPDX-License-Identifier: Apache-2.0
// TECTON KIT | Original author: Mohammadreza Mohseni
// https://github.com/mohsenicreative/TECTON-KIT

#include <algorithm>
#include <cmath>
#include <map>
#include <numbers>
#include <tectonkit/core/clip.hpp>
#include <tectonkit/generators/polygon.hpp>
namespace tectonkit {
namespace {
using namespace planar;
constexpr double root2 = std::numbers::sqrt2, root3 = std::numbers::sqrt3;
Bounds vacant() { return {{1e20, 1e20}, {-1e20, -1e20}}; }
void expand(Bounds& b, Point2 p) {
    b.low.x = std::min(b.low.x, p.x);
    b.low.y = std::min(b.low.y, p.y);
    b.high.x = std::max(b.high.x, p.x);
    b.high.y = std::max(b.high.y, p.y);
}
double mm(Tick t) { return double(t) / ticks_per_mm; }

bool extrude(Floor& out, const Cap& cap, double h, double minimum, Point2 dir,
             std::size_t& budget) {
    if (cap.triangles.empty())
        return true;
    std::vector<Bounds> bounds(cap.components, vacant());
    for (std::size_t i = 0; i < cap.triangles.size(); ++i)
        for (auto v : cap.triangles[i]) {
            const auto p = cap.vertices[v];
            expand(bounds[cap.component[i]],
                   {p.x * dir.x + p.y * dir.y, p.y * dir.x - p.x * dir.y});
        }
    std::vector<bool> keep;
    for (auto b : bounds) {
        keep.push_back(std::min(b.high.x - b.low.x, b.high.y - b.low.y) + 1e-6 >= minimum);
        if (!keep.back())
            ++out.discarded_pieces;
    }
    auto& mesh = out.mesh;
    const auto before = mesh.vertices.size();
    std::map<std::pair<unsigned, unsigned>, unsigned> cache;
    auto add = [&](unsigned a, unsigned b, unsigned c, unsigned mask) {
        mesh.triangles.push_back({a, b, c});
        out.visible.push_back(static_cast<std::uint8_t>(mask));
    };
    for (std::size_t i = 0; i < cap.triangles.size(); ++i) {
        const auto part = cap.component[i];
        if (!keep[part])
            continue;
        auto tri = cap.triangles[i];
        const unsigned mask = cap.perimeter[i];
        const auto faces = 2u + 2u * ((mask & 1) + ((mask >> 1) & 1) + (mask >> 2));
        const auto cost = faces * (sizeof(Triangle) + sizeof(std::uint8_t));
        if (cost > budget)
            return false;
        budget -= cost;
        for (auto& v : tri) {
            const auto [it, fresh] =
                cache.emplace(std::pair{part, v}, static_cast<unsigned>(mesh.vertices.size()));
            if (fresh) {
                if (budget < 2 * sizeof(Point))
                    return false;
                budget -= 2 * sizeof(Point);
                auto p = cap.vertices[v];
                mesh.vertices.push_back({p.x, p.y, 0});
                mesh.vertices.push_back({p.x, p.y, h});
            }
            v = it->second;
        }
        auto [a, b, c] = tri;
        add(a + 1, b + 1, c + 1, mask);
        add(a, c, b, ((mask & 1) << 2) | (mask & 2) | (mask >> 2));
        for (unsigned j = 0; j < 3; ++j)
            if (mask & (1u << j)) {
                const auto x = tri[j], y = tri[(j + 1) % 3];
                add(x, y, y + 1, 3);
                add(x, y + 1, x + 1, 6);
            }
    }
    if (mesh.vertices.size() > before)
        ++out.occupied_tiles;
    return true;
}
} // namespace
bool polygon_layout(const Lattice& grid, Bounds bounds, double degrees, const PanelVisitor& visit) {
    const auto id = grid.pattern;
    const auto angle = std::remainder(degrees + (id == PatternId::diagonal ? 45. : 0.), 360.) *
                       std::numbers::pi / 180;
    const double c = std::cos(angle), s = std::sin(angle);
    Bounds local = vacant();
    for (double x : {0., bounds.high.x - bounds.low.x})
        for (double y : {0., bounds.high.y - bounds.low.y})
            expand(local, {c * x + s * y, c * y - s * x});
    const double w = mm(grid.width), d = mm(grid.depth), gap = mm(grid.gap);
    if (!(w > 0 && d > 0 && gap > 0))
        return false;
    std::size_t count = 0;
    auto send = [&](Ring points, PanelKey key) {
        if (++count > 65536)
            return false;
        Bounds box = vacant();
        for (auto& p : points) {
            p = {bounds.low.x + c * p.x - s * p.y, bounds.low.y + s * p.x + c * p.y};
            expand(box, p);
        }
        return box.high.x <= bounds.low.x || box.high.y <= bounds.low.y ||
               box.low.x >= bounds.high.x || box.low.y >= bounds.high.y || visit(points, key);
    };
    if (id <= PatternId::diagonal) {
        auto start = [](double x) { return static_cast<Tick>(std::floor(x * ticks_per_mm)); };
        const Tick x0 = start(local.low.x), y0 = start(local.low.y);
        auto shifted = grid;
        shifted.u -= x0;
        shifted.v -= y0;
        std::size_t tested = 0;
        return place_panels(shifted, -start(-local.high.x) - x0, -start(-local.high.y) - y0,
                            [&](Placement p) {
                                if (++tested > 65536)
                                    return false;
                                if (!p.occupied)
                                    return true;
                                const double x = mm(p.x + x0), y = mm(p.y + y0),
                                             r = x + mm(p.width), t = y + mm(p.depth);
                                return send({{x, y}, {r, y}, {r, t}, {x, t}}, p.key);
                            });
    }
    const double u = mm(grid.u), v = mm(grid.v);
    // Each motif repeats in a rectangular block. Include a one-block
    // margin for strips that cross a block edge.
    const double W = w + gap, D = d + gap;
    const double du = id == PatternId::herringbone ? root2 * D : W;
    const double dv = id == PatternId::herringbone ? root2 * W
                      : id == PatternId::chevron   ? root2 * D
                                                   : root3 * W / 2;
    const auto first = [](double x, double step) {
        return static_cast<Tick>(std::floor(x / step)) - 1;
    };
    const auto x0 = first(local.low.x - u, du), x1 = first(local.high.x - u, du) + 2;
    const auto y0 = first(local.low.y - v - (id == PatternId::chevron ? W : 0), dv),
               y1 = first(local.high.y - v, dv) + 2;
    if (id == PatternId::herringbone && W < D)
        return false;
    if (id == PatternId::herringbone) {
        // Stagger block origins by the actual strip reach. Pairs fill the
        // plane under translations (-D,D) and (W,W) before a 45 degree turn.
        for (Tick row = y0; row <= y1; ++row) {
            const double y = v + double(row) * dv;
            auto start = first(local.low.x - u - W / root2, du);
            for (Tick col = start; col <= x1; ++col) {
                const double x = u + double(col) * du;
                auto board = [&](double a, double b, double width, double depth, Tick k) {
                    auto point = [&](double i, double j) {
                        return Point2{x + (i - j) / root2, y + (i + j) / root2};
                    };
                    return send({point(a, b), point(a + width, b), point(a + width, b + depth),
                                 point(a, b + depth)},
                                {row, 2 * col + k});
                };
                if (!board(0, 0, w, d, 0) || !board(W, 0, d, w, 1))
                    return false;
            }
        }
        return true;
    }
    for (Tick row = y0; row <= y1; ++row)
        for (Tick col = x0; col <= x1; ++col) {
            const double x = u + double(col) * du, y = v + double(row) * dv;
            if (id == PatternId::chevron) {
                const double a = y + (col % 2 ? w : 0), b = y + (col % 2 ? 0 : w);
                if (!send({{x, a}, {x + w, b}, {x + w, b + root2 * d}, {x, a + root2 * d}},
                          {row, col}))
                    return false;
            } else {
                const double r = w / root3, cx = x + w / 2 + (row % 2 ? W / 2 : 0), cy = y + r;
                if (!send({{cx, cy - r},
                           {cx + w / 2, cy - r / 2},
                           {cx + w / 2, cy + r / 2},
                           {cx, cy + r},
                           {cx - w / 2, cy + r / 2},
                           {cx - w / 2, cy - r / 2}},
                          {row, col}))
                    return false;
            }
        }
    return true;
}

FloorResult polygon_floor(const Boundary& input, const PanelPattern& g, std::size_t budget) try {
    auto checked = normalize(input);
    if (auto* error = std::get_if<Error>(&checked))
        return *error;
    const auto& boundary = std::get<Boundary>(checked);
    auto bounds = vacant();
    for (auto& ring : boundary)
        for (auto p : ring)
            expand(bounds, p);
    auto ticks = [](double value) { return std::llround(value * ticks_per_mm); };
    const auto& dist = g.distribution;
    const Lattice grid{dist.resolve(g.stagger), dist.seed,       ticks(g.width_mm),
                       ticks(g.depth_mm),       ticks(g.gap_mm), ticks(g.origin_u_mm),
                       ticks(g.origin_v_mm)};
    if (grid.pattern == PatternId::herringbone && grid.width < grid.depth)
        return FloorError::invalid_dimensions;
    Floor out;
    FloorError failure = FloorError::work_limit;
    std::size_t work = 16000000, field_work = 8388608;
    const auto checks =
        g.stack.cost() + g.fields.spline.segments.size() + g.fields.object.segments.size();
    const bool ok =
        polygon_layout(grid, bounds, g.angle_degrees, [&](const Ring& panel, PanelKey key) {
            if (checks > field_work)
                return false;
            field_work -= checks;
            Point2 center{};
            for (auto p : panel) {
                center.x += p.x;
                center.y += p.y;
            }
            center.x /= double(panel.size());
            center.y /= double(panel.size());
            auto factors =
                g.fields.sample(center, (center.x - bounds.low.x) / (bounds.high.x - bounds.low.x),
                                (center.y - bounds.low.y) / (bounds.high.y - bounds.low.y));
            auto adjusted = dist;
            adjusted.density_percent =
                static_cast<int>(std::lround(dist.density_percent * factors.density));
            auto sample = sample_panel(
                adjusted, key,
                std::max<Tick>(1, std::llround(double(ticks(g.thickness_mm)) * factors.height)));
            Frame pose;
            const Point anchor{center.x, center.y, 0};
            if (!sample.present || !g.stack.evaluate(key, anchor, bounds.low, bounds.high, pose))
                return true;
            auto cut = clip_panel(boundary, panel, work);
            if (auto* error = std::get_if<Error>(&cut)) {
                if (*error != Error::limit)
                    failure = *error == Error::allocation ? FloorError::allocation
                                                          : FloorError::invalid_mesh;
                return false;
            }
            const double dx = panel[1].x - panel[0].x, dy = panel[1].y - panel[0].y,
                         length = std::hypot(dx, dy);
            const auto start = out.mesh.vertices.size();
            if (!extrude(out, std::get<Cap>(cut), mm(sample.height), mm(ticks(g.minimum_cut_mm)),
                         {dx / length, dy / length}, budget)) {
                failure = FloorError::budget;
                return false;
            }
            if (!g.stack.rows.empty())
                for (auto i = start; i < out.mesh.vertices.size(); ++i) {
                    auto& p = out.mesh.vertices[i];
                    p = pose.apply({p.x - anchor.x, p.y - anchor.y, p.z});
                    p.x += anchor.x;
                    p.y += anchor.y;
                    if (!(std::abs(p.x) <= 1e7 && std::abs(p.y) <= 1e7 && std::abs(p.z) <= 1e7)) {
                        failure = FloorError::invalid_dimensions;
                        return false;
                    }
                }
            return true;
        });
    if (!ok)
        return failure;
    if (!out.occupied_tiles)
        return FloorError::empty;
    if (!valid_triangles(out.mesh))
        return FloorError::invalid_mesh;
    return out;
} catch (const std::bad_alloc&) {
    return FloorError::allocation;
}
} // namespace tectonkit
