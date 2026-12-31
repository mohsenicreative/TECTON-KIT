// SPDX-FileCopyrightText: 2026 Mohammadreza Mohseni
// SPDX-License-Identifier: Apache-2.0
// TECTON KIT | Original author: Mohammadreza Mohseni
// https://github.com/mohsenicreative/TECTON-KIT

#include <algorithm>
#include <cmath>
#include <map>
#include <numeric>
#include <tectonkit/generators/conform.hpp>

namespace tectonkit {
namespace {
Point add(Point a, Point b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
Point mul(Point p, double f) { return {p.x * f, p.y * f, p.z * f}; }
Point sub(Point a, Point b) { return add(a, mul(b, -1)); }
Point cross(Point a, Point b) {
    return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x};
}
double len(Point p) { return std::hypot(p.x, p.y, p.z); }
Point unit(Point p) { return mul(p, 1 / len(p)); }
struct Face {
    std::size_t id;
    Point a, u, v, n;
};
struct Box {
    double x = 1e20, y = 1e20, r = -1e20, t = -1e20;
    std::size_t first = 0, end = 0, right = 0;
    void include(Point p) {
        x = std::min(x, p.x);
        y = std::min(y, p.y);
        r = std::max(r, p.x);
        t = std::max(t, p.y);
    }
};
struct Hit {
    double z = 1e30;
    Point normal{0, 0, 1};
    std::size_t id = SIZE_MAX;
    bool multiple = false;
};
// Median BVH over projected triangles. Equal distances favor the original face order.
struct Index {
    const Mesh& mesh;
    const ConformSettings& settings;
    std::vector<Face> faces;
    std::vector<Point> normals;
    std::vector<Box> boxes;
    std::size_t work = 32000000;
    Index(const Mesh& m, const ConformSettings& p) : mesh(m), settings(p) {}
    std::size_t build(std::size_t first, std::size_t end) {
        Box b;
        b.first = first;
        b.end = end;
        for (auto i = first; i < end; ++i)
            for (auto v : mesh.triangles[faces[i].id])
                b.include(mesh.vertices[v]);
        auto id = boxes.size();
        boxes.push_back(b);
        if (end - first > 8) {
            auto mid = std::midpoint(first, end);
            auto center = [&](const Face& f) {
                auto p = add(mul(f.a, 3), add(f.u, f.v));
                return b.r - b.x > b.t - b.y ? p.x : p.y;
            };
            std::nth_element(faces.begin() + first, faces.begin() + mid, faces.begin() + end,
                             [&](auto& a, auto& c) {
                                 return std::pair{center(a), a.id} < std::pair{center(c), c.id};
                             });
            build(first, mid);
            boxes[id].right = build(mid, end);
        }
        return id;
    }
    bool init(const TargetMesh& target, ProjectionReport& report) {
        if (mesh.vertices.size() > 500000 || mesh.triangles.empty() ||
            mesh.triangles.size() > 250000 ||
            (settings.selected && target.selected.size() != mesh.triangles.size()))
            return false;
        for (auto p : mesh.vertices)
            if (!(std::abs(p.x) <= 1e7 && std::abs(p.y) <= 1e7 && std::abs(p.z) <= 1e7))
                return false;
        normals.resize(mesh.vertices.size());
        for (std::size_t i = 0; i < mesh.triangles.size(); ++i) {
            if (settings.selected && !target.selected[i])
                continue;
            auto tri = mesh.triangles[i];
            if (*std::max_element(tri.begin(), tri.end()) >= mesh.vertices.size())
                return false;
            auto a = mesh.vertices[tri[0]], u = sub(mesh.vertices[tri[1]], a),
                 v = sub(mesh.vertices[tri[2]], a);
            auto n = cross(u, v);
            if (std::abs(n.z) <= std::max(1e-10, len(n) * 1e-6)) {
                ++report.ignored;
                continue;
            }
            if (n.z < 0)
                n = mul(n, -1);
            faces.push_back({i, a, u, v, unit(n)});
            for (auto k : tri)
                normals[k] = add(normals[k], n);
        }
        report.faces = faces.size();
        if (faces.empty())
            return false;
        for (auto& n : normals)
            if (n.z > 0)
                n = unit(n);
        build(0, faces.size());
        return true;
    }
    bool query(std::size_t node, Point p, Hit& hit) {
        auto& b = boxes[node];
        if (!work)
            return false;
        --work;
        if (p.x < b.x - 1e-8 || p.y < b.y - 1e-8 || p.x > b.r + 1e-8 || p.y > b.t + 1e-8)
            return true;
        if (b.right)
            return query(node + 1, p, hit) && query(b.right, p, hit);
        for (auto i = b.first; i < b.end; ++i) {
            if (!work)
                return false;
            --work;
            auto& f = faces[i];
            auto d = sub(p, f.a);
            auto denom = cross(f.u, f.v).z;
            double u = cross(d, f.v).z / denom, v = cross(f.u, d).z / denom, w = 1 - u - v;
            if (std::min({u, v, w}) < -1e-9)
                continue;
            auto z = f.a.z + f.u.z * u + f.v.z * v;
            if (hit.id != SIZE_MAX && std::abs(z - hit.z) > 1e-6)
                hit.multiple = true;
            if (std::pair{std::abs(z), f.id} >= std::pair{std::abs(hit.z), hit.id})
                continue;
            hit.z = z;
            hit.id = f.id;
            if (!settings.align)
                continue;
            hit.normal = f.n;
            if (settings.smooth) {
                auto tri = mesh.triangles[f.id];
                hit.normal = unit(add(mul(normals[tri[0]], w),
                                      add(mul(normals[tri[1]], u), mul(normals[tri[2]], v))));
            }
        }
        return true;
    }
};
Mesh extract(const Mesh& m, std::size_t first, std::size_t end) {
    Mesh part;
    std::map<unsigned, unsigned> ids;
    for (auto i = first; i < end; ++i) {
        auto tri = m.triangles[i];
        for (auto& v : tri) {
            auto [it, added] = ids.emplace(v, unsigned(ids.size()));
            if (added)
                part.vertices.push_back(m.vertices[v]);
            v = it->second;
        }
        part.triangles.push_back(tri);
    }
    return part;
}
// Subdivide geometry and each independent UV topology in identical child order.
void refine(Mesh& m) {
    std::map<std::pair<unsigned, unsigned>, unsigned> mid;
    auto half = [&](unsigned a, unsigned b) {
        auto [it, added] = mid.emplace(std::minmax(a, b), unsigned(m.vertices.size()));
        if (added)
            m.vertices.push_back(mul(add(m.vertices[a], m.vertices[b]), .5));
        return it->second;
    };
    auto old = std::move(m.triangles);
    m.triangles.clear();
    m.triangles.reserve(old.size() * 4);
    for (auto [a, b, c] : old) {
        auto x = half(a, b), y = half(b, c), z = half(c, a);
        m.triangles.insert(m.triangles.end(), {{a, x, z}, {x, b, y}, {z, y, c}, {x, y, z}});
    }
}
void split_edges(std::vector<std::uint8_t>& bits) {
    auto old = std::move(bits);
    bits.clear();
    for (auto v : old) {
        for (unsigned mask : {5u, 3u, 6u, 0u})
            bits.push_back(std::uint8_t(v & mask));
    }
}
} // namespace

FloorResult conform(const planar::Boundary& input, const PanelPattern& options,
                    const TargetMesh& target, const ConformSettings& p, ProjectionReport& report,
                    std::size_t budget, Inspection* inspect) try {
    report = {};
    if (inspect)
        inspect->reset();
    if (options.path.enabled || p.subdivisions < 0 || p.subdivisions > 3 ||
        !(p.distance >= .1 && p.distance <= 100000 && std::abs(p.offset) <= 100000))
        return FloorError::invalid_target;
    Index index(target.mesh, p);
    if (!index.init(target, report))
        return FloorError::invalid_target;
    Inspection trace;
    if (inspect) {
        trace.layer = inspect->layer;
        trace.cache = std::move(inspect->cache);
    }
    auto g = options;
    g.edges.smooth = g.edges.explicit_normals = false;
    auto generated = generate_floor(input, g, budget, &trace);
    if (inspect)
        inspect->cache = std::move(trace.cache);
    auto* flat = std::get_if<Floor>(&generated);
    if (!flat)
        return generated;
    Floor out;
    out.discarded_pieces = flat->discarded_pieces;
    out.reduced_edges = flat->reduced_edges;
    out.hard_edges = flat->hard_edges;
    auto levels = p.deform ? p.subdivisions : 0;
    auto factor = std::size_t(1) << (levels * 2);
    std::size_t surface = 0, work = 16000000;
    for (auto& probe : trace.probes) {
        auto first = probe.first, end = probe.end;
        probe.first = probe.end = out.mesh.triangles.size();
        if (first == end)
            continue;
        const SurfaceRange* src = nullptr;
        if (surface < flat->surfaces.size() && flat->surfaces[surface].first_face == first)
            src = &flat->surfaces[surface++];
        auto count = (end - first) * factor;
        if (count > work)
            return FloorError::work_limit;
        work -= count;
        // Bound both refinement scratch and final payload before creating child triangles.
        auto bytes = sizeof(Triangle) + 3 * sizeof(Point) + sizeof(std::uint8_t);
        if (src) {
            if (!src->materials.empty())
                bytes += sizeof(std::uint16_t);
            for (int i = 0; i < SurfaceSettings::channels; ++i)
                if (!src->map(i).triangles.empty())
                    bytes += sizeof(Triangle) + 3 * sizeof(Point);
        }
        if (count > budget / bytes)
            return FloorError::budget;
        auto part = extract(flat->mesh, first, end);
        Point lo = part.vertices.front(), hi = lo;
        for (auto v : part.vertices) {
            lo.x = std::min(lo.x, v.x);
            lo.y = std::min(lo.y, v.y);
            hi.x = std::max(hi.x, v.x);
            hi.y = std::max(hi.y, v.y);
        }
        Point center{(lo.x + hi.x) * .5, (lo.y + hi.y) * .5, 0};
        Hit anchor;
        if (!index.query(0, center, anchor))
            return FloorError::work_limit;
        bool multiple = anchor.multiple;
        bool missing = anchor.id == SIZE_MAX, distant = !missing && std::abs(anchor.z) > p.distance;
        if (!missing && !distant) {
            for (int i = 0; i < levels; ++i)
                refine(part);
            auto n = anchor.normal;
            auto x = unit(Point{n.z, 0, -n.x}), y = cross(n, x);
            center.z = anchor.z;
            for (auto& v : part.vertices) {
                if (p.deform) {
                    Hit hit;
                    if (!index.query(0, v, hit))
                        return FloorError::work_limit;
                    multiple |= hit.multiple;
                    if (hit.id == SIZE_MAX) {
                        missing = true;
                        break;
                    }
                    if (std::abs(hit.z) > p.distance) {
                        distant = true;
                        break;
                    }
                    v = add({v.x, v.y, hit.z}, mul(hit.normal, p.offset + v.z));
                } else {
                    v = add(add(center, mul(n, p.offset + v.z)),
                            add(mul(x, v.x - center.x), mul(y, v.y - center.y)));
                }
                if (!(std::abs(v.x) <= 1e7 && std::abs(v.y) <= 1e7 && std::abs(v.z) <= 1e7))
                    return FloorError::invalid_target;
            }
        }
        report.multiple += multiple;
        if (missing || distant) {
            report.missed += missing;
            report.distant += distant;
            continue;
        }
        if (!valid_triangles(part))
            return FloorError::invalid_mesh;
        budget -= count * bytes;
        auto start = out.mesh.vertices.size();
        out.mesh.vertices.insert(out.mesh.vertices.end(), part.vertices.begin(),
                                 part.vertices.end());
        for (auto tri : part.triangles) {
            for (auto& v : tri)
                v += unsigned(start);
            out.mesh.triangles.push_back(tri);
        }
        std::vector<std::uint8_t> bits(flat->visible.begin() + first, flat->visible.begin() + end);
        for (int i = 0; i < levels; ++i)
            split_edges(bits);
        out.visible.insert(out.visible.end(), bits.begin(), bits.end());
        if (src) {
            if (budget < sizeof(SurfaceRange))
                return FloorError::budget;
            budget -= sizeof(SurfaceRange);
            auto& dst = out.surfaces.emplace_back();
            dst.first_face = probe.first;
            for (auto id : src->materials)
                dst.materials.insert(dst.materials.end(), factor, id);
            for (int ch = 0; ch < SurfaceSettings::channels; ++ch) {
                auto& map = dst.map(ch);
                map = src->map(ch);
                if (!map.triangles.empty())
                    for (int i = 0; i < levels; ++i)
                        refine(map);
            }
        }
        FloorError failure = FloorError::budget;
        if (!detail::shade(out, probe.first, start, options.edges, budget, work, failure))
            return failure;
        probe.end = out.mesh.triangles.size();
        probe.center = add(center, mul(anchor.normal, p.offset));
        ++report.placed;
    }
    out.occupied_tiles = report.placed;
    if (surface != flat->surfaces.size())
        return FloorError::invalid_mesh;
    if (!report.placed)
        return FloorError::no_projection;
    if (inspect && inspect->capture) {
        inspect->probes = std::move(trace.probes);
        inspect->guides = std::move(trace.guides);
    }
    return out;
} catch (const std::bad_alloc&) {
    return FloorError::allocation;
}
} // namespace tectonkit
