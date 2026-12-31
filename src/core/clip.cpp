// SPDX-FileCopyrightText: 2026 Mohammadreza Mohseni
// SPDX-License-Identifier: Apache-2.0
// TECTON KIT | Original author: Mohammadreza Mohseni
// https://github.com/mohsenicreative/TECTON-KIT

#include <algorithm>
#include <cmath>
#include <map>
#include <numeric>
#include <tectonkit/core/clip.hpp>

namespace tectonkit::planar {
namespace {
// Only merge numerical noise at coincident cut lines, in millimetres.
constexpr double eps = 1e-7;
struct Line {
    Point2 a, b;
    double y(double x) const {
        if (x == a.x)
            return a.y;
        if (x == b.x)
            return b.y;
        return std::lerp(a.y, b.y, (x - a.x) / (b.x - a.x));
    }
};
using Lines = std::vector<Line>;
void append(Lines& lines, const Ring& ring) {
    auto a = ring.back();
    for (auto b : ring) {
        if (std::abs(a.x - b.x) > eps)
            lines.push_back(a.x < b.x ? Line{a, b} : Line{b, a});
        a = b;
    }
}
void unique(std::vector<double>& values) {
    std::sort(values.begin(), values.end());
    std::size_t count = 0;
    for (double x : values)
        if (!count || x - values[count - 1] > eps)
            values[count++] = x;
    values.resize(count);
}
struct Span {
    double low, high;
};
struct Strip {
    std::size_t index;
    Span left, right;
};

// Match cap edges before extrusion. Components that touch only at a vertex
// must remain independent solids.
bool classify(Cap& cap) {
    const auto n = static_cast<unsigned>(cap.triangles.size());
    auto& parent = cap.component;
    parent.resize(n);
    std::iota(parent.begin(), parent.end(), 0u);
    auto root = [&](unsigned i) {
        while (parent[i] != i) {
            parent[i] = parent[parent[i]];
            i = parent[i];
        }
        return i;
    };
    cap.perimeter.assign(n, 7);
    std::map<std::pair<unsigned, unsigned>, std::pair<unsigned, unsigned>> edges;
    for (unsigned i = 0; i < n; ++i) {
        auto tri = cap.triangles[i];
        for (unsigned k = 0; k < 3; ++k) {
            auto a = tri[k], b = tri[(k + 1) % 3];
            auto it = edges.find({b, a});
            if (it == edges.end()) {
                if (!edges.emplace(std::pair{a, b}, std::pair{i, k}).second)
                    return false;
            } else {
                auto [j, l] = it->second;
                parent[root(i)] = root(j);
                cap.perimeter[i] ^= static_cast<std::uint8_t>(1u << k);
                cap.perimeter[j] ^= static_cast<std::uint8_t>(1u << l);
                edges.erase(it);
            }
        }
    }
    std::vector<unsigned> labels(n, n);
    for (unsigned i = 0; i < n; ++i) {
        const auto r = root(i);
        if (labels[r] == n)
            labels[r] = cap.components++;
    }
    for (auto& id : parent)
        id = labels[id];
    return true;
}
std::variant<Cap, Error> sweep(const Boundary& boundary, const Ring& panel, std::size_t& work,
                               Lines edges, bool solid,
                               std::span<const std::array<double, 2>> excluded = {},
                               const Boundary& mask = {}) {
    Lines room;
    std::vector<double> xs;
    for (auto p : panel)
        xs.push_back(p.x);
    auto [low, high] = std::minmax_element(xs.begin(), xs.end());
    const auto xmin = *low, xmax = *high;
    // A band removes whole sweep slabs. Keeping the two new boundary events
    // lets the ordinary perimeter and component pass close both sides of the cut.
    if (excluded.size() > 2048 || excluded.size() > work)
        return Error::limit;
    work -= excluded.size();
    double previous = -1e30;
    for (auto [a, b] : excluded) {
        if (!(a >= previous && a < b && std::abs(a) <= 1e7 && std::abs(b) <= 1e7))
            return Error::invalid_ring;
        previous = b;
        if (a > xmin && a < xmax)
            xs.push_back(a);
        if (b > xmin && b < xmax)
            xs.push_back(b);
    }
    std::size_t total = 0;
    for (const auto& ring : boundary) {
        if (ring.size() < 3 || ring.size() > max_points - total)
            return Error::limit;
        total += ring.size();
        append(room, ring);
        for (auto p : ring)
            if (p.x > xmin && p.x < xmax)
                xs.push_back(p.x);
    }
    Lines selection;
    std::size_t extra = 0;
    for (const auto& ring : mask) {
        if (ring.size() < 3 || ring.size() > 2048 - extra)
            return Error::limit;
        extra += ring.size();
        for (auto p : ring)
            if (!(std::abs(p.x) <= 1e7 && std::abs(p.y) <= 1e7))
                return Error::invalid_ring;
        append(selection, ring);
        for (auto p : ring)
            if (p.x > xmin && p.x < xmax)
                xs.push_back(p.x);
    }
    if (extra * (room.size() + edges.size()) > work)
        return Error::limit;
    work -= extra * (room.size() + edges.size());
    total += extra;
    // Between consecutive events the order of all nonvertical edges is fixed.
    auto crossing = [&](Line a, Line b) {
        double lo = std::max(a.a.x, b.a.x), hi = std::min(a.b.x, b.b.x);
        if (hi <= lo)
            return;
        double l = a.y(lo) - b.y(lo), h = a.y(hi) - b.y(hi);
        if ((l < 0) != (h < 0)) {
            double x = std::lerp(lo, hi, l / (l - h));
            if (x > xmin && x < xmax)
                xs.push_back(x);
        }
    };
    for (auto a : room)
        for (auto b : edges)
            crossing(a, b);
    for (auto line : selection) {
        for (auto a : room)
            crossing(a, line);
        for (auto a : edges)
            crossing(a, line);
    }
    // A tilted prism also has internal ridges where its upper or lower face changes.
    if (solid)
        for (std::size_t i = 0; i < edges.size(); ++i)
            for (std::size_t j = 0; j < i; ++j)
                crossing(edges[i], edges[j]);
    unique(xs);
    const auto cost = xs.size() * (total + (solid ? edges.size() : panel.size()));
    if (cost > work)
        return Error::limit;
    work -= cost;
    std::vector<Strip> strips;
    std::vector<std::vector<double>> cuts(xs.size());
    Lines active;
    for (std::size_t i = 1; i < xs.size(); ++i) {
        const double x0 = xs[i - 1], x1 = xs[i], mid = std::midpoint(x0, x1);
        while (!excluded.empty() && excluded.front()[1] <= mid)
            excluded = excluded.subspan(1);
        if (!excluded.empty() && excluded.front()[0] <= mid)
            continue;
        auto lower = [&](Line a, Line b) { return a.y(mid) < b.y(mid); };
        auto spans = [&](Line a) { return a.a.x < mid && mid < a.b.x; };
        active.clear();
        for (auto edge : edges)
            if (spans(edge))
                active.push_back(edge);
        if (active.empty())
            continue;
        if (active.size() < 2 || (!solid && active.size() != 2))
            return Error::invalid_ring;
        std::sort(active.begin(), active.end(), lower);
        const Line bottom = active.front(), top = active.back();
        Lines ridges;
        if (solid)
            ridges.assign(active.begin() + 1, active.end() - 1);
        active.clear();
        for (auto edge : room)
            if (spans(edge))
                active.push_back(edge);
        if (active.size() % 2)
            return Error::invalid_ring;
        std::sort(active.begin(), active.end(), lower);
        if (!mask.empty()) {
            Lines spans2, intersection;
            for (auto line : selection)
                if (spans(line))
                    spans2.push_back(line);
            if (spans2.size() % 2)
                return Error::invalid_ring;
            std::sort(spans2.begin(), spans2.end(), lower);
            // Intersect two ordered sets of occupied intervals, retaining the actual
            // supporting lines so the clipped sides close at both column boundaries.
            for (std::size_t j = 0, k = 0; j < active.size() && k < spans2.size();) {
                auto a = std::max(active[j], spans2[k], lower);
                auto b = std::min(active[j + 1], spans2[k + 1], lower);
                if (lower(a, b)) {
                    intersection.push_back(a);
                    intersection.push_back(b);
                }
                if (lower(active[j + 1], spans2[k + 1]))
                    j += 2;
                else
                    k += 2;
            }
            active.swap(intersection);
        }
        for (std::size_t j = 0; j < active.size(); j += 2) {
            auto a = std::max(bottom, active[j], lower), b = std::min(top, active[j + 1], lower);
            if (b.y(mid) - a.y(mid) <= eps)
                continue;
            auto emit = [&](Line upper) {
                auto side = [&](std::size_t k) {
                    double l = a.y(xs[k]), h = upper.y(xs[k]);
                    if (h < l)
                        h = l;
                    cuts[k].push_back(l);
                    cuts[k].push_back(h);
                    return Span{l, h};
                };
                strips.push_back({i - 1, side(i - 1), side(i)});
                a = upper;
            };
            for (auto ridge : ridges)
                if (ridge.y(mid) > a.y(mid) + eps && ridge.y(mid) < b.y(mid) - eps)
                    emit(ridge);
            emit(b);
        }
    }
    Cap cap;
    std::vector<unsigned> offsets;
    for (std::size_t k = 0; k < cuts.size(); ++k) {
        unique(cuts[k]);
        offsets.push_back(static_cast<unsigned>(cap.vertices.size()));
        for (auto y : cuts[k])
            cap.vertices.push_back({xs[k], y});
    }
    // Split both vertical sides at the union of adjacent endpoints. Zipper
    // the two sorted chains so there are no T junctions, even around holes.
    for (auto s : strips) {
        auto index = [&](std::size_t k, double y) {
            const auto& list = cuts[k];
            return offsets[k] +
                   static_cast<unsigned>(std::lower_bound(list.begin(), list.end(), y - eps) -
                                         list.begin());
        };
        const auto k = s.index;
        auto a = index(k, s.left.low), b = index(k + 1, s.right.low);
        const auto c = index(k, s.left.high), d = index(k + 1, s.right.high);
        if (c >= offsets[k + 1] || d >= cap.vertices.size() ||
            (k + 2 < offsets.size() && d >= offsets[k + 2]))
            return Error::invalid_ring;
        while (a < c || b < d) {
            if (b == d || (a < c && cap.vertices[a + 1].y < cap.vertices[b + 1].y)) {
                cap.triangles.push_back({a, b, a + 1});
                ++a;
            } else {
                cap.triangles.push_back({a, b, b + 1});
                ++b;
            }
        }
    }
    if (!classify(cap))
        return Error::invalid_ring;
    return cap;
}
Point sub(Point a, Point b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
Point cross(Point a, Point b) {
    return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x};
}
} // namespace
std::variant<Cap, Error> clip_panel(const Boundary& boundary, const Ring& panel,
                                    std::size_t& work) try {
    if (panel.size() < 3 || panel.size() > 6 || boundary.empty())
        return Error::invalid_ring;
    Lines edges;
    append(edges, panel);
    return sweep(boundary, panel, work, std::move(edges), false);
} catch (const std::bad_alloc&) {
    return Error::allocation;
}

std::variant<Cap, Error> clip_prism(const Boundary& boundary, const std::vector<Point>& base,
                                    Point rise, std::size_t& work,
                                    std::span<const std::array<double, 2>> excluded,
                                    const Boundary& mask) try {
    if (base.size() < 3 || base.size() > 6 || boundary.empty())
        return Error::invalid_ring;
    struct Plane {
        Point p, n;
    };
    std::vector<Plane> planes;
    auto normal = cross(sub(base[1], base[0]), sub(base[2], base[0]));
    if (!(normal.x * rise.x + normal.y * rise.y + normal.z * rise.z > 0))
        return Error::invalid_ring;
    auto top = [&](Point p) { return Point{p.x + rise.x, p.y + rise.y, p.z + rise.z}; };
    planes.push_back({base[0], sub({}, normal)});
    planes.push_back({top(base[0]), normal});
    Lines edges;
    Ring vertices;
    auto line = [&](Point a, Point b) {
        if (a.x > b.x)
            std::swap(a, b);
        if (b.x - a.x > eps)
            edges.push_back({{a.x, a.y}, {b.x, b.y}});
    };
    Point a = base.back();
    for (auto b : base) {
        for (auto p : {b, top(b)}) {
            if (!(std::abs(p.x) <= 1e7 && std::abs(p.y) <= 1e7 && std::abs(p.z) <= 1e7))
                return Error::limit;
            vertices.push_back({p.x, p.y});
        }
        line(a, b);
        line(top(a), top(b));
        line(b, top(b));
        planes.push_back({a, cross(sub(b, a), rise)});
        a = b;
    }
    auto result = sweep(boundary, vertices, work, std::move(edges), true, excluded, mask);
    if (auto* cap = std::get_if<Cap>(&result)) {
        // Intersect a vertical line with the outward half-spaces of the prism.
        // On each sweep triangle both height envelopes are affine.
        for (auto xy : cap->vertices) {
            double low = -1e20, high = 1e20;
            for (auto [p, n] : planes) {
                if (std::abs(n.z) <= 1e-12 * std::hypot(n.x, n.y))
                    continue;
                double z = p.z - ((xy.x - p.x) * n.x + (xy.y - p.y) * n.y) / n.z;
                if (n.z > 0)
                    high = std::min(high, z);
                else
                    low = std::max(low, z);
            }
            if (!(low >= -1e7 - eps && high <= 1e7 + eps && low <= high + eps))
                return Error::invalid_ring;
            if (high - low < eps)
                high = low = std::midpoint(low, high);
            cap->heights.push_back({low, high});
            std::array<unsigned, 2> support{};
            for (unsigned i = 0; i < planes.size(); ++i) {
                auto [p, n] = planes[i];
                if (std::abs(n.z) <= 1e-12 * std::hypot(n.x, n.y))
                    continue;
                const double z = p.z - ((xy.x - p.x) * n.x + (xy.y - p.y) * n.y) / n.z;
                if (std::abs(z - (n.z > 0 ? high : low)) <= eps)
                    support[n.z > 0] |= 1u << i;
            }
            cap->supports.push_back(support);
        }
    }
    return result;
} catch (const std::bad_alloc&) {
    return Error::allocation;
}
} // namespace tectonkit::planar
