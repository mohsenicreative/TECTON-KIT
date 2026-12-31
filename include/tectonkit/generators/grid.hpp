// SPDX-FileCopyrightText: 2026 Mohammadreza Mohseni
// SPDX-License-Identifier: Apache-2.0
// TECTON KIT | Original author: Mohammadreza Mohseni
// https://github.com/mohsenicreative/TECTON-KIT

#pragma once
#include <cstddef>
#include <tectonkit/core/mesh.hpp>
#include <variant>

namespace tectonkit {
struct GridV1 {
    std::uint32_t columns = 1, rows = 1;
    double width_mm = 600, depth_mm = 300, thickness_mm = 20, gap_mm = 3;
};

enum class GridError { invalid_input, index_limit, extent_limit, budget, allocation, invalid_mesh };
inline constexpr std::size_t panel_bytes = 8 * sizeof(Point) + 12 * sizeof(Triangle);

[[nodiscard]] std::variant<Mesh, GridError>
generate_grid(GridV1 grid, std::size_t payload_budget = 64 * 1024 * 1024);
} // namespace tectonkit
