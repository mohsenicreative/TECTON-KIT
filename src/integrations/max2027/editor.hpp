// SPDX-FileCopyrightText: 2026 Mohammadreza Mohseni
// SPDX-License-Identifier: Apache-2.0
// TECTON KIT | Original author: Mohammadreza Mohseni
// https://github.com/mohsenicreative/TECTON-KIT

#pragma once
#include <string>
#include <tectonkit/generators/layers.hpp>
#include <tectonkit/generators/surface.hpp>
namespace tectonkit::editor {
bool edit_surface(SurfaceSettings&);
struct Row : LayerSettings {
    int slot = 0;
    unsigned handle = 0;
    std::wstring file;
    bool solo = false;
};
struct Node {
    unsigned handle;
    std::wstring name;
};
bool edit(std::vector<Row>& rows, const std::vector<Node>& nodes, bool legacy);
} // namespace tectonkit::editor