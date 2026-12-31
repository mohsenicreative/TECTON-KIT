// SPDX-FileCopyrightText: 2026 Mohammadreza Mohseni
// SPDX-License-Identifier: Apache-2.0
// TECTON KIT | Original author: Mohammadreza Mohseni
// https://github.com/mohsenicreative/TECTON-KIT

#include "designer.hpp"
#include <QApplication>
#include <QCheckBox>
#include <QComboBox>
#include <QDialog>
#include <QDialogButtonBox>
#include <QDirIterator>
#include <QDoubleSpinBox>
#include <QFileDialog>
#include <QFileInfo>
#include <QGridLayout>
#include <QGroupBox>
#include <QLabel>
#include <QLineEdit>
#include <QListWidget>
#include <QMouseEvent>
#include <QPainter>
#include <QPushButton>
#include <QSignalBlocker>
#include <QSpinBox>
#include <QTextDocument>
#include <algorithm>
#include <cmath>

namespace tectonkit::designer {
namespace {
QDoubleSpinBox* number(double low, double high) {
    auto* n = new QDoubleSpinBox;
    n->setRange(low, high);
    n->setDecimals(3);
    n->setKeyboardTracking(false);
    return n;
}
struct Triple {
    std::array<QDoubleSpinBox*, 3> fields{};
    void init(QGridLayout& grid, int line, const char* title, double lo, double hi) {
        grid.addWidget(new QLabel(title), line, 0);
        int column = 1;
        for (auto& n : fields) {
            n = number(lo, hi);
            grid.addWidget(n, line, column++);
        }
    }
    void set(Point p) {
        fields[0]->setValue(p.x);
        fields[1]->setValue(p.y);
        fields[2]->setValue(p.z);
    }
};
QString title(const Element& e) {
    return QString("%1   %2   %3 × %4 × %5 mm%6")
        .arg(e.id + 1)
        .arg(e.mesh.vertices.empty() ? "Panel" : "Mesh")
        .arg(e.size.x)
        .arg(e.size.y)
        .arg(e.size.z)
        .arg(e.enabled ? "" : "   Off");
}
// Draw the same dimensions, addresses and footprints used by the CPU generator.
bool draw(QLabel& label, const Motif& motif, int selected, int seed) {
    QPixmap pix(920, 560);
    pix.fill(QColor("#182329"));
    QPainter p(&pix);
    p.setRenderHint(QPainter::Antialiasing);
    double scale = std::min(530. / motif.width, 336. / motif.depth);
    double left = (920 - motif.width * scale) * .5, top = (560 - motif.depth * scale) * .5;
    const QRectF cell(left, top, motif.width * scale, motif.depth * scale);
    p.fillRect(cell, QColor("#2b3c44"));
    auto point = [&](planar::Point2 a) {
        return QPointF(left + scale * a.x, cell.bottom() - scale * a.y);
    };
    const Lattice lattice{PatternId::motif, seed, 0, 0, 0, 0, 0};
    std::size_t remaining = 150000;
    const bool ok =
        motif_layout(motif, lattice, {{0, 0}, {motif.width, motif.depth}}, 0, {},
                     std::max(motif.width, motif.depth) * .45,
                     [&](const planar::Ring& ring, PanelKey key, const Element& e, Point, double) {
                         const auto cost = 1 + e.mesh.triangles.size();
                         if (cost > remaining)
                             return false;
                         remaining -= cost;
                         bool primary = key.row == 0 && key.column == e.id;
                         QColor fill(e.id == selected ? "#77dccd" : "#719db3");
                         if (!primary)
                             fill = fill.darker(210);
                         p.setBrush(fill);
                         p.setPen(QPen(QColor("#15252a"), 1.5));
                         if (e.mesh.vertices.empty()) {
                             QPolygonF poly;
                             for (auto v : ring)
                                 poly << point(v);
                             p.drawPolygon(poly);
                         } else {
                             auto a = point(ring[0]), u = point(ring[1]) - a,
                                  v = point(ring[3]) - a;
                             auto at = [&](unsigned i) {
                                 auto q = e.mesh.vertices[i];
                                 return a + u * q.x + v * q.y;
                             };
                             p.setPen(QPen(QColor(21, 37, 42, 110), 1));
                             for (auto [i, j, k] : e.mesh.triangles) {
                                 QPolygonF tri;
                                 tri << at(i) << at(j) << at(k);
                                 p.drawPolygon(tri);
                             }
                         }
                         return true;
                     });
    p.setBrush(Qt::NoBrush);
    p.setPen(QPen(QColor("#ffffff"), 2, Qt::DashLine));
    p.drawRect(cell);
    p.end();
    if (ok)
        label.setPixmap(pix.scaled(460, 280, Qt::KeepAspectRatio, Qt::SmoothTransformation));
    else
        label.setText("Preview limit reached. Check the cell pitch and element sizes.");
    return ok;
}
} // namespace
bool edit(Design& design, const std::vector<editor::Node>& nodes, const Capture& capture,
          int seed) {
    Design draft = design;
    auto& m = draft.motif;
    auto& rows = m.elements;
    if (!m.valid())
        return false;
    QDialog d(QApplication::activeWindow());
    d.setWindowTitle("TECTON KIT  /  Motif designer");
    auto* main = new QVBoxLayout(&d);
    auto* file = new QHBoxLayout;
    main->addLayout(file);
    auto* name = new QLineEdit(QString::fromStdWString(draft.name));
    name->setMaxLength(80);
    name->setObjectName("motifName");
    file->addWidget(new QLabel("Motif"));
    file->addWidget(name, 1);
    auto button = [](QHBoxLayout& line, const char* text) {
        auto* b = new QPushButton(text);
        b->setAutoDefault(false);
        b->setObjectName(text);
        line.addWidget(b);
        return b;
    };
    auto* open = button(*file, "Load preset...");
    auto* saveAs = button(*file, "Save preset...");
    auto* body = new QHBoxLayout;
    main->addLayout(body);
    auto* left = new QVBoxLayout;
    body->addLayout(left);
    auto* list = new QListWidget;
    list->setMinimumWidth(310);
    left->addWidget(new QLabel("Elements"));
    left->addWidget(list, 1);
    auto* actions = new QHBoxLayout;
    left->addLayout(actions);
    auto* add = button(*actions, "Add panel");
    auto* duplicate = button(*actions, "Duplicate");
    auto* remove = button(*actions, "Remove");
    auto* source = new QComboBox;
    source->setSizeAdjustPolicy(QComboBox::AdjustToMinimumContentsLengthWithIcon);
    source->setObjectName("meshSource");
    source->addItem("Choose a scene mesh", 0u);
    for (auto& n : nodes)
        source->addItem(QString::fromStdWString(n.name) + "  #" + QString::number(n.handle),
                        n.handle);
    left->addWidget(source);
    auto* meshActions = new QHBoxLayout;
    left->addLayout(meshActions);
    auto* grab = button(*meshActions, "Capture mesh");
    auto* clear = button(*meshActions, "Convert to panel");
    auto* info = new QLabel("Capture replaces the selected shape with a static copy.\nOnly whole "
                            "mesh elements are placed.");
    left->addWidget(info);
    auto* right = new QVBoxLayout;
    body->addLayout(right);
    auto* preview = new QLabel;
    preview->setObjectName("motifPreview");
    preview->setFixedSize(460, 280);
    preview->setAlignment(Qt::AlignCenter);
    right->addWidget(preview, 0, Qt::AlignCenter);
    auto* cell = new QHBoxLayout;
    right->addLayout(cell);
    auto* width = number(.1, 100000);
    auto* depth = number(.1, 100000);
    width->setObjectName("pitchU");
    cell->addWidget(new QLabel("Cell U (mm)"));
    cell->addWidget(width);
    cell->addWidget(new QLabel("V (mm)"));
    cell->addWidget(depth);
    auto* box = new QGroupBox("Selected element");
    right->addWidget(box);
    auto* grid = new QGridLayout(box);
    auto* enabled = new QCheckBox("Enabled");
    grid->addWidget(enabled, 0, 0);
    int column = 1;
    for (auto text : {"U", "V", "N"})
        grid->addWidget(new QLabel(text), 0, column++);
    Triple center, size, variation;
    center.init(*grid, 1, "Base center (mm)", -100000, 100000);
    size.init(*grid, 2, "Size (mm)", .1, 100000);
    variation.init(*grid, 3, "Max reduction (%)", 0, 95);
    size.fields[0]->setObjectName("sizeU");
    auto* angle = number(-360000, 360000);
    grid->addWidget(new QLabel("Rotation (deg)"), 4, 0);
    grid->addWidget(angle, 4, 1);
    auto* hint = new QLabel;
    main->addWidget(hint);
    auto* buttons = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel);
    buttons->button(QDialogButtonBox::Ok)->setText("Use motif");
    main->addWidget(buttons);
    bool loading = false;
    auto refresh = [&] {
        int i = list->currentRow();
        if (loading || i < 0)
            return;
        auto& e = rows[i];
        list->item(i)->setText(title(e));
        bool room = rows.size() < Motif::capacity;
        add->setEnabled(room);
        duplicate->setEnabled(room);
        remove->setEnabled(rows.size() > 1);
        clear->setEnabled(!e.mesh.vertices.empty());
        grab->setEnabled(source->currentIndex() > 0);
        const bool valid = !name->text().trimmed().isEmpty() && m.valid();
        buttons->button(QDialogButtonBox::Ok)->setEnabled(valid);
        saveAs->setEnabled(valid);
        hint->setText(valid ? "Dashed outline = one cell. Preview uses the current seed before "
                              "repeats, scene rotation and layers."
                            : "Enter a name and check geometry limits.");
        draw(*preview, m, e.id, seed);
    };
    // Bind only the changed coordinate. Other values may have more precision than the display.
    auto bind = [&](QDoubleSpinBox* spin, auto assign) {
        QObject::connect(spin, &QDoubleSpinBox::valueChanged, &d, [&, assign](double v) {
            if (loading || list->currentRow() < 0)
                return;
            assign(rows[list->currentRow()], v);
            refresh();
        });
    };
    bind(width, [&](Element&, double v) { m.width = v; });
    bind(depth, [&](Element&, double v) { m.depth = v; });
    bind(angle, [](Element& e, double v) { e.angle = v; });
    auto bindTriple = [&](Triple& widgets, Point Element::* member) {
        int i = 0;
        for (auto axis : {&Point::x, &Point::y, &Point::z})
            bind(widgets.fields[i++],
                 [member, axis](Element& e, double v) { (e.*member).*axis = v; });
    };
    bindTriple(center, &Element::center);
    bindTriple(size, &Element::size);
    bindTriple(variation, &Element::variation);
    auto select = [&](int i) {
        if (loading || i < 0)
            return;
        loading = true;
        const auto& e = rows[i];
        center.set(e.center);
        size.set(e.size);
        variation.set(e.variation);
        angle->setValue(e.angle);
        enabled->setChecked(e.enabled);
        loading = false;
        refresh();
    };
    auto rebuild = [&](int i) {
        loading = true;
        list->clear();
        for (auto& e : rows)
            list->addItem(title(e));
        name->setText(QString::fromStdWString(draft.name));
        width->setValue(m.width);
        depth->setValue(m.depth);
        list->setCurrentRow(i);
        loading = false;
        select(i);
    };
    auto append = [&](Element e) {
        e.id = 0;
        while (std::any_of(rows.begin(), rows.end(), [&](auto& old) { return e.id == old.id; }))
            ++e.id;
        rows.push_back(std::move(e));
        if (!m.valid()) {
            rows.pop_back();
            hint->setText("This copy exceeds the motif mesh budget.");
            return;
        }
        rebuild(int(rows.size()) - 1);
    };
    QObject::connect(list, &QListWidget::currentRowChanged, &d, select);
    QObject::connect(name, &QLineEdit::textChanged, &d, [&] {
        if (!loading) {
            draft.name = name->text().trimmed().toStdWString();
            refresh();
        }
    });
    QObject::connect(enabled, &QCheckBox::toggled, &d, [&](bool on) {
        if (!loading && list->currentRow() >= 0) {
            rows[list->currentRow()].enabled = on;
            refresh();
        }
    });
    QObject::connect(source, &QComboBox::currentIndexChanged, &d, refresh);
    QObject::connect(add, &QPushButton::clicked, &d, [&] {
        Element e;
        e.center = {m.width / 2, m.depth / 2, 0};
        e.size = {std::max(.1, m.width / 2), std::max(.1, m.depth / 2), 20};
        append(e);
    });
    QObject::connect(duplicate, &QPushButton::clicked, &d,
                     [&] { append(rows[list->currentRow()]); });
    QObject::connect(remove, &QPushButton::clicked, &d, [&] {
        int i = list->currentRow();
        rows.erase(rows.begin() + i);
        rebuild(std::min(i, int(rows.size()) - 1));
    });
    QObject::connect(clear, &QPushButton::clicked, &d, [&] {
        auto& e = rows[list->currentRow()];
        e.mesh = {};
        e.visible.clear();
        refresh();
    });
    QObject::connect(grab, &QPushButton::clicked, &d, [&] {
        auto& e = rows[list->currentRow()];
        Element snapshot;
        if (!capture(source->currentData().toUInt(), snapshot)) {
            hint->setText("Cannot capture this node. Use valid XY geometry within 8,192 vertices "
                          "and 16,384 faces.");
            return;
        }
        auto backup = e;
        e.mesh = std::move(snapshot.mesh);
        e.visible = std::move(snapshot.visible);
        if (!m.valid()) {
            e = std::move(backup);
            hint->setText("Combined motif exceeds its mesh budget.");
            return;
        }
        refresh();
    });

