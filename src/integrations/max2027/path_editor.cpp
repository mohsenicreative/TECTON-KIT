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
    dialog.setWindowTitle("TECTON KIT — Path & Corners");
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
    auto* bend = new QComboBox;
    bend->setObjectName("bend");
    bend->addItems({"Flexible sweep", "Rigid tangent", "Flat chord fit"});
    bend->setCurrentIndex(int(settings.bend));
    auto diagrams = [](QComboBox* combo, visual::Diagram first) {
        combo->setIconSize({48, 27});
        for (int i = 0; i < combo->count(); ++i) {
            auto image = visual::diagram(static_cast<visual::Diagram>(int(first) + i), {96, 54});
            image.setDevicePixelRatio(2);
            combo->setItemIcon(i, QPixmap::fromImage(image));
        }
    };
    diagrams(bend, visual::Diagram::sweep);
    form->addRow("Panel placement", bend);
    auto* height = number("Wall Height (mm)", settings.height, .1, 100000);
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
    diagrams(corner, visual::Diagram::miter);
    corner->setCurrentIndex(int(settings.join));
    form->addRow("Corners", corner);
    auto* radius = number("Radius (mm)", settings.radius, .1, 10000);
    auto* split = new QCheckBox("Split panels at corners");
    split->setObjectName("split");
    split->setChecked(settings.split_corners);
    form->addRow(split);
    auto* angle = number("Minimum turn (deg)", settings.split_angle, 1, 170);
    auto* gap = number("Corner joint (mm)", settings.corner_gap, 0, 10000);
    gap->setSpecialValueText("Use Panel Joint");
    gap->setSingleStep(.1);
    gap->setDecimals(1);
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
        draft.bend = Bend(bend->currentIndex());
        draft.split_corners = split->isChecked();
        draft.split_angle = angle->value();
        draft.corner_gap = gap->value();
        form->setRowVisible(angle, draft.split_corners);
        form->setRowVisible(gap, draft.split_corners);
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
        QString guidance;
        switch (draft.bend) {
        case Bend::flexible:
            guidance = "Panels bend along the path. Joints are measured on the developed surface.";
            break;
        case Bend::rigid:
            guidance = "Keep dimensions and align to the midpoint tangent. Long panels can overlap "
                       "or stand off the curve.";
            break;
        case Bend::chord:
            guidance =
                "Keep panels flat. Fit their width between endpoints to retain joint positions.";
            break;
        }
        if (draft.split_corners)
            guidance +=
                " Turns at or above the threshold cut through the full wall after transforms.";
        hint->setText(guidance);
        preview->request([&] {
            auto g = scene.options;
            g.path = draft;
            preview->draw(g);
        });
    };
    for (auto* s : dialog.findChildren<QDoubleSpinBox*>())
        QObject::connect(s, &QDoubleSpinBox::valueChanged, &dialog, refresh);
    for (auto* c : {side, corner, bend})
        QObject::connect(c, &QComboBox::currentIndexChanged, &dialog, refresh);
    for (auto* c : {unwrap, reverse, split})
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
