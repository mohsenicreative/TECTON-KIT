// SPDX-FileCopyrightText: 2026 Mohammadreza Mohseni
// SPDX-License-Identifier: Apache-2.0
// TECTON KIT | Original author: Mohammadreza Mohseni
// https://github.com/mohsenicreative/TECTON-KIT

#include "preview.hpp"
#include "window.hpp"
#include <QApplication>
#include <QDialogButtonBox>
#include <QDoubleSpinBox>
#include <QFormLayout>
#include <QLabel>
#include <QListWidget>
#include <QPushButton>
#include <algorithm>
namespace tectonkit::editor {
bool edit_cuts(CutDraft& value, const Scene& scene) {
    QDialog dialog(QApplication::activeWindow());
    dialog.setWindowTitle("TECTON KIT   /   Architectural openings");
    auto draft = value;
    auto& settings = draft.settings;
    auto& cuts = settings.cuts;
    if (cuts.size() != draft.nodes.size() || cuts.size() > Openings::capacity)
        return false;
    auto* root = new QVBoxLayout(&dialog);
    auto* body = new QHBoxLayout;
    root->addLayout(body);
    auto* preview = new Preview(scene);
    body->addWidget(preview);
    auto* controls = new QVBoxLayout;
    body->addLayout(controls);
    auto* list = new QListWidget;
    list->setMaximumHeight(120);
    controls->addWidget(list);
    auto* actions = new QHBoxLayout;
    controls->addLayout(actions);
    auto button = [&](const char* text) {
        auto* b = new QPushButton(text);
        b->setObjectName(text);
        b->setAutoDefault(false);
        actions->addWidget(b);
        return b;
    };
    auto *door = button("Door"), *window = button("Window"), *spline = button("Spline"),
         *remove = button("Remove");
    auto* form = new QFormLayout;
    controls->addLayout(form);
    auto number = [&](const char* name, double min = 0, double max = 100000) {
        auto* b = new QDoubleSpinBox;
        b->setObjectName(name);
        b->setRange(min, max);
        b->setDecimals(1);
        b->setSuffix(" mm");
        form->addRow(name, b);
        return b;
    };
    auto *u = number("Left / U"), *v = number("Sill / V"), *width = number("Width", .1),
         *height = number("Height", .1);
    auto* pick = new QPushButton("Pick closed spline in viewport");
    pick->setObjectName("pickCut");
    form->addRow(pick);
    auto *border = number("Outer inset", 0, 10000),
         *clearance = number("Opening clearance", 0, 10000);
    border->setValue(settings.border);
    clearance->setValue(settings.clearance);
    auto* hint = new QLabel;
    hint->setWordWrap(true);
    hint->setFixedWidth(330);
    controls->addWidget(hint);
    controls->addStretch();
    auto* buttons = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel);
    root->addWidget(buttons);
    auto* ok = buttons->button(QDialogButtonBox::Ok);
    auto domain = scene.rings;
    double seamGap = 0;
    if (scene.options.path.enabled && !domain.empty()) {
        auto route = build_route(domain.front(), scene.options.path, scene.options.thickness_mm,
                                 scene.options.gap_mm);
        if (route) {
            seamGap = route->seam_gap;
            auto w = route->width, h = scene.options.path.height;
            domain = {{{0, 0}, {w, 0}, {w, h}, {0, h}}};
        } else
            domain.clear();
    }
    bool loading = false;
    auto refresh = [&] {
        if (loading)
            return;
        settings.border = border->value();
        settings.clearance = clearance->value();
        int i = list->currentRow();
        if (i >= 0 && i < int(cuts.size())) {
            auto& cut = cuts[i];
            cut.u = u->value();
            cut.v = v->value();
            cut.width = width->value();
            cut.height = height->value();
            QString title = cut.kind == CutKind::door ? "Door"
                            : cut.kind == CutKind::window
                                ? "Window"
                                : "Spline   " + QString::fromStdWString(draft.nodes[i].name);
            list->item(i)->setText(QString::number(i + 1) + "    " + title + "    /    U " +
                                   QString::number(cut.u));
        }
        bool valid = domain.empty() || std::holds_alternative<planar::Boundary>(
                                           cut_openings(domain, settings, seamGap));
        for (auto& cut : cuts)
            if (cut.kind == CutKind::spline && cut.profile.empty())
                valid = false;
        ok->setEnabled(valid);
        hint->setText(
            !valid ? "Check closed profiles, clearances and overlaps. Doors must meet a "
                     "straight bottom edge."
            : seamGap > 0
                ? "A cut crossing the end continues at the start. The seam joint stays open."
            : domain.empty()
                ? "Sample only. Evaluate the modifier to check actual dimensions."
                : "Measure from bottom left before inset. On paths U follows the wall. "
                  "Spline profiles use local XY.");
        preview->request([&] {
            auto g = scene.options;
            g.openings = settings;
            preview->draw(g);
        });
    };
    auto select = [&](int i) {
        loading = true;
        bool selected = i >= 0 && i < int(cuts.size());
        auto cut = selected ? cuts[i] : Opening{};
        remove->setEnabled(selected);
        for (auto* b : {door, window, spline})
            b->setEnabled(cuts.size() < Openings::capacity);
        u->setValue(cut.u);
        v->setValue(cut.v);
        width->setValue(cut.width);
        height->setValue(cut.height);
        form->setRowVisible(u, selected);
        form->setRowVisible(v, selected && cut.kind != CutKind::door);
        for (auto* box : {width, height})
            form->setRowVisible(box, selected && cut.kind != CutKind::spline);
        form->setRowVisible(pick, selected && cut.kind == CutKind::spline);
        loading = false;
        refresh();
    };
    auto rebuild = [&](int selected) {
        list->blockSignals(true);
        list->clear();
        for (size_t i = 0; i < cuts.size(); ++i) {
            auto& cut = cuts[i];
            if (cut.kind == CutKind::spline && scene.profile) {
                cut.profile.clear();
                scene.profile(draft.nodes[i].handle, cut.profile);
            }
            list->addItem(QString::number(i + 1) +
                          (cut.kind == CutKind::door     ? "    Door"
                           : cut.kind == CutKind::window ? "    Window"
                                                         : "    Spline") +
                          "    /    U " + QString::number(cut.u));
        }
        list->setCurrentRow(selected);
        list->blockSignals(false);
        select(selected);
    };
    QObject::connect(list, &QListWidget::currentRowChanged, &dialog, select);
    for (auto* b : {u, v, width, height, border, clearance})
        QObject::connect(b, &QDoubleSpinBox::valueChanged, &dialog, refresh);
    for (auto* b : {door, window, spline})
        QObject::connect(b, &QPushButton::clicked, &dialog, [&, b] {
            if (cuts.size() >= Openings::capacity)
                return;
            auto& cut = cuts.emplace_back();
            draft.nodes.push_back({});
            cut.kind = b == door ? CutKind::door : b == window ? CutKind::window : CutKind::spline;
            cut.u = 200;
            cut.v = b == door ? 0 : 900;
            if (b == window)
                cut.height = 1200;
            rebuild(int(cuts.size()) - 1);
        });
    QObject::connect(remove, &QPushButton::clicked, &dialog, [&] {
        int i = list->currentRow();
        if (i < 0)
            return;
        cuts.erase(cuts.begin() + i);
        draft.nodes.erase(draft.nodes.begin() + i);
        rebuild(std::min(i, int(cuts.size()) - 1));
    });
    QObject::connect(pick, &QPushButton::clicked, &dialog, [&] {
        if (!scene.pick)
            return;
        int i = list->currentRow();
        hint->setText("Pick one closed XY spline. Right-click to cancel.");
        scene.pick(SourceKind::spline, [&, i](Node n) {
            if (i < 0 || i != list->currentRow() || cuts[i].kind != CutKind::spline)
                return;
            draft.nodes[i] = std::move(n);
            rebuild(i);
        });
    });
    QObject::connect(buttons, &QDialogButtonBox::accepted, &dialog, &QDialog::accept);
    QObject::connect(buttons, &QDialogButtonBox::rejected, &dialog, &QDialog::reject);
    rebuild(cuts.empty() ? -1 : 0);
    if (run(dialog) != QDialog::Accepted)
        return false;
    value = std::move(draft);
    return true;
}
} // namespace tectonkit::editor
