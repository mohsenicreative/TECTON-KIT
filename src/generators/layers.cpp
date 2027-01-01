// SPDX-FileCopyrightText: 2026 Mohammadreza Mohseni
// SPDX-License-Identifier: Apache-2.0
// TECTON KIT | Original author: Mohammadreza Mohseni
// https://github.com/mohsenicreative/TECTON-KIT

#include "jobs.hpp"
#include <algorithm>
#include <cmath>
#include <numbers>
#include <tectonkit/generators/inspection.hpp>

namespace tectonkit {
namespace {
double bilinear(const GrayField& image, double u, double v) {
    const double x = std::clamp(u, 0., 1.) * static_cast<double>(image.width - 1);
    const double y = (1 - std::clamp(v, 0., 1.)) * static_cast<double>(image.height - 1);
    const auto i = static_cast<std::size_t>(x), j = static_cast<std::size_t>(y);
    auto line = [&](std::size_t row) {
        auto first = row * image.width;
        return std::lerp(double(image.pixels[first + i]),
                         double(image.pixels[first + std::min(i + 1, image.width - 1)]),
                         x - double(i));
    };
    return std::lerp(line(j), line(std::min(j + 1, image.height - 1)), y - double(j)) / 255.;
}
} // namespace
double GrayField::sample(double u, double v) const noexcept {
    return pixels.empty() ? 0 : bilinear(*this, u, v);
}

namespace {
Point add(Point a, Point b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
Point mul(Point a, double k) { return {a.x * k, a.y * k, a.z * k}; }
Point diff(Point a, Point b) { return add(a, mul(b, -1)); }
double dot(Point a, Point b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
Point cross(Point a, Point b) {
    return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x};
}
Point linear(const Frame& f, Point p) {
    return add(add(mul(f.x, p.x), mul(f.y, p.y)), mul(f.z, p.z));
}
double determinant(const Frame& f) { return dot(f.x, cross(f.y, f.z)); }
Point inverse(const Frame& f, Point p) {
    return mul({dot(p, cross(f.y, f.z)), dot(p, cross(f.z, f.x)), dot(p, cross(f.x, f.y))},
               1 / determinant(f));
}
bool within(Point p, double lo, double hi) {
    return p.x >= lo && p.x <= hi && p.y >= lo && p.y <= hi && p.z >= lo && p.z <= hi;
}
bool bounded(Point p) { return within(p, -1e7, 1e7); }
Point project(Projection axes, Point p) {
    switch (axes) {
    case Projection::xy:
        return {p.x, p.y, 0};
    case Projection::yz:
        return {p.y, p.z, 0};
    case Projection::zx:
        return {p.z, p.x, 0};
    default:
        return p;
    }
}
// SplitMix64 finalizer. Keep chance, source and selection on independent streams.
std::uint64_t mix(std::uint64_t v) {
    v = (v ^ (v >> 30)) * 0xbf58476d1ce4e5b9ULL;
    v = (v ^ (v >> 27)) * 0x94d049bb133111ebULL;
    return v ^ (v >> 31);
}
double noise(const Layer& l, PanelKey key, unsigned stream) {
    auto v = mix(std::uint64_t(l.seed) * 128 + std::uint64_t(l.id) * 4 + stream);
    return double(mix(mix(v ^ std::uint64_t(key.row)) ^ std::uint64_t(key.column)) >> 11) * 0x1p-53;
}
double uv(double v, double low, double high) {
    return high - low > 1e-9 ? (v - low) / (high - low) : 0.5;
}
// Keep the sampling footprint and invalidation coordinates identical.
detail::FieldRegion image_bounds(const Layer& l, const Frame& surface, planar::Point2 lo,
                                 planar::Point2 hi) {
    Point a{1e30, 1e30, 0}, b = mul(a, -1);
    for (double x : {lo.x, hi.x})
        for (double y : {lo.y, hi.y}) {
            Point p{x, y, 0};
            auto q = project(l.projection, l.world ? surface.apply(p) : p);
            a.x = std::min(q.x, a.x);
            a.y = std::min(q.y, a.y);
            b.x = std::max(q.x, b.x);
            b.y = std::max(q.y, b.y);
        }
    return {a, b, l.projection, l.world};
}
double weight(const Layer& l, const Frame& surface, Point center, PanelKey key, planar::Point2 lo,
              planar::Point2 hi, DistanceCache* cache) {
    auto projected = [&](Point p) { return project(l.projection, l.world ? surface.apply(p) : p); };
    const auto p = projected(center);
    switch (l.kind) {
    case SourceKind::uniform:
        return l.level * 0.01;
    case SourceKind::random:
        return noise(l, key, 1);
    case SourceKind::grid: {
        auto wave = [&](double d) {
            return 1 - 2 * std::abs(std::remainder(d, l.radius)) / l.radius;
        };
        return wave(p.x) * wave(p.y) * wave(p.z);
    }
    case SourceKind::camera: {
        double depth = dot(diff(surface.apply(center), l.eye), l.forward) /
                       std::sqrt(dot(l.forward, l.forward));
        return depth < 0 ? 0 : std::max(0., 1 - depth / l.radius);
    }
    case SourceKind::image: {
        auto box = image_bounds(l, surface, lo, hi);
        return l.image.sample(uv(p.x, box.low.x, box.high.x), uv(p.y, box.low.y, box.high.y));
    }
    default: {
        auto guide = [&](Point q) {
            return project(l.projection, l.world ? q : inverse(surface, diff(q, surface.origin)));
        };
        auto* entry = cache ? &cache->entries[l.id - 1] : nullptr;
        const std::array<double, 3> location{p.x, p.y, p.z};
        if (entry) {
            if (auto found = entry->distances.find(location); found != entry->distances.end()) {
                ++cache->hits;
                return std::max(0., 1 - found->second / l.radius);
            }
            ++cache->misses;
        }
        double best = 1e100;
        for (auto s : l.guides) {
            auto a = guide(s.a), d = diff(guide(s.b), a), r = diff(p, a);
            auto consider = [&] {
                const auto dd = dot(d, d);
                auto delta = diff(r, mul(d, dd > 0 ? std::clamp(dot(r, d) / dd, 0., 1.) : 0));
                best = std::min(best, dot(delta, delta));
            };
            if (l.period > 0 && l.projection != Projection::yz) {
                auto along = [&](Point& value) -> double& {
                    return l.projection == Projection::zx ? value.y : value.x;
                };
                along(d) = std::remainder(along(d), l.period);
                along(r) = std::remainder(along(r), l.period);
                consider();
                along(r) += l.period;
                consider();
                along(r) -= 2 * l.period;
            }
            consider();
        }
        double distance = std::sqrt(best);
        if (entry && entry->distances.size() < 8192)
            entry->distances.emplace(location, distance);
        return std::max(0., 1 - distance / l.radius);
    }
    }
}
void compose(Frame& pose, const Layer& l, double w, const Frame& surface) {
    auto radians = mul(l.turn, w * std::numbers::pi / 180);
    auto scale = add({1, 1, 1}, mul(l.scale, w * 0.01));
    auto rotate = [](double& a, double& b, double angle) {
        const double c = std::cos(angle), s = std::sin(angle), x = c * a - s * b;
        b = s * a + c * b;
        a = x;
    };
    auto transform = [&](Point p, bool translate) {
        if (l.world)
            p = linear(surface, p);
        p = {p.x * scale.x, p.y * scale.y, p.z * scale.z};
        rotate(p.y, p.z, radians.x);
        rotate(p.z, p.x, radians.y);
        rotate(p.x, p.y, radians.z);
        if (translate)
            p = add(p, mul(l.move, w));
        return l.world ? inverse(surface, p) : p;
    };
    pose = {transform(pose.x, false), transform(pose.y, false), transform(pose.z, false),
            transform(pose.origin, true)};
}
} // namespace
Point Frame::local(Point p) const noexcept { return inverse(*this, diff(p, origin)); }
Point Frame::apply(Point p) const noexcept { return add(linear(*this, p), origin); }
bool LayerSettings::valid() const noexcept {
    return kind >= SourceKind::uniform && kind <= SourceKind::camera &&
           selection >= Selection::transform_only && selection <= Selection::probability &&
           projection >= Projection::xy && projection <= Projection::xyz &&
           curve >= Curve::linear && curve <= Curve::step && chance >= 0 && chance <= 100 &&
           level >= 0 && level <= 100 && low >= 0 && low < high && high <= 100 && seed >= 0 &&
           radius >= 0.1 && radius <= 1000000 && within(scale, -99, 900) &&
           within(move, -1000000, 1000000) && within(turn, -360000, 360000);
}
bool LayerStack::active() const noexcept {
    return std::any_of(rows.begin(), rows.end(), [](const auto& l) { return l.enabled(); });
}
std::size_t LayerStack::cost() const noexcept {
    std::size_t total = 0;
    for (auto& l : rows)
        if (l.enabled())
            total += l.guides.size() * (l.period > 0 ? 3 : 1);
    return total;
}
double LayerStack::reach(double panel_radius) const noexcept {
    // Bound a matrix's Euclidean operator norm by sqrt(one-norm * infinity-norm).
    auto norm = [](Point x, Point y, Point z) {
        auto sum = [](Point p) { return std::abs(p.x) + std::abs(p.y) + std::abs(p.z); };
        const auto cols = std::max({sum(x), sum(y), sum(z)});
        const auto rows =
            std::max({sum({x.x, y.x, z.x}), sum({x.y, y.y, z.y}), sum({x.z, y.z, z.z})});
        return std::sqrt(cols * rows);
    };
    double reach = 0;
    bool linear_change = false;
    for (auto& row : rows)
        if (row.enabled()) {
            const bool changed = row.scale != Point{} || row.turn != Point{};
            if (!changed && row.move == Point{})
                continue;
            if (!linear_change && changed) {
                reach += panel_radius;
                linear_change = true;
            }
            if (!changed) {
                auto move = row.world ? inverse(surface, row.move) : row.move;
                reach += std::sqrt(dot(move, move));
                continue;
            }
            if (row.world)
                reach *= norm(surface.x, surface.y, surface.z);
            reach *= 1 + std::max({0., row.scale.x, row.scale.y, row.scale.z}) / 100;
            reach += std::sqrt(dot(row.move, row.move));
            if (row.world)
                reach *= norm(inverse(surface, {1, 0, 0}), inverse(surface, {0, 1, 0}),
                              inverse(surface, {0, 0, 1}));
        }
    return reach;
}
bool LayerStack::valid() const noexcept {
    if (route) {
        if (route->stations.size() < 2 || route->joints.size() > 2048)
            return false;
        double last = 0;
        for (auto [a, b] : route->joints) {
            if (!(last <= a && a < b && b <= route->width))
                return false;
            last = b;
        }
    }
    if (rows.size() > capacity)
        return false;
    if (active() && (!bounded(surface.x) || !bounded(surface.y) || !bounded(surface.z) ||
                     !bounded(surface.origin) || !(std::abs(determinant(surface)) > 1e-12)))
        return false;
    bool used[capacity + 1]{};
    std::size_t pixels = pixel_limit;
    for (auto& l : rows) {
        if (l.id < 1 || l.id > capacity || used[l.id] || !l.valid())
            return false;
        used[l.id] = true;
        if (!l.enabled())
            continue;
        if (l.kind == SourceKind::camera &&
            (!bounded(l.eye) || !bounded(l.forward) || dot(l.forward, l.forward) < 1e-12))
            return false;
        if ((l.kind == SourceKind::pivot && l.guides.size() != 1) ||
            (l.kind == SourceKind::spline && l.guides.empty()) ||
            l.guides.size() > LayerStack::max_segments)
            return false;
        for (auto s : l.guides)
            if (!bounded(s.a) || !bounded(s.b))
                return false;
        const auto& im = l.image;
        if (l.kind == SourceKind::image &&
            (im.width == 0 || im.height == 0 || im.width > LayerStack::max_side ||
             im.height > LayerStack::max_side || im.width * im.height != im.pixels.size()))
            return false;
        if (im.pixels.size() > pixels)
            return false;
        pixels -= im.pixels.size();
    }
    return true;
}
void Inspection::prepare(const LayerStack& stack) {
    cache.prepare(stack);
    for (auto& l : stack.rows)
        if (l.id == layer && l.enabled()) {
            auto local = [&](Point q) {
                return inverse(stack.surface, diff(q, stack.surface.origin));
            };
            auto ring = [&](Point center, Projection plane) {
                Point prev{};
                for (int i = 0; i <= 48; ++i) {
                    double angle = i * std::numbers::pi / 24;
                    double x = l.radius * std::cos(angle), y = l.radius * std::sin(angle);
                    Point delta = plane == Projection::yz   ? Point{0, x, y}
                                  : plane == Projection::zx ? Point{y, 0, x}
                                                            : Point{x, y, 0};
                    auto q = l.world ? local(add(center, delta)) : add(local(center), delta);
                    if (i)
                        guides.push_back({prev, q});
                    prev = q;
                }
            };
            if (l.kind == SourceKind::pivot || l.kind == SourceKind::spline) {
                for (auto& segment : l.guides)
                    guides.push_back({local(segment.a), local(segment.b)});
                auto radius = [&](Point p) {
                    ring(p, l.projection);
                    if (l.projection == Projection::xyz) {
                        ring(p, Projection::yz);
                        ring(p, Projection::zx);
                    }
                };
                radius(l.guides.front().a);
                if (l.kind == SourceKind::spline)
                    radius(l.guides.back().b);
            }
            if (l.kind == SourceKind::camera)
                guides.push_back(
                    {local(l.eye),
                     local(add(l.eye,
                               mul(l.forward, l.radius / std::sqrt(dot(l.forward, l.forward)))))});
        }
}
bool detail::FieldRegion::contains(Point center, const Frame& surface) const {
    auto p = project(axes, world ? surface.apply(center) : center);
    if (width) {
        auto x = std::size_t(std::clamp(uv(p.x, low.x, high.x), 0., 1.) * double(width - 1));
        auto y =
            std::size_t((1. - std::clamp(uv(p.y, low.y, high.y), 0., 1.)) * double(height - 1));
        auto row = [&](size_t j) {
            return pixels[j * width + x] || pixels[j * width + std::min(x + 1, width - 1)];
        };
        return row(y) || row(std::min(y + 1, height - 1));
    }
    return p.x >= low.x && p.x <= high.x && p.y >= low.y && p.y <= high.y && p.z >= low.z &&
           p.z <= high.z;
}
// Outside both the previous and new support the raw weight is exactly zero.
// Compare all other settings, including inversion and ordered layer identity.
std::optional<std::vector<detail::FieldRegion>> detail::changed_regions(const LayerStack& before,
                                                                        const LayerStack& after,
                                                                        planar::Point2 lo,
                                                                        planar::Point2 hi) {
    if (bool(before.route) != bool(after.route) ||
        (before.route && *before.route != *after.route) || before.surface != after.surface ||
        before.rows.size() != after.rows.size())
        return {};
    std::vector<FieldRegion> regions;
    for (size_t i = 0; i < after.rows.size(); ++i) {
        const auto& a = before.rows[i];
        const auto& b = after.rows[i];
        if (a == b)
            continue;
        // Bounds below are in developed coordinates. World samples follow the sweep.
        if (after.route && (b.world || !after.route->unwrapped))
            return {};
        if (b.kind == SourceKind::image) {
            if (a.id != b.id ||
                static_cast<const LayerSettings&>(a) != static_cast<const LayerSettings&>(b) ||
                a.image.width != b.image.width || a.image.height != b.image.height || !b.enabled())
                return {};
            auto& box = regions.emplace_back(image_bounds(b, after.surface, lo, hi));
            box.width = b.image.width;
            box.height = b.image.height;
            box.pixels.resize(b.image.pixels.size());
            for (size_t j = 0; j < box.pixels.size(); ++j)
                box.pixels[j] = a.image.pixels[j] != b.image.pixels[j];
            continue;
        }
        auto settings = static_cast<const LayerSettings&>(a);
        settings.radius = b.radius;
        if (!b.enabled() || a.id != b.id || settings != static_cast<const LayerSettings&>(b) ||
            (b.kind != SourceKind::pivot && b.kind != SourceKind::spline) || a.period != 0 ||
            b.period != 0)
            return {};
        for (auto* l : {&a, &b}) {
            const auto& f = after.surface;
            const double r = l->radius + 1e-6;
            FieldRegion box{
                {1e100, 1e100, 1e100}, {-1e100, -1e100, -1e100}, l->projection, l->world};
            for (auto seg : l->guides)
                for (Point q : {seg.a, seg.b}) {
                    auto p = project(l->projection, l->world ? q : inverse(f, diff(q, f.origin)));
                    box.low = {std::min(box.low.x, p.x - r), std::min(box.low.y, p.y - r),
                               std::min(box.low.z, p.z - r)};
                    box.high = {std::max(box.high.x, p.x + r), std::max(box.high.y, p.y + r),
                                std::max(box.high.z, p.z + r)};
                }
            regions.push_back(box);
        }
    }
    return regions;
}
void DistanceCache::prepare(const LayerStack& stack) {
    hits = misses = 0;
    std::array<bool, 16> active{};
    for (auto& l : stack.rows)
        if (l.enabled() && (l.kind == SourceKind::spline || l.kind == SourceKind::pivot)) {
            active.at(l.id - 1) = true;
            auto& e = entries.at(l.id - 1);
            if (e.world != l.world || e.projection != l.projection || e.frame != stack.surface ||
                e.guides != l.guides || e.period != l.period)
                e = Entry{stack.surface, l.projection, l.world, l.guides, {}, l.period};
        }
    for (size_t i = 0; i < active.size(); ++i)
        if (!active[i])
            entries[i] = {};
}
bool LayerStack::evaluate(PanelKey key, Point center, planar::Point2 lo, planar::Point2 hi,
                          Frame& pose, Reading* reading, DistanceCache* cache) const {
    pose = {};
    for (auto& l : rows) {
        bool selected = reading && l.id == reading->id;
        if (!l.enabled())
            continue;
        if (noise(l, key, 0) >= l.chance * .01) {
            if (selected)
                reading->state = SampleState::skipped;
            continue;
        }
        const bool spatial =
            route &&
            (l.kind == SourceKind::camera || l.world ||
             (!route->unwrapped && (l.kind == SourceKind::pivot || l.kind == SourceKind::spline)));
        auto w = std::clamp(
            (100 * weight(l, surface, spatial ? route->map(center) : center, key, lo, hi, cache) -
             l.low) /
                (l.high - l.low),
            0., 1.);
        if (l.curve == Curve::smooth)
            w = w * w * (3 - 2 * w);
        if (l.curve == Curve::step)
            w = w >= 0.5 ? 1 : 0;
        if (l.invert)
            w = 1 - w;
        if (selected) {
            reading->weight = w;
            reading->state = SampleState::applied;
        }
        constexpr int bayer[4][4] = {{0, 8, 2, 10}, {12, 4, 14, 6}, {3, 11, 1, 9}, {15, 7, 13, 5}};
        if ((l.selection == Selection::threshold && w < 0.5) ||
            (l.selection == Selection::ordered &&
             w < (bayer[key.row & 3][key.column & 3] + 0.5) / 16) ||
            (l.selection == Selection::probability && noise(l, key, 2) >= w)) {
            if (selected)
                reading->state = SampleState::rejected;
            else if (reading && reading->state == SampleState::inactive)
                reading->state = SampleState::blocked;
            return false;
        }
        if (w > 0) {
            if (route && l.world) {
                auto t = route->tangent(center.x);
                Frame axes{
                    linear(surface, {t.x, t.y, 0}), surface.z, linear(surface, {t.y, -t.x, 0}), {}};
                compose(pose, l, w, axes);
            } else
                compose(pose, l, w, surface);
        }
    }
    return true;
}
} // namespace tectonkit
