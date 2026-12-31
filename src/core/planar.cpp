// SPDX-FileCopyrightText: 2026 Mohammadreza Mohseni
// SPDX-License-Identifier: Apache-2.0
// TECTON KIT | Original author: Mohammadreza Mohseni
// https://github.com/mohsenicreative/TECTON-KIT

#include <algorithm>
#include <cmath>
#include <new>
#include <tectonkit/core/planar.hpp>

namespace tectonkit::planar {
namespace {
struct Vertex {
    Tick x, y;
    bool operator==(const Vertex&) const = default;
};
using Loop = std::vector<Vertex>;
struct Edge {
    Vertex a, b;
};
bool overlap1d(Tick a, Tick b, Tick c, Tick d) {
    return std::max(std::min(a, b), std::min(c, d)) <= std::min(std::max(a, b), std::max(c, d));
}
Tick side(Vertex a, Vertex b, Vertex c) {
    return (b.x - a.x) * (c.y - a.y) - (b.y - a.y) * (c.x - a.x);
}
bool straddles(Edge e, Edge f) {
    const auto s = side(e.a, e.b, f.a), t = side(e.a, e.b, f.b);
    return !s || !t || (s < 0) != (t < 0);
}
bool touches(Edge e, Edge f) {
    if (!straddles(e, f) || !straddles(f, e))
        return false;
    return overlap1d(e.a.x, e.b.x, f.a.x, f.b.x) && overlap1d(e.a.y, e.b.y, f.a.y, f.b.y);
}
// Use integer orientation for the ray crossing test. Boundary points
// are never queried. Doubled coordinates preserve half-tick midpoints.
bool contains(const Loop& loop, Tick x2, Tick y2) {
    bool in = false;
    auto a = loop.back();
    for (auto b : loop) {
        if ((2 * a.y > y2) != (2 * b.y > y2) &&
            (((b.x - a.x) * (y2 - 2 * a.y) > (x2 - 2 * a.x) * (b.y - a.y)) == (b.y > a.y)))
            in = !in;
        a = b;
    }
    return in;
}
void sort_axis(std::vector<Tick>& axis) {
    std::sort(axis.begin(), axis.end());
    axis.erase(std::unique(axis.begin(), axis.end()), axis.end());
}
std::variant<std::vector<Loop>, Error> validate(const Boundary& boundary, bool rectangular) {
    if (boundary.empty())
        return Error::invalid_ring;
    std::vector<Loop> loops;
    std::vector<Edge> edges;

    for (const auto& input : boundary) {
        if (input.size() < (rectangular ? 4u : 3u))
            return Error::invalid_ring;
        if (input.size() > max_points - edges.size())
            return Error::limit;
        Loop loop;
        for (auto p : input) {
            if (!(std::abs(p.x) <= 100000 && std::abs(p.y) <= 100000))
                return Error::limit;
            loop.push_back({std::llround(p.x * ticks_per_mm), std::llround(p.y * ticks_per_mm)});
        }
        const auto start = edges.size();
        for (std::size_t i = 0; i < loop.size(); ++i) {
            const auto a = loop[i], b = loop[(i + 1) % loop.size()],
                       c = loop[(i + 2) % loop.size()];
            if (a == b)
                return Error::invalid_ring;
            if (rectangular && a.x != b.x && a.y != b.y)
                return Error::non_orthogonal;
            // Adjacent collinear segments may continue, never double back.
            if (side(a, b, c) == 0 && (b.x - a.x) * (c.x - b.x) + (b.y - a.y) * (c.y - b.y) < 0)
                return Error::intersection;
            for (std::size_t j = 0; j < edges.size(); ++j) {
                if (j >= start && (j + 1 == edges.size() || (j == start && i + 1 == loop.size())))
                    continue;
                if (touches(edges[j], {a, b}))
                    return Error::intersection;
            }

            edges.push_back({a, b});
        }
        loops.push_back(std::move(loop));
    }
    int roots = 0;
    for (const auto& loop : loops) {
        int depth = 0;
        for (const auto& other : loops) {
            if (&loop != &other && contains(other, 2 * loop.front().x, 2 * loop.front().y))
                ++depth;
        }
        if (depth > 1)
            return Error::containment;
        if (!depth)
            ++roots;
    }
    if (roots != 1)
        return Error::containment;
    return loops;
}
} // namespace
std::variant<Boundary, Error> normalize(const Boundary& boundary) try {
    auto checked = validate(boundary, false);
    if (auto* err = std::get_if<Error>(&checked))
        return *err;
    Boundary snapped;
    for (const auto& loop : std::get<std::vector<Loop>>(checked)) {
        auto& ring = snapped.emplace_back();
        for (auto p : loop)
            ring.push_back({double(p.x) / ticks_per_mm, double(p.y) / ticks_per_mm});
    }
    return snapped;
} catch (const std::bad_alloc&) {
    return Error::allocation;
}

std::variant<Region, Error> decompose(const Boundary& boundary) try {
    auto checked = validate(boundary, true);
    if (auto* err = std::get_if<Error>(&checked))
        return *err;
    const auto& loops = std::get<std::vector<Loop>>(checked);
    Region region;
    for (const auto& loop : loops)
        for (auto p : loop) {
            region.x.push_back(p.x);
            region.y.push_back(p.y);
        }
    sort_axis(region.x);
    sort_axis(region.y);
    for (std::size_t j = 1; j < region.y.size(); ++j) {
        for (std::size_t i = 1; i < region.x.size(); ++i) {
            bool in = false;
            for (const auto& loop : loops)
                in ^= contains(loop, region.x[i - 1] + region.x[i], region.y[j - 1] + region.y[j]);
            region.inside.push_back(in);
        }
    }
    return region;
} catch (const std::bad_alloc&) {
    return Error::allocation;
}

Range overlap(const std::vector<Tick>& axis, Tick low, Tick high) {
    if (axis.size() < 2 || low >= high || high <= axis.front() || low >= axis.back())
        return {};
    auto first = std::upper_bound(axis.begin(), axis.end(), std::max(low, axis.front())) - 1;
    auto end = std::lower_bound(first, axis.end(), std::min(high, axis.back()));
    return {static_cast<std::size_t>(first - axis.begin()),
            static_cast<std::size_t>(end - axis.begin())};
}
} // namespace tectonkit::planar
