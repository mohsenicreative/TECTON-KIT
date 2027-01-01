// SPDX-FileCopyrightText: 2027 Mohammadreza Mohseni
// SPDX-License-Identifier: Apache-2.0

#include "preview.hpp"
#include "window.hpp"
#include <QCheckBox>
#include <QComboBox>
#include <QDoubleSpinBox>
#include <QFileDialog>
#include <QFormLayout>
#include <QLabel>
#include <QMouseEvent>
#include <QPainter>
#include <QSignalBlocker>
#include <cmath>
#include <numbers>

namespace tectonkit::editor {
namespace {
constexpr double rad = std::numbers::pi / 180;
class Dial final : public QWidget {
    QPointF start;
    double u0{}, v0{}, a0{}, previous{}, delta{};
    bool rotating = false;
    QPointF center() const { return QRectF(rect()).center(); }
    double angle(QPointF p) const {
        auto offset = p - center();
        return std::atan2(-offset.y(), offset.x()) / rad;
    }
    void paintEvent(QPaintEvent*) override {
        QPainter p(this);
        p.setRenderHint(QPainter::Antialiasing);
        p.fillRect(rect(), QColor("#19242b"));
        p.translate(center());
        p.setPen(QColor("#3c535e"));
        for (int i = -6; i <= 6; ++i) {
            p.drawLine(i * 16, -72, i * 16, 72);
            p.drawLine(-96, i * 16, 96, i * 16);
        }
        QColor cyan("#58d6c8"), gold("#ffbc65");
        p.setPen(QPen(gold, 2));
        p.drawEllipse(QPointF(), 80, 80);
        for (int i = 0; i < 24; ++i) {
            p.drawLine(80, 0, i % 6 ? 84 : 89, 0);
            p.rotate(15);
        }
        p.setPen(cyan);
        p.drawText(96, 5, "U");
        p.drawText(10, -84, "V");
        p.save();
        p.rotate(-a->value());
        p.setPen(QPen(gold, 2));
        p.drawLine(0, 0, 80, 0);
        p.setBrush(gold);
        p.drawEllipse(QPointF(80, 0), 6, 6);
        p.restore();
        auto x = std::remainder(u->value() / pitch, 1.) * 80;
        auto y = -std::remainder(v->value() / pitch, 1.) * 80;
        p.setPen(QPen(cyan, 2));
        p.drawLine(QPointF(x - 10, y), QPointF(x + 10, y));
        p.drawLine(QPointF(x, y - 10), QPointF(x, y + 10));
        p.setBrush(cyan);
        p.drawEllipse(QPointF(x, y), 4, 4);
    }
    void mousePressEvent(QMouseEvent* e) override {
        if (e->button() != Qt::LeftButton)
            return;
        start = e->position();
        rotating = QLineF(center(), start).length() >= 68;
        u0 = u->value();
        v0 = v->value();
        a0 = a->value();
        previous = angle(start);
        delta = 0;
    }
    void mouseMoveEvent(QMouseEvent* e) override {
        auto pos = e->position();
        if (!(e->buttons() & Qt::LeftButton)) {
            setCursor(QLineF(center(), pos).length() >= 68 ? Qt::CrossCursor : Qt::SizeAllCursor);
            return;
        }
        auto snap = [&](double n, double unit) {
            return e->modifiers() & Qt::ShiftModifier ? std::round(n / unit) * unit : n;
        };
        if (rotating) {
            if (QLineF(center(), pos).length() < 8)
                return;
            double next = angle(pos);
            delta += std::remainder(next - previous, 360.);
            previous = next;
            a->setValue(snap(a0 + delta, 15));
        } else {
            u->setValue(snap(u0 + (pos - start).x() * pitch / 80, 10));
            v->setValue(snap(v0 - (pos - start).y() * pitch / 80, 10));
        }
    }

