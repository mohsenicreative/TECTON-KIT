// SPDX-FileCopyrightText: 2026 Mohammadreza Mohseni
// SPDX-License-Identifier: Apache-2.0
// TECTON KIT | Original author: Mohammadreza Mohseni
// https://github.com/mohsenicreative/TECTON-KIT

#pragma once
#include "editor.hpp"
#include <tectonkit/generators/polygon.hpp>
namespace tectonkit::designer {
struct Design {
    std::wstring name = L"Untitled";
    Motif motif;
};
constexpr std::size_t byte_limit = 2 * 1024 * 1024;
bool decode(const wchar_t* text, Design& value);
std::wstring encode(const Design& value);
bool load(const std::wstring& path, Design& value);
bool save(const std::wstring& path, const Design& value);
using Capture = std::function<bool(unsigned, Element&)>;
bool edit(Design& design, const std::vector<editor::Node>& nodes, const Capture& capture, int seed,
          const std::wstring& modulePath = {}, const editor::Pick& pick = {},
          const editor::Scene& scene = {});
bool browse(Design&, const std::wstring& directory, int seed);
} // namespace tectonkit::designer
