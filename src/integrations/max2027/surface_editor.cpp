// SPDX-FileCopyrightText: 2026 Mohammadreza Mohseni
// SPDX-License-Identifier: Apache-2.0
// TECTON KIT | Original author: Mohammadreza Mohseni
// https://github.com/mohsenicreative/TECTON-KIT

#include "editor.hpp"
#include "window.hpp"
#include <QApplication>
#include <QCheckBox>
#include <QComboBox>
#include <QDialog>
#include <QDialogButtonBox>
#include <QDoubleSpinBox>
#include <QFormLayout>
#include <QGroupBox>
#include <QHeaderView>
#include <QLabel>
#include <QPushButton>
#include <QSpinBox>
#include <QTabWidget>
#include <QTableWidget>
#include <QVBoxLayout>

namespace tectonkit::editor {
bool edit_surface(SurfaceSettings& value) {
    auto draft = value;
    QDialog d(QApplication::activeWindow());
    d.setWindowTitle("TECTON KIT  /  UV and materials");
    QVBoxLayout layout(&d);
    auto* body = new QHBoxLayout;
    layout.addLayout(body);
    auto* left = new QVBoxLayout;
    body->addLayout(left);
    auto* tabs = new QTabWidget;
    left->addWidget(tabs);
    auto* right = new QVBoxLayout;
    body->addLayout(right);
    auto* weighted = new QCheckBox("Weighted material IDs");
    weighted->setObjectName("weightedIDs");
    weighted->setChecked(draft.weighted);
    right->addWidget(weighted);
    auto* table = new QTableWidget(draft.slot_count, 3);
    table->setHorizontalHeaderLabels({"Max ID", "Weight", "Chance"});
    table->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);
    table->setMinimumWidth(310);
    table->setEditTriggers(QAbstractItemView::NoEditTriggers);
    right->addWidget(table);
    auto check = [&](QVBoxLayout* column, const char* text, bool& flag) {
        auto* box = new QCheckBox(text);
        column->addWidget(box);
        box->setChecked(flag);
        QObject::connect(box, &QCheckBox::toggled, &d, [&flag](bool on) { flag = on; });
    };
    check(left, "Replace captured UVs on enabled channels", draft.replace_uv);
    check(right, "Replace captured face IDs", draft.replace_ids);
    auto* seed = new QSpinBox;
    seed->setObjectName("surfaceSeed");
    seed->setPrefix("Surface seed   ");
    seed->setRange(0, 1000000);
    seed->setValue(draft.seed);
    left->addWidget(seed);
    auto* hint = new QLabel;
    layout.addWidget(hint);
    auto* buttons = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel);
    layout.addWidget(buttons);
    for (int i = 0; i < draft.channels; ++i) {
        auto& row = draft.maps[i];
        auto* page = new QWidget;
        auto* form = new QFormLayout(page);
        tabs->addTab(page, QString("UV %1").arg(i + 1));
        auto* mode = new QComboBox;
        mode->setObjectName(QString("mode%1").arg(i + 1));
        mode->addItems({"Off", "Continuous box", "Panel box"});
        mode->setCurrentIndex(int(row.mode));
        form->addRow("Projection", mode);
        auto number = [&](const char* title, double& data, double low, double high) {
            auto* spin = new QDoubleSpinBox;
            spin->setObjectName(QString("%1.%2").arg(i + 1).arg(title));
            spin->setDecimals(4);
            spin->setRange(low, high);
            spin->setValue(data);
            spin->setEnabled(mode->currentIndex() > 0);
            form->addRow(title, spin);
            QObject::connect(mode, &QComboBox::currentIndexChanged, spin,
                             [spin](int v) { spin->setEnabled(v > 0); });
            QObject::connect(spin, &QDoubleSpinBox::valueChanged, &d,
                             [&data](double v) { data = v; });
        };
        QObject::connect(mode, &QComboBox::currentIndexChanged, &d,
                         [&row](int v) { row.mode = static_cast<Mapping>(v); });
        number("Width (mm)", row.size.x, .1, 1e6);
        number("Height (mm)", row.size.y, .1, 1e6);
        number("Rotation (deg)", row.size.z, -360, 360);
        number("U offset", row.offset.x, -10000, 10000);
        number("V offset", row.offset.y, -10000, 10000);
        form->addRow(new QLabel("Random range per panel (+/-)"));
        number("U shift", row.jitter.x, 0, 10000);
        number("V shift", row.jitter.y, 0, 10000);
        number("Turn (deg)", row.offset.z, 0, 360);
        number("Scale (%)", row.jitter.z, 0, 95);
    }
    auto refresh = [&] {
        draft.weighted = weighted->isChecked();
        table->setEnabled(draft.weighted);
        int total = 0;
        for (auto slot : draft.palette)
            total += slot.weight;
        for (int i = 0; i < draft.slot_count; ++i)
            table->item(i, 2)->setText(
                total ? QString::number(100. * draft.palette[i].weight / total, 'f', 2) + "%"
                      : "-");
        bool valid = !draft.weighted || total > 0;
        buttons->button(QDialogButtonBox::Ok)->setEnabled(valid);
        hint->setText(
            valid
                ? "Use matching Multi/Sub material slots on the target. Off retains captured maps."
                : "Enter at least one positive weight or disable weighted material IDs.");
    };
    for (int i = 0; i < draft.slot_count; ++i) {
        table->setItem(i, 2, new QTableWidgetItem);
        for (int j = 0; j < 2; ++j) {
            auto* spin = new QSpinBox;
            spin->setRange(j ? 0 : 1, j ? 10000 : 65535);
            auto& field = j ? draft.palette[i].weight : draft.palette[i].id;
            spin->setValue(field);
            table->setCellWidget(i, j, spin);
            QObject::connect(spin, &QSpinBox::valueChanged, &d, [&field, &refresh](int v) {
                field = v;
                refresh();
            });
        }
    }
    QObject::connect(weighted, &QCheckBox::toggled, &d, refresh);
    QObject::connect(buttons, &QDialogButtonBox::accepted, &d, &QDialog::accept);
    QObject::connect(buttons, &QDialogButtonBox::rejected, &d, &QDialog::reject);
    refresh();
    if (tectonkit::editor::run(d) != QDialog::Accepted)
        return false;
    draft.seed = seed->value();
    if (!draft.valid())
        return false;
    value = draft;
    return true;
}
} // namespace tectonkit::editor
