// SPDX-FileCopyrightText: 2026 Mohammadreza Mohseni
// SPDX-License-Identifier: Apache-2.0
// TECTON KIT | Original author: Mohammadreza Mohseni
// https://github.com/mohsenicreative/TECTON-KIT

#include <algorithm>
#include <cmath>
#include <tectonkit/generators/openings.hpp>
namespace tectonkit {
namespace {
using namespace planar;
double area2(const Ring& r) {
    double sum = 0;
    auto a = r.back();
    for (auto b : r) {
        sum += a.x * b.y - b.x * a.y;
        a = b;
    }
    return sum;
}
double snap(double v) { return std::round(v * ticks_per_mm) / ticks_per_mm; }
// Shift the supporting lines and intersect neighbors. Reject collapsed or reversed edges.
bool inset(Ring& r, double d) {
    if (!d)
        return true;
    if (area2(r) < 0)
        d = -d;
    auto inward = [](Point2 a, Point2 b) {
        double len = std::hypot(b.x - a.x, b.y - a.y);
        return Point2{(a.y - b.y) / len, (b.x - a.x) / len};
    };
    Ring shifted;
    auto a = inward(r.back(), r.front());
    for (size_t i = 0; i < r.size(); ++i) {
        auto p = r[i], b = inward(p, r[(i + 1) % r.size()]);
        double den = 1 + a.x * b.x + a.y * b.y;
        if (!(den >= .02))
            return false;
        shifted.push_back({snap(p.x + d * (a.x + b.x) / den), snap(p.y + d * (a.y + b.y) / den)});
        a = b;
    }
    for (size_t i = 0; i < r.size(); ++i) {
        size_t j = (i + 1) % r.size();
        if (!((shifted[j].x - shifted[i].x) * (r[j].x - r[i].x) +
                  (shifted[j].y - shifted[i].y) * (r[j].y - r[i].y) >
              0))
            return false;
    }
    r.swap(shifted);
    return true;
}
size_t outer(const Boundary& rings) {
    return size_t(
        std::max_element(rings.begin(), rings.end(),
                         [](auto& a, auto& b) { return std::abs(area2(a)) < std::abs(area2(b)); }) -
        rings.begin());
}
} // namespace
std::variant<planar::Boundary, planar::Error> cut_openings(const planar::Boundary& input,
                                                           const Openings& settings) try {
    using namespace planar;
    auto c = settings.clearance;
    if (!(c >= 0 && c <= 10000 && settings.border >= 0 && settings.border <= 10000) ||
        settings.cuts.size() > Openings::capacity)
        return Error::limit;
    auto normalized = normalize(input);
    if (auto* e = std::get_if<Error>(&normalized))
        return *e;
    auto rings = std::get<Boundary>(std::move(normalized));
    std::swap(rings.front(), rings[outer(rings)]);
    auto low = rings.front().front();
    size_t count = 0;
    for (auto p : rings.front()) {
        low.x = std::min(low.x, p.x);
        low.y = std::min(low.y, p.y);
    }
    for (auto& ring : rings) {
        count += ring.size();
        if (!inset(ring, &ring == &rings.front() ? settings.border : -c))
            return Error::intersection;
    }
    auto& shell = rings.front();
    if (area2(shell) < 0)
        std::reverse(shell.begin(), shell.end());
    // A door replaces a span of the lower edge so the threshold is open.
    for (auto& cut : settings.cuts) {
        if (!(std::abs(cut.u) <= 100000 && std::abs(cut.v) <= 100000 && cut.width >= .1 &&
              cut.width <= 100000 && cut.height >= .1 && cut.height <= 100000))
            return Error::invalid_ring;
        if (cut.kind != CutKind::door)
            continue;
        if (count + 4 > max_points)
            return Error::limit;
        count += 4;
        double l = snap(low.x + cut.u - c), r = snap(low.x + cut.u + cut.width + c),
               top = snap(low.y + cut.height + c), base = snap(low.y + settings.border);
        if (top <= base)
            return Error::intersection;
        bool found = false;
        for (size_t i = 0; i < shell.size(); ++i) {
            auto a = shell[i], b = shell[(i + 1) % shell.size()];
            if (a.y == base && b.y == base && a.x < l && b.x > r) {
                shell.insert(shell.begin() + std::ptrdiff_t(i + 1),
                             {{l, base}, {l, top}, {r, top}, {r, base}});
                found = true;
                break;
            }
        }
        if (!found)
            return Error::intersection;
    }
    for (auto& cut : settings.cuts) {
        if (cut.kind == CutKind::door)
            continue;
        auto n = cut.kind == CutKind::window ? size_t(4) : cut.profile.size();
        if (n > max_points - count || n < 3)
            return Error::limit;
        count += n;
        Ring r;
        if (cut.kind == CutKind::window)
            r = {{0, 0}, {cut.width, 0}, {cut.width, cut.height}, {0, cut.height}};
        else if (cut.kind == CutKind::spline)
            r = cut.profile;
        else
            return Error::invalid_ring;
        auto origin = r.front();
        for (auto p : r) {
            if (!(std::abs(p.x) <= 100000 && std::abs(p.y) <= 100000))
                return Error::invalid_ring;
            origin.x = std::min(origin.x, p.x);
            origin.y = std::min(origin.y, p.y);
        }
        for (auto& p : r)
            p = {low.x + cut.u + p.x - origin.x, low.y + cut.v + p.y - origin.y};
        auto checked = normalize({r});
        if (!std::holds_alternative<Boundary>(checked))
            return Error::invalid_ring;
        r = std::move(std::get<Boundary>(checked).front());
        if (!inset(r, -c))
            return Error::intersection;
        rings.push_back(std::move(r));
    }
    auto result = normalize(rings);
    if (auto* finished = std::get_if<Boundary>(&result); finished && outer(*finished) != 0)
        return Error::containment;
    return result;
} catch (const std::bad_alloc&) {
    return planar::Error::allocation;
}
} // namespace tectonkit
