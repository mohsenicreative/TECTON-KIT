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
#include <QElapsedTimer>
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
namespace {
PatternResult preview_result(const Scene& scene, const planar::Boundary& rings,
                             const PanelPattern& g, Inspection& trace) {
    constexpr std::size_t limit = 16 * 1024 * 1024;
    if (!scene.target)
        return generate_pattern(rings, g, limit, &trace);
    ProjectionReport report;
    auto cfg = scene.projection;
    cfg.diagnostics = false;
    trace.capture = true;
    return conform(scene.direct ? planar::Boundary{} : rings, g, *scene.target, cfg, report, limit,
                   &trace);
}
} // namespace
// Editors with their own canvas only need a coalesced, bounded geometry pass.
std::function<void()> wire_preview(QDialogButtonBox* buttons, const Scene& scene,
                                   std::function<bool(PanelPattern&)> setup) {
    if (!scene.viewport || !scene.available)
        return [] {};
    auto* wire = buttons->addButton("Viewport", QDialogButtonBox::ActionRole);
    wire->setObjectName("liveWire");
    wire->setAutoDefault(false);
    wire->setCheckable(true);
    wire->setChecked(true);
    wire->setToolTip("Show sampled cyan edges on the evaluated layout.");
    auto* timer = new QTimer(wire);
    timer->setSingleShot(true);
    QObject::connect(timer, &QTimer::timeout, wire, [&scene, setup = std::move(setup)]() {
        try {
            auto g = scene.options;
            if (!setup(g))
                return scene.viewport(nullptr);
            g.edges = {};
            g.surface = {};
            Execution run;
            run.workers = 0;
            run.preview_limit = 512;
            run.cache_limit = 4 * 1024 * 1024;
            Inspection trace;
            trace.execution = &run;
            auto result = preview_result(scene, scene.rings, g, trace);
            scene.viewport(std::get_if<PatternGeometry>(&result));
        } catch (...) {
            scene.viewport(nullptr);
        }
    });
    QObject::connect(wire, &QPushButton::toggled, wire, [timer, &scene](bool enabled) {
        if (enabled)
            timer->start(0);
        else {
            timer->stop();
            scene.viewport(nullptr);
        }
    });
    return [timer, wire] {
        if (wire->isChecked() && !timer->isActive())
            timer->start(90);
    };
}
Preview::Preview(const Scene& input, bool layers) : scene(input) {
    auto* layout = new QVBoxLayout(this);
    layout->setContentsMargins(0, 0, 0, 0);
    auto* header = new QHBoxLayout;
    layout->addLayout(header);
    header->addWidget(new QLabel(scene.target          ? "Mesh Projection"
                                 : scene.projected     ? "Source Only (large mesh)"
                                 : scene.rings.empty() ? "Sample Layout"
                                                       : "Last Evaluated Layout"));
    header->addStretch();
    if (scene.viewport) {
        auto* wire = new QCheckBox("Viewport");
        wire->setObjectName("liveWire");
        wire->setChecked(true);
        wire->setToolTip(
            "Show sampled cyan edges over the committed mesh while this modifier is active.");
        header->addWidget(wire);
        connect(wire, &QCheckBox::toggled, this, [this](bool on) {
            live = on;
            if (!on)
                scene.viewport(nullptr);
            else if (refresh)
                refresh();
        });
    }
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
    if (layers) {
        legend = new QLabel;
        legend->setFixedSize(392, 7);
        legend->hide();
        layout->addWidget(legend);
    }
    stats = new QLabel;
    stats->setFixedWidth(392);
    stats->setMinimumHeight(stats->fontMetrics().lineSpacing() * 3);
    stats->setWordWrap(true);
    layout->addWidget(stats);
    stats->setObjectName("summary");
    auto* toolbar = new QHBoxLayout;
    layout->addLayout(toolbar);
    auto action = [&](const char* title, bool check = true) {
        auto* button = new QPushButton(title);
        button->setObjectName(title);
        button->setCheckable(check);
        button->setAutoDefault(false);
        toolbar->addWidget(button);
        return button;
    };
    if (layers)
        heat = action("Influence Weights");
    overlaps = action("Overlaps");
    manual = action("Manual");
    auto* update = action("Refresh", false);
    if (heat)
        heat->setToolTip("Show the selected layer after falloff and chance.");
    overlaps->setToolTip("Check for possible intersections between panels. Hollow or split shapes "
                         "may give extra warnings.");
    manual->setToolTip(
        "Pause automatic updates on large layouts. Use Refresh to rebuild the view.");
    fast = new QTimer(this);
    fast->setSingleShot(true);
    timer = new QTimer(this);
    auto redraw = [this] {
        timer->stop();
        fast->stop();
        coarse = false;
        if (refresh)
            refresh();
    };
    connect(update, &QPushButton::clicked, this, redraw);
    connect(manual, &QPushButton::clicked, this, redraw);
    connect(overlaps, &QPushButton::clicked, this, [this, redraw] {
        if (heat)
            heat->setChecked(false);
        redraw();
    });
    if (heat)
        connect(heat, &QPushButton::clicked, this, [this, redraw] {
            overlaps->setChecked(false);
            redraw();
        });
    connect(fast, &QTimer::timeout, this, [this] {
        coarse = true;
        if (refresh)
            refresh();
        coarse = false;
    });
    timer->setSingleShot(true);
    connect(timer, &QTimer::timeout, this, redraw);
    connect(toggle, &QPushButton::clicked, this, [this, toggle, redraw] {
        plan = !plan;
        toggle->setText(plan ? "3D view" : "Top view");
        redraw();
    });
}
void Preview::request(std::function<void()> fn) {
    refresh = std::move(fn);
    if (manual->isChecked()) {
        if (scene.viewport)
            scene.viewport(nullptr);
        stats->setText("Draft changed. Refresh to preview.");
        return;
    }
    if (scene.rings.empty()) {
        refresh();
        return;
    }
    bool burst = timer->isActive();
    bool slow = lastFullMs > 120;
    if ((burst || slow) && !fast->isActive())
        fast->start(slow ? 90 : 45);
    timer->start(slow ? std::clamp(lastFullMs, 300, 800) : burst ? 220 : 85);
}
void Preview::clear(const QString& message) {
    if (scene.viewport)
        scene.viewport(nullptr);
    if (legend)
        legend->hide();
    image->setText(message);
    stats->clear();
}
namespace {
// Orthographic software depth buffer. The dashed guide stays visible over raised panels.
QColor heatColor(const Reading& r) {
    switch (r.state) {
    case SampleState::applied:
        return QColor::fromHsvF(float((1 - r.weight) * .63), .75f, .98f);
    case SampleState::skipped:
        return QColor("#cccccc");
    case SampleState::rejected:
        return QColor("#ff5273");
    case SampleState::blocked:
        return QColor("#805e86");
    default:
        return QColor("#627080");
    }
}
// Use the same post-falloff readings and colors as the software preview.
std::vector<HeatStroke> heat_strokes(const PatternGeometry& geometry, const Inspection& trace,
                                     double size) {
    std::vector<HeatStroke> lines;
    constexpr std::size_t budget = 8192;
    lines.reserve(budget);
    const auto stride = std::max<std::size_t>(1, (trace.probes.size() + 511) / 512);
    for (std::size_t i = 0; i < trace.probes.size() && lines.size() + 2 <= budget; i += stride) {
        const auto& p = trace.probes[i];
        auto c = heatColor(p.reading);
        Point color{c.redF(), c.greenF(), c.blueF()};
        if (p.reading.state == SampleState::rejected || p.reading.state == SampleState::blocked) {
            const auto [x, y, z] = p.center;
            lines.push_back({{x - size, y - size, z}, {x + size, y + size, z}, color});
            lines.push_back({{x - size, y + size, z}, {x + size, y - size, z}, color});
            continue;
        }
        auto limit = std::min(budget, lines.size() + 16);
        for (auto face = p.first;
             face < p.end && face < geometry.mesh.triangles.size() && lines.size() < limit;
             ++face) {
            auto tri = geometry.mesh.triangles[face];
            for (int j = 0; j < 3 && lines.size() < limit; ++j)
                if (geometry.visible[face] & (1 << j))
                    lines.push_back({geometry.mesh.vertices[tri[j]],
                                     geometry.mesh.vertices[tri[(j + 1) % 3]], color});
        }
    }
    return lines;
}
QPixmap thumbnail(const PatternGeometry& f, const planar::Boundary& rings, bool plan,
                  const Inspection& inspect, bool weights, bool conflicts, bool draft,
                  const PathSettings& path) {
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
    if (draft) {
        QPainter pen(&result);
        pen.setPen(QPen(QColor("#69c8c0"), 2));
        for (auto& probe : inspect.probes) {
            if (probe.first == probe.end)
                continue;
            if (weights)
                pen.setPen(QPen(heatColor(probe.reading), 2));
            for (auto i = probe.first; i < probe.end; ++i) {
                auto t = f.mesh.triangles[i];
                for (int j = 0; j < 3; ++j)
                    if (f.visible[i] & (1 << j)) {
                        auto a = pixel(f.mesh.vertices[t[j]]),
                             b = pixel(f.mesh.vertices[t[(j + 1) % 3]]);
                        pen.drawLine(QPointF(a.x, a.y), QPointF(b.x, b.y));
                    }
            }
        }
        pen.end();
        return QPixmap::fromImage(result.scaled(w / 2, h / 2));
    }
    std::vector<double> depth(w * h, -1e30);
    auto cross2 = [](Point a, Point b, double x, double y) {
        return (b.x - a.x) * (y - a.y) - (b.y - a.y) * (x - a.x);
    };
    auto light = [](Point n) {
        return std::clamp(.65 + .25 * n.z - .3 * n.x - .25 * n.y, .25, 1.15);
    };
    std::size_t work = 24000000;
    std::size_t index = 0;
    for (std::size_t i = 0; i < f.mesh.triangles.size(); ++i) {
        while (index < inspect.probes.size() && inspect.probes[index].end <= i)
            ++index;
        QColor tint(108, 198, 191);
        if (index < inspect.probes.size()) {
            auto& probe = inspect.probes[index];
            if (weights)
                tint = heatColor(probe.reading);
            if (conflicts && probe.conflict)
                tint = QColor("#ff475c");
        }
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
                k = weights ? 1. : std::min(k, 1.);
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
        if (path.enabled && !path.closed)
            painter.drawPolyline(outline);
        else
            painter.drawPolygon(outline);
    }
    if (path.enabled && !inspect.guides.empty()) {
        auto& start = inspect.guides.back();
        auto a = pixel(start.a), b = pixel(start.b);
        painter.setPen(QPen(QColor("#ff825c"), 5));
        painter.drawLine(QPointF(a.x, a.y), QPointF(b.x, b.y));
    }
    if (weights) {
        painter.setPen(QPen(QColor("#ffffff"), 2));
        for (auto& line : inspect.guides) {
            auto a = pixel(line.a), b = pixel(line.b);
            painter.drawLine(QPointF(a.x, a.y), QPointF(b.x, b.y));
        }
        painter.setPen(Qt::NoPen);
        for (auto& probe : inspect.probes) {
            if (probe.reading.state != SampleState::rejected &&
                probe.reading.state != SampleState::blocked)
                continue;
            auto q = pixel(probe.center);
            painter.setBrush(heatColor(probe.reading));
            painter.drawEllipse(QPointF(q.x, q.y), 4, 4);
        }
    }
    painter.end();
    return QPixmap::fromImage(
        result.scaled(w / 2, h / 2, Qt::IgnoreAspectRatio, Qt::SmoothTransformation));
}
} // namespace
void Preview::draw(const PanelPattern& settings, const std::vector<Row>* rows, int layer) try {
    auto rings = scene.rings;
    auto g = settings;
    g.surface = {};
    if (rings.empty()) {
        double w = 5.4 * g.width_mm, h = 6.7 * g.depth_mm;
        if (g.path.enabled) {
            rings = {{{0, 0}, {w, 0}, {w, h}}};
            if (g.path.closed)
                rings[0].push_back({0, h});
        } else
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
    const bool weights = heat && heat->isChecked();
    if (weights && !layer)
        return clear("Select a distribution layer to see its weights.");
    QElapsedTimer latency;
    latency.start();
    inspection.layer = layer;
    inspection.execution = coarse ? &draftRun : &fullRun;
    inspection.execution->workers = 0;
    inspection.execution->preview_limit = coarse && !weights ? 512 : 0;
    inspection.execution->cache_limit = 4 * 1024 * 1024;
    if (coarse) {
        g.edges = {};
        g.surface = {};
        g.path.tolerance = std::max(g.path.tolerance, 2.);
    }
    auto result = preview_result(scene, rings, g, inspection);
    if (auto* error = std::get_if<PatternError>(&result);
        error && *error == PatternError::empty && weights && !inspection.probes.empty())
        result = PatternGeometry{};
    auto* f = std::get_if<PatternGeometry>(&result);
    if (!f) {
        auto* error = std::get_if<PatternError>(&result);
        if (error && *error == PatternError::invalid_openings)
            return clear("Check opening positions and clearances. Leave space between cuts and the "
                         "boundary.");
        if (error && *error == PatternError::invalid_path)
            return clear("Check the spline, bend radius, offset and thickness. The path must not "
                         "fold back on itself.");
        if (error && *error == PatternError::empty)
            return clear("No panels remain. Check skips, cuts or presence.");
        if (scene.target)
            return clear(
                "Projection unavailable. Check selected faces, reach and preview complexity.");
        return clear("Cannot preview this layout. Check dimensions or simplify the pattern.");
    }
    if (f->mesh.triangles.size() > 100000)
        return clear("Preview limit reached. Try a coarser pattern.");
    bool conflicts = overlaps->isChecked() && !coarse;
    if (conflicts)
        inspection.analyze(*f);
    auto pix = thumbnail(*f, rings, plan, inspection, weights, conflicts, coarse, g.path);
    if (pix.isNull())
        return clear("Too many pieces to preview. Try larger panels.");
    if (live && weights && scene.heatmap)
        scene.heatmap(heat_strokes(*f, inspection, .08 * std::min(g.width_mm, g.depth_mm)));
    else if (live && scene.viewport)
        scene.viewport(f);
    image->setPixmap(pix);
    QString summary = QString("%1 panels   /   %2 triangles   /   Gold = cut boundary")
                          .arg(f->occupied_tiles)
                          .arg(f->mesh.triangles.size());
    if (g.path.enabled)
        summary = QString("%1 panels   /   Path %2 mm\nGold = input spline    Coral = start")
                      .arg(f->occupied_tiles)
                      .arg(f->path_length, 0, 'f', 1);
    if (g.path.enabled && g.path.split_corners)
        summary += f->joint_bands ? QString("\nCorner joint bands: %1").arg(f->joint_bands)
                                  : QString("\nNo turns meet this angle after corner treatment.");
    if (f->reduced_edges || f->hard_edges)
        summary += QString("\n%1 reduced profiles, %2 left sharp")
                       .arg(f->reduced_edges)
                       .arg(f->hard_edges);
    if (legend)
        legend->setVisible(weights);
    if (weights) {
        QPixmap ramp(legend->size());
        QPainter bar(&ramp);
        for (int x = 0; x < ramp.width(); ++x) {
            bar.setPen(heatColor({layer, double(x) / (ramp.width() - 1), SampleState::applied}));
            bar.drawLine(x, 0, x, ramp.height() - 1);
        }
        bar.end();
        legend->setPixmap(ramp);
        std::array<int, 5> counts{};
        for (auto& p : inspection.probes)
            ++counts[std::size_t(p.reading.state)];
        auto count = [&](SampleState state) { return counts[std::size_t(state)]; };
        summary = QString("Layer %1    Blue 0%  →  Green 50%  →  Red 100%").arg(layer);
        summary += QString("\nGray   %1 skipped, %2 inactive")
                       .arg(count(SampleState::skipped))
                       .arg(count(SampleState::inactive));
        summary += QString("\nPink   %1 rejected     /     Purple   %2 blocked")
                       .arg(count(SampleState::rejected))
                       .arg(count(SampleState::blocked));
        stats->setToolTip("Counts include candidate centers before clipping. Earlier layers or "
                          "base density can block a panel.");
    } else
        stats->setToolTip({});
    if (conflicts)
        summary += QString("\n%1 possible overlap pairs in red%2")
                       .arg(inspection.pairs)
                       .arg(inspection.incomplete ? " (partial scan)" : "");
    if (coarse)
        summary = "Fast draft   /   Full layout and edge checks pending";
    if (!coarse)
        lastFullMs = int(std::min<qint64>(latency.elapsed(), 10000));
    stats->setText(summary);
} catch (...) {
    clear("Preview unavailable.");
}
bool edit_edges(EdgeSettings& settings, const Scene& scene) {
    QDialog dialog(QApplication::activeWindow());
    dialog.setWindowTitle("TECTON KIT — Edges & Shading");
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
    if (tectonkit::editor::run(dialog) != QDialog::Accepted)
        return false;
    settings = draft;
    return true;
}
} // namespace tectonkit::editor
