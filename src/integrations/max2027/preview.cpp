// SPDX-FileCopyrightText: 2026 Mohammadreza Mohseni
// SPDX-License-Identifier: Apache-2.0
// TECTON KIT | Original author: Mohammadreza Mohseni
// https://github.com/mohsenicreative/TECTON-KIT

#include "preview.hpp"
#include <QApplication>
#include <QCheckBox>
#include <QComboBox>
#include <QDialog>
#include <QDialogButtonBox>
#include <QDoubleSpinBox>
#include <QFormLayout>
#include <QLabel>
#include <QPainter>
#include <QPushButton>
#include <QSpinBox>
#include <QTimer>
#include <algorithm>
#include <cmath>
#include <numbers>

namespace tectonkit::editor {
Preview::Preview(const Scene& input, bool) : scene(input) {
    auto* layout = new QVBoxLayout(this);
    layout->setContentsMargins(0, 0, 0, 0);
    auto* header = new QHBoxLayout;
    layout->addLayout(header);
    header->addWidget(
        new QLabel(scene.rings.empty() ? "SAMPLE   /   Layout" : "LAST EVALUATED SHAPE"));
    header->addStretch();
    auto* toggle = new QPushButton("Top view");
    toggle->setAutoDefault(false);
    toggle->setObjectName("view");
    header->addWidget(toggle);
    image = new QLabel;
    image->setObjectName("preview");
    image->setFixedSize(392, 260);
    image->setWordWrap(true);
    image->setAlignment(Qt::AlignCenter);
    layout->addWidget(image);
    stats = new QLabel;
    stats->setObjectName("summary");
    layout->addWidget(stats);
    timer = new QTimer(this);
    timer->setSingleShot(true);
    connect(timer, &QTimer::timeout, this, [this] { if (refresh) refresh(); });
    connect(toggle, &QPushButton::clicked, this, [this, toggle] {
        plan = !plan;
        toggle->setText(plan ? "3D view" : "Top view");
        if (refresh) refresh();
    });
}
void Preview::request(std::function<void()> fn) {
    refresh = std::move(fn);
    if (scene.rings.empty()) refresh();
    else timer->start(85);
}
void Preview::clear(const QString& message) {
    image->setText(message);
    stats->clear();
}
namespace {
// Orthographic software depth buffer. The dashed guide stays visible over raised panels.
QPixmap thumbnail(const Floor& f, const planar::Boundary& rings, bool plan) {
    constexpr int w = 784, h = 520;
    QImage result(w, h, QImage::Format_RGB32);
    result.fill(qRgb(26, 33, 40));
    auto project = [&](Point p) {
        if (plan)
            return Point{p.x, -p.y, p.z};
        double y = -.6 * p.x + .8 * p.y;
        return Point{.8 * p.x + .6 * p.y, -.8 * y - .6 * p.z, -.6 * y + .8 * p.z};
    };
    double x0 = 1e30, x1 = -1e30, y0 = x0, y1 = x1;
    auto bounds = [&](Point p) {
        auto q = project(p);
        x0 = std::min(x0, q.x);
        x1 = std::max(x1, q.x);
        y0 = std::min(y0, q.y);
        y1 = std::max(y1, q.y);
    };
    for (auto& ring : rings)
        for (auto p : ring)
            bounds({p.x, p.y, 0});
    for (auto p : f.mesh.vertices)
        bounds(p);
    double scale = std::min((w - 48) / std::max(.01, x1 - x0), (h - 48) / std::max(.01, y1 - y0));
    auto pixel = [&](Point p) {
        auto q = project(p);
        return Point{w * .5 + (q.x - (x1 + x0) * .5) * scale,
                     h * .5 + (q.y - (y1 + y0) * .5) * scale, q.z};
    };
    std::vector<double> depth(w * h, -1e30);
    auto cross2 = [](Point a, Point b, double x, double y) {
        return (b.x - a.x) * (y - a.y) - (b.y - a.y) * (x - a.x);
    };
    auto light = [](Point n) {
        return std::clamp(.65 + .25 * n.z - .3 * n.x - .25 * n.y, .25, 1.15);
    };
    std::size_t work = 24000000;
    for (std::size_t i = 0; i < f.mesh.triangles.size(); ++i) {
        QColor tint(108, 198, 191);
        auto tri = f.mesh.triangles[i];
        auto u = f.mesh.vertices[tri[0]], v = f.mesh.vertices[tri[1]], r = f.mesh.vertices[tri[2]];
        auto a = pixel(u), b = pixel(v), c = pixel(r);
        double area = cross2(a, b, c.x, c.y);
        if (area >= -1e-8)
            continue;
        Point normal{(v.y - u.y) * (r.z - u.z) - (v.z - u.z) * (r.y - u.y),
                     (v.z - u.z) * (r.x - u.x) - (v.x - u.x) * (r.z - u.z),
                     (v.x - u.x) * (r.y - u.y) - (v.y - u.y) * (r.x - u.x)};
        double len = std::hypot(normal.x, normal.y, normal.z);
        double base = light({normal.x / len, normal.y / len, normal.z / len});
        int left = int(std::min({a.x, b.x, c.x})), right = int(std::max({a.x, b.x, c.x}));
        int top = int(std::min({a.y, b.y, c.y})), bottom = int(std::max({a.y, b.y, c.y}));
        auto cost = std::size_t(right - left + 1) * (bottom - top + 1);
        if (cost > work)
            return {};
        work -= cost;
        for (int y = top; y <= bottom; ++y)
            for (int x = left; x <= right; ++x) {
                double l = cross2(b, c, x, y) / area, m = cross2(c, a, x, y) / area, n = 1 - l - m;
                if (std::min({l, m, n}) < -1e-9)
                    continue;
                double z = l * a.z + m * b.z + n * c.z;
                if (z < depth[y * w + x])
                    continue;
                depth[y * w + x] = z;
                double k = base;
                if (!f.normals.empty()) {
                    auto& normals = f.normals[i];
                    k = l * light(normals[0]) + m * light(normals[1]) + n * light(normals[2]);
                }
                k = std::min(k, 1.);
                result.setPixel(
                    x, y, qRgb(int(tint.red() * k), int(tint.green() * k), int(tint.blue() * k)));
            }
    }
    QPainter painter(&result);
    painter.setRenderHint(QPainter::Antialiasing);
    painter.setPen(QPen(QColor("#ffce78"), 2, Qt::DashLine));
    for (auto& ring : rings) {
        QPolygonF outline;
        for (auto p : ring) {
            auto q = pixel({p.x, p.y, 0});
            outline << QPointF(q.x, q.y);
        }
            painter.drawPolygon(outline);
    }
    painter.end();
    return QPixmap::fromImage(
        result.scaled(w / 2, h / 2, Qt::IgnoreAspectRatio, Qt::SmoothTransformation));
}
} // namespace
void Preview::draw(const PanelPattern& settings, const std::vector<Row>* rows, int) try {
    auto rings = scene.rings;
    auto g = settings;
    g.surface = {};
    if (rings.empty()) {
        double w = 5.4 * g.width_mm, h = 6.7 * g.depth_mm;
            rings = {{{0, 0}, {w, 0}, {w, h}, {0, h}},
                     {{.32 * w, .3 * h}, {.55 * w, .3 * h}, {.55 * w, .6 * h}, {.32 * w, .6 * h}}};
    }
    if (rows) {
        g.stack = {};
        if (scene.resolve) {
            if (!scene.resolve(*rows, g.stack))
                return clear("Check the selected node, image or layer settings.");
        } else {
            bool solo = std::any_of(rows->begin(), rows->end(),
                                    [](auto& r) { return r.solo && r.enabled(); });
            for (auto& r : *rows)
                if (r.enabled() && (!solo || r.solo)) {
                    if (r.kind >= SourceKind::image)
                        return clear("Evaluate the modifier to preview scene sources.");
                    auto& l = g.stack.rows.emplace_back();
                    static_cast<LayerSettings&>(l) = r;
                    l.id = r.slot + 1;
                }
        }
    } else if (!scene.available)
        return clear("Check distribution sources.");
    auto result = generate_floor(rings, g, 16 * 1024 * 1024);
    auto* f = std::get_if<Floor>(&result);
    if (!f) {
        auto* error = std::get_if<FloorError>(&result);
        if (error && *error == FloorError::empty)
            return clear("No panels remain. Check skips, cuts or presence.");
        return clear("Cannot preview this layout. Check dimensions or simplify the pattern.");
    }
    if (f->mesh.triangles.size() > 100000)
        return clear("Preview limit reached. Try a coarser pattern.");
    auto pix = thumbnail(*f, rings, plan);
    if (pix.isNull())
        return clear("Preview exceeds drawing budget.");
    image->setPixmap(pix);
    QString summary = QString("%1 panels   /   %2 triangles   /   Gold = cut boundary")
                          .arg(f->occupied_tiles)
                          .arg(f->mesh.triangles.size());
    if (f->reduced_edges || f->hard_edges)
        summary += QString("\n%1 reduced profiles, %2 left sharp")
                       .arg(f->reduced_edges)
                       .arg(f->hard_edges);
    stats->setText(summary);
} catch (...) {
    clear("Preview unavailable.");
}
bool edit_edges(EdgeSettings& settings, const Scene& scene) {
    QDialog dialog(QApplication::activeWindow());
    dialog.setWindowTitle("TECTON KIT   /   Edges and normals");
    auto* layout = new QVBoxLayout(&dialog);
    auto* body = new QHBoxLayout;
    layout->addLayout(body);
    auto* preview = new Preview(scene);
    body->addWidget(preview);
    auto* form = new QFormLayout;
    body->addLayout(form);
    auto* profile = new QComboBox;
    profile->addItems({"Sharp", "Chamfer   /   45 degrees", "Bevel   /   custom slope", "Round"});
    profile->setCurrentIndex(int(settings.profile));
    form->addRow("Panel rim", profile);
    auto* diagram = new QLabel;
    diagram->setObjectName("section");
    form->addRow(diagram);
    auto number = [&](const char* title, double value, double low, double high) {
        auto* spin = new QDoubleSpinBox;
        spin->setRange(low, high);
        spin->setValue(value);
        spin->setKeyboardTracking(false);
        form->addRow(title, spin);
        return spin;
    };
    auto* width = number("Width (mm)", settings.width, .01, 10000);
    auto* depth = number("Depth (mm)", settings.depth, .01, 10000);
    auto* segments = new QSpinBox;
    segments->setRange(2, 16);
    segments->setValue(settings.segments);
    form->addRow("Segments", segments);
    auto flag = [&](const char* title, bool state) {
        auto* box = new QCheckBox(title);
        box->setChecked(state);
        form->addRow(box);
        return box;
    };
    auto* bottom = flag("Finish underside too", settings.bottom);
    auto* smooth = flag("Generate smoothing groups", settings.smooth);
    auto* custom = flag("Write explicit corner normals", settings.explicit_normals);
    auto* angle = number("Smooth up to (deg)", settings.angle, 0, 180);
    auto* bias = number("Face bias (%)", settings.bias, 0, 100);
    bias->setToolTip("0 blends neighboring normals by corner angle. 100 uses the face normal.");
    layout->addWidget(
        new QLabel("Profiles shrink to fit narrow cuts. Captured meshes keep their shape."));
    auto* buttons = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel);
    layout->addWidget(buttons);
    auto draft = settings;
    auto refresh = [&] {
        draft = {EdgeProfile(profile->currentIndex()),
                 width->value(),
                 depth->value(),
                 segments->value(),
                 bottom->isChecked(),
                 smooth->isChecked(),
                 custom->isChecked(),
                 angle->value(),
                 bias->value()};
        bool on = draft.profile != EdgeProfile::off, round = draft.profile == EdgeProfile::round;
        static_cast<QLabel*>(form->labelForField(width))
            ->setText(round ? "Radius (mm)" : "Width (mm)");
        form->setRowVisible(width, on);
        form->setRowVisible(depth, draft.profile == EdgeProfile::bevel);
        form->setRowVisible(segments, round);
        form->setRowVisible(bottom, on);
        form->setRowVisible(angle, draft.smooth || draft.explicit_normals);
        form->setRowVisible(bias, draft.explicit_normals);
        QPixmap pix(262, 80);
        pix.fill(QColor("#1a2128"));
        QPainter p(&pix);
        p.setRenderHint(QPainter::Antialiasing);
        p.setPen(QPen(QColor("#ffce78"), 2));
        p.setBrush(QColor("#438780"));
        double d = draft.profile == EdgeProfile::bevel ? draft.depth : draft.width;
        double unit = on ? 54 / std::max(d, draft.width) : 0;
        QPolygonF line;
        line << QPointF(-2, 10);
        int n = round ? draft.segments : 1;
        for (int i = 0; i <= n; ++i) {
            double a = i * std::numbers::pi / (2 * n);
            line << QPointF(215 - unit * draft.width * (1 - std::sin(a)),
                            10 + unit * d * (1 - std::cos(a)));
        }
        line << QPointF(215, 82) << QPointF(-2, 82);
        p.drawPolygon(line);
        p.end();
        diagram->setPixmap(pix);
        preview->request([&] {
            auto g = scene.options;
            g.edges = draft;
            preview->draw(g);
        });
    };
    for (auto* s : dialog.findChildren<QDoubleSpinBox*>())
        QObject::connect(s, &QDoubleSpinBox::valueChanged, &dialog, refresh);
    for (auto* c : dialog.findChildren<QCheckBox*>())
        QObject::connect(c, &QCheckBox::toggled, &dialog, refresh);
    QObject::connect(profile, &QComboBox::currentIndexChanged, &dialog, refresh);
    QObject::connect(segments, &QSpinBox::valueChanged, &dialog, refresh);
    QObject::connect(buttons, &QDialogButtonBox::accepted, &dialog, &QDialog::accept);
    QObject::connect(buttons, &QDialogButtonBox::rejected, &dialog, &QDialog::reject);
    refresh();
    if (dialog.exec() != QDialog::Accepted)
        return false;
    settings = draft;
    return true;
}
} // namespace tectonkit::editor
