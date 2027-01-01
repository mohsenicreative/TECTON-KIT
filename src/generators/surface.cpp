// SPDX-FileCopyrightText: 2026 Mohammadreza Mohseni
// SPDX-License-Identifier: Apache-2.0
// TECTON KIT | Original author: Mohammadreza Mohseni
// https://github.com/mohsenicreative/TECTON-KIT

#include <algorithm>
#include <cmath>
#include <numbers>
#include <tectonkit/generators/pattern.hpp>
namespace tectonkit {
bool SurfaceSettings::valid() const noexcept {
    if (seed < 0 || seed > 1000000)
        return false;
    for (auto& m : maps) {
        if (m.mode < Mapping::off || m.mode > Mapping::panel ||
            !(m.size.x >= .1 && m.size.x <= 1e6 && m.size.y >= .1 && m.size.y <= 1e6 &&
              std::abs(m.size.z) <= 360 && std::abs(m.offset.x) <= 10000 &&
              std::abs(m.offset.y) <= 10000 && m.offset.z >= 0 && m.offset.z <= 360 &&
              m.jitter.x >= 0 && m.jitter.x <= 10000 && m.jitter.y >= 0 && m.jitter.y <= 10000 &&
              m.jitter.z >= 0 && m.jitter.z <= 95))
            return false;
    }
    int total = 0;
    for (auto slot : palette) {
        if (slot.id < 1 || slot.id > 65535 || slot.weight < 0 || slot.weight > 10000)
            return false;
        total += slot.weight;
    }
    return !weighted || total > 0;
}
bool SurfaceSettings::active() const noexcept {
    return weighted ||
           std::any_of(maps.begin(), maps.end(), [](auto& m) { return m.mode != Mapping::off; });
}
namespace {
std::uint64_t mix(std::uint64_t n) {
    n = (n ^ (n >> 30)) * 0xbf58476d1ce4e5b9ULL;
    n = (n ^ (n >> 27)) * 0x94d049bb133111ebULL;
    return n ^ (n >> 31);
}
Point sub(Point a, Point b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
Point cross(Point a, Point b) {
    return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x};
}
double dot(Point a, Point b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
Point unit(Point a) {
    double len = std::sqrt(dot(a, a));
    return len > 0 ? Point{a.x / len, a.y / len, a.z / len} : Point{};
}
struct Basis {
    Point origin{}, x{1, 0, 0}, y{0, 1, 0}, z{0, 0, 1};
    Point local(Point p) const {
        auto d = sub(p, origin);
        return {dot(d, x), dot(d, y), dot(d, z)};
    }
};
// Use signed dominant-axis charts. Reuse indices across triangulation diagonals.
bool project(const PatternGeometry& out, Mesh& uv, std::size_t first, std::size_t start,
             Basis frame, const UVSettings& m, std::uint64_t state) {
    const auto& mesh = out.mesh;
    auto random = [&](unsigned i) { return double(mix(state + i) >> 11) * 0x1p-52 - 1; };
    double angle = (m.size.z + m.offset.z * random(0)) * std::numbers::pi / 180;
    double zoom = 1 + m.jitter.z * .01 * random(1);
    double c = std::cos(angle) / zoom, s = std::sin(angle) / zoom;
    double du = m.offset.x + m.jitter.x * random(2), dv = m.offset.y + m.jitter.y * random(3);
    std::vector<std::array<std::uint32_t, 6>> cache(mesh.vertices.size() - start);
    uv.triangles.reserve(mesh.triangles.size() - first);
    for (auto f = first; f < mesh.triangles.size(); ++f) {
        auto tri = mesh.triangles[f];
        auto local = [&](int i) { return frame.local(mesh.vertices[tri[i]]); };
        auto a = local(0), b = local(1), d = local(2);
        auto n = cross(sub(b, a), sub(d, a));
        if (!(dot(n, n) > 0))
            return false;
        int plane = std::abs(n.z) >= std::max(std::abs(n.x), std::abs(n.y)) ? 0
                    : std::abs(n.y) >= std::abs(n.x)                        ? 1
                                                                            : 2;
        bool flip = (plane == 0 ? n.z : plane == 1 ? -n.y : n.x) < 0;
        // Continue a planar cap's chart down its rim, leaving a seam only at the wall.
        if (f < out.rim_chart.size() && out.rim_chart[f] &&
            out.rim_chart[f] * n.z > 1e-8 * std::sqrt(dot(n, n))) {
            plane = 0;
            flip = out.rim_chart[f] < 0;
        }
        Triangle face{};
        for (int i = 0; i < 3; ++i) {
            auto& idx = cache[tri[i] - start][2 * plane + int(flip)];
            if (!idx) {
                auto p = local(i);
                double x = (plane == 2 ? p.y : p.x) * (flip ? -1 : 1), y = plane == 0 ? p.y : p.z;
                uv.vertices.push_back(
                    {(c * x - s * y) / m.size.x + du, (s * x + c * y) / m.size.y + dv, 0});
                idx = static_cast<std::uint32_t>(uv.vertices.size());
            }
            face[i] = idx - 1;
        }
        uv.triangles.push_back(face);
    }
    return true;
}
} // namespace
bool finish_surface(PatternGeometry& out, const SurfaceSettings& settings, PanelKey key,
                    std::size_t first, std::size_t start, Point center, Point edge, Point tangent,
                    const SurfaceData* source, std::size_t& budget, PatternError& failure) {
    const auto count = out.mesh.triangles.size() - first;
    if (!count ||
        (!settings.active() && (!source || (source->materials.empty() && !source->mapped()))))
        return true;
    const auto state =
        mix(mix(std::uint64_t(key.row)) ^ mix(std::uint64_t(key.column) + 0x8538ec832a32e293ULL) ^
            mix(std::uint64_t(settings.seed) + 33));
    auto charge = [&](std::size_t n, std::size_t bytes) {
        if (n > budget / bytes) {
            failure = PatternError::budget;
            return false;
        }
        budget -= n * bytes;
        return true;
    };
    if (!charge(1, sizeof(SurfaceRange)))
        return false;
    SurfaceRange range;
    range.first_face = first;
    bool ids = source && !source->materials.empty();
    if (ids || settings.weighted) {
        if (!charge(count, sizeof(std::uint16_t)))
            return false;
        if (ids && !(settings.weighted && settings.replace_ids))
            range.materials = source->materials;
        else {
            unsigned sum = 0;
            for (auto slot : settings.palette)
                sum += slot.weight;
            auto draw = mix(state) % sum;
            for (auto slot : settings.palette) {
                if (draw < unsigned(slot.weight)) {
                    range.materials.assign(count, static_cast<std::uint16_t>(slot.id - 1));
                    break;
                }
                draw -= slot.weight;
            }
        }
    }
    for (int i = 0; i < settings.channels; ++i) {
        auto& m = settings.maps[i];
        auto& output = range.map(i);
        if (source && !source->map(i).vertices.empty() &&
            (m.mode == Mapping::off || !settings.replace_uv)) {
            auto& src = source->map(i);
            if (!charge(count, sizeof(Triangle)) || !charge(src.vertices.size(), sizeof(Point)))
                return false;
            output = src;
        } else if (m.mode != Mapping::off) {
            if (!charge(count, sizeof(Triangle) + 3 * sizeof(Point)))
                return false;
            Basis frame;
            if (m.mode == Mapping::panel) {
                frame.origin = center;
                frame.x = unit(edge);
                frame.z = unit(cross(edge, tangent));
                frame.y = cross(frame.z, frame.x);
            }
            if (!project(out, output, first, start, frame, m, mix(state + 1 + i))) {
                failure = PatternError::invalid_mesh;
                return false;
            }
            budget += (count * 3 - output.vertices.size()) * sizeof(Point);
        }
    }
    out.surfaces.push_back(std::move(range));
    return true;
}
} // namespace tectonkit
