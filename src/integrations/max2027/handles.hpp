// SPDX-FileCopyrightText: 2027 Mohammadreza Mohseni
// SPDX-License-Identifier: Apache-2.0
#pragma once
#include "editor.hpp"
namespace tectonkit::editor {
std::shared_ptr<HandleTool> arm(unsigned id, int frame, double scale, double z, int axis,
                                std::function<bool(const Handle*)> draw,
                                std::function<void(Handle)> update);
}
