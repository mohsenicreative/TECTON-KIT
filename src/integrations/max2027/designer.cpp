// SPDX-FileCopyrightText: 2026 Mohammadreza Mohseni
// SPDX-License-Identifier: Apache-2.0
// TECTON KIT | Original author: Mohammadreza Mohseni
// https://github.com/mohsenicreative/TECTON-KIT

#include "designer.hpp"
#include "preview.hpp"
#include "window.hpp"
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
struct Canvas final : QLabel {
    std::vector<std::pair<int, QPolygonF>> hits;
    std::function<void(int)> select;
    std::function<void(QPointF, Qt::KeyboardModifiers)> moveBy;
    QPointF last;
    bool dragging = false;
    double scale = 1;
    void mousePressEvent(QMouseEvent* event) override {
        if (event->button() != Qt::LeftButton)
            return;
        dragging = false;
        for (auto it = hits.rbegin(); it != hits.rend(); ++it) {
            if (it->second.containsPoint(event->position() * 2, Qt::OddEvenFill)) {
                last = event->position();
                dragging = true;
                select(it->first);
                return;
            }
        }
    }
    void mouseMoveEvent(QMouseEvent* event) override {
        if (!dragging || !(event->buttons() & Qt::LeftButton))
            return;
        const auto delta = (event->position() - last) / scale;
        last = event->position();
        moveBy({delta.x(), -delta.y()}, event->modifiers());
    }
    void mouseReleaseEvent(QMouseEvent*) override { dragging = false; }
};
bool draw(QLabel& label, const Motif& motif, int selected, int seed, Canvas* canvas = nullptr) {
    QPixmap pix(920, 560);
    pix.fill(QColor("#182329"));
    QPainter p(&pix);
    p.setRenderHint(QPainter::Antialiasing);
    double scale = std::min(530. / motif.width, 336. / motif.depth);
    if (canvas) {
        canvas->hits.clear();
        canvas->scale = scale / 2;
    }
    double left = (920 - motif.width * scale) * .5, top = (560 - motif.depth * scale) * .5;
    const QRectF cell(left, top, motif.width * scale, motif.depth * scale);
    p.fillRect(cell, QColor("#2b3c44"));
    auto point = [&](planar::Point2 a) {
        return QPointF(left + scale * a.x, cell.bottom() - scale * a.y);
    };
    const Lattice lattice{PatternId::motif, seed, 0, 0, 0, 0, 0};
    std::size_t remaining = 150000;
    const bool ok = motif_layout(
        motif, lattice, {{0, 0}, {motif.width, motif.depth}}, 0, {},
        std::max(motif.width, motif.depth) * .45,
        [&](const planar::Ring& ring, PanelKey key, const Element& e, Point, double) {
            const auto& choice = e.choose(key, seed);
            const auto cost = 1 + choice.mesh.triangles.size();
            if (cost > remaining)
                return false;
            remaining -= cost;
            bool primary = key.row == 0 && key.column == e.id;
            QColor fill(e.id == selected ? "#77dccd" : "#719db3");
            if (!primary)
                fill = fill.darker(210);
            p.setBrush(fill);
            p.setPen(QPen(QColor("#15252a"), 1.5));
            if (canvas) {
                QPolygonF polygon;
                for (auto v : ring)
                    polygon << point(v);
                canvas->hits.emplace_back(e.id, polygon);
            }
            if (choice.mesh.vertices.empty()) {
                QPolygonF poly;
                for (auto v : ring)
                    poly << point(v);
                p.drawPolygon(poly);
            } else {
                auto a = point(ring[0]), u = point(ring[1]) - a, v = point(ring[3]) - a;
                auto at = [&](unsigned i) {
                    auto q = choice.mesh.vertices[i];
                    return a + u * q.x + v * q.y;
                };
                p.setPen(QPen(QColor(21, 37, 42, 110), 1));
                std::size_t face = 0;
                for (auto [i, j, k] : choice.mesh.triangles) {
                    QColor color = fill;
                    if (!choice.materials.empty() && choice.materials[face] != 0) {
                        color = QColor::fromHsv((choice.materials[face] * 137 + 255) % 360, 155,
                                                primary ? 222 : 108);
                    }
                    ++face;
                    p.setBrush(color);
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
    if (!ok && canvas)
        canvas->hits.clear();
    return ok;
}
} // namespace
bool browse(Design& design, const std::wstring& directory, int seed) {
    QDialog d(QApplication::activeWindow());
    d.setWindowTitle("TECTON KIT — Saved Patterns");
    d.resize(790, 540);
    QVBoxLayout layout(&d);
    QHBoxLayout bar;
    layout.addLayout(&bar);
    QLineEdit query;
    query.setPlaceholderText("Search by name, filename, panel or mesh");
    bar.addWidget(&query, 1);
    QPushButton folder("Choose folder..."), rescan("Refresh");
    bar.addWidget(&folder);
    bar.addWidget(&rescan);
    QLabel path, status;
    path.setTextFormat(Qt::PlainText);
    layout.addWidget(&path);
    QListWidget cards;
    cards.setProperty("tkCards", true);
    query.setProperty("tkSearch", true);
    cards.setViewMode(QListView::IconMode);
    cards.setMovement(QListView::Static);
    cards.setResizeMode(QListView::Adjust);
    cards.setIconSize({210, 128});
    cards.setGridSize({240, 177});
    cards.setWordWrap(true);
    layout.addWidget(&cards, 1);
    layout.addWidget(&status);
    QDialogButtonBox buttons(QDialogButtonBox::Ok | QDialogButtonBox::Cancel);
    layout.addWidget(&buttons);
    auto* use = buttons.button(QDialogButtonBox::Ok);
    use->setText("Open in Editor");
    QString root = QString::fromStdWString(directory);
    int skipped = 0;
    bool limited = false;
    auto filter = [&] {
        int first = -1, count = 0;
        for (int i = 0; i < cards.count(); ++i) {
            auto* item = cards.item(i);
            bool match = item->data(Qt::UserRole + 1)
                             .toString()
                             .contains(query.text().trimmed(), Qt::CaseInsensitive);
            item->setHidden(!match);
            if (match) {
                if (first < 0)
                    first = i;
                ++count;
            }
        }
        cards.setCurrentRow(first);
        use->setEnabled(first >= 0);
        status.setText(
            QString("%1 matching   /   %2 skipped%3")
                .arg(count)
                .arg(skipped)
                .arg(limited ? "   /   Scan limit reached. Choose a smaller folder." : ""));
    };
    auto scan = [&] {
        cards.clear();
        skipped = 0;
        limited = false;
        path.setText(path.fontMetrics().elidedText(root, Qt::ElideMiddle, 680));
        path.setToolTip(root);
        QDirIterator files(root, QStringList{"*.tecton.json"},
                           QDir::Files | QDir::Readable | QDir::NoSymLinks);
        qint64 remaining = 32 * 1024 * 1024;
        while (files.hasNext()) {
            if (cards.count() + skipped >= 128) {
                limited = true;
                break;
            }
            auto filename = files.next();
            auto length = files.fileInfo().size();
            if (length < 1 || length > qint64(byte_limit)) {
                ++skipped;
                continue;
            }
            if (length > remaining) {
                limited = true;
                break;
            }
            remaining -= length;
            Design value;
            if (!load(filename.toStdWString(), value)) {
                ++skipped;
                continue;
            }
            QLabel image;
            if (!draw(image, value.motif, -1, seed)) {
                ++skipped;
                continue;
            }
            int meshes = 0;
            for (auto& e : value.motif.elements)
                if (!e.mesh.vertices.empty())
                    ++meshes;
            auto panels = int(value.motif.elements.size()) - meshes;
            auto title = QString::fromStdWString(value.name);
            auto tags = QString("%1 × %2 mm").arg(value.motif.width).arg(value.motif.depth);
            if (meshes)
                tags += " · mesh";
            if (panels)
                tags += " · panel";
            auto* item = new QListWidgetItem(QIcon(image.pixmap()), title + "\n" + tags, &cards);
            item->setData(Qt::UserRole, filename);
            item->setData(Qt::UserRole + 1, title + " " + tags + " " + files.fileName());
            item->setToolTip(Qt::convertFromPlainText(files.fileName()));
        }
        cards.sortItems();
        filter();
    };
    QObject::connect(&query, &QLineEdit::textChanged, &d, filter);
    QObject::connect(&rescan, &QPushButton::clicked, &d, scan);
    QObject::connect(&folder, &QPushButton::clicked, &d, [&] {
        auto dir = QFileDialog::getExistingDirectory(&d, "Saved Patterns", root);
        if (!dir.isEmpty()) {
            root = dir;
            scan();
        }
    });
    QObject::connect(&cards, &QListWidget::itemDoubleClicked, &d, [&] { use->click(); });
    QObject::connect(&buttons, &QDialogButtonBox::accepted, &d, [&] {
        auto* item = cards.currentItem();
        if (item && !item->isHidden() &&
            load(item->data(Qt::UserRole).toString().toStdWString(), design))
            d.accept();
        else
            status.setText("Preset unavailable or invalid. Refresh this folder.");
    });
    QObject::connect(&buttons, &QDialogButtonBox::rejected, &d, &QDialog::reject);
    scan();
    return tectonkit::editor::run(d) == QDialog::Accepted;
}
bool edit(Design& design, const std::vector<editor::Node>& nodes, const Capture& capture, int seed,
          const std::wstring& modulePath, const editor::Pick& pick, const editor::Scene& scene) {
    Design draft = design;
    auto& m = draft.motif;
    auto& rows = m.elements;
    if (!m.valid())
        return false;
    QDialog d(QApplication::activeWindow());
    d.setWindowTitle("TECTON KIT — Pattern Editor");
    auto* main = new QVBoxLayout(&d);
    auto* file = new QHBoxLayout;
    main->addLayout(file);
    auto* name = new QLineEdit(QString::fromStdWString(draft.name));
    name->setMaxLength(80);
    name->setObjectName("motifName");
    file->addWidget(new QLabel("Repeat Unit"));
    file->addWidget(name, 1);
    auto button = [](QHBoxLayout& line, const char* text) {
        auto* b = new QPushButton(text);
        b->setAutoDefault(false);
        b->setObjectName(text);
        line.addWidget(b);
        return b;
    };
    auto* library = button(*file, "Saved Patterns...");
    auto* open = button(*file, "Load Pattern...");
    auto* saveAs = button(*file, "Save Pattern...");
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
    if (pick) {
        auto* choose = new QPushButton("Pick mesh in viewport");
        left->addWidget(choose);
        QObject::connect(choose, &QPushButton::clicked, &d, [&] {
            pick(SourceKind::pivot, [source](editor::Node selected) {
                if (source->findData(selected.handle) < 0)
                    source->addItem(QString::fromStdWString(selected.name), selected.handle);
                source->setCurrentIndex(source->findData(selected.handle));
            });
        });
    }
    auto* meshActions = new QHBoxLayout;
    left->addLayout(meshActions);
    auto* grab = button(*meshActions, "Capture mesh");
    auto* clear = button(*meshActions, "Convert to panel");
    auto* info = new QLabel("Capture replaces the selected shape with a static copy.\nOnly whole "
                            "mesh elements are placed.");
    left->addWidget(info);
    auto* right = new QVBoxLayout;
    body->addLayout(right);
    auto* variants = new QHBoxLayout;
    left->addLayout(variants);
    auto* variant = new QComboBox;
    variant->setObjectName("variant");
    variants->addWidget(variant, 1);
    auto* weight = new QSpinBox;
    weight->setObjectName("weight");
    weight->setRange(0, 10000);
    weight->setPrefix("Weight ");
    variants->addWidget(weight);
    auto* variantActions = new QHBoxLayout;
    left->addLayout(variantActions);
    auto* appendChoice = button(*variantActions, "Add variant");
    auto* drop = button(*variantActions, "Remove variant");
    grab->setToolTip("Replace the selected shape or variant from the scene.");
    appendChoice->setToolTip("Capture the selected scene node as an additional weighted choice.");
    auto* preview = new Canvas;
    preview->setCursor(Qt::OpenHandCursor);
    preview->setToolTip(
        "Drag to move. Shift + drag to size U/V. Ctrl + drag horizontally to rotate.");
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
    buttons->button(QDialogButtonBox::Ok)->setText("Apply Pattern");
    main->addWidget(buttons);
    auto wire = editor::wire_preview(buttons, scene, [&m](PanelPattern& g) {
        if (!m.valid())
            return false;
        g.distribution.pattern = PatternId::motif;
        g.motif = m;
        return true;
    });
    bool loading = false;
    int active = 0;
    auto current = [&](Element& e) -> MeshChoice& {
        return active ? e.alternatives[active - 1] : static_cast<MeshChoice&>(e);
    };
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
        {
            QSignalBlocker block(variant), mute(weight);
            const bool mesh = !e.mesh.vertices.empty();
            variant->clear();
            for (int j = 0; j <= int(e.alternatives.size()); ++j) {
                const auto& shape = j ? e.alternatives[j - 1] : static_cast<const MeshChoice&>(e);
                variant->addItem(
                    mesh ? QString("Mesh %1   (%2 faces)").arg(j + 1).arg(shape.visible.size())
                         : "Panel");
            }
            variant->setCurrentIndex(active);
            variant->setEnabled(mesh);
            weight->setValue(current(e).weight);
            weight->setEnabled(mesh);
            drop->setEnabled(!e.alternatives.empty());
            appendChoice->setEnabled(mesh && source->currentIndex() > 0 &&
                                     e.alternatives.size() + 1 < Element::max_choices);
        }
        const bool valid = !name->text().trimmed().isEmpty() && m.valid();
        buttons->button(QDialogButtonBox::Ok)->setEnabled(valid);
        saveAs->setEnabled(valid);
        hint->setText(valid ? "Dashed outline = one cell. Preview uses the current seed before "
                              "repeats, scene rotation and layers."
                            : "Check the name, mesh limits and weights. Each element needs a "
                              "positive total weight.");
        draw(*preview, m, e.id, seed, preview);
        wire();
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
        active = 0;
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
            hint->setText("This copy exceeds the pattern mesh budget.");
            return;
        }
        rebuild(int(rows.size()) - 1);
    };
    preview->select = [&](int id) {
        for (int i = 0; i < int(rows.size()); ++i)
            if (rows[i].id == id) {
                list->setCurrentRow(i);
                break;
            }
    };
    preview->moveBy = [&](QPointF delta, Qt::KeyboardModifiers keys) {
        if (list->currentRow() < 0)
            return;
        auto& e = rows[list->currentRow()];
        loading = true;
        if (keys.testFlag(Qt::ShiftModifier)) {
            e.size.x = std::clamp(e.size.x + delta.x(), .1, 100000.);
            e.size.y = std::clamp(e.size.y + delta.y(), .1, 100000.);
            size.set(e.size);
        } else if (keys.testFlag(Qt::ControlModifier)) {
            e.angle = std::clamp(e.angle + delta.x() * preview->scale, -360000., 360000.);
            angle->setValue(e.angle);
        } else {
            e.center.x = std::clamp(e.center.x + delta.x(), -100000., 100000.);
            e.center.y = std::clamp(e.center.y + delta.y(), -100000., 100000.);
            center.set(e.center);
        }
        loading = false;
        refresh();
    };
    QObject::connect(variant, &QComboBox::currentIndexChanged, &d, [&](int i) {
        if (i >= 0) {
            active = i;
            refresh();
        }
    });
    QObject::connect(weight, &QSpinBox::valueChanged, &d, [&](int value) {
        current(rows[list->currentRow()]).weight = value;
        refresh();
    });
    QObject::connect(drop, &QPushButton::clicked, &d, [&] {
        auto& e = rows[list->currentRow()];
        if (!active)
            static_cast<MeshChoice&>(e) = std::move(e.alternatives.front());
        e.alternatives.erase(e.alternatives.begin() + std::max(0, active - 1));
        active = 0;
        refresh();
    });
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
        static_cast<MeshChoice&>(e) = {};
        e.alternatives.clear();
        active = 0;
        refresh();
    });
    auto captureChoice = [&](bool addVariant) {
        auto& e = rows[list->currentRow()];
        Element snapshot;
        if (!capture(source->currentData().toUInt(), snapshot)) {
            hint->setText("Cannot capture this node. Use valid XY geometry within 8,192 vertices "
                          "and 16,384 faces.");
            return;
        }
        auto backup = e;
        if (addVariant) {
            e.alternatives.emplace_back(std::move(static_cast<MeshChoice&>(snapshot)));
        } else {
            snapshot.weight = current(e).weight;
            current(e) = std::move(static_cast<MeshChoice&>(snapshot));
        }
        if (!m.valid()) {
            e = std::move(backup);
            hint->setText("Combined pattern exceeds its mesh budget.");
            return;
        }
        if (addVariant)
            active = int(e.alternatives.size());
        refresh();
    };
    QObject::connect(grab, &QPushButton::clicked, &d, [&] { captureChoice(false); });
    QObject::connect(appendChoice, &QPushButton::clicked, &d, [&] { captureChoice(true); });
    QObject::connect(library, &QPushButton::clicked, &d, [&] {
        auto folder = QFileInfo(QString::fromStdWString(modulePath))
                          .absoluteDir()
                          .absoluteFilePath("../../../../presets");
        if (browse(draft, QDir::cleanPath(folder).toStdWString(), seed))
            rebuild(0);
    });
    QObject::connect(open, &QPushButton::clicked, &d, [&] {
        auto path =
            QFileDialog::getOpenFileName(&d, "Load Pattern", {}, "TECTON KIT (*.tecton.json)");
        if (path.isEmpty())
            return;
        if (!load(path.toStdWString(), draft)) {
            hint->setText("Invalid, unsupported or oversized preset. Draft unchanged.");
            return;
        }
        rebuild(0);
    });
    QObject::connect(saveAs, &QPushButton::clicked, &d, [&] {
        QFileDialog dialog(&d, "Save Pattern");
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
    if (tectonkit::editor::run(d) != QDialog::Accepted)
        return false;
    design = std::move(draft);
    return true;
}
} // namespace tectonkit::designer
