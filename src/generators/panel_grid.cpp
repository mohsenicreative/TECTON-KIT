// SPDX-FileCopyrightText: 2026 Mohammadreza Mohseni
// SPDX-License-Identifier: Apache-2.0
// TECTON KIT | Original author: Mohammadreza Mohseni
// https://github.com/mohsenicreative/TECTON-KIT

#include <iterator>
#include <limits>
#include <new>
#include <tectonkit/generators/panel_grid.hpp>
#include <utility>

namespace tectonkit {
namespace {
constexpr Triangle faces[] = {{0, 2, 1}, {0, 3, 2}, {4, 5, 6}, {4, 6, 7}, {0, 1, 5}, {0, 5, 4},
                              {1, 2, 6}, {1, 6, 5}, {2, 3, 7}, {2, 7, 6}, {3, 0, 4}, {3, 4, 7}};
static_assert(std::size(faces) == 12);
constexpr double max_mm = 1e8;
bool dimension(double mm) { return mm >= 0.001 && mm <= max_mm; }
} // namespace

std::variant<Mesh, PanelGridError> generate_panel_grid(PanelGrid g, std::size_t payload_budget) {
    if (!g.columns || !g.rows || !dimension(g.width_mm) || !dimension(g.depth_mm) ||
        !dimension(g.thickness_mm) || !dimension(g.gap_mm)) {
        return PanelGridError::invalid_input;
    }
    const auto count = std::uint64_t{g.columns} * g.rows;
    if (count > (std::uint64_t{1} << 32) / 8)
        return PanelGridError::index_limit;
    const double dx = g.width_mm + g.gap_mm, dy = g.depth_mm + g.gap_mm;
    if ((g.columns - 1) * dx + g.width_mm > max_mm || (g.rows - 1) * dy + g.depth_mm > max_mm)
        return PanelGridError::extent_limit;
    Mesh mesh;
    if (count > payload_budget / panel_bytes || count > mesh.vertices.max_size() / 8 ||
        count > mesh.triangles.max_size() / 12)
        return PanelGridError::budget;
    try {
        mesh.vertices.reserve(static_cast<std::size_t>(count) * 8);
        mesh.triangles.reserve(static_cast<std::size_t>(count) * 12);
    } catch (const std::bad_alloc&) {
        return PanelGridError::allocation;
    }
    for (std::uint32_t row = 0; row < g.rows; ++row) {
        for (std::uint32_t col = 0; col < g.columns; ++col) {
            const double x = col * dx, y = row * dy, r = x + g.width_mm, t = y + g.depth_mm;
            const auto base = static_cast<std::uint32_t>(mesh.vertices.size());
            for (double z : {0.0, g.thickness_mm}) {
                mesh.vertices.insert(mesh.vertices.end(),
                                     {{x, y, z}, {r, y, z}, {r, t, z}, {x, t, z}});
            }
            for (auto [a, b, c] : faces)
                mesh.triangles.push_back({base + a, base + b, base + c});
        }
    }
    if (!valid_triangles(mesh))
        return PanelGridError::invalid_mesh;
    return std::variant<Mesh, PanelGridError>{std::move(mesh)};
}
} // namespace tectonkit
