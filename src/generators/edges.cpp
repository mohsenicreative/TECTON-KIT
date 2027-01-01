// SPDX-FileCopyrightText: 2026 Mohammadreza Mohseni
// SPDX-License-Identifier: Apache-2.0
// TECTON KIT | Original author: Mohammadreza Mohseni
// https://github.com/mohsenicreative/TECTON-KIT

#include <algorithm>
#include <cmath>
#include <map>
#include <numbers>
#include <tectonkit/generators/pattern.hpp>
namespace tectonkit {
bool EdgeSettings::valid() const noexcept {
    return profile >= EdgeProfile::off && profile <= EdgeProfile::round && width >= .01 &&
           width <= 10000 && depth >= .01 && depth <= 10000 && segments >= 2 && segments <= 16 &&
           angle >= 0 && angle <= 180 && bias >= 0 && bias <= 100;
}
namespace detail {
using planar::Cap;
using planar::Point2;
namespace {
Point sub(Point a, Point b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
Point cross(Point a, Point b) {
    return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x};
}
double dot(Point a, Point b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
Point mul(Point p, double t) { return {p.x * t, p.y * t, p.z * t}; }
Point add(Point a, Point b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
Point unit(Point p) {
    double l = std::sqrt(dot(p, p));
    return l > 1e-25 ? mul(p, 1 / l) : Point{};
}
double area(Point2 a, Point2 b, Point2 c) {
    return (b.x - a.x) * (c.y - a.y) - (b.y - a.y) * (c.x - a.x);
}
struct Corner {
    Point2 inward{};
    unsigned links = 0, base = 0;
};
} // namespace
EdgeResult rim(PatternGeometry& out, const Cap& cap, const std::vector<bool>& keep, double height,
               const EdgeSettings& s, std::size_t& budget) {
    double lo = 0, hi = height;
    if (!cap.heights.empty()) {
        lo = cap.heights.front()[0];
        hi = cap.heights.front()[1];
        for (auto pair : cap.heights)
            if (std::abs(pair[0] - lo) > 1e-7 || std::abs(pair[1] - hi) > 1e-7)
                return EdgeResult::hard;
    }
    if (hi - lo < .005)
        return EdgeResult::hard;
    const int steps = s.profile == EdgeProfile::round ? s.segments : 1;
    const int bands = steps * (s.bottom ? 2 : 1);
    const auto& points = cap.vertices;
    std::vector<Corner> corners(points.size());
    std::size_t edges = 0, faces = 0;
    for (std::size_t i = 0; i < cap.triangles.size(); ++i) {
        if (!keep[cap.component[i]])
            continue;
        faces += 2;
        auto tri = cap.triangles[i];
        for (int j = 0; j < 3; ++j)
            if (cap.perimeter[i] & (1 << j)) {
                auto a = tri[j], b = tri[(j + 1) % 3];
                double dx = points[b].x - points[a].x, dy = points[b].y - points[a].y;
                double len = std::hypot(dx, dy);
                if (len < 1e-7)
                    return EdgeResult::hard;
                for (auto v : {a, b}) {
                    corners[v].inward.x -= dy / len;
                    corners[v].inward.y += dx / len;
                    ++corners[v].links;
                }
                ++edges;
            }
    }
    if (!edges)
        return EdgeResult::hard;
    for (auto& c : corners)
        if (c.links) {
            auto& n = c.inward;
            double den = (n.x * n.x + n.y * n.y) / 2;
            if (c.links != 2 || den < 1e-6)
                return EdgeResult::hard;
            n.x /= den;
            n.y /= den;
        }
    // Preserve the slope if thickness or a short edge limits the requested profile.
    double depth = s.profile == EdgeProfile::bevel ? s.depth : s.width;
    double factor = std::min(1., (hi - lo) * (s.bottom ? .49 : .98) / depth);
    auto inset = [&](unsigned v, double amount) {
        auto p = points[v], n = corners[v].inward;
        return Point2{p.x + n.x * amount, p.y + n.y * amount};
    };
    // Signed area varies quadratically. Check the entire sweep, including the minimum.
    auto safe = [&](double w) {
        for (std::size_t i = 0; i < cap.triangles.size(); ++i) {
            if (!keep[cap.component[i]])
                continue;
            auto [a, b, c] = cap.triangles[i];
            auto at = [&](double t) {
                return area(inset(a, w * t), inset(b, w * t), inset(c, w * t));
            };
            double x = at(0), y = at(.5), z = at(1), qa = 2 * (x + z - 2 * y), qb = z - x - qa;
            double minimum = std::min(x, z);
            if (qa > 0 && qb < 0 && -qb < 2 * qa)
                minimum = std::min(minimum, at(-qb / (2 * qa)));
            if (!(minimum > std::max(1e-12, x * 1e-4)))
                return false;
        }
        return true;
    };
    int retries = 0;
    while (!safe(s.width * factor)) {
        if (++retries > 12)
            return EdgeResult::hard;
        factor *= .5;
    }
    double width = s.width * factor;
    depth *= factor;
    if (std::min(width, depth) < .001)
        return EdgeResult::hard;
    if (factor < 1)
        ++out.reduced_edges;
    faces += edges * 2 * (bands + 1);
    auto cost =
        (2 * points.size() + edges * bands) * sizeof(Point) + faces * (sizeof(Triangle) + 2);
    auto& mesh = out.mesh;
    if (cost > budget || mesh.vertices.size() + points.size() * 2 + edges * bands > UINT32_MAX)
        return EdgeResult::budget;
    budget -= cost;
    const auto first = mesh.triangles.size();
    out.rim_chart.resize(first + faces);
    auto face = [&](unsigned a, unsigned b, unsigned c, unsigned mask, int chart) {
        out.rim_chart[mesh.triangles.size()] = static_cast<std::int8_t>(chart);
        mesh.triangles.push_back({a, b, c});
        out.visible.push_back(static_cast<std::uint8_t>(mask));
    };
    // Store rings bottom-to-top. Only boundary vertices have intermediate samples.
    auto vertex = [&](unsigned v, int row) {
        auto& corner = corners[v];
        if (!corner.base) {
            corner.base = unsigned(mesh.vertices.size() + 1);
            auto ring = [&](double w, double z) {
                auto p = inset(v, w);
                mesh.vertices.push_back({p.x, p.y, z});
            };
            auto sample = [&](int k, bool top) {
                auto theta = std::numbers::pi * .5 * double(k) / steps;
                double w = k == 0 ? width : k == steps ? 0 : width * (1 - std::sin(theta));
                double dz = k == 0 ? 0 : k == steps ? depth : depth * (1 - std::cos(theta));
                ring(w, top ? hi - dz : lo + dz);
            };
            if (!corner.links) {
                ring(0, lo);
                ring(0, hi);
            } else {
                if (s.bottom)
                    for (int k = 0; k <= steps; ++k)
                        sample(k, false);
                else
                    ring(0, lo);
                for (int k = steps; k >= 0; --k)
                    sample(k, true);
            }
        }
        return corner.base - 1 + unsigned(corner.links ? row : row != 0);
    };
    for (std::size_t i = 0; i < cap.triangles.size(); ++i) {
        if (!keep[cap.component[i]])
            continue;
        auto tri = cap.triangles[i];
        unsigned mask = cap.perimeter[i];
        auto a = tri[0], b = tri[1], c = tri[2];
        // Allocate in a defined order across compilers before indexing the bands.
        for (auto v : tri)
            vertex(v, 0);
        face(vertex(a, 0), vertex(c, 0), vertex(b, 0), ((mask & 1) << 2) | (mask & 2) | (mask >> 2),
             -1);
        face(vertex(a, bands + 1), vertex(b, bands + 1), vertex(c, bands + 1), mask, 1);
        for (int j = 0; j < 3; ++j)
            if (mask & (1 << j)) {
                auto u = tri[j], v = tri[(j + 1) % 3];
                for (int k = 0; k <= bands; ++k) {
                    int chart = k - (s.bottom ? steps : 0);
                    chart = (chart > 0) - (chart < 0);
                    face(vertex(u, k), vertex(v, k), vertex(v, k + 1), 3, chart);
                    face(vertex(u, k), vertex(v, k + 1), vertex(u, k + 1), 6, chart);
                }
            }
    }
    ++out.occupied_tiles;
    return EdgeResult::built;
}

bool shade(PatternGeometry& out, std::size_t first, std::size_t start, const EdgeSettings& s,
           std::size_t& budget, std::size_t& work, PatternError& failure,
           const std::function<bool()>& stop) {
    if (!s.smooth && !s.explicit_normals)
        return true;
    auto cancelledAt = [&](size_t i) {
        if (!i || i % 256 || !stop || !stop())
            return false;
        failure = PatternError::cancelled;
        return true;
    };
    const auto& mesh = out.mesh;
    const auto count = mesh.triangles.size() - first;
    if (!count)
        return true;
    auto bytes = sizeof(std::uint32_t) + (s.explicit_normals ? sizeof(std::array<Point, 3>) : 0);
    if (count > budget / bytes) {
        failure = PatternError::budget;
        return false;
    }
    budget -= count * bytes;
    std::vector<std::vector<unsigned>> adjacent(mesh.vertices.size() - start);
    std::vector<Point> normals(count);
    out.smoothing.resize(mesh.triangles.size());
    if (s.explicit_normals)
        out.normals.resize(mesh.triangles.size());
    for (unsigned i = 0; i < count; ++i) {
        if (cancelledAt(i))
            return false;
        auto tri = mesh.triangles[first + i];
        for (auto v : tri)
            adjacent[v - start].push_back(i);
        auto p = mesh.vertices[tri[0]];
        auto n = unit(cross(sub(mesh.vertices[tri[1]], p), sub(mesh.vertices[tri[2]], p)));
        if (dot(n, n) < .9) {
            failure = PatternError::invalid_mesh;
            return false;
        }
        normals[i] = n;
    }
    const double limit = std::cos(s.angle * std::numbers::pi / 180) - 1e-10;
    auto group = [&](unsigned i) -> std::uint32_t& { return out.smoothing[first + i]; };
    auto neighbors = [&](unsigned i, auto visit) {
        for (auto v : mesh.triangles[first + i])
            for (auto j : adjacent[v - start])
                visit(j);
    };
    // Share a bit only if all faces using it at a common vertex satisfy the crease angle.
    // Allocate additional bits at junctions. Exhaustion leaves a hard seam.
    std::vector<std::uint32_t> banned(count);
    for (auto& list : adjacent) {
        if (list.size() > 128 || list.size() * list.size() > work) {
            failure = PatternError::work_limit;
            return false;
        }
        work -= list.size() * list.size();
    }
    auto assign = [&](unsigned i, std::uint32_t bit) {
        if (group(i) & bit)
            return;
        group(i) |= bit;
        neighbors(i, [&](unsigned j) {
            if (dot(normals[i], normals[j]) < limit)
                banned[j] |= bit;
        });
    };
    if (s.smooth) {
        for (unsigned i = 0; i < count; ++i) {
            if (cancelledAt(i))
                return false;
            neighbors(i, [&](unsigned j) {
                if (j <= i || (group(i) & group(j)) || dot(normals[i], normals[j]) < limit)
                    return;
                auto available = ~(banned[i] | banned[j]);
                if (!available)
                    return;
                auto bit = available & (~available + 1u);
                assign(i, bit);
                assign(j, bit);
            });
        }
    }
    if (!s.explicit_normals)
        return true;
    // Each incident face contributes the same weighted normal to every compatible
    // neighbor. Preserve face order and bound scratch by the valence check above.
    std::array<Point, 128> weighted;
    for (size_t slot = 0; slot < adjacent.size(); ++slot) {
        if (cancelledAt(slot))
            return false;
        auto v = start + slot;
        auto& list = adjacent[slot];
        auto corner = [&](unsigned index) {
            auto tri = mesh.triangles[first + index];
            return tri[0] == v ? 0 : tri[1] == v ? 1 : 2;
        };
        for (size_t k = 0; k < list.size(); ++k) {
            auto j = list[k];
            auto tri = mesh.triangles[first + j];
            auto c = corner(j);
            auto dir = [&](int side) {
                return unit(sub(mesh.vertices[tri[(c + side) % 3]], mesh.vertices[v]));
            };
            weighted[k] = mul(normals[j], std::acos(std::clamp(dot(dir(1), dir(2)), -1., 1.)));
        }
        for (auto i : list) {
            Point sum{};
            for (size_t k = 0; k < list.size(); ++k)
                if (dot(normals[i], normals[list[k]]) >= limit)
                    sum = add(sum, weighted[k]);
            auto n = unit(add(mul(unit(sum), 1 - s.bias * .01), mul(normals[i], s.bias * .01)));
            out.normals[first + i][corner(i)] = dot(n, normals[i]) > 1e-6 ? n : normals[i];
        }
    }
    return true;
}
} // namespace detail
} // namespace tectonkit
