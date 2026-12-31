// SPDX-FileCopyrightText: 2026 Mohammadreza Mohseni
// SPDX-License-Identifier: Apache-2.0
// TECTON KIT | Original author: Mohammadreza Mohseni
// https://github.com/mohsenicreative/TECTON-KIT

#include <cmath>
#include <tectonkit/core/mesh.hpp>

namespace tectonkit {
namespace {
bool finite_point(Point p) {
    return std::isfinite(p.x) && std::isfinite(p.y) && std::isfinite(p.z);
}
} // namespace

bool valid_triangles(const Mesh& mesh) noexcept {
    if (mesh.triangles.empty())
        return false;
    for (auto p : mesh.vertices) {
        if (!finite_point(p))
            return false;
    }
    for (auto [i, j, k] : mesh.triangles) {
        const auto n = mesh.vertices.size();
        if (i >= n || j >= n || k >= n)
            return false;
        const auto a = mesh.vertices[i], b = mesh.vertices[j], c = mesh.vertices[k];
        const Point u{b.x - a.x, b.y - a.y, b.z - a.z};
        const Point v{c.x - a.x, c.y - a.y, c.z - a.z};
        const Point normal{u.y * v.z - u.z * v.y, u.z * v.x - u.x * v.z, u.x * v.y - u.y * v.x};
        if (!finite_point(normal) || normal == Point{})
            return false;
    }
    return true;
}
} // namespace tectonkit
