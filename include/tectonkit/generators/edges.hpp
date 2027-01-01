// SPDX-FileCopyrightText: 2026 Mohammadreza Mohseni
// SPDX-License-Identifier: Apache-2.0
// TECTON KIT | Original author: Mohammadreza Mohseni
// https://github.com/mohsenicreative/TECTON-KIT

#pragma once
#include <functional>
#include <tectonkit/core/clip.hpp>
namespace tectonkit {
enum class EdgeProfile : int { off, chamfer, bevel, round };
struct EdgeSettings {
    bool operator==(const EdgeSettings&) const = default;
    EdgeProfile profile{};
    double width = 2, depth = 1;
    int segments = 4;
    bool bottom = false, smooth = false, explicit_normals = false;
    double angle = 35, bias = 0;
    bool valid() const noexcept;
};
struct PatternGeometry;
enum class PatternError;
namespace detail {
enum class EdgeResult { built, hard, budget };
EdgeResult rim(PatternGeometry&, const planar::Cap&, const std::vector<bool>& keep, double height,
               const EdgeSettings&, std::size_t& budget);
bool shade(PatternGeometry&, std::size_t first, std::size_t start, const EdgeSettings&,
           std::size_t& budget, std::size_t& work, PatternError&,
           const std::function<bool()>& stop = {});
} // namespace detail
} // namespace tectonkit
