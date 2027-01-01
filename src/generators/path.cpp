// SPDX-FileCopyrightText: 2026 Mohammadreza Mohseni
// SPDX-License-Identifier: Apache-2.0
// TECTON KIT | Original author: Mohammadreza Mohseni
// https://github.com/mohsenicreative/TECTON-KIT

#include "jobs.hpp"
#include <algorithm>
#include <cmath>
#include <map>
#include <numbers>
#include <tectonkit/generators/execution.hpp>
#include <tectonkit/generators/inspection.hpp>
#include <tuple>

namespace tectonkit {
namespace {
using planar::Point2;
using planar::Ring;
constexpr std::size_t limit = 2048;
Point2 add(Point2 a, Point2 b) { return {a.x + b.x, a.y + b.y}; }
Point2 sub(Point2 a, Point2 b) { return {a.x - b.x, a.y - b.y}; }
Point2 mul(Point2 a, double k) { return {a.x * k, a.y * k}; }
double dot(Point2 a, Point2 b) { return a.x * b.x + a.y * b.y; }
double cross(Point2 a, Point2 b) { return a.x * b.y - a.y * b.x; }
double length2(Point2 a) { return std::hypot(a.x, a.y); }
Point2 unit(Point2 a) { return mul(a, 1 / length2(a)); }
Point2 right(Point2 a) { return {a.y, -a.x}; }
Point2 mix(Point2 a, Point2 b, double t) { return add(a, mul(sub(b, a), t)); }
Point mix(Point a, Point b, double t) {
    return {std::lerp(a.x, b.x, t), std::lerp(a.y, b.y, t), std::lerp(a.z, b.z, t)};
}
bool bounded(Point2 p) { return std::abs(p.x) <= 100000 && std::abs(p.y) <= 100000; }
bool flatten(Ring& points, Point2 b, Point2 c, Point2 d, double tolerance, int depth) {
    if (points.size() >= limit)
        return false;
    auto a = points.back(), axis = sub(d, a);
    auto distance = [&](Point2 q) {
        auto delta = sub(q, a);
        double t =
            dot(axis, axis) > 0 ? std::clamp(dot(delta, axis) / dot(axis, axis), 0., 1.) : 0.;
        return length2(sub(delta, mul(axis, t)));
    };
    if (std::max(distance(b), distance(c)) <= tolerance && length2(axis) > 1e-6) {
        points.push_back(d);
        return true;
    }
    if (depth >= 16)
        return false;
    auto ab = mix(a, b, .5), bc = mix(b, c, .5), cd = mix(c, d, .5);
    auto abc = mix(ab, bc, .5), bcd = mix(bc, cd, .5);
    return flatten(points, ab, abc, mix(abc, bcd, .5), tolerance, depth + 1) &&
           flatten(points, bcd, cd, d, tolerance, depth + 1);
}
bool intersects(Point2 a, Point2 b, Point2 c, Point2 d) {
    auto apart = [](double x, double y, double z, double w) {
        return std::max(x, y) < std::min(z, w) || std::max(z, w) < std::min(x, y);
    };
    if (apart(a.x, b.x, c.x, d.x) || apart(a.y, b.y, c.y, d.y))
        return false;
    auto side = [](Point2 p, Point2 q, Point2 r) { return cross(sub(q, p), sub(r, p)); };
    return side(a, b, c) * side(a, b, d) <= 0 && side(c, d, a) * side(c, d, b) <= 0;
}
std::size_t segment(const Route& r, double u) {
    auto it = std::upper_bound(r.stations.begin(), r.stations.end(), u,
                               [](double v, const Route::Station& s) { return v < s.u; });
    return std::size_t(std::clamp(it, r.stations.begin() + 1, r.stations.end() - 1) -
                       r.stations.begin() - 1);
}
} // namespace
bool PathSettings::valid() const noexcept {
    return height >= .1 && height <= 100000 && std::abs(offset) <= 100000 && seam >= 0 &&
           seam <= 100 && radius >= .1 && radius <= 10000 && tolerance >= .01 && tolerance <= 100 &&
           alignment >= Alignment::center && alignment <= Alignment::right && join >= Join::miter &&
           join <= Join::round && bend >= Bend::flexible && bend <= Bend::chord &&
           split_angle >= 1 && split_angle <= 170 &&
           (corner_gap == 0 || (corner_gap >= .1 && corner_gap <= 10000));
}
bool append_cubic(Ring& points, Point2 b, Point2 c, Point2 d, double tolerance) {
    if (points.empty() || !bounded(points.back()) || !bounded(b) || !bounded(c) || !bounded(d) ||
        !(tolerance >= .01 && tolerance <= 100))
        return false;
    auto before = points.size();
    if (flatten(points, b, c, d, tolerance, 0))
        return true;
    points.resize(before);
    return false;
}
std::optional<Route> build_route(Ring points, const PathSettings& settings, double thickness,
                                 double joint) {
    bool loop = settings.closed;
    auto n = points.size();
    if (n < (loop ? 3u : 2u) || n > limit || !settings.valid() ||
        !(thickness > 0 && thickness <= 10000 && joint > 0 && joint <= 10000))
        return {};
    if (settings.reverse)
        std::reverse(points.begin() + (loop ? 1 : 0), points.end());
    for (std::size_t i = 0; i < n; ++i)
        if (!bounded(points[i]) ||
            ((i || loop) && length2(sub(points[i], points[(i + n - 1) % n])) < .0001))
            return {};
    Ring path;
    for (std::size_t i = 0; i < n; ++i) {
        auto p = points[i];
        if (!loop && (i == 0 || i + 1 == n)) {
            path.push_back(p);
            continue;
        }
        auto a = sub(p, points[(i + n - 1) % n]), b = sub(points[(i + 1) % n], p);
        auto t = unit(a), v = unit(b);
        double angle = std::atan2(cross(t, v), dot(t, v));
        if (std::abs(angle) > std::numbers::pi * .96)
            return {};
        if (settings.join == Join::miter || std::abs(angle) < std::numbers::pi / 12) {
            path.push_back(p);
            continue;
        }
        double tanHalf = std::tan(std::abs(angle) / 2);
        const double trim =
            std::min(.45 * std::min(length2(a), length2(b)),
                     settings.radius * (settings.join == Join::round ? tanHalf : 1));
        auto start = sub(p, mul(t, trim)), end = add(p, mul(v, trim));
        path.push_back(start);
        if (settings.join == Join::round) {
            double radius = trim / tanHalf;
            auto center = sub(start, mul(right(t), std::copysign(radius, angle)));
            auto arm = sub(start, center);
            auto step = 2 * std::acos(std::clamp(1 - settings.tolerance / radius, 0., 1.));
            auto count = std::max(2, int(std::ceil(std::abs(angle) / step)));
            if (path.size() + count > limit)
                return {};
            for (int k = 1; k < count; ++k) {
                double u = angle * k / count;
                path.push_back(add(center, {arm.x * std::cos(u) - arm.y * std::sin(u),
                                            arm.y * std::cos(u) + arm.x * std::sin(u)}));
            }
        }
        path.push_back(end);
        if (path.size() > limit)
            return {};
    }
    n = path.size();
    if (n > limit)
        return {};
    if (loop)
        path.push_back(path.front());
    Route route;
    route.closed = loop;
    route.unwrapped = settings.unwrapped;
    route.shift = settings.offset - (settings.alignment == Alignment::center ? .5
                                     : settings.alignment == Alignment::left ? 1.
                                                                             : 0.) *
                                        thickness;
    route.seam_gap = loop ? joint : 0;
    for (std::size_t i = 0; i + 1 < path.size(); ++i) {
        for (std::size_t j = 0; j + 1 < i; ++j) {
            if (loop && j == 0 && i + 2 == path.size())
                continue;
            if (intersects(path[j], path[j + 1], path[i], path[i + 1]))
                return {};
        }
        auto t = unit(sub(path[i + 1], path[i]));
        auto prev = i      ? unit(sub(path[i], path[i - 1]))
                    : loop ? unit(sub(path[0], path[n - 1]))
                           : t;
        double den = 1 + dot(prev, t);
        if (!(den > .007))
            return {};
        route.stations.push_back({path[i], mul(right(add(prev, t)), 1 / den), route.length});
        route.length += length2(sub(path[i + 1], path[i]));
    }
    if (!(route.length <= 100000 && route.length - route.seam_gap >= .1))
        return {};
    auto last = loop ? route.stations.front().normal : right(unit(sub(path.back(), path[n - 2])));
    route.stations.push_back({path.back(), last, route.length});
    if (loop && settings.seam > 0 && settings.seam < 100) {
        double u = route.length * settings.seam / 100;
        auto i = segment(route, u);
        auto a = route.stations[i], b = route.stations[i + 1];
        double t = (u - a.u) / (b.u - a.u);
        Route::Station start{mix(a.p, b.p, t), mix(a.normal, b.normal, t), 0};
        std::vector<Route::Station> shifted{start};
        for (std::size_t k = 1; k <= n; ++k) {
            auto s = route.stations[(i + k) % n];
            s.u += s.u < u ? route.length - u : -u;
            if (s.u > .000001 && s.u < route.length - .000001)
                shifted.push_back(s);
        }
        start.u = route.length;
        shifted.push_back(start);
        route.stations = std::move(shifted);
    }
    route.width = std::round((route.length - route.seam_gap) * 10) / 10;
    // U is the quantized development coordinate. The physical seam is centered on station zero.
    for (auto& station : route.stations)
        station.u =
            (station.u - route.seam_gap * .5) * route.width / (route.length - route.seam_gap);
    if (settings.split_corners) {
        const auto& stations = route.stations;
        const auto lastIndex = stations.size() - 1;
        const double scale = route.width / (route.length - route.seam_gap);
        std::vector<std::array<double, 2>> intervals;
        auto reserve = [&](double center, double half) {
            double a = std::max(0., center - half), b = std::min(route.width, center + half);
            if (b - a > 1e-7)
                intervals.push_back({a, b});
        };
        for (std::size_t i = 0; i < lastIndex; ++i) {
            if (!loop && i == 0)
                continue;
            auto incoming =
                unit(sub(stations[i ? i : lastIndex].p, stations[i ? i - 1 : lastIndex - 1].p));
            auto outgoing = unit(sub(stations[i + 1].p, stations[i].p));
            double turn = std::atan2(cross(incoming, outgoing), dot(incoming, outgoing));
            if (std::abs(turn) * 180 / std::numbers::pi + 1e-8 < settings.split_angle)
                continue;
            double half = (settings.corner_gap > 0 ? settings.corner_gap : joint) * .5;
            // Flat square ends meet at the inside face first. Reserve the nominal
            // inside depth and project the requested gap onto the angle bisector.
            if (settings.bend != Bend::flexible) {
                double inside = std::max(0., turn > 0 ? -route.shift : route.shift + thickness);
                half = inside * std::tan(std::abs(turn) * .5) + half / std::cos(turn * .5);
            }
            double center = stations[i].u;
            reserve(center, half * scale);
            // A corner can straddle the seam even when the seam is not at a knot.
            if (loop) {
                reserve(center + route.length * scale, half * scale);
                reserve(center - route.length * scale, half * scale);
            }
        }
        std::sort(intervals.begin(), intervals.end());
        for (auto [a, b] : intervals) {
            if (!route.joints.empty() && a <= route.joints.back()[1] + 1e-7)
                route.joints.back()[1] = std::max(route.joints.back()[1], b);
            else
                route.joints.push_back({a, b});
        }
    }
    if (!route.fits(0, thickness))
        return {};
    return route;
}
bool Route::fits(double low, double high) const noexcept {
    for (std::size_t i = 1; i < stations.size(); ++i) {
        auto a = stations[i - 1], b = stations[i];
        auto delta = sub(b.p, a.p);
        for (double z : {low + shift, high + shift})
            if (!(dot(delta, add(delta, mul(sub(b.normal, a.normal), z))) >
                  dot(delta, delta) * 1e-5))
                return false;
    }
    return true;
}
namespace {
double wrap(const Route& r, double u) {
    if (!r.closed)
        return u;
    double start = r.stations.front().u, end = r.stations.back().u;
    if (u >= start && u < end)
        return u;
    double offset = std::fmod(u - start, end - start);
    return (offset < 0 ? end : start) + offset;
}
} // namespace
Point Route::map(Point p) const noexcept {
    p.x = wrap(*this, p.x);
    auto i = segment(*this, p.x);
    auto a = stations[i], b = stations[i + 1];
    double t = (p.x - a.u) / (b.u - a.u);
    auto q =
        add(mix(a.p, b.p, t), mul(mix(a.normal, b.normal, std::clamp(t, 0., 1.)), shift + p.z));
    return {q.x, q.y, p.y};
}
Point2 Route::tangent(double u) const noexcept {
    auto i = segment(*this, wrap(*this, u));
    return unit(sub(stations[i + 1].p, stations[i].p));
}
Point Route::project(Point p) const noexcept {
    double best = 1e100;
    Point result{};
    for (std::size_t i = 1; i < stations.size(); ++i) {
        auto a = stations[i - 1], b = stations[i];
        auto delta = sub(b.p, a.p);
        auto r = sub({p.x, p.y}, a.p);
        double t = std::clamp(dot(delta, r) / dot(delta, delta), 0., 1.);
        auto d = sub(r, mul(delta, t));
        if (dot(d, d) < best) {
            best = dot(d, d);
            result = {std::lerp(a.u, b.u, t), p.z, dot(d, right(unit(delta))) - shift};
        }
    }
    return result;
}

namespace {
// A cross section on a source edge has the same index on both incident faces.
// Chart seams remain independent by keying map vertices separately.
struct Cut {
    int a, b;
    std::size_t station;
    unsigned mask;
};
using Key = std::tuple<unsigned, unsigned, std::size_t>;
// One orthogonal frame per candidate and uninterrupted run. A hole does
// not change the orientation of the rest of the panel on the same run.
struct FlatFrame {
    double low = 1e30, high = -1e30;
    Point2 origin{}, axis{}, normal{};
    double factor = 1;
    bool fit(const Route& route, Bend mode) {
        auto centerline = [&](double u) {
            auto p = route.map({u, 0, -route.shift});
            return Point2{p.x, p.y};
        };
        double mid = (low + high) * .5;
        origin = centerline(mid);
        axis = route.tangent(mid);
        // At an exact knot the angle bisector is independent of travel direction.
        auto index = segment(route, mid);
        if (index && std::abs(route.stations[index].u - mid) < 1e-8) {
            auto n = unit(route.stations[index].normal);
            axis = {-n.y, n.x};
        }
        if (mode == Bend::chord && high - low > 1e-8) {
            auto a = centerline(low), b = centerline(high);
            auto delta = sub(b, a);
            factor = length2(delta) / (high - low);
            if (!(factor > 1e-6))
                return false;
            origin = mix(a, b, .5);
            axis = unit(delta);
        }
        normal = right(axis);
        return true;
    }
    Point place(Point p, double shift) const {
        auto q = add(origin,
                     add(mul(axis, (p.x - (low + high) * .5) * factor), mul(normal, p.z + shift)));
        return {q.x, q.y, p.y};
    }
};
struct Sweep {
    const Route& route;
    Bend bend;
    const PatternGeometry& flat;
    PatternGeometry& out;
    std::size_t budget, work = 16000000;
    PatternError failure = PatternError::budget;
    Inspection* inspection = nullptr;
    bool stopped() {
        if (!cancelled(inspection))
            return false;
        failure = PatternError::cancelled;
        return true;
    }
    bool charge(std::size_t bytes) {
        if (bytes > budget)
            return false;
        budget -= bytes;
        return true;
    }
    bool panel(Probe& probe, const SurfaceRange* source, const EdgeSettings& edges) {
        const auto first = out.mesh.triangles.size(), start = out.mesh.vertices.size();
        std::map<std::size_t, FlatFrame> frames;
        auto run = [&](double u) {
            return std::size_t(std::partition_point(route.joints.begin(), route.joints.end(),
                                                    [u](auto& b) { return b[1] <= u + 1e-7; }) -
                               route.joints.begin());
        };
        if (bend != Bend::flexible) {
            if (probe.end - probe.first > work) {
                failure = PatternError::work_limit;
                return false;
            }
            work -= probe.end - probe.first;
            for (auto i = probe.first; i < probe.end; ++i) {
                if (i % 256 == 0 && stopped())
                    return false;
                auto tri = flat.mesh.triangles[i];
                auto key = run(flat.mesh.vertices[tri[0]].x);
                auto& frame = frames[key];
                for (auto v : tri) {
                    double u = flat.mesh.vertices[v].x;
                    if (run(u) != key) {
                        failure = PatternError::invalid_path;
                        return false;
                    }
                    frame.low = std::min(frame.low, u);
                    frame.high = std::max(frame.high, u);
                }
            }
            for (auto& entry : frames)
                if (!entry.second.fit(route, bend)) {
                    failure = PatternError::invalid_path;
                    return false;
                }
        }
        std::map<Key, unsigned> ids;
        std::array<std::map<Key, unsigned>, SurfaceSettings::channels> maps;
        SurfaceRange* target = nullptr;
        if (source) {
            if (!charge(sizeof(SurfaceRange)))
                return false;
            target = &out.surfaces.emplace_back();
            target->first_face = first;
        }
        for (auto f = probe.first; f < probe.end; ++f) {
            auto tri = flat.mesh.triangles[f];
            auto x = [&](int i) { return flat.mesh.vertices[tri[i]].x; };
            double low = std::min({x(0), x(1), x(2)}), high = std::max({x(0), x(1), x(2)});
            auto* frame = bend == Bend::flexible ? nullptr : &frames.at(run(low));
            auto begin = frame ? std::size_t(0) : segment(route, low),
                 end = frame ? std::size_t(0) : segment(route, high);
            // Only stations strictly inside this triangle split it.
            if (end > begin && route.stations[end].u >= high - 1e-8)
                --end;
            if (begin < end && route.stations[begin + 1].u <= low + 1e-8)
                ++begin;
            for (auto span = begin; span <= end; ++span) {
                if (work % 256 == 0 && stopped())
                    return false;
                if (!work) {
                    failure = PatternError::work_limit;
                    return false;
                }
                --work;
                double lo = span == begin ? low : route.stations[span].u;
                double hi = span == end ? high : route.stations[span + 1].u;
                std::array<Cut, 9> polygon{};
                int n = 0;
                for (int a = 0; a < 3; ++a) {
                    int b = (a + 1) % 3;
                    auto visible = unsigned(flat.visible[f]);
                    if (x(a) >= lo - 1e-8 && x(a) <= hi + 1e-8)
                        polygon[n++] = {a, a, 0, visible & ((1u << a) | (1u << ((a + 2) % 3)))};
                    auto slice = [&](std::size_t k) {
                        auto u = route.stations[k].u;
                        if (u > std::min(x(a), x(b)) + 1e-8 && u < std::max(x(a), x(b)) - 1e-8)
                            polygon[n++] = {a, b, k, visible & (1u << a)};
                    };
                    if (x(a) < x(b)) {
                        if (span > begin)
                            slice(span);
                        if (span < end)
                            slice(span + 1);
                    } else {
                        if (span < end)
                            slice(span + 1);
                        if (span > begin)
                            slice(span);
                    }
                }
                if (n < 3) {
                    failure = PatternError::invalid_mesh;
                    return false;
                }
                std::array<unsigned, 9> indices{};
                std::array<std::array<unsigned, 9>, SurfaceSettings::channels> textures{};
                for (int i = 0; i < n; ++i) {
                    auto [a, b, k, mask] = polygon[i];
                    if (tri[a] > tri[b])
                        std::swap(a, b);
                    double t = a == b ? 0 : (route.stations[k].u - x(a)) / (x(b) - x(a));
                    auto [it, created] =
                        ids.try_emplace({tri[a], tri[b], k}, unsigned(out.mesh.vertices.size()));
                    indices[i] = it->second;
                    if (created) {
                        if (!charge(sizeof(Point)))
                            return false;
                        auto p = mix(flat.mesh.vertices[tri[a]], flat.mesh.vertices[tri[b]], t);
                        if (k)
                            p.x = route.stations[k].u;
                        auto q = frame ? frame->place(p, route.shift) : route.map(p);
                        if (!(std::abs(q.x) <= 1e7 && std::abs(q.y) <= 1e7 &&
                              std::abs(q.z) <= 1e7)) {
                            failure = PatternError::invalid_path;
                            return false;
                        }
                        out.mesh.vertices.push_back(q);
                    }
                    if (source)
                        for (int ch = 0; ch < SurfaceSettings::channels; ++ch) {
                            auto& uv = source->map(ch);
                            if (uv.triangles.empty())
                                continue;
                            auto face = uv.triangles[f - source->first_face];
                            auto& dest = target->map(ch);
                            auto [item, fresh] = maps[ch].try_emplace(
                                {face[a], face[b], indices[i]}, unsigned(dest.vertices.size()));
                            textures[ch][i] = item->second;
                            if (fresh) {
                                if (!charge(sizeof(Point)))
                                    return false;
                                dest.vertices.push_back(
                                    mix(uv.vertices[face[a]], uv.vertices[face[b]], t));
                            }
                        }
                }
                for (int j = 1; j + 1 < n; ++j) {
                    if (!charge(sizeof(Triangle) + 1))
                        return false;
                    out.mesh.triangles.push_back({indices[0], indices[j], indices[j + 1]});
                    auto visible = [&](int a, int b) {
                        return (polygon[a].mask & polygon[b].mask) != 0;
                    };
                    unsigned mask = (j == 1 && visible(0, j) ? 1u : 0u) |
                                    (visible(j, j + 1) ? 2u : 0u) |
                                    (j + 2 == n && visible(j + 1, 0) ? 4u : 0u);
                    out.visible.push_back(static_cast<std::uint8_t>(mask));
                    if (!source)
                        continue;
                    if (!source->materials.empty()) {
                        if (!charge(sizeof(std::uint16_t)))
                            return false;
                        target->materials.push_back(source->materials[f - source->first_face]);
                    }
                    for (int ch = 0; ch < SurfaceSettings::channels; ++ch)
                        if (!source->map(ch).triangles.empty()) {
                            if (!charge(sizeof(Triangle)))
                                return false;
                            auto& tx = textures[ch];
                            target->map(ch).triangles.push_back({tx[0], tx[j], tx[j + 1]});
                        }
                }
            }
        }
        probe.first = first;
        probe.end = out.mesh.triangles.size();
        return detail::shade(out, first, start, edges, budget, work, failure,
                             [&] { return stopped(); });
    }
};
} // namespace
class SweepCache {
  public:
    struct Panel {
        std::weak_ptr<const void> source;
        PatternGeometry geometryResult;
        size_t budget, work;
        size_t bytes() const { return sizeof(Panel) + 32 + detail::panel_bytes(geometryResult); }
    };
    std::shared_ptr<const Route> route;
    Bend bend;
    EdgeSettings edges;
    std::vector<std::shared_ptr<const Panel>> panels;
};
PatternResult generate_path(const planar::Boundary& input, const PanelPattern& options,
                            std::size_t budget, Inspection* inspect) try {
    if (input.size() != 1 || input[0].size() > limit)
        return PatternError::invalid_path;
    auto built = build_route(input[0], options.path, options.thickness_mm, options.gap_mm);
    if (!built)
        return PatternError::invalid_path;
    auto* run = inspect ? inspect->execution : nullptr;
    auto previous = run ? std::move(run->sweeps) : nullptr;
    auto route = std::make_shared<Route>(std::move(*built));
    PanelPattern g = options;
    g.path.enabled = false;
    g.edges.smooth = false;
    g.edges.explicit_normals = false;
    g.stack.route = route;
    bool wrapGuide = false;
    std::size_t work = 8388608;
    for (auto& row : g.stack.rows) {
        if (!row.enabled() || row.world || !route->unwrapped ||
            (row.kind != SourceKind::pivot && row.kind != SourceKind::spline))
            continue;
        auto& frame = g.stack.surface;
        auto unwrap = [&](Point p) { return frame.apply(route->project(frame.local(p))); };
        if (route->closed)
            row.period = route->stations.back().u - route->stations.front().u;
        if (inspect && row.id == inspect->layer)
            wrapGuide = true;
        for (auto& s : row.guides) {
            if (work < 2 * route->stations.size())
                return PatternError::work_limit;
            work -= 2 * route->stations.size();
            s = {unwrap(s.a), unwrap(s.b)};
        }
    }
    // The seam reserves one joint. Trim transformed loop panels before sweeping.
    if (route->closed || !route->joints.empty())
        g.clip_after = true;
    auto width = route->width, height = options.path.height;
    Inspection trace;
    if (inspect) {
        trace.execution = inspect->execution;
        trace.layer = inspect->layer;
        trace.cache = std::move(inspect->cache);
    }
    auto source =
        generate_pattern({{{0, 0}, {width, 0}, {width, height}, {0, height}}}, g, budget, &trace);
    if (inspect)
        inspect->cache = std::move(trace.cache);
    auto* flat = std::get_if<PatternGeometry>(&source);
    auto publish = [&] {
        if (!inspect || !inspect->capture)
            return;
        for (auto& probe : trace.probes)
            probe.center = route->map(probe.center);
        if (wrapGuide)
            for (auto& line : trace.guides)
                line = {route->map(line.a), route->map(line.b)};
        auto seam = route->map({0, 0, 0});
        trace.guides.push_back({seam, {seam.x, seam.y, height}});
        inspect->guides = std::move(trace.guides);
        inspect->probes = std::move(trace.probes);
    };
    if (!flat) {
        if (auto* error = std::get_if<PatternError>(&source);
            error && *error == PatternError::empty)
            publish();
        return source;
    }
    double low = 1e30, high = -low;
    size_t scanned = 0;
    for (auto p : flat->mesh.vertices) {
        if (scanned++ % 4096 == 0 && cancelled(inspect))
            return PatternError::cancelled;
        low = std::min(low, p.z);
        high = std::max(high, p.z);
    }
    if (!route->fits(low, high))
        return PatternError::invalid_path;
    PatternGeometry result;
    result.path_length = route->length;
    result.joint_bands = route->joints.size();
    result.occupied_tiles = flat->occupied_tiles;
    result.discarded_pieces = flat->discarded_pieces;
    result.hard_edges = flat->hard_edges;
    result.reduced_edges = flat->reduced_edges;
    // Flat piece identity includes the input geometry, UVs and material choices.
    // A route edit or a shading change also invalidates the swept output.
    if (previous && (*previous->route != *route || previous->bend != options.path.bend ||
                     previous->edges != options.edges))
        previous.reset();
    std::shared_ptr<SweepCache> next;
    if (run && run->cache && run->stats.retained && !run->stats.sampled) {
        auto base = sizeof(SweepCache) + 32 + sizeof(Route) + 32 +
                    route->stations.capacity() * sizeof(Route::Station) +
                    route->joints.capacity() * sizeof(route->joints[0]);
        if (base + trace.probes.size() * sizeof(std::shared_ptr<const SweepCache::Panel>) <=
            run->cache_limit - run->stats.retained) {
            next = std::make_shared<SweepCache>();
            next->route = route;
            next->bend = options.path.bend;
            next->edges = options.edges;
            next->panels.resize(trace.probes.size());
            run->stats.retained += base + next->panels.capacity() * sizeof(next->panels[0]);
        }
    }
    Sweep sweep{*route, options.path.bend, *flat, result, budget};
    sweep.inspection = inspect;
    std::size_t index = 0;
    for (auto& probe : trace.probes) {
        if (cancelled(inspect))
            return PatternError::cancelled;
        if (probe.first == probe.end) {
            probe.first = probe.end = result.mesh.triangles.size();
            continue;
        }
        const SurfaceRange* data = nullptr;
        if (index < flat->surfaces.size() && flat->surfaces[index].first_face == probe.first)
            data = &flat->surfaces[index++];
        const auto slot = static_cast<size_t>(&probe - trace.probes.data());
        auto token = next ? detail::panel_token(*run, slot) : nullptr;
        if (!token || run->cache_limit - run->stats.retained < sizeof(SweepCache::Panel)) {
            if (!sweep.panel(probe, data, options.edges))
                return sweep.failure;
            continue;
        }
        std::shared_ptr<const SweepCache::Panel> panel;
        if (previous && slot < previous->panels.size()) {
            const auto& old = previous->panels[slot];
            if (old && old->source.lock() == token) {
                if (old->budget > sweep.budget)
                    return PatternError::budget;
                if (old->work > sweep.work)
                    return PatternError::work_limit;
                sweep.budget -= old->budget;
                sweep.work -= old->work;
                panel = old;
                ++run->stats.sweeps_reused;
            }
        }
        if (!panel) {
            auto fresh = std::make_shared<SweepCache::Panel>();
            fresh->source = token;
            Sweep local{*route,       options.path.bend, *flat, fresh->geometryResult,
                        sweep.budget, sweep.work};
            local.inspection = inspect;
            if (!local.panel(probe, data, options.edges))
                return local.failure;
            fresh->budget = sweep.budget - local.budget;
            fresh->work = sweep.work - local.work;
            sweep.budget = local.budget;
            sweep.work = local.work;
            panel = std::move(fresh);
        }
        probe.first = result.mesh.triangles.size();
        detail::merge_panel(result, panel->geometryResult);
        probe.end = result.mesh.triangles.size();
        auto cost = panel->bytes();
        if (cost <= run->cache_limit - run->stats.retained) {
            next->panels[slot] = std::move(panel);
            run->stats.retained += cost;
        }
    }
    if (index != flat->surfaces.size() || !valid_triangles(result.mesh))
        return PatternError::invalid_mesh;
    if (run)
        run->sweeps = std::move(next);
    publish();
    return result;
} catch (const std::bad_alloc&) {
    return PatternError::allocation;
}
} // namespace tectonkit
