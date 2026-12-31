// SPDX-FileCopyrightText: 2026 Mohammadreza Mohseni
// SPDX-License-Identifier: Apache-2.0
// TECTON KIT | Original author: Mohammadreza Mohseni
// https://github.com/mohsenicreative/TECTON-KIT

#pragma once
#include <tectonkit/core/mesh.hpp>
#include <tectonkit/generators/surface.hpp>

namespace tectonkit {
struct SurfaceData {
    bool operator==(const SurfaceData&) const = default;
    std::vector<std::uint16_t> materials;
    Mesh uv; // Channel 1. Degenerate texture triangles are legal.
    std::array<Mesh, SurfaceSettings::channels - 1> extra{};
    Mesh& map(int i) noexcept { return i ? extra[i - 1] : uv; }
    const Mesh& map(int i) const noexcept { return i ? extra[i - 1] : uv; }
    bool mapped() const noexcept {
        for (int i = 0; i < SurfaceSettings::channels; ++i)
            if (!map(i).vertices.empty())
                return true;
        return false;
    }
};
struct MeshChoice : SurfaceData {
    bool operator==(const MeshChoice&) const = default;
    Mesh mesh{};
    std::vector<std::uint8_t> visible{};
    int weight = 100;
};
struct Element : MeshChoice {
    bool operator==(const Element&) const = default;
    static constexpr int max_choices = 8;
    int id = 0;
    bool enabled = true;
    Point center{300, 150, 0}; // XY center in the cell and base elevation in mm
    Point size{596, 296, 20};
    Point variation{}; // maximum percent reduction by axis
    double angle = 0;
    std::vector<MeshChoice> alternatives;
    const MeshChoice& choose(PanelKey key, int seed) const noexcept;
    Point dimensions(PanelKey key, int seed) const noexcept;
};
struct Motif {
    bool operator==(const Motif&) const = default;
    static constexpr int capacity = 32;
    static constexpr std::size_t max_vertices = 8192, max_faces = 16384;
    double width = 600, depth = 300;
    std::vector<Element> elements{};
    bool valid() const noexcept;
};
// Convert object-space geometry to a size-independent snapshot. Flat XY meshes are supported.
bool normalize_element(Mesh& mesh) noexcept;
} // namespace tectonkit
