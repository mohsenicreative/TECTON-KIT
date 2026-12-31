// SPDX-FileCopyrightText: 2026 Mohammadreza Mohseni
// SPDX-License-Identifier: Apache-2.0
// TECTON KIT | Original author: Mohammadreza Mohseni
// https://github.com/mohsenicreative/TECTON-KIT

#include "gallery.hpp"
#include <QApplication>
#include <QCheckBox>
#include <QComboBox>
#include <QDialog>
#include <QDialogButtonBox>
#include <QDoubleSpinBox>
#include <QFormLayout>
#include <QHeaderView>
#include <QLabel>
#include <QPainter>
#include <QPushButton>
#include <QSpinBox>
#include <QTableWidget>
#include <algorithm>
#include <cmath>

namespace tectonkit::gallery {
namespace {
struct Controls {
    std::array<QDoubleSpinBox*, 3> fields{};
    void init(Point value) {
        int axis = 0;
        for (double n : {value.x, value.y, value.z}) {
            auto* spin = new QDoubleSpinBox;
            spin->setDecimals(3);
            spin->setRange(-100000, 100000);
            spin->setKeyboardTracking(false);
            spin->setValue(n);
            fields[axis++] = spin;
        }
    }
    Point read() const { return {fields[0]->value(), fields[1]->value(), fields[2]->value()}; }
};
bool preview(QLabel& label, const Lattice& lattice, double angle, const Repeat& r,
             const Motif* motif) {
    QPixmap image(680, 440);
    image.fill(QColor("#1c252d"));
    QPainter painter(&image);
    painter.setRenderHint(QPainter::Antialiasing);
    const double extent =
        motif ? std::max(motif->width, motif->depth) * 5
              : std::max(double(lattice.width + lattice.gap), double(lattice.depth + lattice.gap)) *
                    6 / planar::ticks_per_mm;
    const double factor = image.width() / extent;
    painter.setPen(QPen(QColor("#182329"), 1));
    int count = 0;
    auto panel = [&](const planar::Ring& ring, double z) {
        if (++count > 3000)
            return false;
        QPolygonF poly;
        for (auto p : ring)
            poly << QPointF(p.x * factor, image.height() - p.y * factor);
        painter.setBrush(QColor("#66beb5").lighter(int(100 + 45 * std::tanh(z / 20))));
        painter.drawPolygon(poly);
        return true;
    };
    const Bounds bounds{{0, 0}, {extent, image.height() / factor}};
    bool ok = motif ? motif_layout(*motif, lattice, bounds, angle, r, 0,
                                   [&](auto& ring, PanelKey, const Element&, Point, double z) {
                                       return panel(ring, z);
                                   })
                    : polygon_layout(
                          lattice, bounds, angle,
                          [&](auto& ring, PanelKey key) {
                              return panel(ring, r.count ? r.offset(r.index(key)).z : 0);
                          },
                          r);
    painter.end();
    if (ok)
        label.setPixmap(image.scaled(340, 220, Qt::KeepAspectRatio, Qt::SmoothTransformation));
    else
        label.setText("Preview exceeds limit or dimensions are invalid.");
    return ok && count;
}
} // namespace
bool edit_repeat(Repeat& repeat, bool& clip_after, const Lattice& lattice, double angle,
                 const Motif* motif) {
    QDialog dialog(QApplication::activeWindow());
    dialog.setWindowTitle("TECTON KIT  /  Repeat and clipping");
    auto* layout = new QVBoxLayout(&dialog);
    auto* body = new QHBoxLayout;
    layout->addLayout(body);
    auto* left = new QFormLayout;
    body->addLayout(left);
    auto* image = new QLabel;
    image->setFixedSize(340, 220);
    image->setWordWrap(true);
    image->setObjectName("preview");
    left->addRow(image);
    left->addRow(new QLabel("Layout before layers. Lighter panels sit higher."));
    auto* axis = new QComboBox;
    axis->addItems({"Rows", "Columns", "Row + column", "Row - column"});
    axis->setCurrentIndex(int(repeat.by));
    left->addRow("Advance by", axis);
    auto* count = new QSpinBox;
    count->setRange(0, Repeat::capacity);
    count->setSpecialValueText("Off");
    count->setObjectName("count");
    count->setValue(repeat.count);
    left->addRow("Cycle length", count);
    auto* phase = new QSpinBox;
    phase->setRange(-1000000, 1000000);
    phase->setValue(repeat.phase);
    left->addRow("Phase", phase);
    Controls delta;
    delta.init(repeat.step);
    int index = 0;
    for (auto text : {"U per step (mm)", "V per step (mm)", "N per step (mm)"})
        left->addRow(text, delta.fields[index++]);
    delta.fields[2]->setObjectName("rise");
    auto* clip = new QCheckBox("Clip after layer transforms");
    clip->setObjectName("clip");
    clip->setChecked(clip_after);
    left->addRow(clip);
    auto* right = new QVBoxLayout;
    body->addLayout(right);
    right->addWidget(new QLabel("Step adjustments (mm)"));
    right->addWidget(new QLabel("Offset = step number × increment + adjustment."));
    auto* table = new QTableWidget(Repeat::capacity, 4);
    right->addWidget(table);
    table->setHorizontalHeaderLabels({"U", "V", "N", "Skip"});
    table->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);
    table->setMinimumWidth(504);
    table->setSelectionMode(QAbstractItemView::NoSelection);
    std::array<Controls, Repeat::capacity> controls;
    std::array<QCheckBox*, Repeat::capacity> skip{};
    for (int i = 0; i < Repeat::capacity; ++i) {
        table->setVerticalHeaderItem(i, new QTableWidgetItem(QString::number(i)));
        controls[i].init(repeat.extra[i]);
        for (int j = 0; j < 3; ++j)
            table->setCellWidget(i, j, controls[i].fields[j]);
        skip[i] = new QCheckBox("Skip");
        skip[i]->setChecked(repeat.omit[i]);
        table->setCellWidget(i, 3, skip[i]);
    }
    auto* hint = new QLabel;
    layout->addWidget(hint);
    auto* buttons = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel |
                                         QDialogButtonBox::Reset);
    layout->addWidget(buttons);
    Repeat draft = repeat;
    bool resetting = false;
    auto refresh = [&] {
        if (resetting)
            return;
        draft.count = count->value();
        draft.phase = phase->value();
        draft.by = RepeatBy(axis->currentIndex());
        draft.step = delta.read();
        for (int i = 0; i < Repeat::capacity; ++i) {
            table->setRowHidden(i, i >= draft.count);
            draft.extra[i] = controls[i].read();
            draft.omit[i] = skip[i]->isChecked();
        }
        buttons->button(QDialogButtonBox::Ok)->setEnabled(draft.valid());
        if (!draft.valid()) {
            image->clear();
            hint->setText("Each combined offset must stay within +/-100,000 mm.");
        } else if (!preview(*image, lattice, angle, draft, motif))
            hint->setText("No preview. Check dimensions, skipped steps or large offsets.");
        else
            hint->setText(clip->isChecked()
                              ? "Cut posed panels to the outline and holes. Large transforms may "
                                "increase work."
                              : "Cut first, then apply layers. Panels may overhang or overlap.");
    };
    for (auto* s : dialog.findChildren<QDoubleSpinBox*>())
        QObject::connect(s, &QDoubleSpinBox::valueChanged, &dialog, refresh);
    for (auto* s : {count, phase})
        QObject::connect(s, &QSpinBox::valueChanged, &dialog, refresh);
    for (auto* c : dialog.findChildren<QCheckBox*>())
        QObject::connect(c, &QCheckBox::toggled, &dialog, refresh);
    QObject::connect(axis, &QComboBox::currentIndexChanged, &dialog, refresh);
    QObject::connect(buttons->button(QDialogButtonBox::Reset), &QPushButton::clicked, &dialog, [&] {
        resetting = true;
        for (auto* spin : dialog.findChildren<QDoubleSpinBox*>())
            spin->setValue(0);
        for (auto* check : dialog.findChildren<QCheckBox*>())
            check->setChecked(false);
        axis->setCurrentIndex(0);
        count->setValue(0);
        phase->setValue(0);
        resetting = false;
        refresh();
    });
    QObject::connect(buttons, &QDialogButtonBox::accepted, &dialog, &QDialog::accept);
    QObject::connect(buttons, &QDialogButtonBox::rejected, &dialog, &QDialog::reject);
    refresh();
    if (dialog.exec() != QDialog::Accepted)
        return false;
    repeat = draft;
    clip_after = clip->isChecked();
    return true;
}
} // namespace tectonkit::gallery