    QObject::connect(open, &QPushButton::clicked, &d, [&] {
        auto path =
            QFileDialog::getOpenFileName(&d, "Load motif", {}, "TECTON KIT (*.tecton.json)");
        if (path.isEmpty())
            return;
        if (!load(path.toStdWString(), draft)) {
            hint->setText("Invalid, unsupported or oversized preset. Draft unchanged.");
            return;
        }
        rebuild(0);
    });
    QObject::connect(saveAs, &QPushButton::clicked, &d, [&] {
        QFileDialog dialog(&d, "Save motif");
        dialog.setAcceptMode(QFileDialog::AcceptSave);
        dialog.setNameFilter("TECTON KIT (*.tecton.json)");
        dialog.setDefaultSuffix("tecton.json");
        if (dialog.exec() != QDialog::Accepted)
            return;
        auto path = dialog.selectedFiles().value(0);
        if (!path.endsWith(".tecton.json", Qt::CaseInsensitive)) {
            hint->setText("Use a filename ending in .tecton.json.");
            return;
        }
        hint->setText(save(path.toStdWString(), draft) ? "Preset saved to " + path
                                                       : "Could not save this preset.");
    });
    QObject::connect(buttons, &QDialogButtonBox::accepted, &d, &QDialog::accept);
    QObject::connect(buttons, &QDialogButtonBox::rejected, &d, &QDialog::reject);
    rebuild(0);
    if (d.exec() != QDialog::Accepted)
        return false;
    design = std::move(draft);
    return true;
}
} // namespace tectonkit::designer
