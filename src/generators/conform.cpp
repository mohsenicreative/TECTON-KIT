// SPDX-FileCopyrightText: 2026 Mohammadreza Mohseni
// SPDX-License-Identifier: Apache-2.0
// TECTON KIT | Original author: Mohammadreza Mohseni
// https://github.com/mohsenicreative/TECTON-KIT

#include <algorithm>
#include <cmath>
#include <map>
#include <numeric>
#include <tectonkit/generators/conform.hpp>
#include <tectonkit/generators/execution.hpp>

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
struct Interrupted {};
void checkpoint(Inspection* inspect, std::size_t iteration = 0) {
    if (iteration % 1024 == 0 && cancelled(inspect))
        throw Interrupted{};
}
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

    bool junction = false;
    std::array<size_t, 12> planes{};
    size_t incident = 0;
};
// Median BVH over projected triangles. Equal distances favor the original face order.
struct Index {
    const Mesh& mesh;
    ConformSettings settings;
    std::vector<Face> faces;
    std::vector<Point> normals;
    std::vector<Box> boxes;
    std::vector<Point> folded;
    // Positive-area overlap in developed coordinates. An edge or vertex contact
    // alone is legitimate. Test both triangles' axes with a distance tolerance.
    bool collision(const Face& a, const Face& b) const {
        auto separates = [&](const Face& p, const Face& q) {
            auto u = mesh.triangles[p.id], v = mesh.triangles[q.id];
            double sign = cross(p.u, p.v).z > 0 ? 1 : -1;
            for (int k = 0; k < 3; ++k) {
                auto x = mesh.vertices[u[k]], edge = sub(mesh.vertices[u[(k + 1) % 3]], x);
                double tolerance = 1e-8 * len(edge);
                bool outside = true;
                for (auto j : v)
                    if (sign * cross(edge, sub(mesh.vertices[j], x)).z > tolerance)
                        outside = false;
                if (outside)
                    return true;
            }
            return false;
        };
        return !separates(a, b) && !separates(b, a);
    }
    bool check_chart(ProjectionReport& report, Inspection* inspect, size_t& work) const {
        for (size_t i = 0; i < faces.size(); ++i) {
            checkpoint(inspect, i);
            auto& a = faces[i];
            Box bounds;
            for (auto v : mesh.triangles[a.id])
                bounds.include(mesh.vertices[v]);
            auto visit = [&](auto&& self, size_t node) -> bool {
                if (!work)
                    return false;
                checkpoint(inspect, --work);
                auto& box = boxes[node];
                if (box.end <= i + 1 || bounds.r <= box.x || bounds.x >= box.r ||
                    bounds.t <= box.y || bounds.y >= box.t)
                    return true;
                if (box.right)
                    return self(self, node + 1) && self(self, box.right);
                for (size_t j = std::max(i + 1, box.first); j < box.end; ++j) {
                    if (!work)
                        return false;
                    --work;
                    if (collision(a, faces[j])) {
                        report.overlap_a = std::min(a.id, faces[j].id) + 1;
                        report.overlap_b = std::max(a.id, faces[j].id) + 1;
                        return false;
                    }
                }
                return true;
            };
            if (!visit(visit, 0))
                return false;
        }
        return true;
    }
    Index(const Mesh& m, const ConformSettings& p) : mesh(m), settings(p) {}
    std::size_t build(std::size_t first, std::size_t end, Inspection* inspect) {
        if (end - first >= 4096)
            checkpoint(inspect);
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
            build(first, mid, inspect);
            boxes[id].right = build(mid, end, inspect);
        }
        return id;
    }
    bool init(const TargetMesh& target, ProjectionReport& report, Inspection* inspect) {
        if (mesh.vertices.size() > 500000 || mesh.triangles.empty() ||
            mesh.triangles.size() > 250000 ||
            (settings.selected && target.selected.size() != mesh.triangles.size()))
            return false;
        for (auto p : mesh.vertices)
            if (!(std::abs(p.x) <= 1e7 && std::abs(p.y) <= 1e7 && std::abs(p.z) <= 1e7))
                return false;
        normals.resize(mesh.vertices.size());
        for (std::size_t i = 0; i < mesh.triangles.size(); ++i) {
            checkpoint(inspect, i);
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
        build(0, faces.size(), inspect);
        return true;
    }
    bool query(std::size_t node, Point p, Hit& hit, std::size_t& work) const {
        auto& b = boxes[node];
        if (!work)
            return false;
        --work;
        if (p.x < b.x - 1e-8 || p.y < b.y - 1e-8 || p.x > b.r + 1e-8 || p.y > b.t + 1e-8)
            return true;
        if (b.right)
            return query(node + 1, p, hit, work) && query(b.right, p, hit, work);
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
            if (!folded.empty()) {
                bool known = false;
                for (size_t k = 0; k < hit.incident; ++k)
                    known |= len(sub(folded[hit.planes[k]], folded[f.id])) <= 1e-7;
                if (!known) {
                    if (hit.incident < hit.planes.size())
                        hit.planes[hit.incident++] = f.id;
                    else
                        hit.junction = true;
                }
            }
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

// Orient all projected triangles consistently, then cancel shared interior edges.
// Single-sided boundaries may contain holes or separate selected islands.
bool perimeter(const Index& index, planar::Boundary& mask, Inspection* inspect) {
    using Pair = std::pair<unsigned, unsigned>;
    std::map<Pair, int> edges;
    auto& m = index.mesh;
    std::size_t visited = 0;
    for (auto& f : index.faces) {
        checkpoint(inspect, visited++);
        auto tri = m.triangles[f.id];
        if (cross(f.u, f.v).z < 0)
            std::swap(tri[0], tri[1]);
        auto a = tri.back();
        for (auto b : tri) {
            int direction = a < b ? 1 : -1;
            auto [it, added] = edges.emplace(std::minmax(a, b), direction);
            if (!added) {
                if (it->second != -direction)
                    return false;
                it->second = 0;
            }
            a = b;
        }
    }
    std::map<unsigned, unsigned> next;
    for (auto [edge, d] : edges)
        if (d) {
            auto [a, b] = edge;
            if (d < 0)
                std::swap(a, b);
            if (!next.emplace(a, b).second)
                return false;
        }
    if (next.empty() || next.size() > 32768)
        return false;
    auto turn = [](auto a, auto b, auto c) {
        return (b.x - a.x) * (c.y - a.y) - (b.y - a.y) * (c.x - a.x);
    };
    auto straight = [&](auto a, auto b, auto c) {
        return std::abs(turn(a, b, c)) <= 1e-9 * std::hypot(c.x - a.x, c.y - a.y) &&
               (a.x - b.x) * (c.x - b.x) + (a.y - b.y) * (c.y - b.y) < 0;
    };
    using P = planar::Point2;
    std::vector<std::pair<P, P>> segments;
    while (!next.empty()) {
        auto first = next.begin()->first, i = first;
        auto& ring = mask.emplace_back();
        do {
            auto it = next.find(i);
            if (it == next.end())
                return false;
            auto v = m.vertices[i];
            P p{v.x, v.y};
            if (ring.size() >= 2 && straight(ring[ring.size() - 2], ring.back(), p))
                ring.pop_back();
            ring.push_back(p);
            i = it->second;
            next.erase(it);
        } while (i != first);
        if (ring.size() >= 3 && straight(ring[ring.size() - 2], ring.back(), ring.front()))
            ring.pop_back();
        if (ring.size() >= 3 && straight(ring.back(), ring.front(), ring[1]))
            ring.erase(ring.begin());
        if (ring.size() < 3 || ring.size() + segments.size() > 2048)
            return false;
        P a = ring.back();
        for (auto b : ring) {
            if (std::hypot(a.x - b.x, a.y - b.y) < 1e-7)
                return false;
            segments.emplace_back(a, b);
            a = b;
        }
    }
    auto same = [](P a, P b) { return a.x == b.x && a.y == b.y; };
    for (std::size_t i = 0; i < segments.size(); ++i) {
        checkpoint(inspect, i);
        auto [a, b] = segments[i];
        for (std::size_t j = 0; j < i; ++j) {
            auto [c, d] = segments[j];
            if (same(a, d) || same(b, c))
                continue;
            if (std::max(a.x, b.x) < std::min(c.x, d.x) ||
                std::max(c.x, d.x) < std::min(a.x, b.x) ||
                std::max(a.y, b.y) < std::min(c.y, d.y) || std::max(c.y, d.y) < std::min(a.y, b.y))
                continue;
            if (turn(a, b, c) * turn(a, b, d) <= 0 && turn(c, d, a) * turn(c, d, b) <= 0)
                return false;
        }
    }
    // A nested outer sheet would produce an artificial hole under the parity rule.
    for (auto& ring : mask) {
        auto p = ring[0];
        bool nested = false;
        for (auto& other : mask)
            if (&other != &ring) {
                P a = other.back();
                for (auto b : other) {
                    if ((a.y > p.y) != (b.y > p.y) &&
                        p.x < a.x + (b.x - a.x) * (p.y - a.y) / (b.y - a.y))
                        nested = !nested;
                    a = b;
                }
            }
        double area = 0;
        for (std::size_t j = 2; j < ring.size(); ++j)
            area += turn(p, ring[j - 1], ring[j]);
        if (std::abs(area) < 1e-9 || (area < 0) != nested)
            return false;
    }
    return true;
}
double dot(Point a, Point b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
struct Frame3 {
    Point origin{}, x{1, 0, 0}, y{0, 1, 0}, z{0, 0, 1};
    Point place(Point p) const {
        return add(origin, add(add(mul(x, p.x), mul(y, p.y)), mul(z, p.z)));
    }
};
// Unfold a welded sheet across shared edges. A previously placed vertex is a
// closure constraint, including at the far side of a hole. Never scale to fit.
// Split each crossing edge once in geometry space. UV corners are local to a
// face so a chart seam never inherits coordinates from the opposite chart.
void cut_fold(Mesh& mesh, SurfaceRange& surface, std::vector<uint8_t>& bits, GuideLine line,
              size_t limit, size_t& work, Inspection* inspect) {
    auto axis = unit(sub(line.b, line.a));
    auto distance = [&](unsigned i) {
        auto d = cross(axis, sub(mesh.vertices[i], line.a)).z;
        return std::abs(d) < 1e-8 ? 0. : d;
    };
    // Seed endpoints inside projected faces so the segment can terminate
    // without extending the cut to the opposite edge of a triangle.
    const auto extent = len(sub(line.b, line.a));
    for (auto end : {line.a, line.b}) {
        auto n = mesh.triangles.size();
        if (n > work)
            throw PatternError::work_limit;
        work -= n;
        for (size_t i = 0; i < n; ++i) {
            checkpoint(inspect, i);
            auto tri = mesh.triangles[i];
            auto a = mesh.vertices[tri[0]], u = sub(mesh.vertices[tri[1]], a),
                 v = sub(mesh.vertices[tri[2]], a);
            auto det = cross(u, v).z;
            if (std::abs(det) < 1e-12)
                continue;
            double b = cross(sub(end, a), v).z / det, c = cross(u, sub(end, a)).z / det;
            if (std::min({b, c, 1 - b - c}) <= 1e-9)
                continue;
            if (mesh.triangles.size() + 2 > limit)
                throw PatternError::budget;
            auto fan = [&](Mesh& m) {
                auto t = m.triangles[i];
                auto id = unsigned(m.vertices.size());
                m.vertices.push_back(add(mul(m.vertices[t[0]], 1 - b - c),
                                         add(mul(m.vertices[t[1]], b), mul(m.vertices[t[2]], c))));
                m.triangles[i] = {t[0], t[1], id};
                m.triangles.push_back({t[1], t[2], id});
                m.triangles.push_back({t[2], t[0], id});
            };
            fan(mesh);
            for (int ch = 0; ch < SurfaceSettings::channels; ++ch)
                if (!surface.map(ch).triangles.empty())
                    fan(surface.map(ch));
            if (!surface.materials.empty())
                surface.materials.insert(surface.materials.end(), 2, surface.materials[i]);
            auto mask = bits[i];
            bits[i] = mask & 1;
            bits.push_back((mask >> 1) & 1);
            bits.push_back((mask >> 2) & 1);
        }
    }
    std::map<std::pair<unsigned, unsigned>, unsigned> shared;
    auto count = mesh.triangles.size();
    if (count > work)
        throw PatternError::work_limit;
    work -= count;
    for (size_t i = 0; i < count; ++i) {
        checkpoint(inspect, i);
        // A triangle has at most two crossing edges. After the first split only
        // one child can still straddle the plane.
        size_t face = i;
        for (int step = 0; step < 2; ++step) {
            auto tri = mesh.triangles[face];
            unsigned j = 0;
            for (; j < 3; ++j) {
                auto a = tri[j], b = tri[(j + 1) % 3];
                if (distance(a) * distance(b) >= 0)
                    continue;
                auto point = add(mesh.vertices[a], mul(sub(mesh.vertices[b], mesh.vertices[a]),
                                                       distance(a) / (distance(a) - distance(b))));
                auto station = dot(sub(point, line.a), axis);
                if (station >= -1e-8 && station <= extent + 1e-8)
                    break;
            }
            if (j == 3)
                break;
            if (mesh.triangles.size() >= limit)
                throw PatternError::budget;
            auto k = (j + 1) % 3, l = (j + 2) % 3;
            auto a = tri[j], b = tri[k], c = tri[l];
            auto t = distance(a) / (distance(a) - distance(b));
            auto split = [&](Mesh& m, bool geometric) {
                auto old = m.triangles[face];
                unsigned id = unsigned(m.vertices.size());
                if (geometric)
                    id = shared.emplace(std::minmax(a, b), id).first->second;
                if (id == m.vertices.size())
                    m.vertices.push_back(
                        add(mul(m.vertices[old[j]], 1 - t), mul(m.vertices[old[k]], t)));
                m.triangles[face] = {old[j], id, old[l]};
                m.triangles.push_back({id, old[k], old[l]});
            };
            split(mesh, true);
            for (int ch = 0; ch < SurfaceSettings::channels; ++ch)
                if (!surface.map(ch).triangles.empty())
                    split(surface.map(ch), false);
            if (!surface.materials.empty())
                surface.materials.push_back(surface.materials[face]);
            auto bit = [&](unsigned n) { return (bits[face] >> n) & 1; };
            auto along = dot(sub(mesh.vertices[c], line.a), axis);
            auto ridge = distance(c) == 0 && along >= -1e-8 && along <= extent + 1e-8;
            bits.push_back(uint8_t(bit(j) | (bit(k) << 1) | (ridge ? 4 : 0)));
            bits[face] = uint8_t(bit(j) | (ridge ? 2 : 0) | (bit(l) << 2));
            if (distance(b) * distance(c) < 0)
                face = mesh.triangles.size() - 1;
        }
    }
}
struct Basis {
    std::vector<Frame3> frames;
    std::vector<GuideLine> folds;
    Point place(Point p, std::size_t id) const {
        return frames.empty() || id == SIZE_MAX ? p : frames[id].place(p);
    }
    Point deform(Point p, const Hit& hit, double offset, bool* fallback = nullptr) const {
        double distance = p.z + offset;
        if (fallback)
            *fallback = true;
        if (hit.incident >= 2 && !hit.junction) {
            auto a = frames[hit.planes[0]].z, b = frames[hit.planes[1]].z;
            if (hit.incident >= 3) {
                // Minimize sum((normal . delta - 1)^2), weighting each distinct plane once.
                Point x{}, y{}, z{}, rhs{};
                for (size_t k = 0; k < hit.incident; ++k) {
                    auto n = frames[hit.planes[k]].z;
                    x = add(x, mul(n, n.x));
                    y = add(y, mul(n, n.y));
                    z = add(z, mul(n, n.z));
                    rhs = add(rhs, n);
                }
                auto det = dot(x, cross(y, z));
                if (det > 1e-12 * len(x) * len(y) * len(z)) {
                    auto delta = mul(add(mul(cross(y, z), rhs.x),
                                         add(mul(cross(z, x), rhs.y), mul(cross(x, y), rhs.z))),
                                     1 / det);
                    if (len(delta) <= 4) {
                        if (fallback)
                            *fallback = false;
                        return add(place({p.x, p.y, hit.z}, hit.id), mul(delta, distance));
                    }
                }
                return place(add({p.x, p.y, hit.z}, mul(hit.normal, distance)), hit.id);
            }
            double denominator = 1 + dot(a, b);
            // Intersect the two offset planes. Cap near-foldback amplification.
            if (denominator >= .125) {
                if (fallback)
                    *fallback = false;
                return add(place({p.x, p.y, hit.z}, hit.id),
                           mul(add(a, b), distance / denominator));
            }
        }
        return place(add({p.x, p.y, hit.z}, mul(hit.normal, distance)), hit.id);
    }
    bool flatten(TargetMesh& t, const Mesh& m, bool selected, Inspection* inspect) {
        using Edge = std::pair<unsigned, unsigned>;
        std::map<Edge, std::size_t> owners;
        const auto count = m.triangles.size();
        std::vector<std::array<std::size_t, 3>> adjacent(count, {SIZE_MAX, SIZE_MAX, SIZE_MAX});
        std::vector<std::size_t> queue;
        std::vector<bool> known(m.vertices.size()), visited(count);
        auto& uv = t.mesh.vertices;
        frames.resize(count);
        for (std::size_t i = 0; i < count; ++i) {
            checkpoint(inspect, i);
            if (selected && !t.selected[i])
                continue;
            auto tri = m.triangles[i];
            if (*std::max_element(tri.begin(), tri.end()) >= uv.size())
                return false;
            for (unsigned j = 0; j < 3; ++j) {
                auto a = tri[j], b = tri[(j + 1) % 3];
                if (a == b)
                    return false;
                auto [it, ok] = owners.emplace(std::minmax(a, b), i * 3 + j);
                if (!ok) {
                    auto other = it->second;
                    if (other == SIZE_MAX)
                        return false;
                    adjacent[i][j] = other;
                    adjacent[other / 3][other % 3] = i * 3 + j;
                    it->second = SIZE_MAX;
                }
            }
        }
        for (std::size_t root = 0; root < count; ++root) {
            checkpoint(inspect, root);
            if (visited[root] || (selected && !t.selected[root]))
                continue;
            auto tri = m.triangles[root];
            auto a = m.vertices[tri[0]];
            auto normal = cross(sub(m.vertices[tri[1]], a), sub(m.vertices[tri[2]], a));
            if (!(len(normal) > 1e-10))
                return false;
            auto n = unit(normal.z < 0 ? mul(normal, -1) : normal);
            // A vertical seed has no useful XY projection. Use the horizontal
            // tangent of its plane and preserve winding for the sheet normal.
            auto x = std::abs(n.z) < 1e-6 ? unit({-n.y, n.x, 0}) : unit({n.z, 0, -n.x});
            auto y = cross(n, x);
            for (auto k : tri) {
                if (known[k])
                    return false;
                auto v = m.vertices[k];
                uv[k] = {dot(v, x), dot(v, y), 0};
                known[k] = true;
            }
            queue.clear();
            queue.push_back(root);
            visited[root] = true;
            for (std::size_t head = 0; head < queue.size(); ++head) {
                checkpoint(inspect, head);
                auto face = queue[head];
                auto ids = m.triangles[face];
                auto i = ids[0], j = ids[1], k = ids[2];
                auto u = sub(uv[j], uv[i]), v = sub(uv[k], uv[i]);
                auto det = cross(u, v).z;
                if (std::abs(det) < 1e-9)
                    return false;
                auto du = sub(m.vertices[j], m.vertices[i]), dv = sub(m.vertices[k], m.vertices[i]);
                auto& frame = frames[face];
                frame.x = mul(sub(mul(du, v.y), mul(dv, u.y)), 1 / det);
                frame.y = mul(sub(mul(dv, u.x), mul(du, v.x)), 1 / det);
                if (std::abs(len(frame.x) - 1) > 1e-6 || std::abs(len(frame.y) - 1) > 1e-6 ||
                    std::abs(dot(frame.x, frame.y)) > 1e-6)
                    return false;
                frame.z = unit(cross(frame.x, frame.y));
                frame.origin = sub(m.vertices[i], frame.place(uv[i]));
                for (unsigned side = 0; side < 3; ++side) {
                    auto other = adjacent[face][side];
                    if (other == SIZE_MAX || visited[other / 3])
                        continue;
                    auto s = ids[side], e = ids[(side + 1) % 3];
                    auto tip = m.triangles[other / 3][(other % 3 + 2) % 3];
                    auto tangent = unit(sub(uv[e], uv[s]));
                    auto world = unit(sub(m.vertices[e], m.vertices[s]));
                    auto d = sub(m.vertices[tip], m.vertices[s]);
                    auto h = len(cross(world, d));
                    if (!(h > 1e-8))
                        return false;
                    auto across = Point{-tangent.y, tangent.x, 0};
                    auto pt =
                        add(uv[s], add(mul(tangent, dot(world, d)), mul(across, det > 0 ? -h : h)));
                    if (known[tip] && len(sub(uv[tip], pt)) > 1e-5)
                        return false;
                    uv[tip] = pt;
                    known[tip] = true;
                    visited[other / 3] = true;
                    queue.push_back(other / 3);
                }
            }
        }
        for (size_t i = 0; i < count; ++i)
            for (unsigned j = 0; j < 3; ++j) {
                auto peer = adjacent[i][j];
                if (visited[i] && peer != SIZE_MAX && peer / 3 > i &&
                    len(sub(frames[i].z, frames[peer / 3].z)) > 1e-7) {
                    auto ids = m.triangles[i];
                    folds.push_back({uv[ids[j]], uv[ids[(j + 1) % 3]]});
                }
            }
        return !queue.empty();
    }
};
} // namespace

class ProjectionCache {
  public:
    TargetMesh source, flat;
    Basis basis;
    Index index;
    planar::Boundary mask;
    std::size_t ignored = 0;
    ProjectionCache(const TargetMesh& t, const ConformSettings& p)
        : source(t), index(p.preserve ? flat.mesh : source.mesh, p) {}
    bool matches(const TargetMesh& t, const ConformSettings& p) const {
        auto& s = index.settings;
        return s.selected == p.selected && s.align == p.align && s.smooth == p.smooth &&
               s.preserve == p.preserve && s.exact == p.exact && source.mesh == t.mesh &&
               (!p.selected || source.selected == t.selected);
    }
};
PatternResult conform(const planar::Boundary& input, const PanelPattern& options,
                      const TargetMesh& target, const ConformSettings& p, ProjectionReport& report,
                      std::size_t budget, Inspection* inspect,
                      std::shared_ptr<ProjectionCache>* cache) try {
    report = {};
    if (inspect)
        inspect->reset();
    if (options.path.enabled || p.subdivisions < 0 || p.subdivisions > 3 ||
        !(p.distance >= .1 && p.distance <= 100000 && std::abs(p.offset) <= 100000))
        return PatternError::invalid_target;
    if (!(p.tolerance >= .001 && p.tolerance <= 10000) || target.mesh.vertices.size() > 500000 ||
        target.mesh.triangles.size() > 250000 || target.selected.size() > 250000 ||
        (p.selected && target.selected.size() != target.mesh.triangles.size()) ||
        (p.preserve && !input.empty()))
        return PatternError::invalid_target;
    checkpoint(inspect);
    bool direct = input.empty();
    auto cfg = p;
    cfg.exact |= direct;
    auto prepared = cache ? *cache : nullptr;
    if (prepared && prepared->matches(target, cfg)) {
        report.reused = true;
        report.ignored = prepared->ignored;
        report.faces = prepared->index.faces.size();
    } else {
        prepared = std::make_shared<ProjectionCache>(target, cfg);
        if (p.preserve) {
            for (auto v : target.mesh.vertices)
                if (!(std::abs(v.x) <= 1e7 && std::abs(v.y) <= 1e7 && std::abs(v.z) <= 1e7))
                    return PatternError::invalid_target;
            prepared->flat = target;
            if (!prepared->basis.flatten(prepared->flat, target.mesh, p.selected, inspect))
                return PatternError::invalid_target;
        }
        if (!prepared->index.init(p.preserve ? prepared->flat : prepared->source, report, inspect))
            return PatternError::invalid_target;
        if (p.preserve) {
            size_t work = 32000000;
            if (!prepared->index.check_chart(report, inspect, work))
                return report.overlap_a ? PatternError::invalid_target : PatternError::work_limit;
            if (p.align && p.smooth) {
                auto& folded = prepared->index.folded;
                folded.reserve(prepared->basis.frames.size());
                for (auto& frame : prepared->basis.frames)
                    folded.push_back(frame.z);
            }
        }
        prepared->ignored = report.ignored;
        if (cfg.exact && !perimeter(prepared->index, prepared->mask, inspect))
            return PatternError::invalid_target;
        checkpoint(inspect);
        if (cache)
            *cache = prepared;
    }
    const auto& index = prepared->index;
    const auto& basis = prepared->basis;
    std::size_t queries = 32000000;
    planar::Boundary bounds;
    if (direct) {
        Box box;
        for (auto& ring : prepared->mask)
            for (auto a : ring)
                box.include({a.x, a.y, 0});
        double l = std::floor(box.x * 10) / 10, r = std::ceil(box.r * 10) / 10,
               b = std::floor(box.y * 10) / 10, t = std::ceil(box.t * 10) / 10;
        bounds = {{{l, b}, {r, b}, {r, t}, {l, t}}};
    }
    Inspection trace;
    if (inspect) {
        trace.execution = inspect->execution;
        trace.layer = inspect->layer;
        trace.cache = std::move(inspect->cache);
    }
    auto g = options;
    g.edges.smooth = g.edges.explicit_normals = false;
    if (cfg.exact) {
        g.clip_after = true;
        g.projection_mask = prepared->mask;
    }
    auto generated = generate_pattern(direct ? bounds : input, g, budget, &trace);
    if (inspect)
        inspect->cache = std::move(trace.cache);
    auto* flat = std::get_if<PatternGeometry>(&generated);
    if (!flat)
        return generated;
    PatternGeometry out;
    out.discarded_pieces = flat->discarded_pieces;
    out.reduced_edges = flat->reduced_edges;
    out.hard_edges = flat->hard_edges;

    std::size_t surface = 0, work = 16000000;
    for (auto& probe : trace.probes) {
        if (cancelled(inspect))
            return PatternError::cancelled;
        auto first = probe.first, end = probe.end;
        probe.first = probe.end = out.mesh.triangles.size();
        if (first == end)
            continue;
        const SurfaceRange* src = nullptr;
        if (surface < flat->surfaces.size() && flat->surfaces[surface].first_face == first)
            src = &flat->surfaces[surface++];
        // Bound both refinement scratch and final payload before creating child triangles.
        auto bytes = sizeof(Triangle) + 3 * sizeof(Point) + sizeof(std::uint8_t);
        if (src) {
            if (!src->materials.empty())
                bytes += sizeof(std::uint16_t);
            for (int i = 0; i < SurfaceSettings::channels; ++i)
                if (!src->map(i).triangles.empty())
                    bytes += sizeof(Triangle) + 3 * sizeof(Point);
        }
        if (end - first > budget / bytes)
            return PatternError::budget;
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
        if (!index.query(0, center, anchor, queries))
            return PatternError::work_limit;
        if (cfg.exact && anchor.id == SIZE_MAX) {
            center = part.vertices.front();
            center.z = 0;
            if (!index.query(0, center, anchor, queries))
                return PatternError::work_limit;
        }
        size_t samples = 0, fallbacks = 0;
        double residual = 0;
        auto mark_start = report.problem_folds.size();
        bool multiple = anchor.multiple;
        bool missing = anchor.id == SIZE_MAX, distant = !missing && std::abs(anchor.z) > p.distance;
        int levels = 0;
        SurfaceRange dst;
        std::vector<std::uint8_t> bits;
        if (!missing && !distant) {
            while (p.deform && levels < p.subdivisions) {
                if (part.triangles.size() > work)
                    return PatternError::work_limit;
                work -= part.triangles.size();
                if (p.adaptive) {
                    bool split = false;
                    for (auto tri : part.triangles) {
                        auto a = part.vertices[tri.back()];
                        for (auto k : tri) {
                            auto b = part.vertices[k];
                            Hit u, v, mid;
                            if (!index.query(0, a, u, queries) || !index.query(0, b, v, queries) ||
                                !index.query(0, mul(add(a, b), .5), mid, queries))
                                return PatternError::work_limit;
                            multiple |= u.multiple || v.multiple || mid.multiple;
                            if (u.id == SIZE_MAX || v.id == SIZE_MAX || mid.id == SIZE_MAX) {
                                missing = true;
                                break;
                            }
                            if (std::max({std::abs(u.z), std::abs(v.z), std::abs(mid.z)}) >
                                p.distance) {
                                distant = true;
                                break;
                            }
                            auto sample = [&](Hit h, Point pt) {
                                return basis.deform(pt, h, p.offset);
                            };
                            if (len(sub(sample(mid, mul(add(a, b), .5)),
                                        mul(add(sample(u, a), sample(v, b)), .5))) > p.tolerance) {
                                split = true;
                                break;
                            }
                            a = b;
                        }
                        if (split || missing || distant)
                            break;
                    }
                    if (!split)
                        break;
                }
                if (part.triangles.size() > budget / bytes / 4)
                    return PatternError::budget;
                refine(part);
                ++levels;
            }
            bits.assign(flat->visible.begin() + first, flat->visible.begin() + end);
            for (int i = 0; i < levels; ++i)
                split_edges(bits);
            if (src) {
                auto factor = std::size_t(1) << (levels * 2);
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

            if (p.deform)
                for (auto line : basis.folds) {
                    if (!work)
                        return PatternError::work_limit;
                    --work;
                    if (std::max(line.a.x, line.b.x) < lo.x ||
                        std::min(line.a.x, line.b.x) > hi.x ||
                        std::max(line.a.y, line.b.y) < lo.y || std::min(line.a.y, line.b.y) > hi.y)
                        continue;
                    cut_fold(part, dst, bits, line, budget / bytes, work, inspect);
                }
            auto n = anchor.normal;
            auto x = unit(Point{n.z, 0, -n.x}), y = cross(n, x);
            center.z = anchor.z;
            for (auto& v : part.vertices) {
                if (p.deform) {
                    Hit hit;
                    if (!index.query(0, v, hit, queries))
                        return PatternError::work_limit;
                    multiple |= hit.multiple;
                    if (hit.id == SIZE_MAX) {
                        missing = true;
                        break;
                    }
                    if (std::abs(hit.z) > p.distance) {
                        distant = true;
                        break;
                    }
                    bool fallback = false;
                    auto placed = basis.deform(v, hit, p.offset, &fallback);
                    if (hit.incident >= 2) {
                        ++samples;
                        fallbacks += fallback;
                        bool problem = fallback;
                        auto delta = sub(placed, basis.place({v.x, v.y, hit.z}, hit.id));
                        for (size_t j = 0; j < hit.incident; ++j) {
                            auto error =
                                dot(delta, basis.frames[hit.planes[j]].z) - (v.z + p.offset);
                            residual = std::max(residual, std::abs(error));
                            problem |= std::abs(error) > .001;
                        }
                        if (problem && p.diagnostics && report.problem_folds.size() < 512)
                            report.problem_folds.push_back(placed);
                    }
                    v = placed;
                } else {
                    v = add(add(center, mul(n, p.offset + v.z)),
                            add(mul(x, v.x - center.x), mul(y, v.y - center.y)));
                }
                if (!(std::abs(v.x) <= 1e7 && std::abs(v.y) <= 1e7 && std::abs(v.z) <= 1e7))
                    return PatternError::invalid_target;
            }
        }
        if (p.diagnostics && report.marks.size() < 2048) {
            Point base{center.x, center.y, 0};
            auto at = anchor.id == SIZE_MAX ? base : Point{center.x, center.y, anchor.z};
            report.marks.push_back({basis.place(base, anchor.id), basis.place(at, anchor.id),
                                    missing    ? Coverage::missed
                                    : distant  ? Coverage::distant
                                    : multiple ? Coverage::multiple
                                               : Coverage::placed});
        }
        report.multiple += multiple;
        if (missing || distant) {
            report.problem_folds.resize(mark_start);
            report.missed += missing;
            report.distant += distant;
            continue;
        }
        auto count = part.triangles.size();
        if (count > work)
            return PatternError::work_limit;
        work -= count;
        if (levels)
            ++report.refined;

        if (p.preserve && !p.deform)
            for (auto& v : part.vertices)
                v = basis.place(v, anchor.id);
        if (!valid_triangles(part))
            return PatternError::invalid_mesh;
        budget -= count * bytes;
        auto start = out.mesh.vertices.size();
        out.mesh.vertices.insert(out.mesh.vertices.end(), part.vertices.begin(),
                                 part.vertices.end());
        for (auto tri : part.triangles) {
            for (auto& v : tri)
                v += unsigned(start);
            out.mesh.triangles.push_back(tri);
        }
        out.visible.insert(out.visible.end(), bits.begin(), bits.end());
        if (src) {
            if (budget < sizeof(SurfaceRange))
                return PatternError::budget;
            budget -= sizeof(SurfaceRange);
            dst.first_face = probe.first;
            out.surfaces.push_back(std::move(dst));
        }
        PatternError failure = PatternError::budget;
        if (!detail::shade(out, probe.first, start, options.edges, budget, work, failure,
                           [&] { return cancelled(inspect); }))
            return failure;
        probe.end = out.mesh.triangles.size();
        probe.center = basis.place(add(center, mul(anchor.normal, p.offset)), anchor.id);
        report.corner_samples += samples;
        report.corner_fallbacks += fallbacks;
        report.max_corner_error_mm = std::max(report.max_corner_error_mm, residual);
        ++report.placed;
    }
    out.occupied_tiles = report.placed;
    if (surface != flat->surfaces.size())
        return PatternError::invalid_mesh;
    if (!report.placed)
        return PatternError::no_projection;
    if (inspect && inspect->capture) {
        inspect->probes = std::move(trace.probes);
        inspect->guides = std::move(trace.guides);
    }
    return out;
} catch (PatternError e) {
    return e;
} catch (const Interrupted&) {
    return PatternError::cancelled;
} catch (const std::bad_alloc&) {
    return PatternError::allocation;
}
} // namespace tectonkit
