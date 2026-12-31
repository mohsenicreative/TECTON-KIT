// SPDX-FileCopyrightText: 2026 Mohammadreza Mohseni
// SPDX-License-Identifier: Apache-2.0
// TECTON KIT | Original author: Mohammadreza Mohseni
// https://github.com/mohsenicreative/TECTON-KIT

#include <algorithm>
#include <cmath>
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
void Inspection::analyze(const Floor& floor, std::size_t work) {
    const auto& mesh = floor.mesh;
    pairs = 0;
    incomplete = false;
    std::vector<Box> sweep;
    auto each = [&](const Probe& p, auto fn) {
        for (auto i = p.first; i < p.end; ++i)
            for (auto v : mesh.triangles[i])
                fn(mesh.vertices[v]);
    };
    for (std::size_t i = 0; i < probes.size(); ++i) {
        auto& p = probes[i];
        p.conflict = false;
        if (p.first >= p.end || p.end > mesh.triangles.size())
            continue;
        Box box{{1e30, 1e30, 1e30}, {-1e30, -1e30, -1e30}, i};
        auto& a = box.low;
        auto& b = box.high;
        each(p, [&](Point q) {
            a = {std::min(q.x, a.x), std::min(q.y, a.y), std::min(q.z, a.z)};
            b = {std::max(q.x, b.x), std::max(q.y, b.y), std::max(q.z, b.z)};
        });
        sweep.push_back(box);
    }
    std::stable_sort(sweep.begin(), sweep.end(),
                     [](auto& a, auto& b) { return a.low.x < b.low.x; });
    auto intersect = [&](const Probe& a, const Probe& b) {
        auto separates = [&](Point axis) {
            auto cost = 3 * (a.end - a.first + b.end - b.first);
            if (work < cost) {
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
            return std::min(x.second, y.second) - std::max(x.first, y.first) <= epsilon * len;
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
        for (auto j = i + 1; j < sweep.size() && sweep[j].low.x < a.high.x - epsilon; ++j) {
            if (!work) {
                incomplete = true;
                return;
            }
            --work;
            auto& b = sweep[j];
            if (a.low.y >= b.high.y - epsilon || a.high.y <= b.low.y + epsilon ||
                a.low.z >= b.high.z - epsilon || a.high.z <= b.low.z + epsilon)
                continue;
            auto& u = probes[a.index];
            auto& v = probes[b.index];
            if (intersect(u, v)) {
                u.conflict = v.conflict = true;
                ++pairs;
            }
            if (incomplete)
                return;
        }
    }
}
} // namespace tectonkit
