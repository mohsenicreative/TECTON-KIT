// SPDX-FileCopyrightText: 2026 Mohammadreza Mohseni
// SPDX-License-Identifier: Apache-2.0
// TECTON KIT | Original author: Mohammadreza Mohseni
// https://github.com/mohsenicreative/TECTON-KIT

#include <algorithm>
#include <cmath>
#include <tectonkit/generators/execution.hpp>
#include <tectonkit/generators/inspection.hpp>

namespace tectonkit {
void Inspection::reset() {
    probes.clear();
    guides.clear();
    pairs = self_intersections = 0;
    incomplete = false;
    cache.hits = cache.misses = 0;
}
namespace {
struct Box {
    Point low, high;
    std::size_t index;
};
Point diff(Point a, Point b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
Point cross(Point a, Point b) {
    return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x};
}
double dot(Point a, Point b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
constexpr double epsilon = 1e-7;
Point scaled(Point a, double s) { return {a.x * s, a.y * s, a.z * s}; }
double squared(Point a) { return dot(a, a); }
using Facet = std::array<Point, 3>;
Facet facet(const Mesh& m, size_t i) {
    auto t = m.triangles[i];
    return {m.vertices[t[0]], m.vertices[t[1]], m.vertices[t[2]]};
}
Point normal(const Facet& t) { return cross(diff(t[1], t[0]), diff(t[2], t[0])); }
bool interior(Point p, const Facet& t, Point n, double tolerance) {
    for (int k = 0; k < 3; ++k) {
        auto edge = diff(t[(k + 1) % 3], t[k]);
        if (dot(cross(edge, diff(p, t[k])), n) <= tolerance * std::sqrt(squared(edge)))
            return false;
    }
    return true;
}
// Strict edge piercing excludes boundary contact. For positive clearance
// enumerate vertex/face and edge/edge closest features as well.
bool near_faces(const Facet& a, const Facet& b, double gap) {
    double limit = gap * gap;
    for (int side = 0; side < 2; ++side) {
        const auto& x = side ? a : b;
        const auto& y = side ? b : a;
        auto n = normal(y);
        double length = std::sqrt(squared(n));
        if (length == 0)
            continue;
        n = scaled(n, 1 / length);
        for (int i = 0; i < 3; ++i) {
            Point p = x[i], q = x[(i + 1) % 3], u = diff(q, p);
            double h = dot(diff(p, y[0]), n), k = dot(diff(q, y[0]), n);
            if (std::min(h, k) < -epsilon && std::max(h, k) > epsilon &&
                interior(diff(p, scaled(u, h / (h - k))), y, n, gap > 0 ? -epsilon : epsilon))
                return true;
            if (gap <= 0)
                continue;
            if (std::abs(h) < gap && interior(p, y, n, -epsilon))
                return true;
            for (int j = 0; j < 3; ++j) {
                auto v = diff(y[(j + 1) % 3], y[j]), w = diff(p, y[j]);
                auto vv = squared(v);
                if (vv == 0)
                    continue;
                if (squared(diff(w, scaled(v, std::clamp(dot(w, v) / vv, 0., 1.)))) < limit)
                    return true;
                if (side)
                    continue;
                auto axis = cross(u, v);
                auto det = squared(axis);
                if (det == 0)
                    continue;
                auto s = -dot(cross(w, v), axis) / det, t = -dot(cross(w, u), axis) / det;
                if (s > 0 && s < 1 && t > 0 && t < 1 &&
                    squared(diff(diff(w, scaled(v, t)), scaled(u, -s))) < limit)
                    return true;
            }
        }
    }
    return false;
}
struct Exhausted {};
struct SolidCheck {
    const Mesh& mesh;
    size_t& work;
    Inspection* inspect;
    void step() {
        if (!work || ((work & 1023) == 0 && cancelled(inspect)))
            throw Exhausted{};
        --work;
    }
    bool inside(Point p, const Probe& shell) {
        double omega = 0;
        for (size_t i = shell.first; i < shell.end; ++i) {
            step();
            auto t = facet(mesh, i);
            auto n = normal(t);
            auto len = std::sqrt(squared(n));
            if (len == 0)
                continue;
            if (std::abs(dot(diff(p, t[0]), n)) <= epsilon * len &&
                interior(p, t, scaled(n, 1 / len), -epsilon))
                return false;
            auto a = diff(t[0], p), b = diff(t[1], p), c = diff(t[2], p);
            auto x = std::sqrt(squared(a)), y = std::sqrt(squared(b)), z = std::sqrt(squared(c));
            omega += 2 * std::atan2(dot(a, cross(b, c)),
                                    x * y * z + x * dot(b, c) + y * dot(c, a) + z * dot(a, b));
        }
        return std::abs(omega) > 6.283185307179586;
    }
    bool check(const Probe& a, const Probe& b, double gap) {
        bool self = &a == &b;
        for (auto i = a.first; i < a.end; ++i) {
            auto x = facet(mesh, i);
            for (auto j = self ? i + 1 : b.first; j < b.end; ++j) {
                step();
                if (self) {
                    auto t = mesh.triangles[j];
                    int shared = 0;
                    for (auto v : mesh.triangles[i])
                        shared += std::find(t.begin(), t.end(), v) != t.end();
                    if (shared >= 2)
                        continue;
                }
                if (near_faces(x, facet(mesh, j), gap))
                    return true;
            }
        }
        if (self)
            return false;
        // Solid-angle containment also catches nested components and coincident skins.
        // Probe both sides of each centroid to tolerate reversed winding.
        for (auto source : {&a, &b}) {
            auto& target = source == &a ? b : a;
            for (auto i = source->first; i < source->end; ++i) {
                auto t = facet(mesh, i);
                Point center{(t[0].x + t[1].x + t[2].x) / 3, (t[0].y + t[1].y + t[2].y) / 3,
                             (t[0].z + t[1].z + t[2].z) / 3};
                if (inside(t[0], target) || inside(center, target))
                    return true;
                auto n = normal(t);
                double len = std::sqrt(squared(n));
                if (!len)
                    continue;
                for (auto sign : {-1., 1.}) {
                    auto p = diff(center, scaled(n, sign * 4 * epsilon / len));
                    if (inside(p, target) && inside(p, *source))
                        return true;
                }
            }
        }
        return false;
    }
};
} // namespace
// Sweep in X, reject by Y/Z, then test face normals and edge cross products.
// Each candidate is a single convex envelope. Concavities may produce warnings.
void Inspection::analyze(const Floor& floor, std::size_t work, double clearance, double minimum_mm3,
                         bool resolve, bool precise) try {
    const auto& mesh = floor.mesh;
    pairs = self_intersections = 0;
    incomplete = false;
    if (!(clearance >= 0 && clearance <= 1e7 && minimum_mm3 >= 0 && minimum_mm3 <= 1e21)) {
        incomplete = true;
        return;
    }
    SolidCheck solids{mesh, work, this};
    std::vector<Box> sweep;
    auto each = [&](const Probe& p, auto fn) {
        for (auto i = p.first; i < p.end; ++i)
            for (auto v : mesh.triangles[i])
                fn(mesh.vertices[v]);
    };
    for (std::size_t i = 0; i < probes.size(); ++i) {
        auto& p = probes[i];
        p.conflict = p.excluded = false;
        if ((i % 256 == 0 && cancelled(this)) || p.end > mesh.triangles.size() || p.first > p.end) {
            incomplete = true;
            return;
        }
        if (p.first >= p.end || p.end > mesh.triangles.size())
            continue;
        Box box{{1e30, 1e30, 1e30}, {-1e30, -1e30, -1e30}, i};
        auto& a = box.low;
        auto& b = box.high;
        each(p, [&](Point q) {
            a = {std::min(q.x, a.x), std::min(q.y, a.y), std::min(q.z, a.z)};
            b = {std::max(q.x, b.x), std::max(q.y, b.y), std::max(q.z, b.z)};
        });
        if (precise && solids.check(p, p, 0)) {
            p.conflict = true;
            ++self_intersections;
        }
        if (minimum_mm3 > 0) {
            double volume = 0;
            for (auto j = p.first; j < p.end; ++j) {
                auto t = mesh.triangles[j];
                volume += dot(diff(mesh.vertices[t[0]], a),
                              cross(diff(mesh.vertices[t[1]], a), diff(mesh.vertices[t[2]], a)));
            }
            if (std::abs(volume) < 6 * minimum_mm3) {
                p.conflict = true;
                if (resolve) {
                    p.excluded = true;
                    continue;
                }
            }
        }
        sweep.push_back(box);
    }
    std::stable_sort(sweep.begin(), sweep.end(),
                     [](auto& a, auto& b) { return a.low.x < b.low.x; });
    auto intersect = [&](const Probe& a, const Probe& b) {
        auto separates = [&](Point axis) {
            auto cost = 3 * (a.end - a.first + b.end - b.first);
            if (work < cost || cancelled(this)) {
                incomplete = true;
                return true;
            }
            work -= cost;
            auto len = std::sqrt(dot(axis, axis));
            if (len < 1e-12)
                return false;
            auto span = [&](const Probe& p) {
                double lo = 1e100, hi = -lo;
                each(p, [&](Point q) {
                    double v = dot(q, axis);
                    lo = std::min(lo, v);
                    hi = std::max(hi, v);
                });
                return std::pair{lo, hi};
            };
            auto x = span(a), y = span(b);
            return std::min(x.second, y.second) - std::max(x.first, y.first) <=
                   (epsilon - clearance) * len;
        };
        auto edge = [&](std::size_t i, int k) {
            auto t = mesh.triangles[i];
            return diff(mesh.vertices[t[(k + 1) % 3]], mesh.vertices[t[k]]);
        };
        std::vector<Point> dirs[2];
        int side = 0;
        for (auto* p : {&a, &b}) {
            auto& unique = dirs[side++];
            for (auto i = p->first; i < p->end; ++i) {
                if (separates(cross(edge(i, 0), edge(i, 1))))
                    return false;
                for (int k = 0; k < 3; ++k) {
                    auto d = edge(i, k);
                    auto length = std::sqrt(dot(d, d));
                    if (length < epsilon)
                        continue;
                    d = {d.x / length, d.y / length, d.z / length};
                    if (std::none_of(unique.begin(), unique.end(),
                                     [&](Point v) { return std::abs(dot(v, d)) > 1 - 1e-12; }))
                        unique.push_back(d);
                }
            }
        }
        for (auto u : dirs[0])
            for (auto v : dirs[1])
                if (separates(cross(u, v)))
                    return false;
        return true;
    };
    for (std::size_t i = 0; i < sweep.size(); ++i) {
        auto& a = sweep[i];
        if (probes[a.index].excluded)
            continue;
        for (auto j = i + 1; j < sweep.size() && sweep[j].low.x < a.high.x + clearance - epsilon;
             ++j) {
            if (!work) {
                incomplete = true;
                return;
            }
            --work;
            auto& b = sweep[j];
            if (probes[b.index].excluded || a.low.y >= b.high.y + clearance - epsilon ||
                a.high.y + clearance <= b.low.y + epsilon ||
                a.low.z >= b.high.z + clearance - epsilon ||
                a.high.z + clearance <= b.low.z + epsilon)
                continue;
            auto& u = probes[a.index];
            auto& v = probes[b.index];
            if (precise ? solids.check(u, v, std::max(0., clearance - epsilon)) : intersect(u, v)) {
                u.conflict = v.conflict = true;
                ++pairs;
                if (resolve)
                    v.excluded = true;
            }
            if (incomplete)
                return;
        }
    }
} catch (Exhausted&) {
    incomplete = true;
}
bool Inspection::compact(Floor& f) {
    if (incomplete || cancelled(this))
        return false;
    auto& m = f.mesh;
    size_t cursor = 0, range = 0;
    for (auto& p : probes) {
        if (p.first == p.end)
            continue;
        if (p.first != cursor || p.end <= p.first || p.end > m.triangles.size())
            return false;
        if (range < f.surfaces.size() && f.surfaces[range].first_face == cursor)
            ++range;
        cursor = p.end;
    }
    if (cursor != m.triangles.size() || range != f.surfaces.size() || f.visible.size() != cursor ||
        (!f.normals.empty() && f.normals.size() != cursor) ||
        (!f.smoothing.empty() && f.smoothing.size() != cursor))
        return false;
    // Mark vertices before moving anything. Preserve vertex order and shared indices.
    std::vector<unsigned> ids(m.vertices.size(), UINT32_MAX);
    for (auto& p : probes)
        if (!p.excluded)
            for (auto j = p.first; j < p.end; ++j)
                for (auto v : m.triangles[j]) {
                    if (v >= ids.size())
                        return false;
                    ids[v] = 0;
                }
    unsigned vertices = 0;
    for (size_t j = 0; j < ids.size(); ++j)
        if (ids[j] == 0) {
            ids[j] = vertices;
            m.vertices[vertices++] = m.vertices[j];
        }
    m.vertices.resize(vertices);
    range = cursor = 0;
    size_t kept = 0;
    for (auto& p : probes) {
        auto start = p.first, end = p.end;
        p.first = p.end = cursor;
        if (start == end)
            continue;
        if (range < f.surfaces.size() && f.surfaces[range].first_face == start) {
            if (!p.excluded) {
                if (kept != range)
                    f.surfaces[kept] = std::move(f.surfaces[range]);
                f.surfaces[kept++].first_face = cursor;
            }
            ++range;
        }
        if (p.excluded) {
            ++f.discarded_pieces;
            if (f.occupied_tiles)
                --f.occupied_tiles;
            continue;
        }
        for (size_t j = start; j < end; ++j) {
            auto t = m.triangles[j];
            for (auto& v : t)
                v = ids[v];
            m.triangles[cursor] = t;
            f.visible[cursor] = f.visible[j];
            if (!f.normals.empty())
                f.normals[cursor] = f.normals[j];
            if (!f.smoothing.empty())
                f.smoothing[cursor] = f.smoothing[j];
            if (cursor < f.rim_chart.size())
                f.rim_chart[cursor] = j < f.rim_chart.size() ? f.rim_chart[j] : 0;
            ++cursor;
        }
        p.end = cursor;
    }
    f.surfaces.resize(kept);
    m.triangles.resize(cursor);
    f.visible.resize(cursor);
    if (!f.normals.empty())
        f.normals.resize(cursor);
    if (!f.smoothing.empty())
        f.smoothing.resize(cursor);
    f.rim_chart.resize(std::min(cursor, f.rim_chart.size()));
    return true;
}
} // namespace tectonkit
