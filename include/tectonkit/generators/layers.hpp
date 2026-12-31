// SPDX-FileCopyrightText: 2026 Mohammadreza Mohseni
// SPDX-License-Identifier: Apache-2.0
// TECTON KIT | Original author: Mohammadreza Mohseni
// https://github.com/mohsenicreative/TECTON-KIT

#pragma once
#include <map>
#include <memory>
#include <tectonkit/core/mesh.hpp>
#include <tectonkit/generators/distribution.hpp>

namespace tectonkit {
struct GrayField {
    bool operator==(const GrayField&) const = default;
    std::size_t width = 0, height = 0;
    std::vector<std::uint8_t> pixels;
    double sample(double u, double v) const noexcept;
};
enum class SourceKind : int { uniform = 1, grid, random, image, spline, pivot, camera };
enum class Selection : int { transform_only, threshold, ordered, probability };
enum class Curve : int { linear, smooth, step };
enum class Projection : int { xy, yz, zx, xyz };
struct LayerSettings {
    bool operator==(const LayerSettings&) const = default;
    SourceKind kind = SourceKind::uniform;
    Selection selection{};
    Curve curve{};
    Projection projection{};
    bool muted = false, world = false, invert = false;
    int chance = 100, seed = 0, level = 100, low = 0, high = 100;
    double radius = 500;
    Point scale{}, move{}, turn{}; // additive percent, mm, degrees
    bool enabled() const noexcept { return !muted && chance != 0; }
    bool valid() const noexcept;
};
struct Segment3 {
    Point a, b;
    bool operator==(const Segment3&) const = default;
};
struct Layer : LayerSettings {
    bool operator==(const Layer&) const = default;
    int id = 1;
    std::vector<Segment3> guides; // world mm
    GrayField image;
    Point eye{}, forward{};
    double period = 0; // Unwrapped loop length including its seam joint.
};
struct Frame {
    bool operator==(const Frame&) const = default;
    Point x{1, 0, 0}, y{0, 1, 0}, z{0, 0, 1}, origin{};
    Point apply(Point p) const noexcept;
    Point local(Point p) const noexcept;
};
enum class SampleState { inactive, skipped, applied, rejected, blocked };
struct Reading {
    int id = 0;
    double weight = 0;
    SampleState state = SampleState::inactive;
};
struct DistanceCache {
    struct Entry {
        Frame frame;
        Projection projection{};
        bool world = false;
        std::vector<Segment3> guides;
        std::map<std::array<double, 3>, double> distances;
        double period = 0;
    };
    std::array<Entry, 16> entries;
    std::size_t hits = 0, misses = 0;
    void prepare(const struct LayerStack&);
};
struct LayerStack {
    bool operator==(const LayerStack&) const = default;
    static constexpr int capacity = 16;
    static constexpr std::size_t max_segments = 1024, max_side = 4096;
    static constexpr std::size_t pixel_limit = 32 * 1024 * 1024;
    Frame surface;
    std::shared_ptr<const struct Route> route;
    std::vector<Layer> rows;
    bool active() const noexcept;
    bool valid() const noexcept;
    std::size_t cost() const noexcept;
    // Conservative reach beyond the original footprint, in surface mm.
    double reach(double panel_radius) const noexcept;
    // Call on a validated stack with a nominal center on the local plane.
    bool evaluate(PanelKey key, Point center, planar::Point2 extent_min, planar::Point2 extent_max,
                  Frame& pose, Reading* reading = nullptr, DistanceCache* cache = nullptr) const;
};
} // namespace tectonkit
