// SPDX-FileCopyrightText: 2026 Mohammadreza Mohseni
// SPDX-License-Identifier: Apache-2.0
// TECTON KIT | Original author: Mohammadreza Mohseni
// https://github.com/mohsenicreative/TECTON-KIT

#pragma once
#include <tectonkit/core/mesh.hpp>
#include <tectonkit/core/planar.hpp>

#include <tectonkit/generators/distribution.hpp>
#include <tectonkit/generators/edges.hpp>
#include <tectonkit/generators/layers.hpp>
#include <tectonkit/generators/motif.hpp>
#include <tectonkit/generators/openings.hpp>
#include <tectonkit/generators/path.hpp>
namespace tectonkit {
inline constexpr unsigned panel_candidate_limit = 131072;
enum class RepeatBy : int { rows, columns, diagonal, anti_diagonal };
struct Repeat {
    bool operator==(const Repeat&) const = default;
    static constexpr int capacity = 16;
    int count = 0, phase = 0;
    RepeatBy by{};
    Point step{};
    std::array<Point, capacity> extra{};
    std::array<bool, capacity> omit{};
    // Zero links the V joint to U. Rectangular rows only.
    double gap_v_mm = 0, row_percent = 0;
    bool fit = false;
    bool spaced() const noexcept { return gap_v_mm != 0 || row_percent != 0 || fit; }
    bool valid() const noexcept;
    int index(PanelKey) const noexcept;
    Point offset(int i) const noexcept;
};
struct PanelPattern {
    double width_mm = 600, depth_mm = 300, thickness_mm = 20, gap_mm = 3;
    bool stagger = false;
    double origin_u_mm = 0, origin_v_mm = 0, minimum_cut_mm = 0;
    Distribution distribution{};
    double angle_degrees = 0;
    LayerStack stack{};
    Repeat repeat{};
    bool clip_after = false;
    Motif motif{};
    SurfaceSettings surface{};
    EdgeSettings edges{};
    PathSettings path{};
    Openings openings{};
    planar::Boundary projection_mask{}; // Validated projected target perimeter, including holes.
};
enum class PatternError {
    invalid_dimensions,
    work_limit,
    budget,
    allocation,
    empty,
    invalid_mesh,
    invalid_path,
    invalid_openings,
    invalid_target,
    no_projection,
    cancelled
};
struct SurfaceRange : SurfaceData {
    std::size_t first_face = 0;
};
struct PatternGeometry {
    std::vector<SurfaceRange> surfaces;
    double path_length = 0;
    std::size_t joint_bands = 0;
    Mesh mesh;
    std::vector<std::uint32_t> smoothing;
    std::vector<std::array<Point, 3>> normals;
    std::vector<std::int8_t> rim_chart;
    std::size_t reduced_edges = 0, hard_edges = 0;
    // Edge bits AB, BC, CA. Internal tessellation is hidden.
    std::vector<std::uint8_t> visible;
    std::size_t occupied_tiles = 0, discarded_pieces = 0;
};
// Finalize only the most recently emitted panel. Source attributes are optional.
bool finish_surface(PatternGeometry&, const SurfaceSettings&, PanelKey, std::size_t first_face,
                    std::size_t first_vertex, Point center, Point edge, Point tangent,
                    const SurfaceData* source, std::size_t& budget, PatternError& failure);
using PatternResult = std::variant<PatternGeometry, planar::Error, PatternError>;
struct Inspection;
PatternResult generate_path(const planar::Boundary&, const PanelPattern&, std::size_t budget,
                            Inspection*);
[[nodiscard]] PatternResult generate_pattern(const planar::Boundary& boundary,
                                             const PanelPattern& options = {},
                                             std::size_t payload_budget = 64 * 1024 * 1024,
                                             Inspection* inspection = nullptr);
} // namespace tectonkit
