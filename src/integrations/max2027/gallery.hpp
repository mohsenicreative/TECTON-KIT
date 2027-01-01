// SPDX-FileCopyrightText: 2026 Mohammadreza Mohseni
// SPDX-License-Identifier: Apache-2.0
// TECTON KIT | Original author: Mohammadreza Mohseni
// https://github.com/mohsenicreative/TECTON-KIT

#pragma once
#include "editor.hpp"
#include <tectonkit/generators/polygon.hpp>
namespace tectonkit::gallery {
const wchar_t* label(PatternId id) noexcept;
bool edit_repeat(Repeat& repeat, bool& clip_after, const Lattice& lattice, double angle,
                 const Motif* motif = nullptr, const editor::Scene& scene = {});
struct Sample {
    double width = 500, depth = 200, joint = 5, angle = 0;
};
PatternId choose(PatternId current, int seed, Sample sample = {}, const editor::Scene& scene = {});
} // namespace tectonkit::gallery
