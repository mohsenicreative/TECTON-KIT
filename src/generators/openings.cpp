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
// Insert the part of a profile lying inside a vertical seam edge as a notch.
// A single chain is required. Multiple disjoint crossings are ambiguous.
bool notch(Ring& shell, const Ring& profile, double side, bool left) {
    auto inside = [&](Point2 p) { return left ? p.x > side : p.x < side; };
    Ring chain;
    auto a = profile.back();
    bool entered = false;
    for (size_t i = 0; i < profile.size(); ++i) {
        auto b = profile[i];
        if (!inside(a) && inside(b)) {
            if (entered)
                return false;
            entered = true;
            auto crossing = [&](Point2 p, Point2 q) {
                return Point2{side, snap(p.y + (q.y - p.y) * (side - p.x) / (q.x - p.x))};
            };
            chain.push_back(crossing(a, b));
            auto j = i;
            while (inside(profile[j])) {
                chain.push_back(profile[j]);
                j = (j + 1) % profile.size();
            }
            chain.push_back(crossing(chain.back(), profile[j]));
        }
        a = b;
    }
    if (!entered || chain.front().y == chain.back().y)
        return false;
    if ((chain.front().y < chain.back().y) == left)
        std::reverse(chain.begin(), chain.end());
    for (size_t i = 0; i < shell.size(); ++i) {
        auto p = shell[i], q = shell[(i + 1) % shell.size()];
        if (p.x != side || q.x != side)
            continue;
        if (left ? p.y > chain.front().y && q.y < chain.back().y
                 : p.y < chain.front().y && q.y > chain.back().y) {
            shell.insert(shell.begin() + std::ptrdiff_t(i + 1), chain.begin(), chain.end());
            return true;
        }
    }
    return false;
}
} // namespace
std::variant<planar::Boundary, planar::Error>
cut_openings(const planar::Boundary& input, const Openings& settings, double seam_gap) try {
    using namespace planar;
    auto c = settings.clearance;
    if (!(seam_gap >= 0 && seam_gap <= 10000))
        return Error::limit;
    if (!(c >= 0 && c <= 10000 && settings.border >= 0 && settings.border <= 10000) ||
        settings.cuts.size() > Openings::capacity)
        return Error::limit;
    auto normalized = normalize(input);
    if (auto* e = std::get_if<Error>(&normalized))
        return *e;
    auto rings = std::get<Boundary>(std::move(normalized));
    std::swap(rings.front(), rings[outer(rings)]);
    // Preserve the original bounding box for the opening datum, including
    // when the wall has a sloped top or a stepped lower edge.
    auto low = rings.front().front();
    double highX = low.x;
    size_t count = 0;
    for (auto p : rings.front()) {
        highX = std::max(highX, p.x);
        low.x = std::min(low.x, p.x);
        low.y = std::min(low.y, p.y);
    }
    for (auto& ring : rings) {
        // A straight sill may contain redundant spline knots at either jamb.
        Ring compact;
        for (size_t i = 0; i < ring.size(); ++i) {
            auto a = ring[(i + ring.size() - 1) % ring.size()], b = ring[i],
                 next = ring[(i + 1) % ring.size()];
            if (a.y != b.y || b.y != next.y)
                compact.push_back(b);
        }
        if (compact.size() < 3)
            return Error::invalid_ring;
        ring.swap(compact);
        count += ring.size();
        if (!inset(ring, &ring == &rings.front() ? settings.border : -c))
            return Error::intersection;
    }
    rings.reserve(rings.size() + settings.cuts.size());
    auto& shell = rings.front();
    if (area2(shell) < 0)
        std::reverse(shell.begin(), shell.end());
    const bool loop = seam_gap > 0;
    const double left = snap(low.x + settings.border);
    double right = left;
    for (auto p : shell)
        right = std::max(right, p.x);
    // U excludes the reserved joint, so the opposite cut loses that span.
    const double period = snap(highX - low.x + seam_gap);
    if (loop && (shell.size() != 4 || right <= left || rings.size() != 1))
        return Error::invalid_ring;
    const auto original = shell;
    auto clipDoor = [&](double l, double r, double base, double top) {
        for (size_t i = 0; i < shell.size(); ++i) {
            auto a = shell[i], b = shell[(i + 1) % shell.size()];
            if (a.y != base || b.y != base || a.x > l || b.x < r)
                continue;
            auto where = shell.begin() + std::ptrdiff_t(i + 1);
            if (a.x < l && b.x > r)
                shell.insert(where, {{l, base}, {l, top}, {r, top}, {r, base}});
            else if (loop && a.x == left && l == left && b.x > r) {
                shell[i].y = top;
                shell.insert(where, {{r, top}, {r, base}});
            } else if (loop && b.x == right && r == right && a.x < l) {
                shell[(i + 1) % shell.size()].y = top;
                shell.insert(where, {{l, base}, {l, top}});
            } else
                return false;
            return true;
        }
        return false;
    };
    // A door replaces a span of the lower edge so the threshold is open.
    for (auto& cut : settings.cuts) {
        if (!(std::abs(cut.u) <= 100000 && std::abs(cut.v) <= 100000 && cut.width >= .1 &&
              cut.width <= 100000 && cut.height >= .1 && cut.height <= 100000))
            return Error::invalid_ring;
        if (loop && !(cut.u >= 0 && cut.u < period))
            return Error::invalid_ring;
        if (cut.kind != CutKind::door)
            continue;
        if (count + 4 > max_points)
            return Error::limit;
        count += 4;
        double l = snap(low.x + cut.u - c), r = snap(low.x + cut.u + cut.width + c),
               top = snap(low.y + cut.height + c), base = snap(low.y + settings.border);
        if (!loop) {
            // Use the lowest exterior edge across the entire threshold. Never
            // attach a second opening to the head of a previously cut door.
            bool found = false;
            for (size_t i = 0; i < original.size(); ++i) {
                auto a = original[i], b = original[(i + 1) % original.size()];
                if (a.y == b.y && a.x < l && b.x > r && (!found || a.y < base)) {
                    found = true;
                    base = a.y;
                }
            }
            if (!found)
                return Error::intersection;
            for (size_t i = 0; i < original.size(); ++i) {
                auto a = original[i], b = original[(i + 1) % original.size()];
                if (std::max(a.x, b.x) > l && std::min(a.x, b.x) < r && std::min(a.y, b.y) < base)
                    return Error::intersection;
            }
        }
        if (top <= base || l >= r)
            return Error::intersection;
        if (loop && (r - l >= period || r <= left || l >= right))
            return Error::intersection;
        if (!clipDoor(loop ? std::max(l, left) : l, loop ? std::min(r, right) : r, base, top))
            return Error::intersection;
        if (loop && snap(r - period) > left && !clipDoor(left, snap(r - period), base, top))
            return Error::intersection;
        if (loop && snap(l + period) < right && !clipDoor(snap(l + period), right, base, top))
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
        if (loop) {
            double lo = r.front().x, hi = lo;
            for (auto p : r) {
                lo = std::min(lo, p.x);
                hi = std::max(hi, p.x);
            }
            if (hi - lo >= period || hi <= left || lo >= right || (lo <= left && hi >= right))
                return Error::intersection;
            if (lo <= left || hi >= right) {
                bool atLeft = lo <= left;
                if (!notch(shell, r, atLeft ? left : right, atLeft))
                    return Error::intersection;
                if (snap(hi - period) > left || snap(lo + period) < right) {
                    for (auto& p : r)
                        p.x = snap(p.x + (atLeft ? period : -period));
                    if (!notch(shell, r, atLeft ? right : left, !atLeft))
                        return Error::intersection;
                }
                count = shell.size();
                for (size_t i = 1; i < rings.size(); ++i)
                    count += rings[i].size();
                if (count > max_points)
                    return Error::limit;
                continue;
            }
        }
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
