// SPDX-FileCopyrightText: 2026 Mohammadreza Mohseni
// SPDX-License-Identifier: Apache-2.0
// TECTON KIT | Original author: Mohammadreza Mohseni
// https://github.com/mohsenicreative/TECTON-KIT

#pragma once
#include <array>
#include <cstdint>
#include <vector>

namespace tectonkit {
struct Point {
    double x, y, z;
    bool operator==(const Point&) const = default;
};
using Triangle = std::array<std::uint32_t, 3>;

struct Mesh {
    std::vector<Point> vertices;
    std::vector<Triangle> triangles;
    bool operator==(const Mesh&) const = default;
};

// Structural check only. Does not certify manifoldness or self-intersection freedom.
[[nodiscard]] bool valid_triangles(const Mesh& mesh) noexcept;
} // namespace tectonkit
