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
    pairs = 0;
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
} // namespace
// Sweep in X, reject by Y/Z, then test face normals and edge cross products.
// Each candidate is a single convex envelope. Concavities may produce warnings.
void Inspection::analyze(const Floor& floor, std::size_t work, double clearance, double minimum_mm3,
                         bool resolve) {
    const auto& mesh = floor.mesh;
    pairs = 0;
    incomplete = false;
    if (!(clearance >= 0 && clearance <= 1e7 && minimum_mm3 >= 0 && minimum_mm3 <= 1e21)) {
        incomplete = true;
        return;
    }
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
            if (intersect(u, v)) {
                u.conflict = v.conflict = true;
                ++pairs;
                if (resolve)
                    v.excluded = true;
            }
            if (incomplete)
                return;
        }
    }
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
