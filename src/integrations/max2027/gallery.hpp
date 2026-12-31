// SPDX-FileCopyrightText: 2026 Mohammadreza Mohseni
// SPDX-License-Identifier: Apache-2.0
// TECTON KIT | Original author: Mohammadreza Mohseni
// https://github.com/mohsenicreative/TECTON-KIT

#pragma once
#include <tectonkit/generators/distribution.hpp>
namespace tectonkit::gallery {
const wchar_t* label(PatternId id) noexcept;
PatternId choose(PatternId current, int seed);
} // namespace tectonkit::gallery
