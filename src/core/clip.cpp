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
} // namespace
std::variant<Cap, Error> clip_panel(const Boundary& boundary, const Ring& panel,
                                    std::size_t& work) try {
    if (panel.size() < 3 || panel.size() > 6 || boundary.empty())
        return Error::invalid_ring;
    Lines room, edges;
    append(edges, panel);
    std::vector<double> xs;
    for (auto p : panel)
        xs.push_back(p.x);
    auto [low, high] = std::minmax_element(xs.begin(), xs.end());
    const auto xmin = *low, xmax = *high;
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
    // Between consecutive events the order of all nonvertical edges is fixed.
    for (auto a : room)
        for (auto b : edges) {
            double lo = std::max(a.a.x, b.a.x), hi = std::min(a.b.x, b.b.x);
            if (hi <= lo)
                continue;
            double l = a.y(lo) - b.y(lo), h = a.y(hi) - b.y(hi);
            if ((l < 0) != (h < 0))
                xs.push_back(std::lerp(lo, hi, l / (l - h)));
        }
    unique(xs);
    const auto cost = xs.size() * (total + panel.size());
    if (cost > work)
        return Error::limit;
    work -= cost;
    std::vector<Strip> strips;
    std::vector<std::vector<double>> cuts(xs.size());
    Lines active;
    for (std::size_t i = 1; i < xs.size(); ++i) {
        const double x0 = xs[i - 1], x1 = xs[i], mid = std::midpoint(x0, x1);
        auto lower = [&](Line a, Line b) { return a.y(mid) < b.y(mid); };
        auto spans = [&](Line a) { return a.a.x < mid && mid < a.b.x; };
        active.clear();
        for (auto edge : edges)
            if (spans(edge))
                active.push_back(edge);
        if (active.empty())
            continue;
        if (active.size() != 2)
            return Error::invalid_ring;
        const Line bottom = std::min(active[0], active[1], lower),
                   top = std::max(active[0], active[1], lower);
        active.clear();
        for (auto edge : room)
            if (spans(edge))
                active.push_back(edge);
        if (active.size() % 2)
            return Error::invalid_ring;
        std::sort(active.begin(), active.end(), lower);
        for (std::size_t j = 0; j < active.size(); j += 2) {
            const auto a = std::max(bottom, active[j], lower),
                       b = std::min(top, active[j + 1], lower);
            if (b.y(mid) - a.y(mid) <= eps)
                continue;
            auto side = [&](std::size_t k) {
                double l = a.y(xs[k]), h = b.y(xs[k]);
                if (h < l)
                    h = l;
                cuts[k].push_back(l);
                cuts[k].push_back(h);
                return Span{l, h};
            };
            strips.push_back({i - 1, side(i - 1), side(i)});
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
} catch (const std::bad_alloc&) {
    return Error::allocation;
}
} // namespace tectonkit::planar
