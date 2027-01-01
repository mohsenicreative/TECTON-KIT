// SPDX-FileCopyrightText: 2027 Mohammadreza Mohseni
// SPDX-License-Identifier: Apache-2.0

#pragma once
#include <QImage>
class QDialog;
namespace tectonkit::visual {
enum class Diagram { outline, path, project, mesh, sweep, tangent, chord, miter, bevel, round };
QImage diagram(Diagram kind, QSize pixels, bool active = false);
void style(QDialog& dialog);
} // namespace tectonkit::visual
