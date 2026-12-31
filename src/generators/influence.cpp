// SPDX-FileCopyrightText: 2026 Mohammadreza Mohseni
// SPDX-License-Identifier: Apache-2.0
// TECTON KIT | Original author: Mohammadreza Mohseni
// https://github.com/mohsenicreative/TECTON-KIT

#include <algorithm>
#include <cmath>
#include <tectonkit/generators/influence.hpp>
namespace tectonkit {
bool Strength::valid() const noexcept {
    return density >= -100 && density <= 100 && height >= -100 && height <= 100;
}
bool Influences::valid() const noexcept {
    for (auto* field : {&object, &spline}) {
        if (!field->strength.valid() || !(field->radius_mm >= 0.1 && field->radius_mm <= 1000000) ||
            field->segments.size() > max_segments)
            return false;
        for (auto s : field->segments)
            for (auto p : {s.a, s.b})
                if (!(std::abs(p.x) <= 10000000 && std::abs(p.y) <= 10000000))
                    return false;
    }
    return image.strength.valid() && image.width <= max_side && image.height <= max_side &&
           (image.width == 0) == (image.height == 0) &&
           image.pixels.size() == image.width * image.height;
}
namespace {
double falloff(const DistanceField& field, planar::Point2 p) {
    double nearest = field.radius_mm * field.radius_mm;
    for (const auto& [a, b] : field.segments) {
        const double x = b.x - a.x, y = b.y - a.y, dx = p.x - a.x, dy = p.y - a.y;
        const double length2 = x * x + y * y;
        const double t = length2 > 0 ? std::clamp((dx * x + dy * y) / length2, 0., 1.) : 0.;
        const double u = dx - t * x, v = dy - t * y;
        nearest = std::min(nearest, u * u + v * v);
    }
    return std::clamp(1 - std::sqrt(nearest) / field.radius_mm, 0., 1.);
}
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
Factors Influences::sample(planar::Point2 p, double u, double v) const noexcept {
    Factors result;
    auto apply = [&](Strength strength, double weight) {
        auto gain = [&](int percent) {
            return 1. - std::abs(percent) * 0.01 * (percent < 0 ? weight : 1. - weight);
        };
        result.density *= gain(strength.density);
        result.height *= gain(strength.height);
    };
    for (auto* field : {&object, &spline})
        if (!field->segments.empty() && field->strength.enabled())
            apply(field->strength, falloff(*field, p));
    if (!image.pixels.empty() && image.strength.enabled())
        apply(image.strength, bilinear(image, u, v));
    return result;
}
} // namespace tectonkit
