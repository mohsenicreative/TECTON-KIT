// SPDX-FileCopyrightText: 2026 Mohammadreza Mohseni
// SPDX-License-Identifier: Apache-2.0
// TECTON KIT | Original author: Mohammadreza Mohseni
// https://github.com/mohsenicreative/TECTON-KIT

#include "preview.hpp"
#include "window.hpp"
#include <QApplication>
#include <QCheckBox>
#include <QComboBox>
#include <QDialog>
#include <QDialogButtonBox>
#include <QDoubleSpinBox>
#include <QFormLayout>
#include <QLabel>
#include <QPushButton>
namespace tectonkit::editor {
bool edit_path(PathSettings& settings, const Scene& scene) {
    QDialog dialog(QApplication::activeWindow());
    dialog.setWindowTitle("TECTON KIT   /   Follow spline");
    auto* layout = new QVBoxLayout(&dialog);
    auto* body = new QHBoxLayout;
    layout->addLayout(body);
    auto* preview = new Preview(scene);
    body->addWidget(preview);
    auto* form = new QFormLayout;
    body->addLayout(form);
    auto number = [&](const char* title, double value, double low, double high) {
        auto* spin = new QDoubleSpinBox;
        spin->setObjectName(title);
        spin->setRange(low, high);
        spin->setValue(value);
        spin->setKeyboardTracking(false);
        form->addRow(title, spin);
        return spin;
    };
    auto* height = number("Height (mm)", settings.height, .1, 100000);
    auto* side = new QComboBox;
    side->addItems({"Center", "Left of path", "Right of path"});
    side->setObjectName("alignment");
    side->setCurrentIndex(int(settings.alignment));
    form->addRow("Align", side);
    auto* offset = number("Offset (mm)", settings.offset, -100000, 100000);
    auto* reverse = new QCheckBox("Reverse direction");
    reverse->setChecked(settings.reverse);
    form->addRow(reverse);
    auto* seam = number("Loop seam (%)", settings.seam, 0, 100);
    form->setRowVisible(seam, settings.closed);
    auto* corner = new QComboBox;
    corner->setObjectName("corner");
    corner->addItems({"Miter", "Bevel", "Round"});
    corner->setCurrentIndex(int(settings.join));
    form->addRow("Corners", corner);
    auto* radius = number("Radius (mm)", settings.radius, .1, 10000);
    auto* unwrap = new QCheckBox("Unwrap local influences");
    unwrap->setChecked(settings.unwrapped);
    unwrap->setToolTip("Use distance along the path and height for local helpers and splines. "
                       "Clear to use scene coordinates.");
    form->addRow(unwrap);
    auto* hint = new QLabel;
    hint->setWordWrap(true);
    hint->setFixedWidth(280);
    form->addRow(hint);
    layout->addWidget(new QLabel(
        settings.closed
            ? "Closed loop   /   One joint at the seam. Final clipping is always on."
            : "Open spline   /   The first knot starts the layout. Positive offset moves right."));
    auto* buttons = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel);
    buttons->button(QDialogButtonBox::Ok)->setText(settings.enabled ? "Apply" : "Enable path");
    layout->addWidget(buttons);
    auto draft = settings;
    auto refresh = [&] {
        draft.enabled = true;
        draft.height = height->value();
        draft.alignment = Alignment(side->currentIndex());
        draft.offset = offset->value();
        draft.reverse = reverse->isChecked();
        draft.seam = seam->value();
        draft.join = Join(corner->currentIndex());
        draft.radius = radius->value();
        draft.unwrapped = unwrap->isChecked();
        form->setRowVisible(radius, draft.join != Join::miter);
        static_cast<QLabel*>(form->labelForField(radius))
            ->setText(draft.join == Join::bevel ? "Setback (mm)" : "Radius (mm)");
        hint->setText(draft.unwrapped ? "Local U measures distance along the path. V measures "
                                        "height. Local helpers and splines follow the surface."
                                      : "Local helpers and splines use the original scene "
                                        "positions. Choose 3D projection to include height.");
        preview->request([&] {
            auto g = scene.options;
            g.path = draft;
            preview->draw(g);
        });
    };
    for (auto* s : dialog.findChildren<QDoubleSpinBox*>())
        QObject::connect(s, &QDoubleSpinBox::valueChanged, &dialog, refresh);
    for (auto* c : {side, corner})
        QObject::connect(c, &QComboBox::currentIndexChanged, &dialog, refresh);
    for (auto* c : {unwrap, reverse})
        QObject::connect(c, &QCheckBox::toggled, &dialog, refresh);
    QObject::connect(buttons, &QDialogButtonBox::accepted, &dialog, &QDialog::accept);
    QObject::connect(buttons, &QDialogButtonBox::rejected, &dialog, &QDialog::reject);
    refresh();
    if (tectonkit::editor::run(dialog) != QDialog::Accepted)
        return false;
    settings = draft;
    return true;
}
} // namespace tectonkit::editor
