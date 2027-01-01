// SPDX-FileCopyrightText: 2027 Mohammadreza Mohseni
// SPDX-License-Identifier: Apache-2.0

#include "visual.hpp"
#include <QDialog>
#include <QDialogButtonBox>
#include <QFormLayout>
#include <QPainter>
#include <QPainterPath>
#include <QPushButton>
#include <cmath>

namespace tectonkit::visual {
void style(QDialog& dialog) {
    // Keep the host palette and native spin controls. Never modify QApplication.
    if (auto* layout = dialog.layout()) {
        layout->setContentsMargins(12, 12, 12, 12);
        layout->setSpacing(8);
    }
    for (auto* form : dialog.findChildren<QFormLayout*>()) {
        form->setVerticalSpacing(5);
        form->setHorizontalSpacing(10);
    }
    for (auto* group : dialog.findChildren<QDialogButtonBox*>()) {
        for (auto* button : group->buttons()) {
            auto role = group->buttonRole(button);
            if (role == QDialogButtonBox::AcceptRole || role == QDialogButtonBox::ApplyRole)
                button->setProperty("tkPrimary", true);
        }
    }
    dialog.setStyleSheet(R"(
        QPushButton { padding: 4px 9px; border: 1px solid #718086; border-radius: 4px;
            background: #37444b; color: #edf6f4; }
        QPushButton:hover { background: #465962; border-color: #80b7b2; }
        QPushButton:checked, QPushButton:pressed { background: #175e56; border-color: #6fdac6; }
        QPushButton:focus { border-color: #6fdac6; }
        QPushButton:disabled { background: #3b4145; border-color: #4a5054; color: #929da0; }
        QPushButton[tkPrimary="true"]:enabled { background: #176961; color: white;
            border: 1px solid #247f74; border-radius: 4px; font-weight: bold; }
        QPushButton[tkPrimary="true"]:hover:enabled { background: #207c71; }
        QPushButton[tkPrimary="true"]:pressed { background: #12564f; }
        QPushButton[tkPrimary="true"]:focus { border: 2px solid #6fdac6; }
        QListWidget[tkCards="true"] { border: none; background: palette(window); }
        QListWidget[tkCards="true"]::item { padding: 4px; border: 2px solid transparent; border-radius: 6px; }
        QListWidget[tkCards="true"]::item:hover { border-color: #559b94; }
        QListWidget[tkCards="true"]::item:selected { background: #164b49; color: white; border-color: #62d1ba; }
        QLineEdit[tkSearch="true"] { padding: 5px; }
    )");
}
QImage diagram(Diagram kind, QSize pixels, bool active) {
    if (pixels.isEmpty() || pixels.width() > 2048 || pixels.height() > 2048)
        return {};
    QImage image(pixels, QImage::Format_RGB32);
    if (image.isNull())
        return {};
    image.fill(active ? QColor("#194843") : QColor("#202930"));
    QPainter p(&image);
    p.setRenderHint(QPainter::Antialiasing);
    const double scale = std::min(pixels.width() / 100., pixels.height() / 56.);
    p.translate(pixels.width() * .5, pixels.height() * .5);
    p.scale(scale, scale);
    p.translate(-50, -28);
    const QColor line("#14272b"), tile("#80d6c1"), accent("#ffcb77");
    auto face = [&](const QPolygonF& polygon, int tone) {
        p.setPen(QPen(line, 1.3));
        p.setBrush(tile.darker(100 + tone * 10));
        p.drawPolygon(polygon);
    };
    auto guide = [&](const QPolygonF& points) {
        p.setPen(QPen(accent, 2.3, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
        p.drawPolyline(points);
    };
    switch (kind) {
    case Diagram::outline:
        for (int y = 0; y < 4; ++y)
            for (int x = 0; x < 4; ++x) {
                if (y < 2 && x == 3)
                    continue;
                face(QPolygonF(QRectF(12 + 19 * x, 6 + 11 * y, 19, 11)), (x + 2 * y) % 3);
            }
        guide({{12, 6}, {69, 6}, {69, 28}, {88, 28}, {88, 50}, {12, 50}, {12, 6}});
        break;
    case Diagram::path: {
        auto at = [](int i, int j) {
            return QPointF(6 + 11 * i, 10 + 10 * j + 10 * std::sin(.8 * i));
        };
        QPolygonF route;
        for (int i = 0; i < 8; ++i) {
            route << at(i, 3);
            for (int j = 0; j < 3; ++j)
                face({at(i, j), at(i + 1, j), at(i + 1, j + 1), at(i, j + 1)}, (i + j) % 3);
        }
        guide(route << at(8, 3));
        break;
    }
    case Diagram::project:
    case Diagram::mesh: {
        const bool projected = kind == Diagram::project;
        auto at = [&](int i, int j) {
            return QPointF(7 + 19 * i + 3 * j,
                           (projected ? 35 : 29) + 6 * j - 7 * (2 - std::abs(i - 2)));
        };
        for (int i = 0; i < 4; ++i)
            for (int j = 0; j < 3; ++j)
                face({at(i, j), at(i + 1, j), at(i + 1, j + 1), at(i, j + 1)}, i < 2 ? j : 4 + j);
        if (projected) {
            guide({{13, 4}, {87, 4}});
            for (double x : {22., 78.}) {
                guide({{x, 4}, {x, 24}});
                guide({{x - 4, 20}, {x, 24}, {x + 4, 20}});
            }
        } else
            guide({at(0, 3), at(2, 3), at(4, 3)});
        break;
    }
    case Diagram::sweep:
    case Diagram::tangent:
    case Diagram::chord: {
        auto at = [](double t) { return QPointF(6 + 88 * t, 45 - 120 * t * (1 - t)); };
        QPolygonF curve;
        for (int i = 0; i <= 60; ++i)
            curve << at(i / 60.);
        guide(curve);
        p.setPen(QPen(tile, 6, Qt::SolidLine, Qt::FlatCap));
        for (int i = 0; i < 3; ++i) {
            QPolygonF panel;
            for (int j = 0; j <= 16; ++j) {
                double f = .04 + .92 * j / 16., t = (i + f) / 3.;
                auto a = at(i / 3.), b = at((i + 1) / 3.);
                auto pt = kind == Diagram::sweep ? at(t) : a + (b - a) * f;
                if (kind == Diagram::tangent)
                    pt += at((i + .5) / 3.) - (a + b) * .5;
                panel << pt - QPointF(0, 6);
            }
            p.drawPolyline(panel);
        }
        break;
    }
    default: {
        guide({{19, 48}, {19, 7}, {87, 7}});
        QPainterPath corner;
        corner.moveTo(29, 48);
        if (kind == Diagram::miter)
            corner.lineTo(29, 17);
        else {
            corner.lineTo(29, 35);
            if (kind == Diagram::bevel)
                corner.lineTo(47, 17);
            else
                corner.quadTo(29, 17, 47, 17);
        }
        corner.lineTo(87, 17);
        p.setPen(QPen(tile, 9, Qt::SolidLine, Qt::FlatCap, Qt::MiterJoin));
        p.drawPath(corner);
    }
    }
    p.end();
    return image;
}
} // namespace tectonkit::visual
