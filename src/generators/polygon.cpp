// SPDX-FileCopyrightText: 2026 Mohammadreza Mohseni
// SPDX-License-Identifier: Apache-2.0
// TECTON KIT | Original author: Mohammadreza Mohseni
// https://github.com/mohsenicreative/TECTON-KIT

#include "jobs.hpp"
#include <algorithm>
#include <cmath>
#include <map>
#include <numbers>
#include <tectonkit/core/clip.hpp>
#include <tectonkit/generators/inspection.hpp>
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

// Only skip the sweep if no outline or hole edge can touch the projected box.
// In that case the entire box has the same parity as its lower corner.
enum class Relation { outside, inside, possible_cut };
Relation classify_box(const Boundary& boundary, const Bounds& box) {
    bool inside = false;
    const auto lo = box.low, hi = box.high;
    for (auto& ring : boundary) {
        auto a = ring.back();
        for (auto b : ring) {
            if (std::min(a.x, b.x) <= hi.x && std::max(a.x, b.x) >= lo.x &&
                std::min(a.y, b.y) <= hi.y && std::max(a.y, b.y) >= lo.y)
                return Relation::possible_cut;
            if ((a.y > lo.y) != (b.y > lo.y) && std::min(a.x, b.x) > hi.x)
                inside = !inside;
            a = b;
        }
    }
    return inside ? Relation::inside : Relation::outside;
}
// The projection of a posed box is a convex sum of three segments. Clip
// boundary edges against its open interior. Edges along a face may touch.
bool fits(const Boundary& boundary, Point center, std::array<Point, 3> axes) {
    struct Slab {
        double x, y, r;
    };
    std::vector<Slab> slabs;
    for (auto axis : axes) {
        double length = std::hypot(axis.x, axis.y);
        if (length < 1e-10)
            continue;
        double x = -axis.y / length, y = axis.x / length, r = 0;
        for (auto d : axes)
            r += std::abs(x * d.x + y * d.y) / 2;
        slabs.push_back({x, y, r - 1e-7});
    }
    bool inside = false;
    for (auto& ring : boundary) {
        auto a = ring.back();
        for (auto b : ring) {
            if ((a.y > center.y) != (b.y > center.y) &&
                center.x < a.x + (b.x - a.x) * (center.y - a.y) / (b.y - a.y))
                inside = !inside;
            double lo = 0, hi = 1;
            for (auto [x, y, r] : slabs) {
                const double start = x * (a.x - center.x) + y * (a.y - center.y);
                const double delta = x * (b.x - a.x) + y * (b.y - a.y);
                if (std::abs(delta) < 1e-12) {
                    if (std::abs(start) >= r) {
                        hi = 0;
                        break;
                    }
                } else {
                    auto t1 = (-r - start) / delta, t2 = (r - start) / delta;
                    lo = std::max(lo, std::min(t1, t2));
                    hi = std::min(hi, std::max(t1, t2));
                }
            }
            if (lo < hi)
                return false;
            a = b;
        }
    }
    return inside;
}
using Bands = std::span<const std::array<double, 2>>;
Bands intersecting(Bands bands, double low, double high) {
    auto start =
        std::partition_point(bands.begin(), bands.end(), [low](auto& b) { return b[1] <= low; });
    auto end = std::partition_point(start, bands.end(), [high](auto& b) { return b[0] < high; });
    return {start, end};
}
bool emit_mesh(PatternGeometry& out, Bands bands, const Boundary& mask, const MeshChoice& e,
               const Ring& panel, Point anchor, double height, const Frame& pose,
               const Boundary& boundary, bool after, double minimum, std::size_t& work,
               std::size_t& budget, PatternError& failure, const std::function<bool()>& stop) {
    const auto& mesh = e.mesh;
    const auto cost =
        mesh.vertices.size() * sizeof(Point) + mesh.triangles.size() * (sizeof(Triangle) + 1);
    std::size_t checks = 0;
    for (auto& ring : boundary)
        checks += ring.size() * 3;
    for (auto& ring : mask)
        checks += ring.size() * 3;
    if (checks > work)
        return false;
    work -= checks;
    const Point x{panel[1].x - panel[0].x, panel[1].y - panel[0].y, 0},
        y{panel[3].x - panel[0].x, panel[3].y - panel[0].y, 0};
    auto map = [&](Point p, const Frame& f) {
        auto q = f.apply({(p.x - .5) * x.x + (p.y - .5) * y.x, (p.x - .5) * x.y + (p.y - .5) * y.y,
                          p.z * height});
        return Point{anchor.x + q.x, anchor.y + q.y, anchor.z + q.z};
    };
    const Frame frame = after ? pose : Frame{};
    auto axis = [&](Point p) {
        auto q = frame.apply(p);
        return Point{q.x - frame.origin.x, q.y - frame.origin.y, q.z - frame.origin.z};
    };
    const auto u = axis(x), v = axis(y), n = axis({0, 0, height});
    const double center = map({.5, .5, .5}, frame).x;
    double radius = (std::abs(u.x) + std::abs(v.x) + std::abs(n.x)) * .5;
    if (!intersecting(bands, center - radius, center + radius).empty())
        return true;
    if (!mask.empty() && !fits(mask, map({.5, .5, .5}, frame), {u, v, n}))
        return true;
    if (!fits(boundary, map({.5, .5, .5}, frame), {u, v, n}))
        return true;
    if (std::min(std::hypot(u.x, u.y), std::hypot(v.x, v.y)) + 1e-6 < minimum) {
        ++out.discarded_pieces;
        return true;
    }
    if (cost > budget || out.mesh.vertices.size() > UINT32_MAX - mesh.vertices.size()) {
        failure = PatternError::budget;
        return false;
    }
    budget -= cost;
    const auto offset = static_cast<std::uint32_t>(out.mesh.vertices.size());
    auto interrupted = [&](size_t count) {
        if (!count || count % 1024 || !stop || !stop())
            return false;
        failure = PatternError::cancelled;
        return true;
    };
    for (auto p : mesh.vertices) {
        if (interrupted(out.mesh.vertices.size()))
            return false;
        auto q = map(p, pose);
        if (!(std::abs(q.x) <= 1e7 && std::abs(q.y) <= 1e7 && std::abs(q.z) <= 1e7)) {
            failure = PatternError::invalid_dimensions;
            return false;
        }
        out.mesh.vertices.push_back(q);
    }
    for (auto [a, b, c] : mesh.triangles) {
        if (interrupted(out.mesh.triangles.size()))
            return false;
        out.mesh.triangles.push_back({a + offset, b + offset, c + offset});
    }
    out.visible.insert(out.visible.end(), e.visible.begin(), e.visible.end());
    ++out.occupied_tiles;
    return true;
}
Cap fan(const Ring& panel) {
    Cap cap;
    cap.components = 1;
    cap.vertices = panel;
    for (unsigned i = 1; i + 1 < panel.size(); ++i) {
        cap.component.push_back(0);
        cap.triangles.push_back({0, i, i + 1});
        cap.perimeter.push_back(
            static_cast<std::uint8_t>(2 | (i == 1 ? 1 : 0) | (i + 2 == panel.size() ? 4 : 0)));
    }
    return cap;
}

