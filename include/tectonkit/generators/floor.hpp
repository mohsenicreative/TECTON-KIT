// SPDX-FileCopyrightText: 2026 Mohammadreza Mohseni
// SPDX-License-Identifier: Apache-2.0
// TECTON KIT | Original author: Mohammadreza Mohseni
// https://github.com/mohsenicreative/TECTON-KIT

#pragma once
#include <tectonkit/core/mesh.hpp>
#include <tectonkit/core/planar.hpp>

#include <tectonkit/generators/distribution.hpp>
#include <tectonkit/generators/influence.hpp>
#include <tectonkit/generators/layers.hpp>
namespace tectonkit {
struct PanelPattern {
    double width_mm = 600, depth_mm = 300, thickness_mm = 20, gap_mm = 3;
    bool stagger = false;
    double origin_u_mm = 0, origin_v_mm = 0, minimum_cut_mm = 0;
    Distribution distribution{};
    Influences fields{};
    double angle_degrees = 0;
    LayerStack stack{};
};
using FloorV1 = PanelPattern;
enum class FloorError { invalid_dimensions, work_limit, budget, allocation, empty, invalid_mesh };
struct Floor {
    Mesh mesh;
    // Edge bits AB, BC, CA. Internal tessellation is hidden.
    std::vector<std::uint8_t> visible;
    std::size_t occupied_tiles = 0, discarded_pieces = 0;
};
using FloorResult = std::variant<Floor, planar::Error, FloorError>;
[[nodiscard]] FloorResult generate_floor(const planar::Boundary& boundary,
                                         const PanelPattern& options = {},
                                         std::size_t payload_budget = 64 * 1024 * 1024);
} // namespace tectonkit
