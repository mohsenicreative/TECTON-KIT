// SPDX-FileCopyrightText: 2026 Mohammadreza Mohseni
// SPDX-License-Identifier: Apache-2.0
// TECTON KIT | Original author: Mohammadreza Mohseni
// https://github.com/mohsenicreative/TECTON-KIT

#include "editor.hpp"
#include "preview.hpp"
#include "window.hpp"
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
#include <QScreen>
#include <QScrollArea>
#include <QSpinBox>
#include <QStackedWidget>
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
        channels << "Rotate";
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
bool edit(std::vector<Row>& rows, const std::vector<Node>& nodes, const Scene& scene) {
    auto draft = rows;
    QDialog dialog(QApplication::activeWindow());
    dialog.setWindowTitle("TECTON KIT — Influence Layers");
    auto* main = new QVBoxLayout(&dialog);
    auto* scroller = new QScrollArea;
    scroller->setObjectName("layerBody");
    scroller->setWidgetResizable(true);
    scroller->setFrameShape(QFrame::NoFrame);
    auto* content = new QWidget;
    auto* body = new QHBoxLayout(content);
    body->setSizeConstraint(QLayout::SetMinimumSize);
    scroller->setWidget(content);
    main->addWidget(scroller, 1);
    auto* left = new QVBoxLayout;
    body->addLayout(left);
    auto* preview = new Preview(scene, true);
    left->addWidget(preview);
    auto* list = new QListWidget;
    list->setMinimumWidth(300);
    list->setSpacing(3);
    left->addWidget(new QLabel("Layers (top to bottom)"));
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
    auto* lift = button("Random lift", 5);
    auto* scatter = button("Scatter", 6);
    auto* stripes = button("Grid gaps", 7);
    auto* inspector = new QWidget;
    // Both pages participate in the size hint. The first Add must not put the
    // transform controls outside a dialog originally sized for the preview alone.
    auto* pages = new QStackedWidget;
    auto* start = new QLabel(
        "<h3>Build an influence</h3>"
        "<p>Choose <b>Add</b> to set a source, strength and transform. "
        "Layers run from top to bottom.</p>"
        "<p>For a starting point, try <b>Random lift</b>, <b>Scatter</b> or <b>Grid gaps</b>.</p>"
        "<p>Choose <b>Influence Weights</b> to see where the selected layer acts.</p>");
    start->setObjectName("emptyLayers");
    start->setWordWrap(true);
    start->setAlignment(Qt::AlignTop | Qt::AlignLeft);
    start->setMargin(12);
    start->setMinimumWidth(300);
    pages->addWidget(start);
    pages->addWidget(inspector);
    body->addWidget(pages);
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
    auto* pick = new QPushButton("Pick in viewport");
    pick->setObjectName("pickSource");
    form->addRow(pick);
    auto* file = new QLineEdit;
    auto* browse = new QPushButton("Browse...");
    form->addRow(browse, file);
    auto* frame = combo("Frame", {"Surface   U / V / N", "World   X / Y / Z"});
    auto* projection = combo("Projection", {"UV / XY", "VN / YZ", "NU / ZX", "3D"});
    auto* radius = new QDoubleSpinBox;
    radius->setObjectName("influenceRadius");
    radius->setRange(0.1, 1000000);
    form->addRow("Radius / period (mm)", radius);
    auto* handle = new QPushButton("Edit radius in viewport");
    handle->setObjectName("armRadius");
    handle->setAutoDefault(false);
    handle->setCheckable(true);
    handle->setToolTip("Drag the gold ring to set grid spacing or reach. Spline reach is measured "
                       "from the first guide point. Hold Shift for 10 mm increments.");
    form->addRow(handle);
    std::shared_ptr<HandleTool> tool;
    Point anchor{};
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
    auto* advanced = new QCheckBox("Edit falloff and seed");
    form->addRow(advanced);
    auto* falloff = new QCheckBox("Drag falloff rings instead of radius");
    falloff->setObjectName("armFalloff");
    falloff->setToolTip("Drag the outer orange start or inner blue end ring. Shift snaps to 5%. At "
                        "100% drag from the center.");
    form->addRow(falloff);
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
    auto* coach = new QGroupBox("Selected layer");
    auto* help = new QLabel;
    help->setWordWrap(true);
    help->setMinimumWidth(300);
    auto* notes = new QVBoxLayout(coach);
    notes->addWidget(help);
    form->addRow(coach);
    const QStringList tips = {
        "Weight sets one strength for every panel. At 50%, a 20 mm lift moves each panel 10 mm.",
        "Period sets the repeat distance of the grid. Try Threshold to leave openings in the "
        "pattern.",
        "Panels get a repeatable random weight. Change the seed for a new arrangement.",
        "Bright areas apply more of the transform. Invert to favor the dark areas.",
        "The nearest point on the spline has full strength. Radius sets where its influence ends.",
        "Move a helper to move the strongest effect. Adjust Radius to extend its reach.",
        "Depth is measured forward from the camera. Radius sets the distance at which weight "
        "reaches zero."};
    auto* hint = new QLabel;
    main->addWidget(hint);
    auto* buttons = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel);
    auto* apply = scene.commit ? buttons->addButton(QDialogButtonBox::Apply) : nullptr;
    if (scene.reloadLayers) {
        auto* reload = buttons->addButton("Reload layers", QDialogButtonBox::ActionRole);
        reload->setObjectName("reloadLayers");
        reload->setToolTip("Discard unapplied changes and reload the current frame.");
        QObject::connect(reload, &QPushButton::clicked, &dialog, [&] {
            scene.reloadLayers();
            dialog.reject();
        });
    }
    bool applied = false;
    main->addWidget(buttons);
    bool loading = false;
    auto sync = [&](const Row& r) {
        if (!tool)
            return;
        Handle h{anchor, r.radius, 0, true};
        h.world = r.world;
        h.plane = r.projection == Projection::xyz ? 0 : int(r.projection);
        h.center = h.coordinates(anchor);
        h.low = r.low;
        h.high = r.high;
        h.falloff = falloff->isChecked() && r.kind != SourceKind::grid && h.low < h.high;
        tool->sync(h);
    };
    QObject::connect(falloff, &QCheckBox::toggled, &dialog, [&](bool on) {
        if (on)
            advanced->setChecked(true);
        int i = list->currentRow();
        if (i >= 0 && i < int(draft.size()))
            sync(draft[i]);
    });
    QObject::connect(handle, &QPushButton::toggled, &dialog, [&](bool on) {
        tool.reset();
        if (!on)
            return;
        auto i = list->currentRow();
        if (!scene.arm || i < 0 || i >= int(draft.size())) {
            handle->setChecked(false);
            return;
        }
        auto r = draft[i];
        anchor = {};
        if (r.kind != SourceKind::grid) {
            LayerStack stack;
            r.muted = false;
            r.chance = 100;
            if (!scene.resolve || !scene.resolve({r}, stack) || stack.rows.empty() ||
                stack.rows.front().guides.empty()) {
                handle->setChecked(false);
                hint->setText("Choose a valid source before editing its radius.");
                return;
            }
            anchor = stack.rows.front().guides.front().a;
            if (!r.world)
                anchor = stack.surface.local(anchor);
        }
        tool = scene.arm([radius, low, high](Handle h) {
            if (h.falloff) {
                low->setValue(h.low);
                high->setValue(h.high);
            } else
                radius->setValue(h.radius);
        });
        if (tool)
            sync(r);
        else
            handle->setChecked(false);
    });
    QObject::connect(list, &QListWidget::currentRowChanged, &dialog, [&] {
        handle->setChecked(false);
        falloff->setChecked(false);
    });
    for (auto* field : {kind, projection, node, frame})
        QObject::connect(field, &QComboBox::currentIndexChanged, &dialog,
                         [&] { handle->setChecked(false); });
    auto refresh = [&] {
        const int index = list->currentRow(), count = int(draft.size());
        const bool selected = index >= 0 && index < count;
        const bool space = count < LayerStack::capacity;
        for (auto* b : {add, lift, scatter, stripes})
            b->setEnabled(space);
        duplicate->setEnabled(space && selected);
        remove->setEnabled(selected);
        up->setEnabled(selected && index > 0);
        down->setEnabled(selected && index + 1 < count);
        pages->setCurrentIndex(selected ? 1 : 0);
        if (selected) {
            auto& r = draft[index];
            list->item(index)->setText(summary(r, *node));
            coach->setTitle(
                QString("Layer %1   /   %2").arg(r.slot + 1).arg(kinds.value(int(r.kind) - 1)));
            help->setText(
                tips.value(int(r.kind) - 1) +
                QString(
                    "\n\nChoose Influence Weights to see the effect. Set Preview Layer to %1 in "
                    "Max to inspect the applied layer.")
                    .arg(r.slot + 1));
            node->setEnabled(r.kind >= SourceKind::spline);
            pick->setVisible(node->isEnabled() && bool(scene.pick));
            file->setEnabled(r.kind == SourceKind::image);
            browse->setEnabled(file->isEnabled());
            level->setEnabled(r.kind == SourceKind::uniform);
            bool period = r.kind == SourceKind::grid;
            bool supports =
                scene.arm && (r.world || !scene.options.path.enabled) &&
                (period ||
                 ((r.kind == SourceKind::pivot || r.kind == SourceKind::spline) && r.handle));
            form->setRowVisible(handle, supports);
            form->setRowVisible(falloff, supports && !period);
            handle->setToolTip(
                r.world ? "Drag in the selected world plane. Shift snaps the radius to 10 mm."
                        : "Drag in the selected surface plane. Shift snaps the radius to 10 mm.");
            handle->setText(period ? "Edit period in viewport" : "Edit reach in viewport");
            if (!supports)
                handle->setChecked(false);
            if (tool)
                sync(r);
            radius->setEnabled(r.kind == SourceKind::grid || r.kind >= SourceKind::spline);
            projection->setEnabled(r.kind == SourceKind::grid ||
                                   (r.kind >= SourceKind::image && r.kind != SourceKind::camera));
        }
        if (selected) {
            for (auto* w : std::array<QWidget*, 5>{node, file, level, radius, projection})
                form->setRowVisible(w, w->isEnabled());
            for (auto* w : std::array<QWidget*, 4>{seed, low, high, curve})
                form->setRowVisible(w, advanced->isChecked());
        }
        bool valid = true;
        for (auto& r : draft)
            if (!r.valid() || (r.enabled() && ((r.kind == SourceKind::image && r.file.empty()) ||
                                               (r.kind >= SourceKind::spline && !r.handle))))
                valid = false;
        buttons->button(QDialogButtonBox::Ok)->setEnabled(valid);
        applied = false;
        if (apply)
            apply->setEnabled(valid);
        preview->request([&] {
            if (!buttons->button(QDialogButtonBox::Ok)->isEnabled())
                return preview->clear("Choose a source and check the falloff range.");
            int row = list->currentRow();
            preview->draw(scene.options, &draft,
                          row >= 0 && row < int(draft.size()) ? draft[row].slot + 1 : 0);
        });
        hint->setFixedWidth(390);
        hint->setWordWrap(true);
        hint->setText(
            !valid  ? "Check source references and falloff. Start must be below end."
            : count ? (scene.options.clip_after
                           ? "Layers apply before the final cut. Gold marks the trimming boundary."
                           : "Panels can overhang the gold outline. Enable final clipping in "
                             "Repeat to trim them.")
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
            advanced->setChecked(r.low || r.high != 100 || r.seed || r.curve != Curve::linear);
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
    QObject::connect(pick, &QPushButton::clicked, &dialog, [&] {
        if (!scene.pick || list->currentRow() < 0)
            return;
        hint->setText("Click a source in the viewport. Right-click to cancel.");
        auto slot = draft[list->currentRow()].slot;
        scene.pick(SourceKind(kind->currentIndex() + 1), [&, slot](Node selected) {
            if (list->currentRow() < 0 || draft[list->currentRow()].slot != slot)
                return;
            if (node->findData(selected.handle) < 0)
                node->addItem(QString::fromStdWString(selected.name) + "  #" +
                                  QString::number(selected.handle),
                              selected.handle);
            node->setCurrentIndex(node->findData(selected.handle));
        });
    });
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
    for (auto* b : {lift, scatter, stripes})
        QObject::connect(b, &QPushButton::clicked, &dialog, [&, b] {
            Row row;
            row.kind = b == stripes ? SourceKind::grid : SourceKind::random;
            if (b == lift)
                row.move.z = scene.options.thickness_mm * 2;
            else
                row.selection = Selection::threshold;
            row.radius = scene.options.width_mm * 2.5;
            append(row);
        });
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
    auto save = [&](bool close) {
        handle->setChecked(false);
        if (scene.commit && !applied) {
            auto error = scene.commit(draft);
            if (!error.empty()) {
                hint->setText(QString::fromStdWString(error));
                return;
            }
        }
        applied = true;
        if (close)
            dialog.accept();
        else {
            apply->setEnabled(false);
            hint->setText("Applied to the modifier. Cancel discards further changes.");
        }
    };
    QObject::connect(buttons, &QDialogButtonBox::accepted, &dialog, [&] { save(true); });
    if (apply)
        QObject::connect(apply, &QPushButton::clicked, &dialog, [&] { save(false); });
    QObject::connect(buttons, &QDialogButtonBox::rejected, &dialog, &QDialog::reject);
    rebuild(draft.empty() ? -1 : 0);
    // Qt sizes and the work area are both expressed in logical pixels.
    auto area = dialog.screen()->availableGeometry().size();
    auto preferred = content->sizeHint() + QSize(52, 115);
    dialog.resize(preferred.boundedTo(area * .92));
    if (tectonkit::editor::run(dialog) != QDialog::Accepted)
        return false;
    rows = std::move(draft);
    return true;
}
} // namespace tectonkit::editor