  public:
    QDoubleSpinBox *u, *v, *a;
    double pitch;
};
} // namespace
// Orient the ring on the nearest eligible triangle under the pattern origin.
// Keep U/V as the editable coordinates even on a tilted target.
Handle layout_handle(const Scene& scene, const PanelPattern& g) {
    Handle h{{g.origin_u_mm, g.origin_v_mm, 0},
             std::max(1., g.width_mm + g.gap_mm) * .6,
             g.angle_degrees};
    if (!scene.target)
        return h;
    const auto& mesh = scene.target->mesh;
    double best = scene.projection.distance;
    for (std::size_t i = 0; i < mesh.triangles.size(); ++i) {
        if (scene.projection.selected &&
            (i >= scene.target->selected.size() || !scene.target->selected[i]))
            continue;
        auto face = mesh.triangles[i];
        auto a = mesh.vertices[face[0]], b = mesh.vertices[face[1]], c = mesh.vertices[face[2]];
        double x = b.x - a.x, y = b.y - a.y, u = c.x - a.x, v = c.y - a.y;
        double det = x * v - y * u;
        if (std::abs(det) < 1e-10)
            continue;
        double du = h.center.x - a.x, dv = h.center.y - a.y;
        double s = (du * v - dv * u) / det, t = (dv * x - du * y) / det;
        if (s < 0 || t < 0 || s + t > 1)
            continue;
        double z = a.z + s * (b.z - a.z) + t * (c.z - a.z);
        if (!std::isfinite(z) || std::abs(z) > best)
            continue;
        best = std::abs(z);
        h.center.z = z;
        h.slopeU = ((b.z - a.z) * v - (c.z - a.z) * y) / det;
        h.slopeV = (x * (c.z - a.z) - u * (b.z - a.z)) / det;
    }
    return h;
}
bool edit_layout(PanelPattern& draft, const Scene& scene) {
    QDialog d;
    d.setWindowTitle("TECTON KIT — Layout Studio");
    auto* root = new QVBoxLayout(&d);
    auto* body = new QHBoxLayout;
    root->addLayout(body);
    auto* preview = new Preview(scene);
    body->addWidget(preview);
    auto* right = new QVBoxLayout;
    body->addLayout(right);
    auto* dial = new Dial;
    dial->setObjectName("layoutDial");
    dial->setMinimumSize(248, 200);
    dial->setMouseTracking(true);
    dial->pitch = std::max(1., draft.width_mm + draft.gap_mm);
    right->addWidget(dial);
    right->addWidget(new QLabel("Drag inside to move • Drag ring to rotate"));
    right->addWidget(new QLabel("Hold Shift to snap to 10 mm or 15°"));
    auto* form = new QFormLayout;
    right->addLayout(form);
    auto field = [&](const char* id, const char* title, double value, double limit) {
        auto* b = new QDoubleSpinBox;
        b->setObjectName(id);
        b->setRange(-limit, limit);
        b->setDecimals(3);
        b->setValue(value);
        form->addRow(title, b);
        return b;
    };
    dial->u = field("layoutU", "Origin U (mm)", draft.origin_u_mm, 100000);
    dial->v = field("layoutV", "Origin V (mm)", draft.origin_v_mm, 100000);
    dial->a = field("layoutAngle", "Rotation (°)", draft.angle_degrees, 360000);
    std::shared_ptr<HandleTool> tool;
    auto g = draft;
    std::function<void()> previewGroup;
    auto refresh = [&] {
        dial->update();
        if (tool)
            tool->sync(layout_handle(scene, g));
        preview->request([&] {
            preview->draw(g);
            if (previewGroup)
                previewGroup();
        });
    };
    auto bind = [&](QDoubleSpinBox* box, double& value) {
        QObject::connect(box, &QDoubleSpinBox::valueChanged, &d, [&](double x) {
            value = x;
            refresh();
        });
    };
    bind(dial->u, g.origin_u_mm);
    bind(dial->v, g.origin_v_mm);
    bind(dial->a, g.angle_degrees);
    auto* row = new QHBoxLayout;
    right->addLayout(row);
    auto action = [&](const char* title, auto fn) {
        auto* b = new QPushButton(title);
        b->setAutoDefault(false);
        QObject::connect(b, &QPushButton::clicked, &d, fn);
        row->addWidget(b);
    };
    action("−90°", [&] { dial->a->setValue(dial->a->value() - 90); });
    action("+90°", [&] { dial->a->setValue(dial->a->value() + 90); });
    action("Reset", [&] {
        dial->u->setValue(0);
        dial->v->setValue(0);
        dial->a->setValue(0);
    });
    root->addWidget(new QLabel(
        scene.viewport
            ? "Cyan wires preview the draft over the original mesh. Apply to update geometry."
            : "Source preview only. Evaluate the modifier or simplify the target mesh."));
    if (scene.arm) {
        auto* arm = new QPushButton("Edit in active viewport");
        arm->setObjectName("armLayout");
        arm->setCheckable(true);
        arm->setAutoDefault(false);
        arm->setToolTip("Drag the cyan cross to move or the gold circle to rotate in the editing "
                        "plane. Right-click during a drag to restore it.");
        root->addWidget(arm);
        QObject::connect(arm, &QPushButton::toggled, &d, [&, arm](bool on) {
            tool.reset();
            if (on) {
                tool = scene.arm([dial](Handle h) {
                    dial->u->setValue(h.center.x);
                    dial->v->setValue(h.center.y);
                    dial->a->setValue(h.angle);
                });
                if (!tool) {
                    arm->setChecked(false);
                    arm->setText("Activate a viewport and retry");
                    return;
                }
                refresh();
            }
            arm->setText(on ? "Drag cross or ring in viewport • Click here to finish"
                            : "Edit in active viewport");
        });
    }
    LayoutOptions settings;
    auto* files = new QHBoxLayout;
    auto* load = new QPushButton("Load layout…");
    auto* save = new QPushButton("Save layout…");
    load->setObjectName("loadLayout");
    save->setObjectName("saveLayout");
    auto* fileStatus = new QLabel("Presets exclude scene links and layers.");
    fileStatus->setWordWrap(true);
    files->addWidget(load);
    files->addWidget(save);
    files->addWidget(fileStatus, 1);
    root->addLayout(files);
    auto choose = [&](bool saving) {
        QFileDialog picker(&d, saving ? "Save layout" : "Load layout");
        picker.setOption(QFileDialog::DontUseNativeDialog);
        picker.setAcceptMode(saving ? QFileDialog::AcceptSave : QFileDialog::AcceptOpen);
        picker.setFileMode(saving ? QFileDialog::AnyFile : QFileDialog::ExistingFile);
        picker.setNameFilter("TECTON layout (*.layout.json)");
        picker.setDefaultSuffix("layout.json");
        if (run(picker) != QDialog::Accepted)
            return;
        auto path = picker.selectedFiles().value(0);
        if (path.isEmpty())
            return;
        if (saving) {
            fileStatus->setText(save_configuration(path.toStdWString(), g)
                                    ? "Saved layout."
                                    : "Could not save this layout.");
            return;
        }
        if (!load_configuration(path.toStdWString(), g)) {
            fileStatus->setText("Invalid or unreadable layout. Draft unchanged.");
            return;
        }
        settings.loaded = true;
        QSignalBlocker u(dial->u), v(dial->v), a(dial->a);
        dial->u->setValue(g.origin_u_mm);
        dial->v->setValue(g.origin_v_mm);
        dial->a->setValue(g.angle_degrees);
        dial->pitch = g.width_mm + g.gap_mm;
        fileStatus->setText("Loaded " + QFileInfo(path).fileName() +
                            ". Apply to update the active layout.");
        refresh();
    };
    QObject::connect(load, &QPushButton::clicked, &d, [&] { choose(false); });
    QObject::connect(save, &QPushButton::clicked, &d, [&] { choose(true); });
    auto* scope = new QComboBox;
    auto* report = new QLabel;
    scope->setObjectName("layoutScope");
    report->setObjectName("scopeStatus");
    report->setWordWrap(true);
    report->setMinimumHeight(3 * report->fontMetrics().lineSpacing());
    scope->addItems({"Active modifier only", "Match active origin and angle",
                     "Apply relative changes", "Align coplanar outlines"});
    auto* capture = new QPushButton("Capture selection");
    capture->setObjectName("captureSelection");
    capture->setAutoDefault(false);
    capture->setToolTip("Select objects in Max. Capture other topmost Tecton Pattern modifiers. "
                        "Instances share one edit.");
    auto* group = new QHBoxLayout;
    group->addWidget(scope, 1);
    group->addWidget(capture);
    root->addLayout(group);
    auto* sync = new QWidget;
    auto* choices = new QHBoxLayout(sync);
    choices->setContentsMargins(0, 0, 0, 0);
    auto* pattern = new QCheckBox("Pattern and repeat");
    auto* dimensions = new QCheckBox("Size and joints");
    auto* distribution = new QCheckBox("Distribution");
    pattern->setObjectName("syncPattern");
    dimensions->setObjectName("syncSize");
    distribution->setObjectName("syncDistribution");
    choices->addWidget(new QLabel("Also match"));
    for (auto* box : {pattern, dimensions, distribution})
        choices->addWidget(box);
    auto* links = new QComboBox;
    links->setObjectName("layerSharing");
    links->addItems({"Keep layer links", "Follow active layers", "Restore local layers"});
    links->setToolTip("Changes apply to captured peers. Linking preserves their local layers for "
                      "later restoration.");
    choices->addWidget(links);
    root->addWidget(sync);
    sync->hide();
    root->addWidget(report);
    bool captured = false;
    scope->setVisible(bool(scene.captureSelection));
    capture->setVisible(bool(scene.captureSelection));
    capture->setEnabled(false);
    report->hide();
    auto readOptions = [&] {
        settings.mode = scope->currentIndex();
        settings.layers = settings.mode ? links->currentIndex() : 0;
        settings.pattern = settings.mode && pattern->isChecked();
        settings.size = settings.mode && dimensions->isChecked();
        settings.distribution = settings.mode && distribution->isChecked();
    };
    auto* status = new QLabel;
    status->setObjectName("groupPreview");
    status->setTextFormat(Qt::PlainText);
    status->setWordWrap(true);
    root->addWidget(status);
    status->hide();
    auto* live = preview->findChild<QCheckBox*>("liveWire");
    previewGroup = [&] {
        if (!captured || !live || !live->isChecked() || !scene.previewSelection)
            return;
        readOptions();
        status->setText(QString::fromStdWString(scene.previewSelection(g, settings)));
        status->show();
    };
    if (live)
        QObject::connect(live, &QCheckBox::toggled, &d, [&](bool enabled) {
            if (!enabled && scene.clearSelectionPreview) {
                scene.clearSelectionPreview();
                status->hide();
            }
        });
    for (auto* box : {pattern, dimensions, distribution})
        QObject::connect(box, &QCheckBox::toggled, &d, [&] {
            if (captured)
                refresh();
        });
    QObject::connect(links, &QComboBox::currentIndexChanged, &d, [&] {
        if (captured)
            refresh();
    });
    QObject::connect(scope, &QComboBox::currentIndexChanged, &d, [&](int mode) {
        captured = false;
        status->hide();
        capture->setEnabled(mode != 0);
        sync->setVisible(mode != 0);
        for (auto* box : {pattern, dimensions, distribution}) {
            box->setEnabled(mode != 3);
            box->setChecked(mode == 3);
        }
        scene.captureSelection(0);
        report->setVisible(mode != 0);
        report->setText("Select other objects in Max and capture them. The active modifier is "
                        "always included.");
    });
    QObject::connect(capture, &QPushButton::clicked, &d, [&] {
        auto result = scene.captureSelection(scope->currentIndex());
        captured = !result.empty();
        status->hide();
        if (captured)
            refresh();
        report->setText(captured ? QString::fromStdWString(result)
                                 : "No additional topmost Tecton Pattern modifiers found. Select "
                                   "other objects and retry.");
    });
    auto* buttons = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel);
    buttons->button(QDialogButtonBox::Ok)->setText("Apply Layout");
    QObject::connect(buttons, &QDialogButtonBox::accepted, &d, [&] {
        if (scope->currentIndex() && !captured) {
            report->setText("Capture the selection before applying.");
            return;
        }
        if (scene.validateLayout) {
            readOptions();
            auto error = scene.validateLayout(g, settings);
            if (!error.empty()) {
                report->setText(QString::fromStdWString(error));
                report->show();
                return;
            }
        }
        d.accept();
    });
    QObject::connect(buttons, &QDialogButtonBox::rejected, &d, &QDialog::reject);
    root->addWidget(buttons);
    refresh();
    if (run(d) != QDialog::Accepted)
        return false;
    draft = std::move(g);
    return true;
}
} // namespace tectonkit::editor