bool extrude(PatternGeometry& out, const Cap& cap, double h, double minimum, Point2 dir,
             const EdgeSettings& edges, std::size_t& budget) {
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
    if (edges.profile != EdgeProfile::off &&
        std::any_of(keep.begin(), keep.end(), [](bool v) { return v; })) {
        auto result = detail::rim(out, cap, keep, h, edges, budget);
        if (result == detail::EdgeResult::built)
            return true;
        if (result == detail::EdgeResult::budget)
            return false;
        ++out.hard_edges;
    }
    auto& mesh = out.mesh;
    const auto before = mesh.vertices.size();
    using Pair = std::array<unsigned, 2>;
    std::map<std::pair<unsigned, unsigned>, Pair> cache;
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
        std::array<Pair, 3> indices{};
        for (unsigned j = 0; j < 3; ++j) {
            auto v = tri[j];
            auto [it, fresh] = cache.try_emplace({part, v});
            if (fresh) {
                const auto heights =
                    cap.heights.empty() ? std::array<double, 2>{0, h} : cap.heights[v];
                auto p = cap.vertices[v];
                auto& pair = it->second;
                if (budget < 2 * sizeof(Point))
                    return false;
                budget -= 2 * sizeof(Point);
                pair[0] = static_cast<unsigned>(mesh.vertices.size());
                mesh.vertices.push_back({p.x, p.y, heights[0]});
                pair[1] = pair[0];
                if (heights[1] > heights[0]) {
                    ++pair[1];
                    mesh.vertices.push_back({p.x, p.y, heights[1]});
                }
            }
            indices[j] = it->second;
        }
        auto [a, b, c] = indices;
        auto visible = [&](unsigned side) {
            unsigned bits = mask;
            if (!cap.supports.empty())
                for (unsigned j = 0; j < 3; ++j) {
                    auto shared = cap.supports[tri[j]][side] & cap.supports[tri[(j + 1) % 3]][side];
                    if (shared & (shared - 1u))
                        bits |= 1u << j;
                }
            return bits;
        };
        add(a[1], b[1], c[1], visible(1));
        const auto bottom = visible(0);
        add(a[0], c[0], b[0], ((bottom & 1) << 2) | (bottom & 2) | (bottom >> 2));
        for (unsigned j = 0; j < 3; ++j)
            if (mask & (1u << j)) {
                auto x = indices[j], y = indices[(j + 1) % 3];
                if (y[0] != y[1])
                    add(x[0], y[0], y[1], x[0] == x[1] ? 7 : 3);
                if (x[0] != x[1])
                    add(x[0], y[1], x[1], y[0] == y[1] ? 7 : 6);
            }
    }
    if (mesh.vertices.size() > before)
        ++out.occupied_tiles;
    return true;
}
} // namespace
bool Repeat::valid() const noexcept {
    if (!((gap_v_mm == 0 || (gap_v_mm >= .1 && gap_v_mm <= 10000)) && std::abs(row_percent) <= 100))
        return false;
    if (count < 0 || count > capacity || phase < -1000000 || phase > 1000000 ||
        by < RepeatBy::rows || by > RepeatBy::anti_diagonal)
        return false;
    auto bounded = [](Point p) {
        return std::abs(p.x) <= 100000 && std::abs(p.y) <= 100000 && std::abs(p.z) <= 100000;
    };
    if (!bounded(step))
        return false;
    for (int i = 0; i < count; ++i)
        if (!bounded(extra[i]) || !bounded(offset(i)))
            return false;
    return true;
}
int Repeat::index(PanelKey key) const noexcept {
    if (!count)
        return 0;
    const auto r = key.row % count, c = key.column % count;
    auto value = by == RepeatBy::rows       ? r
                 : by == RepeatBy::columns  ? c
                 : by == RepeatBy::diagonal ? r + c
                                            : r - c;
    return int(((value + phase) % count + count) % count);
}
Point Repeat::offset(int i) const noexcept {
    auto p = extra[i];
    return {step.x * i + p.x, step.y * i + p.y, step.z * i + p.z};
}
bool polygon_layout(const Lattice& grid, Bounds bounds, double degrees, const PanelVisitor& visit,
                    const Repeat& repeat, double margin) {
    if (!repeat.valid() || !(margin >= 0 && margin <= 1e7) || !(std::abs(degrees) <= 360000))
        return false;
    const auto id = grid.pattern;
    if (id < PatternId::aligned || id > PatternId::alternating ||
        !(bounds.low.x >= -1e7 && bounds.low.y >= -1e7 && bounds.high.x <= 1e7 &&
          bounds.high.y <= 1e7 && bounds.low.x < bounds.high.x && bounds.low.y < bounds.high.y) ||
        grid.width > 100000 || grid.depth > 100000 || grid.gap > 100000 || grid.u < -1000000 ||
        grid.u > 1000000 || grid.v < -1000000 || grid.v > 1000000)
        return false;
    const auto angle = std::remainder(degrees + (id == PatternId::diagonal ? 45. : 0.), 360.) *
                       std::numbers::pi / 180;
    const double c = std::cos(angle), s = std::sin(angle);
    Bounds local = vacant();
    for (double x : {-margin, bounds.high.x - bounds.low.x + margin})
        for (double y : {-margin, bounds.high.y - bounds.low.y + margin})
            expand(local, {c * x + s * y, c * y - s * x});
    if (repeat.count) {
        auto target = local;
        local = vacant();
        for (int i = 0; i < repeat.count; ++i) {
            if (repeat.omit[i])
                continue;
            auto p = repeat.offset(i);
            expand(local, {target.low.x - p.x, target.low.y - p.y});
            expand(local, {target.high.x - p.x, target.high.y - p.y});
        }
        if (local.low.x > local.high.x)
            return true;
    }
    const double w = mm(grid.width), d = mm(grid.depth), gap = mm(grid.gap);
    if (!(w > 0 && d > 0 && gap > 0))
        return false;
    std::size_t count = 0;
    auto send = [&](Ring points, PanelKey key) {
        if (++count > panel_candidate_limit)
            return false;
        if (repeat.count) {
            int i = repeat.index(key);
            if (repeat.omit[i])
                return true;
            auto delta = repeat.offset(i);
            for (auto& p : points) {
                p.x += delta.x;
                p.y += delta.y;
            }
        }
        Bounds box = vacant();
        for (auto& p : points) {
            p = {bounds.low.x + c * p.x - s * p.y, bounds.low.y + s * p.x + c * p.y};
            expand(box, p);
        }
        return box.high.x <= bounds.low.x - margin || box.high.y <= bounds.low.y - margin ||
               box.low.x >= bounds.high.x + margin || box.low.y >= bounds.high.y + margin ||
               visit(points, key);
    };
    // Independent joints on rectangular rows. Keep interlocking layouts on their intrinsic grid.
    if (repeat.spaced() && ((id <= PatternId::checker) || id == PatternId::diagonal ||
                            (id >= PatternId::fifth && id <= PatternId::wave))) {
        const double joint = repeat.gap_v_mm ? std::round(repeat.gap_v_mm * 10) * .1 : gap;
        const bool fit = repeat.fit && id == PatternId::aligned && angle == 0;
        auto pitch = [&](double span, double size, double jointSize) {
            if (!fit)
                return size + jointSize;
            const auto n =
                std::clamp(std::round((span + jointSize) / (size + jointSize)),
                           std::ceil((span + jointSize) / (10000 + jointSize)),
                           std::max(1., std::floor((span + jointSize) / (.1 + jointSize) + 1e-10)));
            return (span + jointSize) / n;
        };
        double du = pitch(bounds.high.x - bounds.low.x, w, gap),
               dv = pitch(bounds.high.y - bounds.low.y, d, joint);
        if (du - gap < .099999 || dv - joint < .099999)
            return false;
        auto u = mm(grid.u), v = mm(grid.v);
        std::size_t tested = 0;
        for (Tick row = Tick(std::floor((local.low.y - v) / dv));; ++row) {
            double y = v + double(row) * dv;
            if (y >= local.high.y)
                break;
            double offset = mm(row_shift(id, grid.seed, row, grid.width + grid.gap));
            double origin =
                u - offset + du * std::remainder(double(row) * repeat.row_percent, 100.) / 100.;
            for (Tick col = Tick(std::floor((local.low.x - origin) / du));; ++col) {
                double x = origin + double(col) * du;
                if (x >= local.high.x)
                    break;
                if (++tested > panel_candidate_limit)
                    return false;
                if (id == PatternId::checker && (row + col) % 2)
                    continue;
                double right = x + du - gap, top = y + dv - joint;
                if (!send({{x, y}, {right, y}, {right, top}, {x, top}}, {row, col}))
                    return false;
            }
        }
        return true;
    }
    if (id == PatternId::diamond) {
        // Half-diagonal pitches expand both axes by the same factor for a perpendicular gap.
        const double factor = 1 + gap * std::hypot(w, d) / (w * d);
        const double du = w * factor, dv = d * factor / 2;
        const double u = mm(grid.u), v = mm(grid.v);
        for (Tick row = Tick(std::floor((local.low.y - v - d) / dv));
             v + double(row) * dv < local.high.y; ++row) {
            const double y = v + double(row) * dv, x0 = u + (row % 2 ? du / 2 : 0);
            for (Tick col = Tick(std::floor((local.low.x - x0) / du));
                 x0 + double(col) * du < local.high.x; ++col) {
                const double x = x0 + double(col) * du;
                if (!send({{x + w / 2, y}, {x + w, y + d / 2}, {x + w / 2, y + d}, {x, y + d / 2}},
                          {row, col}))
                    return false;
            }
        }
        return true;
    }
    if (id <= PatternId::diagonal || id >= PatternId::fifth) {
        auto start = [](double x) { return static_cast<Tick>(std::floor(x * ticks_per_mm)); };
        const Tick x0 = start(local.low.x), y0 = start(local.low.y);
        auto shifted = grid;
        shifted.u -= x0;
        shifted.v -= y0;
        std::size_t tested = 0;
        return place_panels(
            shifted, -start(-local.high.x) - x0, -start(-local.high.y) - y0, [&](Placement p) {
                if (++tested > panel_candidate_limit)
                    return false;
                if (!p.occupied)
                    return true;
                const double x = mm(p.x + x0), y = mm(p.y + y0), r = x + mm(p.width),
                             t = y + mm(p.depth);
                if (id == PatternId::triangles || id == PatternId::alternating) {
                    const double inset = gap * std::hypot(w, d) / (2 * w * d);
                    if (inset >= 1)
                        return false;
                    const double a = inset * w, b = inset * d;
                    auto pair = [&](Ring first, Ring second) {
                        return send(std::move(first), {p.key.row, 2 * p.key.column}) &&
                               send(std::move(second), {p.key.row, 2 * p.key.column + 1});
                    };
                    if (id == PatternId::alternating && (p.key.row + p.key.column) % 2)
                        return pair({{x, y}, {r - a, y}, {x, t - b}},
                                    {{r, t}, {x + a, t}, {r, y + b}});
                    return pair({{x + a, y}, {r, y}, {r, t - b}}, {{x, y + b}, {r - a, t}, {x, t}});
                }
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

PatternResult polygon_pattern(const Boundary& input, const PanelPattern& g, std::size_t budget,
                              Inspection* inspect) try {
    if (inspect)
        inspect->reset();
    if (!g.surface.valid() || !g.edges.valid())
        return PatternError::invalid_dimensions;
    std::size_t maskPoints = 0;
    for (const auto& ring : g.projection_mask) {
        if (ring.size() < 3 || ring.size() > 2048 - maskPoints)
            return PatternError::invalid_target;
        maskPoints += ring.size();
        for (auto point : ring)
            if (!(std::abs(point.x) <= 1e7 && std::abs(point.y) <= 1e7))
                return PatternError::invalid_target;
    }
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
        return PatternError::invalid_dimensions;
    if (grid.pattern == PatternId::motif && !g.motif.valid())
        return PatternError::invalid_dimensions;
    if (grid.pattern >= PatternId::triangles && grid.pattern <= PatternId::alternating &&
        double(grid.gap) * std::hypot(double(grid.width), double(grid.depth)) >=
            2. * double(grid.width) * double(grid.depth))
        return PatternError::invalid_dimensions;
    PatternGeometry out;
    PatternError failure = PatternError::work_limit;
    std::size_t work = 16000000, field_work = 8388608;
    Bands bands;
    if (g.stack.route)
        bands = g.stack.route->joints;
    if ((!bands.empty() || !g.projection_mask.empty()) && !g.clip_after)
        return PatternError::invalid_dimensions;
    const auto checks = g.stack.cost();
    if (inspect)
        inspect->prepare(g.stack);
    const double span = strips(grid.pattern)
                            ? double(strips(grid.pattern)) * mm(grid.depth + grid.gap)
                            : mm(grid.width);
    double radius = span + 2 * mm(grid.depth) + mm(ticks(g.thickness_mm));
    if (grid.pattern == PatternId::motif) {
        radius = 0;
        for (auto& e : g.motif.elements)
            if (e.enabled)
                radius = std::max(radius, std::hypot(e.size.x / 2, e.size.y / 2, e.size.z) + 0.1);
    }
    if (g.repeat.fit && grid.pattern == PatternId::aligned)
        radius *= 2;
    const auto margin = g.clip_after ? g.stack.reach(radius) : 0.;
    std::vector<detail::Job> jobs;
    bool scheduled = inspect && inspect->execution;
    auto build = [&](const detail::Job& job, PatternGeometry& output, std::size_t& bytesLeft,
                     std::size_t& workLeft, PatternError& reason,
                     const std::function<bool()>& stop) {
        auto& panel = job.ring;
        auto& pose = job.pose;
        auto key = job.key;
        auto anchor = job.anchor;
        auto elevation = anchor.z;
        auto height = job.height;
        auto* element = job.element < 0 ? nullptr : &g.motif.elements[std::size_t(job.element)];

        const auto first = output.mesh.triangles.size(), start = output.mesh.vertices.size();
        auto finish = [&](const SurfaceData* source) {
            if (g.edges.profile != EdgeProfile::off &&
                output.rim_chart.size() < output.mesh.triangles.size()) {
                auto extra = output.mesh.triangles.size() - output.rim_chart.size();
                if (extra > bytesLeft) {
                    reason = PatternError::budget;
                    return false;
                }
                bytesLeft -= extra;
                output.rim_chart.resize(output.mesh.triangles.size());
            }
            if (!detail::shade(output, first, start, g.edges, bytesLeft, workLeft, reason, stop))
                return false;
            if (!source && !g.surface.active())
                return true;
            const double x = panel[1].x - panel[0].x, y = panel[1].y - panel[0].y;
            auto direction = [&](double u, double v) {
                return Point{u * pose.x.x + v * pose.y.x, u * pose.x.y + v * pose.y.y,
                             u * pose.x.z + v * pose.y.z};
            };
            Point origin{anchor.x + pose.origin.x, anchor.y + pose.origin.y,
                         anchor.z + pose.origin.z};
            return finish_surface(output, g.surface, key, first, start, origin, direction(x, y),
                                  direction(-y, x), source, bytesLeft, reason);
        };
        if (element && !element->mesh.vertices.empty()) {
            const auto& shape = element->choose(key, grid.seed);
            return emit_mesh(output, bands, g.projection_mask, shape, panel, anchor, height, pose,
                             boundary, g.clip_after, mm(ticks(g.minimum_cut_mm)), workLeft,
                             bytesLeft, reason, stop) &&
                   finish(&shape);
        }
        const Point rise{pose.z.x * height, pose.z.y * height, pose.z.z * height};
        std::vector<Point> base;
        Bands excluded;
        bool whole = false;
        if (g.clip_after) {
            auto box = vacant();
            for (auto p : panel) {
                auto q = pose.apply({p.x - anchor.x, p.y - anchor.y, 0});
                base.push_back({q.x + anchor.x, q.y + anchor.y, q.z + elevation});
                auto a = base.back();
                expand(box, {a.x, a.y});
                expand(box, {a.x + rise.x, a.y + rise.y});
            }
            auto relation = classify_box(boundary, box);
            if (relation == Relation::outside)
                return true;
            excluded = intersecting(bands, box.low.x, box.high.x);
            if (!excluded.empty() && excluded.front()[0] <= box.low.x &&
                excluded.front()[1] >= box.high.x)
                return true;
            whole = excluded.empty() && g.projection_mask.empty() && relation == Relation::inside &&
                    ticks(g.minimum_cut_mm) == 0;
        }
        auto cut = whole ? std::variant<Cap, Error>(fan(panel))
                   : g.clip_after
                       ? clip_prism(boundary, base, rise, workLeft, excluded, g.projection_mask)
                       : clip_panel(boundary, panel, workLeft);
        if (auto* error = std::get_if<Error>(&cut)) {
            if (*error != Error::limit)
                reason = *error == Error::allocation ? PatternError::allocation
                                                     : PatternError::invalid_mesh;
            return false;
        }
        double dx = panel[1].x - panel[0].x, dy = panel[1].y - panel[0].y;
        if (g.clip_after) {
            dx = base[1].x - base[0].x;
            dy = base[1].y - base[0].y;
            if (std::hypot(dx, dy) < 1e-7) {
                dx = base[2].x - base[1].x;
                dy = base[2].y - base[1].y;
            }
        }
        const double length = std::hypot(dx, dy);
        if (!(length > 0)) {
            reason = PatternError::invalid_mesh;
            return false;
        }
        if (!extrude(output, std::get<Cap>(cut), height, mm(ticks(g.minimum_cut_mm)),
                     {dx / length, dy / length}, g.edges, bytesLeft)) {
            reason = PatternError::budget;
            return false;
        }
        if (whole || (!g.clip_after && (!g.stack.rows.empty() || elevation != 0)))
            for (auto i = start; i < output.mesh.vertices.size(); ++i) {
                auto& p = output.mesh.vertices[i];
                p = pose.apply({p.x - anchor.x, p.y - anchor.y, p.z});
                p.x += anchor.x;
                p.y += anchor.y;
                p.z += elevation;
                if (!(std::abs(p.x) <= 1e7 && std::abs(p.y) <= 1e7 && std::abs(p.z) <= 1e7)) {
                    reason = PatternError::invalid_dimensions;
                    return false;
                }
            }
        return finish(nullptr);
    };
    std::vector<detail::FieldRegion> partial;
    if (scheduled) {
        if (auto fast = detail::replay_layout(g, boundary, bounds.low, bounds.high, budget,
                                              *inspect, build, partial))
            return std::move(*fast);
    }
    auto generate = [&](const Ring& panel, PanelKey key, const Element* element, double thickness,
                        double elevation) {
        if (scheduled && jobs.size() >= panel_candidate_limit)
            return false;
        if (scheduled && jobs.size() % 64 == 0 && cancelled(inspect)) {
            failure = PatternError::cancelled;
            return false;
        }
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
        auto sample = sample_panel(dist, key, ticks(thickness));
        Frame pose;
        const Point anchor{center.x, center.y, elevation};
        Probe* probe = nullptr;
        if (inspect && inspect->capture) {
            auto first = out.mesh.triangles.size();
            probe = &inspect->probes.emplace_back(Probe{anchor, {inspect->layer}, first, first});
            if (!sample.present)
                probe->reading.state = SampleState::blocked;
        }
        if (sample.present && !partial.empty() &&
            detail::borrow_job(*inspect, partial, g.stack.surface, jobs.size(), key, anchor,
                               panel)) {
            jobs.push_back({{}, key, {}, anchor, 0, -1, true});
            return true;
        }
        if (!sample.present || !g.stack.evaluate(key, anchor, bounds.low, bounds.high, pose,
                                                 probe ? &probe->reading : nullptr,
                                                 inspect ? &inspect->cache : nullptr)) {
            if (scheduled)
                jobs.push_back({{}, key, {}, anchor, 0, -1, false});
            return true;
        }
        detail::Job job{panel,
                        key,
                        pose,
                        anchor,
                        mm(sample.height),
                        element ? int(element - g.motif.elements.data()) : -1,
                        true};
        if (scheduled) {
            jobs.push_back(std::move(job));
            return true;
        }
        bool built = build(job, out, budget, work, failure, {});
        if (probe)
            probe->end = out.mesh.triangles.size();
        return built;
    };
    const bool ok =
        grid.pattern == PatternId::motif
            ? motif_layout(g.motif, grid, bounds, g.angle_degrees, g.repeat, margin,
                           [&](auto& ring, PanelKey key, const Element& e, Point size, double z) {
                               return generate(ring, key, &e, size.z, z);
                           })
            : polygon_layout(
                  grid, bounds, g.angle_degrees,
                  [&](auto& ring, PanelKey key) {
                      return generate(ring, key, nullptr, g.thickness_mm,
                                      g.repeat.count ? g.repeat.offset(g.repeat.index(key)).z : 0);
                  },
                  g.repeat, margin);
    if (!ok)
        return failure;
    if (scheduled)
        return detail::run_jobs(g, boundary, jobs, budget, *inspect, build, !partial.empty());
    if (!out.occupied_tiles)
        return PatternError::empty;
    if (!valid_triangles(out.mesh))
        return PatternError::invalid_mesh;
    return out;
} catch (const std::bad_alloc&) {
    return PatternError::allocation;
}
} // namespace tectonkit
