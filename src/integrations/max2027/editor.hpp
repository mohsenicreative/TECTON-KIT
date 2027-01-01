// SPDX-FileCopyrightText: 2026 Mohammadreza Mohseni
// SPDX-License-Identifier: Apache-2.0
// TECTON KIT | Original author: Mohammadreza Mohseni
// https://github.com/mohsenicreative/TECTON-KIT

#pragma once
#include <algorithm>
#include <cmath>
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
    bool world = false, falloff = false;
    int plane = 0, low = 0, high = 100;
    double slopeU = 0, slopeV = 0;
    double displayRadius(double width) const {
        if (influence || !std::isfinite(width) || width <= 0)
            return radius;
        return std::clamp(radius, width * .035, width * .105);
    }
    double threshold(int percent) const { return radius * (1. - percent * .01); }
    // Rotate XYZ into the selected working plane and back.
    Point coordinates(Point p) const {
        return plane == 1 ? Point{p.y, p.z, p.x} : plane == 2 ? Point{p.z, p.x, p.y} : p;
    }
    Point restore(Point p) const {
        return plane == 1 ? Point{p.z, p.x, p.y} : plane == 2 ? Point{p.y, p.z, p.x} : p;
    }
};
struct HandleTool {
    virtual ~HandleTool() = default;
    virtual void sync(const Handle&) = 0;
};
struct HeatStroke {
    Point a, b, rgb;
};
bool save_configuration(const std::wstring&, const PanelPattern&);
bool load_configuration(const std::wstring&, PanelPattern&);
struct LayoutOptions {
    int mode = 0;
    bool loaded = false, pattern = false, size = false, distribution = false;
    int layers = 0;
};
struct Scene {
    std::function<std::wstring(const PanelPattern&, LayoutOptions)> previewSelection;
    std::function<void()> clearSelectionPreview;
    std::function<std::wstring(int)> captureSelection;
    std::function<std::wstring(const PanelPattern&, LayoutOptions)> validateLayout;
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
Handle layout_handle(const Scene&, const PanelPattern&);
bool edit_layout(PanelPattern&, const Scene&);
bool edit_path(PathSettings&, const Scene& scene = {});
bool edit_edges(EdgeSettings&, const Scene& scene = {});
bool edit(std::vector<Row>& rows, const std::vector<Node>& nodes, const Scene& scene = {});
} // namespace tectonkit::editor