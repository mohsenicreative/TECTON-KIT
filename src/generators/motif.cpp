// SPDX-FileCopyrightText: 2026 Mohammadreza Mohseni
// SPDX-License-Identifier: Apache-2.0
// TECTON KIT | Original author: Mohammadreza Mohseni
// https://github.com/mohsenicreative/TECTON-KIT

#include <algorithm>
#include <cmath>
#include <numbers>
#include <tectonkit/generators/polygon.hpp>

namespace tectonkit {
namespace {
bool range(Point v, double low, double high) {
    return v.x >= low && v.x <= high && v.y >= low && v.y <= high && v.z >= low && v.z <= high;
}
std::uint64_t mix(std::uint64_t n) {
    n = (n ^ (n >> 30)) * 0xbf58476d1ce4e5b9ULL;
    n = (n ^ (n >> 27)) * 0x94d049bb133111ebULL;
    return n ^ (n >> 31);
}
} // namespace
const MeshChoice& Element::choose(PanelKey key, int seed) const noexcept {
    if (alternatives.empty())
        return *this;
    unsigned total = weight;
    for (auto& choice : alternatives)
        total += choice.weight;
    if (!total)
        return *this;
    const auto state =
        mix(mix(std::uint64_t(key.row)) ^ mix(std::uint64_t(key.column) + 0xd1b54a32d192ed03ULL) ^
            mix(std::uint64_t(seed) + 17));
    auto ticket = state % total;
    if (ticket < unsigned(weight))
        return *this;
    ticket -= weight;
    for (auto& choice : alternatives) {
        if (ticket < unsigned(choice.weight))
            return choice;
        ticket -= choice.weight;
    }
    return *this;
}
Point Element::dimensions(PanelKey key, int seed) const noexcept {
    const auto state =
        mix(mix(std::uint64_t(key.row)) ^ mix(std::uint64_t(key.column) + 0x9e3779b97f4a7c15ULL) ^
            mix(std::uint64_t(seed) + 1));
    auto axis = [&](double value, double reduce, unsigned channel) {
        const auto fraction = double(mix(state + channel) >> 11) * 0x1p-53;
        return std::max(0.1, value * (1 - reduce * 0.01 * fraction));
    };
    return {axis(size.x, variation.x, 1), axis(size.y, variation.y, 2),
            axis(size.z, variation.z, 3)};
}
bool normalize_element(Mesh& mesh) noexcept {
    if (mesh.vertices.size() > Motif::max_vertices || mesh.triangles.size() > Motif::max_faces ||
        !valid_triangles(mesh))
        return false;
    auto lo = mesh.vertices.front(), hi = lo;
    for (auto p : mesh.vertices) {
        if (!range(p, -1e10, 1e10))
            return false;
        lo = {std::min(lo.x, p.x), std::min(lo.y, p.y), std::min(lo.z, p.z)};
        hi = {std::max(hi.x, p.x), std::max(hi.y, p.y), std::max(hi.z, p.z)};
    }
    if (hi.x <= lo.x || hi.y <= lo.y)
        return false;
    for (auto& p : mesh.vertices)
        p = {(p.x - lo.x) / (hi.x - lo.x), (p.y - lo.y) / (hi.y - lo.y),
             hi.z > lo.z ? (p.z - lo.z) / (hi.z - lo.z) : 0};
    return valid_triangles(mesh);
}
bool Motif::valid() const noexcept {
    if (!(width >= 0.1 && width <= 100000 && depth >= 0.1 && depth <= 100000) || elements.empty() ||
        elements.size() > capacity)
        return false;
    bool used[capacity]{};
    auto vertices = max_vertices, faces = max_faces;
    for (auto& e : elements) {
        if (e.id < 0 || e.id >= capacity || used[e.id] || !range(e.center, -100000, 100000) ||
            !range(e.size, 0.1, 100000) || !range(e.variation, 0, 95) ||
            !(std::abs(e.angle) <= 360000))
            return false;
        used[e.id] = true;
        if (e.alternatives.size() >= Element::max_choices)
            return false;
        int total = 0;
        auto validChoice = [&](const MeshChoice& choice) {
            const auto& mesh = choice.mesh;
            auto count = mesh.triangles.size();
            if (choice.weight < 0 || choice.weight > 10000 || mesh.vertices.size() > vertices ||
                count > faces || choice.visible.size() != count ||
                (!choice.materials.empty() && choice.materials.size() != count))
                return false;
            total += choice.weight;
            vertices -= mesh.vertices.size();
            faces -= count;
            for (int channel = 0; channel < SurfaceSettings::channels; ++channel) {
                const auto& uv = choice.map(channel);
                if (!uv.vertices.empty() || !uv.triangles.empty()) {
                    if (!count || uv.vertices.empty() || uv.vertices.size() > 3 * count ||
                        uv.triangles.size() != count)
                        return false;
                    for (auto p : uv.vertices)
                        if (!range(p, -1e6, 1e6))
                            return false;
                    for (auto tri : uv.triangles)
                        for (auto i : tri)
                            if (i >= uv.vertices.size())
                                return false;
                }
            }
            if (mesh.vertices.empty() && !count)
                return e.alternatives.empty();
            if (!valid_triangles(mesh))
                return false;
            for (auto p : mesh.vertices)
                if (!range(p, 0, 1))
                    return false;
            for (auto mask : choice.visible)
                if (mask > 7)
                    return false;
            return true;
        };
        if (!validChoice(e))
            return false;
        for (auto& choice : e.alternatives)
            if (!validChoice(choice))
                return false;
        if (!total)
            return false;
    }
    return true;
}

bool motif_layout(const Motif& motif, const Lattice& grid, Bounds bounds, double degrees,
                  const Repeat& repeat, double margin, const MotifVisitor& visit) {
    using planar::Point2;
    using planar::Tick;
    if (!motif.valid() || !repeat.valid() ||
        !(std::abs(degrees) <= 360000 && margin >= 0 && margin <= 1e7) ||
        !(bounds.low.x >= -1e7 && bounds.low.y >= -1e7 && bounds.high.x <= 1e7 &&
          bounds.high.y <= 1e7 && bounds.high.x > bounds.low.x && bounds.high.y > bounds.low.y))
        return false;
    const auto angle = std::remainder(degrees, 360.) * std::numbers::pi / 180;
    const double c = std::cos(angle), s = std::sin(angle);
    const double u = double(grid.u) / planar::ticks_per_mm,
                 v = double(grid.v) / planar::ticks_per_mm;
    Point2 low{1e30, 1e30}, high{-1e30, -1e30};
    for (double x : {-margin, bounds.high.x - bounds.low.x + margin})
        for (double y : {-margin, bounds.high.y - bounds.low.y + margin}) {
            double a = c * x + s * y - u, b = c * y - s * x - v;
            low = {std::min(low.x, a), std::min(low.y, b)};
            high = {std::max(high.x, a), std::max(high.y, b)};
        }
    // Visit each element's own range. Large cell offsets need no empty intervening cells.
    unsigned remaining = panel_candidate_limit;
    for (auto& e : motif.elements) {
        if (!e.enabled)
            continue;
        const double turn = angle + std::remainder(e.angle, 360.) * std::numbers::pi / 180;
        const double cosine = std::cos(turn), sine = std::sin(turn);
        const double radius = std::hypot(e.size.x, e.size.y) / 2;
        Point2 first{1e30, 1e30}, last{-1e30, -1e30};
        for (int i = 0; i < std::max(1, repeat.count); ++i) {
            if (repeat.count && repeat.omit[i])
                continue;
            const auto offset = repeat.count ? repeat.offset(i) : Point{};
            const double x = e.center.x + offset.x, y = e.center.y + offset.y;
            first = {std::min(first.x, low.x - x - radius), std::min(first.y, low.y - y - radius)};
            last = {std::max(last.x, high.x - x + radius), std::max(last.y, high.y - y + radius)};
        }
        if (first.x > last.x)
            continue;
        const Tick x0 = Tick(std::ceil(first.x / motif.width)),
                   x1 = Tick(std::floor(last.x / motif.width));
        const Tick y0 = Tick(std::ceil(first.y / motif.depth)),
                   y1 = Tick(std::floor(last.y / motif.depth));
        if (x0 > x1 || y0 > y1)
            continue;
        if (x1 - x0 + 1 > remaining / (y1 - y0 + 1))
            return false;
        for (Tick row = y0; row <= y1; ++row)
            for (Tick col = x0; col <= x1; ++col) {
                --remaining;
                auto step = repeat.index({row, col});
                if (repeat.count && repeat.omit[step])
                    continue;
                auto delta = repeat.count ? repeat.offset(step) : Point{};
                const double x = u + double(col) * motif.width + e.center.x + delta.x,
                             y = v + double(row) * motif.depth + e.center.y + delta.y;
                const double cx = bounds.low.x + c * x - s * y, cy = bounds.low.y + s * x + c * y;
                const PanelKey key{row, col * Motif::capacity + e.id};
                auto size = e.dimensions(key, grid.seed);
                auto corner = [&](double a, double b) {
                    return Point2{cx + a * size.x * cosine - b * size.y * sine,
                                  cy + a * size.x * sine + b * size.y * cosine};
                };
                double dx = (std::abs(size.x * cosine) + std::abs(size.y * sine)) / 2 + margin;
                double dy = (std::abs(size.x * sine) + std::abs(size.y * cosine)) / 2 + margin;
                if (cx + dx <= bounds.low.x || cy + dy <= bounds.low.y ||
                    cx - dx >= bounds.high.x || cy - dy >= bounds.high.y)
                    continue;
                if (!visit({corner(-.5, -.5), corner(.5, -.5), corner(.5, .5), corner(-.5, .5)},
                           key, e, size, e.center.z + delta.z))
                    return false;
            }
    }
    return true;
}
} // namespace tectonkit
