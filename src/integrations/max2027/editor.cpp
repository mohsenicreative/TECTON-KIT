// SPDX-FileCopyrightText: 2026 Mohammadreza Mohseni
// SPDX-License-Identifier: Apache-2.0
// TECTON KIT | Original author: Mohammadreza Mohseni
// https://github.com/mohsenicreative/TECTON-KIT

#include "editor.hpp"
#include <QApplication>
#include <QCheckBox>
#include <QComboBox>
#include <QDialog>
#include <QDialogButtonBox>
#include <QDoubleSpinBox>
#include <QFileDialog>
#include <QFileInfo>
#include <QFormLayout>
#include <QGroupBox>
#include <QLabel>
#include <QLineEdit>
#include <QListWidget>
#include <QPushButton>
#include <QSpinBox>
#include <algorithm>
#include <array>

namespace tectonkit::editor {
namespace {
QStringList kinds{"Uniform", "Grid",           "Random",      "Bitmap",
                  "Spline",  "Pivot / helper", "Camera depth"};
QString summary(const Row& r, const QComboBox& nodes) {
    auto title = kinds.value(int(r.kind) - 1, "Invalid");
    if (r.kind == SourceKind::image)
        title += "   " + (r.file.empty() ? QString("Missing file")
                                         : QFileInfo(QString::fromStdWString(r.file)).fileName());
    if (r.kind >= SourceKind::spline)
        title +=
            "   " + (r.handle ? nodes.itemText(nodes.findData(r.handle)) : QString("Missing node"));
    QStringList channels;
    if (r.selection != Selection::transform_only)
        channels << "Presence";
    if (r.scale != Point{})
        channels << "Scale";
    if (r.move != Point{})
        channels << "Move";
    if (r.turn != Point{})
        channels << "Turn";
    if (channels.empty())
        channels << "No effect";
    return QString("%1   %2%3%4\n%5%    %6")
        .arg(r.slot + 1)
        .arg(r.muted ? "Muted   " : "", r.solo ? "Solo   " : "", title)
        .arg(r.chance)
        .arg(channels.join(" / "));
}
struct VectorInput {
    std::array<QDoubleSpinBox*, 3> values{};
    void setup(QGridLayout& grid, int line, const QString& text, double low, double high) {
        grid.addWidget(new QLabel(text), line, 0);
        int column = 1;
        for (auto& v : values) {
            v = new QDoubleSpinBox;
            v->setRange(low, high);
            v->setDecimals(3);
            grid.addWidget(v, line, column++);
        }
    }
    void set(Point p) {
        values[0]->setValue(p.x);
        values[1]->setValue(p.y);
        values[2]->setValue(p.z);
    }
    Point get() const { return {values[0]->value(), values[1]->value(), values[2]->value()}; }
};
} // namespace
bool edit(std::vector<Row>& rows, const std::vector<Node>& nodes, bool legacy) {
    auto draft = rows;
    QDialog dialog(QApplication::activeWindow());
    dialog.setWindowTitle("TECTON KIT   /   Distribution layers");
    auto* main = new QVBoxLayout(&dialog);
    auto* body = new QHBoxLayout;
    main->addLayout(body);
    auto* left = new QVBoxLayout;
    body->addLayout(left);
    auto* list = new QListWidget;
    list->setMinimumWidth(300);
    list->setSpacing(3);
    left->addWidget(new QLabel("Layer order   /   top to bottom"));
    left->addWidget(list);
    auto* actions = new QGridLayout;
    left->addLayout(actions);
    auto button = [&](const char* text, int i) {
        auto* b = new QPushButton(text);
        b->setObjectName(text);
        b->setAutoDefault(false);
        actions->addWidget(b, i / 3, i % 3);
        return b;
    };
    auto* add = button("Add", 0);
    auto* duplicate = button("Duplicate", 1);
    auto* remove = button("Remove", 2);
    auto* up = button("Up", 3);
    auto* down = button("Down", 4);
    if (legacy)
        left->addWidget(new QLabel(
            "Legacy influences run first.\nEdit them in the Legacy influences rollout."));
    auto* inspector = new QWidget;
    body->addWidget(inspector);
    auto* form = new QFormLayout(inspector);
    form->setContentsMargins(8, 0, 0, 0);
    auto* flags = new QHBoxLayout;
    auto* mute = new QCheckBox("Mute");
    auto* solo = new QCheckBox("Solo");
    auto* invert = new QCheckBox("Invert");
    for (auto* box : {mute, solo, invert})
        flags->addWidget(box);
    form->addRow(flags);
    auto combo = [&](const char* name, QStringList items) {
        auto* box = new QComboBox;
        box->setObjectName(name);
        box->addItems(items);
        form->addRow(name, box);
        return box;
    };
    auto* kind = combo("Source", kinds);
    auto* node = combo("Scene node", {});
    node->addItem("Choose a node", 0u);
    node->setSizeAdjustPolicy(QComboBox::AdjustToMinimumContentsLengthWithIcon);
    for (auto& n : nodes)
        node->addItem(QString::fromStdWString(n.name) + "  #" + QString::number(n.handle),
                      n.handle);
    auto* file = new QLineEdit;
    auto* browse = new QPushButton("Browse...");
    form->addRow(browse, file);
    auto* frame = combo("Frame", {"Surface   U / V / N", "World   X / Y / Z"});
    auto* projection = combo("Projection", {"UV / XY", "VN / YZ", "NU / ZX", "3D"});
    auto* radius = new QDoubleSpinBox;
    radius->setRange(0.1, 1000000);
    form->addRow("Radius / period (mm)", radius);
    auto number = [&](const char* title, int max = 100) {
        auto* value = new QSpinBox;
        value->setRange(0, max);
        value->setObjectName(title);
        form->addRow(title, value);
        return value;
    };
    auto* level = number("Weight (%)");
    auto* chance = number("Chance (%)");
    chance->setToolTip("Chance to apply this layer. Skipped panels keep their previous state.");
    auto* seed = number("Seed", 2147483647);
    auto* low = number("Falloff start (%)", 99);
    auto* high = number("Falloff end (%)");
    auto* curve = combo("Curve", {"Linear", "Smooth", "Step"});
    auto* selection =
        combo("Presence", {"Keep all", "Threshold at 50%", "Ordered dither", "Seeded probability"});
    auto* group = new QGroupBox("Transform about panel base");
    auto* grid = new QGridLayout(group);
    int col = 1;
    for (auto label : {"U / X", "V / Y", "N / Z"})
        grid->addWidget(new QLabel(label), 0, col++);
    VectorInput scale, move, turn;
    scale.setup(*grid, 1, "Scale delta (%)", -99, 900);
    move.setup(*grid, 2, "Move (mm)", -1000000, 1000000);
    turn.setup(*grid, 3, "Rotate (deg)", -360000, 360000);
    form->addRow(group);
    auto* hint = new QLabel;
    main->addWidget(hint);
    auto* buttons = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel);
    main->addWidget(buttons);
    bool loading = false;
    auto refresh = [&] {
        const int index = list->currentRow(), count = int(draft.size());
        const bool selected = index >= 0 && index < count;
        const bool space = count < LayerStack::capacity;
        add->setEnabled(space);
        duplicate->setEnabled(space && selected);
        remove->setEnabled(selected);
        up->setEnabled(selected && index > 0);
        down->setEnabled(selected && index + 1 < count);
        inspector->setEnabled(selected);
        if (selected) {
            auto& r = draft[index];
            list->item(index)->setText(summary(r, *node));
            node->setEnabled(r.kind >= SourceKind::spline);
            file->setEnabled(r.kind == SourceKind::image);
            browse->setEnabled(file->isEnabled());
            level->setEnabled(r.kind == SourceKind::uniform);
            radius->setEnabled(r.kind == SourceKind::grid || r.kind >= SourceKind::spline);
            projection->setEnabled(r.kind == SourceKind::grid ||
                                   (r.kind >= SourceKind::image && r.kind != SourceKind::camera));
        }
        bool valid = true;
        for (auto& r : draft)
            if (!r.valid() || (r.enabled() && ((r.kind == SourceKind::image && r.file.empty()) ||
                                               (r.kind >= SourceKind::spline && !r.handle))))
                valid = false;
        buttons->button(QDialogButtonBox::Ok)->setEnabled(valid);
        hint->setText(
            !valid ? "Check source references and falloff. Start must be below end."
            : count
                ? "Transforms follow clipping. Panels may overlap or extend beyond the boundary."
                : "Add a layer to control presence or transforms.");
    };
    auto update = [&] {
        int i = list->currentRow();
        if (loading || i < 0)
            return;
        Row& r = draft[i];
        r.muted = mute->isChecked();
        r.solo = solo->isChecked();
        r.invert = invert->isChecked();
        r.kind = SourceKind(kind->currentIndex() + 1);
        r.handle = node->currentData().toUInt();
        r.file = file->text().toStdWString();
        r.world = frame->currentIndex() == 1;
        r.projection = Projection(projection->currentIndex());
        r.selection = Selection(selection->currentIndex());
        r.curve = Curve(curve->currentIndex());
        r.low = low->value();
        r.high = high->value();
        r.chance = chance->value();
        r.level = level->value();
        r.seed = seed->value();
        r.radius = radius->value();
        r.scale = scale.get();
        r.move = move.get();
        r.turn = turn.get();
        refresh();
    };
    auto select = [&](int i) {
        if (loading)
            return;
        loading = true;
        if (i >= 0) {
            auto& r = draft[i];
            kind->setCurrentIndex(int(r.kind) - 1);
            frame->setCurrentIndex(r.world ? 1 : 0);
            node->setCurrentIndex(std::max(0, node->findData(r.handle)));
            file->setText(QString::fromStdWString(r.file));
            mute->setChecked(r.muted);
            solo->setChecked(r.solo);
            invert->setChecked(r.invert);
            projection->setCurrentIndex(int(r.projection));
            selection->setCurrentIndex(int(r.selection));
            curve->setCurrentIndex(int(r.curve));
            low->setValue(r.low);
            high->setValue(r.high);
            chance->setValue(r.chance);
            level->setValue(r.level);
            seed->setValue(r.seed);
            radius->setValue(r.radius);
            scale.set(r.scale);
            move.set(r.move);
            turn.set(r.turn);
        }
        loading = false;
        refresh();
    };
    auto rebuild = [&](int i) {
        loading = true;
        list->clear();
        for (auto& r : draft)
            list->addItem(summary(r, *node));
        list->setCurrentRow(i);
        loading = false;
        select(i);
    };
    for (auto* v : dialog.findChildren<QSpinBox*>())
        QObject::connect(v, &QSpinBox::valueChanged, &dialog, update);
    for (auto* v : dialog.findChildren<QDoubleSpinBox*>())
        QObject::connect(v, &QDoubleSpinBox::valueChanged, &dialog, update);
    for (auto* v : dialog.findChildren<QComboBox*>())
        QObject::connect(v, &QComboBox::currentIndexChanged, &dialog, update);
    for (auto* v : {mute, solo, invert})
        QObject::connect(v, &QCheckBox::toggled, &dialog, update);
    QObject::connect(file, &QLineEdit::textChanged, &dialog, update);
    QObject::connect(browse, &QPushButton::clicked, &dialog, [&] {
        auto path = QFileDialog::getOpenFileName(&dialog, "Choose a bitmap", file->text());
        if (!path.isEmpty())
            file->setText(path);
    });
    QObject::connect(list, &QListWidget::currentRowChanged, &dialog, select);
    auto append = [&](Row row) {
        int slot = 0;
        while (std::any_of(draft.begin(), draft.end(), [&](auto& r) { return r.slot == slot; }))
            ++slot;
        row.slot = slot;
        draft.push_back(row);
        rebuild(int(draft.size()) - 1);
    };
    QObject::connect(add, &QPushButton::clicked, &dialog, [&] { append({}); });
    QObject::connect(duplicate, &QPushButton::clicked, &dialog,
                     [&] { append(draft[list->currentRow()]); });
    QObject::connect(remove, &QPushButton::clicked, &dialog, [&] {
        int i = list->currentRow();
        draft.erase(draft.begin() + i);
        rebuild(std::min(i, int(draft.size()) - 1));
    });
    for (int step : {-1, 1})
        QObject::connect(step < 0 ? up : down, &QPushButton::clicked, &dialog, [&, step] {
            int i = list->currentRow();
            std::swap(draft[i], draft[i + step]);
            rebuild(i + step);
        });
    QObject::connect(buttons, &QDialogButtonBox::accepted, &dialog, &QDialog::accept);
    QObject::connect(buttons, &QDialogButtonBox::rejected, &dialog, &QDialog::reject);
    rebuild(draft.empty() ? -1 : 0);
    if (dialog.exec() != QDialog::Accepted)
        return false;
    rows = std::move(draft);
    return true;
}
} // namespace tectonkit::editor
