// SPDX-FileCopyrightText: 2026 Mohammadreza Mohseni
// SPDX-License-Identifier: Apache-2.0
// TECTON KIT | Original author: Mohammadreza Mohseni
// https://github.com/mohsenicreative/TECTON-KIT

#pragma once
#include <functional>
#include <string>
#include <tectonkit/generators/conform.hpp>
#include <tectonkit/generators/layers.hpp>
#include <tectonkit/generators/pattern.hpp>
#include <tectonkit/generators/surface.hpp>
namespace tectonkit::editor {
bool edit_surface(SurfaceSettings&);
struct Row : LayerSettings {
    bool operator==(const Row&) const = default;
    int slot = 0;
    unsigned handle = 0;
    std::wstring file;
    bool solo = false;
};
struct Node {
    unsigned handle;
    std::wstring name;
};
using Pick = std::function<void(SourceKind, std::function<void(Node)>)>;
struct CutDraft {
    Openings settings;
    std::vector<Node> nodes;
};
bool edit_cuts(CutDraft&, const struct Scene&);
struct Handle {
    Point center{};
    double radius = 1, angle = 0;
    bool influence = false;
};
struct HandleTool {
    virtual ~HandleTool() = default;
    virtual void sync(const Handle&) = 0;
};
struct HeatStroke {
    Point a, b, rgb;
};
struct Scene {
    std::function<void(const std::vector<HeatStroke>&)> heatmap;
    std::function<std::shared_ptr<HandleTool>(std::function<void(Handle)>)> arm;
    std::function<bool(unsigned, planar::Ring&)> profile;
    Pick pick;
    std::function<void()> reloadLayers;
    std::function<std::wstring(const std::vector<Row>&)> commit;
    planar::Boundary rings;
    PanelPattern options;
    std::function<bool(const std::vector<Row>&, LayerStack&)> resolve;
    std::function<void(const PatternGeometry*)> viewport;
    std::shared_ptr<const TargetMesh> target;
    ConformSettings projection;
    bool direct = false, projected = false;
    bool available = true;
};
bool edit_layout(PanelPattern&, const Scene&);
bool edit_path(PathSettings&, const Scene& scene = {});
bool edit_edges(EdgeSettings&, const Scene& scene = {});
bool edit(std::vector<Row>& rows, const std::vector<Node>& nodes, const Scene& scene = {});
} // namespace tectonkit::editor