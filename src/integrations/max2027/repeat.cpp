// SPDX-FileCopyrightText: 2026 Mohammadreza Mohseni
// SPDX-License-Identifier: Apache-2.0
// TECTON KIT | Original author: Mohammadreza Mohseni
// https://github.com/mohsenicreative/TECTON-KIT

#include "gallery.hpp"
#include "preview.hpp"
#include "window.hpp"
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
} // namespace
bool edit_repeat(Repeat& repeat, bool& clip_after, const Lattice& lattice, double angle,
                 const Motif* motif, const editor::Scene& scene) {
    QDialog dialog(QApplication::activeWindow());
    dialog.setWindowTitle("TECTON KIT  /  Repeat and clipping");
    auto* layout = new QVBoxLayout(&dialog);
    auto* body = new QHBoxLayout;
    layout->addLayout(body);
    auto* left = new QFormLayout;
    body->addLayout(left);
    auto* image = new editor::Preview(scene);
    left->addRow(image);
    auto g = scene.options;
    if (scene.rings.empty()) {
        g.width_mm = double(lattice.width) / 10;
        g.depth_mm = double(lattice.depth) / 10;
        g.gap_mm = double(lattice.gap) / 10;
        g.origin_u_mm = double(lattice.u) / 10;
        g.origin_v_mm = double(lattice.v) / 10;
        g.distribution.pattern = lattice.pattern;
        g.distribution.seed = lattice.seed;
        g.angle_degrees = angle;
        if (motif)
            g.motif = *motif;
    }
    auto* rowShift = new QDoubleSpinBox;
    rowShift->setObjectName("rowPercent");
    rowShift->setRange(-100, 100);
    rowShift->setValue(repeat.row_percent);
    auto* gapV = new QDoubleSpinBox;
    gapV->setObjectName("gapV");
    gapV->setRange(0, 10000);
    gapV->setDecimals(1);
    gapV->setSpecialValueText("Same as U");
    gapV->setValue(repeat.gap_v_mm);
    auto* fit = new QCheckBox("Fit whole rows and columns");
    fit->setObjectName("fit");
    fit->setChecked(repeat.fit);
    auto* readout = new QLabel;
    auto id = g.distribution.resolve(g.stagger);
    bool rectangular = id <= PatternId::checker || id == PatternId::diagonal ||
                       (id >= PatternId::fifth && id <= PatternId::wave);
    left->addRow("Row shift (%)", rowShift);
    left->addRow("V joint (mm)", gapV);
    left->addRow(fit);
    left->addRow(readout);
    left->setRowVisible(rowShift, rectangular);
    left->setRowVisible(gapV, rectangular);
    left->setRowVisible(fit, id == PatternId::aligned && std::remainder(angle, 360.) == 0);
    auto* quick = new QHBoxLayout;
    left->addRow(quick);
    auto* bond = new QPushButton("Half bond");
    auto* steps = new QPushButton("Stair steps");
    auto* skipRows = new QPushButton("Alternate gaps");
    for (auto* b : {bond, steps, skipRows}) {
        b->setAutoDefault(false);
        quick->addWidget(b);
    }
    auto* axis = new QComboBox;
    axis->addItems({"Rows", "Columns", "Row + column", "Row - column"});
    axis->setCurrentIndex(int(repeat.by));

    auto* count = new QSpinBox;
    count->setRange(0, Repeat::capacity);
    count->setSpecialValueText("Off");
    count->setObjectName("count");
    count->setValue(repeat.count);
    left->addRow("Cycle length", count);
    left->addRow("Advance by", axis);
    auto* phase = new QSpinBox;
    phase->setRange(-1000000, 1000000);
    phase->setValue(repeat.phase);
    left->addRow("Phase", phase);
    Controls delta;
    delta.init(repeat.step);
    int index = 0;
    for (auto text : {"Across / U (mm)", "Along / V (mm)", "Lift / N (mm)"})
        left->addRow(text, delta.fields[index++]);
    delta.fields[2]->setObjectName("rise");
    auto* clip = new QCheckBox("Clip after layer transforms");
    clip->setObjectName("clip");
    clip->setChecked(clip_after);
    left->addRow(clip);
    auto* advanced = new QCheckBox("Adjust individual steps");
    left->addRow(advanced);
    auto* detail = new QWidget;
    auto* right = new QVBoxLayout(detail);
    body->addWidget(detail);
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
    for (int i = 0; i < repeat.count; ++i) {
        auto a = repeat.extra[i];
        if (a.x || a.y || a.z || repeat.omit[i])
            advanced->setChecked(true);
    }
    auto* hint = new QLabel;
    hint->setFixedWidth(392);
    hint->setWordWrap(true);
    layout->addWidget(hint);
    auto* buttons = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel |
                                         QDialogButtonBox::Reset);
    layout->addWidget(buttons);
    Repeat draft = repeat;
    bool resetting = false;
    auto refresh = [&] {
        if (resetting)
            return;
        draft.gap_v_mm = gapV->value();
        draft.fit = fit->isChecked();
        draft.row_percent = rowShift->value();
        readout->setText(
            !rectangular ? "This pattern uses its own joint spacing."
            : fit->isVisibleTo(&dialog) && draft.fit
                ? "Fit adjusts panel dimensions before offsets."
                : QString("U joint %1 mm   /   Shift %2 mm per row")
                      .arg(g.gap_mm)
                      .arg((g.width_mm + g.gap_mm) * draft.row_percent / 100, 0, 'f', 2));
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
        bool active = draft.count > 0;
        left->setRowVisible(axis, active);
        left->setRowVisible(phase, active);
        for (auto* field : delta.fields)
            left->setRowVisible(field, active);
        left->setRowVisible(advanced, active);
        detail->setVisible(active && advanced->isChecked());
        dialog.adjustSize();
        image->request([&] {
            if (!draft.valid())
                return image->clear("Each combined offset must stay within +/-100,000 mm.");
            g.repeat = draft;
            g.clip_after = clip->isChecked();
            image->draw(g);
        });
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
    for (auto* b : {bond, steps, skipRows})
        QObject::connect(b, &QPushButton::clicked, &dialog, [&, b] {
            bool wasClip = clip->isChecked();
            buttons->button(QDialogButtonBox::Reset)->click();
            resetting = true;
            clip->setChecked(wasClip);
            count->setValue(b == steps ? 4 : 2);
            if (b == bond)
                delta.fields[0]->setValue((g.width_mm + g.gap_mm) * .5);
            if (b == steps)
                delta.fields[2]->setValue(g.thickness_mm);
            if (b == skipRows) {
                advanced->setChecked(true);
                skip[1]->setChecked(true);
            }
            resetting = false;
            refresh();
        });
    QObject::connect(buttons, &QDialogButtonBox::accepted, &dialog, &QDialog::accept);
    QObject::connect(buttons, &QDialogButtonBox::rejected, &dialog, &QDialog::reject);
    refresh();
    if (tectonkit::editor::run(dialog) != QDialog::Accepted)
        return false;
    repeat = draft;
    clip_after = clip->isChecked();
    return true;
}
} // namespace tectonkit::gallery
