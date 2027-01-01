// SPDX-FileCopyrightText: 2026 Mohammadreza Mohseni
// SPDX-License-Identifier: Apache-2.0
// TECTON KIT | Original author: Mohammadreza Mohseni
// https://github.com/mohsenicreative/TECTON-KIT

#include "gallery.hpp"
#include "designer.hpp"
#include "editor.hpp"
#include "preview.hpp"
#include "window.hpp"
#include <QApplication>
#include <QCheckBox>
#include <QComboBox>
#include <QDialog>
#include <QDialogButtonBox>
#include <QDir>
#include <QDoubleSpinBox>
#include <QFile>
#include <QFileDialog>
#include <QFileInfo>
#include <QLabel>
#include <QLayout>
#include <QLineEdit>
#include <QListWidget>
#include <QMessageBox>
#include <QMouseEvent>
#include <QPushButton>
#include <QScreen>
#include <QScrollArea>
#include <QScrollBar>
#include <QSpinBox>
#include <QTableWidget>
#include <QTemporaryDir>
#include <QTimer>
#include <algorithm>
#include <cstdlib>
#include <vector>
using namespace tectonkit;
int main(int argc, char** argv) {
    QApplication app(argc, argv);
    if (qEnvironmentVariableIsSet("TK_UI_CAPTURE") ||
        qEnvironmentVariableIsSet("TK_PATH_CAPTURE") ||
        qEnvironmentVariableIsSet("TK_OPENINGS_CAPTURE"))
        app.setFont(QFont("Segoe UI", 9));
    // Observe the actual draft sent to Max, independently of the thumbnail.
    editor::Scene slope;
    slope.projected = true;
    slope.rings = {{{0, 0}, {100, 0}, {100, 80}, {0, 80}}};
    auto roof = std::make_shared<TargetMesh>();
    roof->mesh.vertices = {{0, 0, 200}, {100, 0, 250}, {100, 80, 250}, {0, 80, 200}};
    roof->mesh.triangles = {{0, 1, 2}, {0, 2, 3}};
    roof->selected = {0, 0};
    slope.target = roof;
    slope.options.width_mm = 20;
    slope.options.depth_mm = 20;
    slope.options.gap_mm = 1;
    slope.options.thickness_mm = 2;
    auto origin = slope.options;
    origin.origin_u_mm = 50;
    origin.origin_v_mm = 25;
    auto fit = editor::layout_handle(slope, origin);
    if (fit.center.z != 225 || fit.slopeU != .5 || fit.slopeV != 0)
        return 95;
    for (int axis = 0; axis < 3; ++axis) {
        fit.plane = axis;
        auto p = fit.restore(fit.coordinates({1, 2, 3}));
        if (p.x != 1 || p.y != 2 || p.z != 3)
            return 96;
    }
    bool projected = false, cleared = false;
    slope.viewport = [&](const PatternGeometry* f) {
        if (!f) {
            cleared = true;
            return;
        }
        double lo = 1.e9, hi = -1.e9;
        for (auto p : f->mesh.vertices) {
            lo = std::min(lo, p.z);
            hi = std::max(hi, p.z);
        }
        projected = lo > 180 && hi - lo > 35;
    };
    for (bool direct : {false, true}) {
        slope.direct = direct;
        slope.projection.exact = direct;
        slope.projection.selected = false;
        projected = cleared = false;
        editor::Preview preview(slope);
        preview.draw(slope.options);
        if (!projected || cleared)
            return 93;
        slope.projection.selected = true;
        preview.draw(slope.options);
        if (!cleared)
            return 94;
    }
    fit.radius = 60;
    if (fit.displayRadius(1000) != 60 || fit.displayRadius(10000) < 349 ||
        fit.displayRadius(100) > 11)
        return 97;
    fit.influence = true;
    if (fit.displayRadius(10000) != 60 || fit.threshold(25) != 45)
        return 98;
    {
        editor::Scene test;
        test.rings = slope.rings;
        std::vector<editor::HeatStroke> strokes;
        test.heatmap = [&](auto& lines) { strokes = lines; };
        editor::Preview view(test, true);
        view.findChild<QPushButton*>("Influence Weights")->click();
        std::vector<editor::Row> rows(1);
        for (int level : {0, 100}) {
            rows.front().level = level;
            view.draw(slope.options, &rows, 1);
            if (strokes.empty() || strokes.size() > 8192)
                return 99;
            auto color = strokes.front().rgb;
            if ((color.x > color.z) != (level == 100))
                return 100;
        }
    }
    PanelPattern layout;
    layout.width_mm = 97;
    layout.gap_mm = 3;
    QTimer::singleShot(0, [] {
        auto* d = editor::current.data();
        auto* dial = d->findChild<QWidget*>("layoutDial");
        auto mouse = [&](QEvent::Type type, QPointF delta) {
            auto pos = QRectF(dial->rect()).center() + delta;
            QMouseEvent e(type, pos, pos, type == QEvent::MouseMove ? Qt::NoButton : Qt::LeftButton,
                          type == QEvent::MouseButtonRelease ? Qt::NoButton : Qt::LeftButton,
                          Qt::ShiftModifier);
            QApplication::sendEvent(dial, &e);
        };
        mouse(QEvent::MouseButtonPress, {});
        mouse(QEvent::MouseMove, {17, -9});
        mouse(QEvent::MouseButtonRelease, {17, -9});
        mouse(QEvent::MouseButtonPress, {80, 0});
        mouse(QEvent::MouseMove, {54, -59});
        mouse(QEvent::MouseButtonRelease, {54, -59});
        d->accept();
    });
    if (!editor::edit_layout(layout, {}) || layout.origin_u_mm != 20 || layout.origin_v_mm != 10 ||
        layout.angle_degrees != 45)
        return 91;
    editor::Session stale{[] { return false; }};
    editor::session = &stale;
    QTimer::singleShot(0, [] {
        auto* d = editor::current.data();
        d->findChild<QDoubleSpinBox*>("layoutU")->setValue(55);
        d->accept();
    });
    if (editor::edit_layout(layout, {}) || layout.origin_u_mm != 20)
        return 92;
    editor::session = nullptr;
    editor::Scene pickTest;
    bool reloaded = false;
    pickTest.reloadLayers = [&] { reloaded = true; };
    QTimer::singleShot(0, [] {
        auto* d = editor::current.data();
        if (!d || d->isModal())
            std::abort();
        d->resize(480, 340);
        d->layout()->activate();
        auto* scroller = d->findChild<QScrollArea*>("layerBody");
        auto* reload = d->findChild<QPushButton*>("reloadLayers");
        if (!scroller || !reload || !reload->isVisible() ||
            scroller->verticalScrollBar()->maximum() <= 0 ||
            scroller->horizontalScrollBar()->maximum() <= 0)
            std::abort();
        reload->click();
    });
    std::vector<editor::Row> original(1);
    if (editor::edit(original, {}, pickTest) || !reloaded || original.size() != 1)
        return 32;
    int attempts = 0;
    pickTest.pick = [](SourceKind type, auto receive) {
        if (type != SourceKind::spline)
            std::abort();
        receive({91, L"Picked path"});
    };
    pickTest.commit = [&](auto& rows) -> std::wstring {
        if (rows.size() != 1 || rows[0].handle != 91)
            std::abort();
        return ++attempts == 1 ? L"Please retry" : L"";
    };
    QTimer::singleShot(0, [] {
        auto* d = editor::current.data();
        if (!d || d->isModal() || QApplication::activeModalWidget())
            std::abort();
        for (auto* b : d->findChildren<QPushButton*>())
            if (b->text() == "Add")
                b->click();
        d->findChild<QComboBox*>("Source")->setCurrentIndex(4);
        d->findChild<QPushButton*>("pickSource")->click();
        auto* ok = d->findChild<QDialogButtonBox*>()->button(QDialogButtonBox::Ok);
        if (!ok->isEnabled())
            std::abort();
        ok->click();
        if (!d->isVisible())
            std::abort();
        auto* apply = d->findChild<QDialogButtonBox*>()->button(QDialogButtonBox::Apply);
        apply->click();
        if (!d->isVisible() || apply->isEnabled())
            std::abort();
        ok->click();
    });
    std::vector<editor::Row> picked;
    if (!editor::edit(picked, {}, pickTest) || attempts != 2)
        return 31;
    editor::CutDraft draftCuts;
    editor::Scene wall;
    wall.rings = {{{0, 0}, {4000, 0}, {4000, 2600}, {0, 2600}}};
    wall.pick = pickTest.pick;
    wall.profile = [](unsigned handle, planar::Ring& ring) {
        if (handle != 91)
            return false;
        ring = {{0, 0}, {300, 0}, {100, 500}};
        return true;
    };
    QTimer::singleShot(0, [] {
        auto* d = editor::current.data();
        auto click = [&](const char* name) { d->findChild<QPushButton*>(name)->click(); };
        click("Door");
        click("Window");
        auto* ok = d->findChild<QDialogButtonBox*>()->button(QDialogButtonBox::Ok);
        if (ok->isEnabled())
            std::abort();
        auto* u = d->findChild<QDoubleSpinBox*>("Left / U");
        u->setValue(1600);
        click("Spline");
        u->setValue(3200);
        click("pickCut");
        click("view");
        if (d->findChild<QLabel*>("preview")->pixmap().isNull())
            std::abort();
        if (qEnvironmentVariableIsSet("TK_OPENINGS_CAPTURE")) {
            d->adjustSize();
            QApplication::processEvents();
            if (!d->grab().save(qEnvironmentVariable("TK_OPENINGS_CAPTURE")))
                std::abort();
        }
        if (!ok->isEnabled())
            std::abort();
        ok->click();
    });
    if (!editor::edit_cuts(draftCuts, wall) || draftCuts.settings.cuts.size() != 3 ||
        draftCuts.nodes.back().handle != 91)
        return 32;
    editor::CutDraft loopCuts;
    editor::Scene loopWall;
    loopWall.rings = {{{0, 0}, {1000, 0}, {1000, 1000}, {0, 1000}}};
    loopWall.options.path.enabled = loopWall.options.path.closed = true;
    loopWall.options.path.height = 2600;
    QTimer::singleShot(0, [] {
        auto* d = editor::current.data();
        auto* ok = d->findChild<QDialogButtonBox*>()->button(QDialogButtonBox::Ok);
        d->findChild<QPushButton*>("Door")->click();
        auto* u = d->findChild<QDoubleSpinBox*>("Left / U");
        u->setValue(3700);
        if (!ok->isEnabled())
            std::abort();
        d->findChild<QPushButton*>("Window")->click();
        if (ok->isEnabled())
            std::abort();
        u->setValue(1000);
        if (!ok->isEnabled())
            std::abort();
        ok->click();
    });
    if (!editor::edit_cuts(loopCuts, loopWall) || loopCuts.settings.cuts.size() != 2 ||
        loopCuts.settings.cuts.front().u != 3700)
        return 33;
    SurfaceSettings settings;
    QTimer::singleShot(0, [] {
        auto* d = editor::current.data();
        auto* ok = d->findChild<QDialogButtonBox*>()->button(QDialogButtonBox::Ok);
        d->findChild<QCheckBox*>("weightedIDs")->click();
        if (ok->isEnabled())
            std::abort();
        auto* table = d->findChild<QTableWidget*>();
        qobject_cast<QSpinBox*>(table->cellWidget(2, 0))->setValue(8);
        qobject_cast<QSpinBox*>(table->cellWidget(2, 1))->setValue(30);
        qobject_cast<QSpinBox*>(table->cellWidget(1, 1))->setValue(70);
        if (table->item(2, 2)->text() != "30.00%" || !ok->isEnabled())
            std::abort();
        d->findChild<QSpinBox*>("surfaceSeed")->setValue(67);
        d->findChild<QComboBox*>("mode4")->setCurrentIndex(2);
        d->findChild<QDoubleSpinBox*>("4.Width (mm)")->setValue(500);
        ok->click();
    });
    if (!editor::edit_surface(settings) || settings.seed != 67 || settings.maps[3].size.x != 500 ||
        settings.maps[3].mode != Mapping::panel || settings.palette[2].id != 8 ||
        !settings.weighted)
        return 52;
    QTimer::singleShot(0, [] {
        auto* d = editor::current.data();
        d->findChild<QCheckBox*>("weightedIDs")->click();
        d->reject();
    });
    if (editor::edit_surface(settings) || !settings.weighted)
        return 53;
    designer::Design design;
    design.motif.elements.emplace_back().size.y = 56.123456;
    QTimer::singleShot(0, [] {
        auto* d = editor::current.data();
        auto* list = d->findChild<QListWidget*>();
        auto* name = d->findChild<QLineEdit*>("motifName");
        auto* ok = d->findChild<QDialogButtonBox*>()->button(QDialogButtonBox::Ok);
        name->clear();
        if (ok->isEnabled())
            std::abort();
        name->setText(QStringLiteral("Relief \u03b1"));
        d->findChild<QPushButton*>("Add panel")->click();
        d->findChild<QPushButton*>("Remove")->click();
        d->findChild<QPushButton*>("Duplicate")->click();
        d->findChild<QDoubleSpinBox*>("sizeU")->setValue(120);
        d->findChild<QDoubleSpinBox*>("pitchU")->setValue(780);
        d->findChild<QComboBox*>("meshSource")->setCurrentIndex(1);
        d->findChild<QPushButton*>("Capture mesh")->click();
        auto* add = d->findChild<QPushButton*>("Add variant");
        add->click();
        d->findChild<QPushButton*>("Remove variant")->click();
        add->click();
        auto* weight = d->findChild<QSpinBox*>("weight");
        auto* variant = d->findChild<QComboBox*>("variant");
        if (variant->count() != 2)
            std::abort();
        weight->setValue(0);
        variant->setCurrentIndex(0);
        weight->setValue(0);
        if (ok->isEnabled())
            std::abort();
        weight->setValue(3);
        variant->setCurrentIndex(1);
        weight->setValue(1);
        auto* canvas = d->findChild<QLabel*>("motifPreview");
        list->setCurrentRow(0);
        Qt::KeyboardModifiers keys = Qt::NoModifier;
        auto mouse = [&](QEvent::Type type, QPointF pos) {
            QMouseEvent event(
                type, pos, pos, type == QEvent::MouseMove ? Qt::NoButton : Qt::LeftButton,
                type == QEvent::MouseButtonRelease ? Qt::NoButton : Qt::LeftButton, keys);
            QApplication::sendEvent(canvas, &event);
        };
        mouse(QEvent::MouseButtonPress, {200, 140});
        mouse(QEvent::MouseMove, {230, 130});
        mouse(QEvent::MouseButtonRelease, {230, 130});
        for (auto mode : {Qt::ShiftModifier, Qt::ControlModifier}) {
            keys = mode;
            mouse(QEvent::MouseButtonPress, {230, 130});
            mouse(QEvent::MouseMove, {240, 125});
            mouse(QEvent::MouseButtonRelease, {240, 125});
        }
        if (list->currentRow() != 1 || list->count() != 2 || !ok->isEnabled() ||
            d->findChild<QLabel*>("motifPreview")->pixmap().isNull())
            std::abort();
        ok->click();
    });
    auto capture = [](unsigned handle, Element& e) {
        e.mesh.vertices = {{0, 0, 0}, {1, 0, 0}, {0, 1, 1}};
        e.mesh.triangles = {{0, 1, 2}};
        e.visible = {5};
        e.materials = {9};
        e.uv.vertices = {{.125, .25, 0}, {1, 0, 0}, {1, 1, 0}};
        e.uv.triangles = {{0, 1, 2}};
        return handle == 42;
    };
    if (!designer::edit(design, {{42, L"Test"}}, capture, 7) || design.motif.width != 780 ||
        design.motif.elements[0].size.y != 56.123456 || design.motif.elements.size() != 2 ||
        design.motif.elements[1].size.x < 149 || design.motif.elements[1].angle != 10 ||
        design.motif.elements[1].center.x < 380 || design.motif.elements[1].center.y < 175 ||
        design.motif.elements[1].weight != 3 || design.motif.elements[1].alternatives.size() != 1 ||
        design.motif.elements[1].alternatives.front().weight != 1 ||
        design.motif.elements[1].visible != std::vector<std::uint8_t>{5})
        return 40;
    const auto json = designer::encode(design);
    QTimer::singleShot(0, [] {
        auto* d = editor::current.data();
        d->findChild<QListWidget*>()->setCurrentRow(1);
        d->findChild<QPushButton*>("Convert to panel")->click();
        d->reject();
    });
    if (designer::edit(design, {}, capture, 7) || designer::encode(design) != json || json.empty())
        return 41;
    QTemporaryDir tmp;
    {
        auto file = tmp.filePath("board.layout.json");
        auto conf = file.toStdWString();
        PanelPattern layoutPreset, loadedConfig;
        layoutPreset.distribution.pattern = PatternId::motif;
        layoutPreset.motif = design.motif;
        layoutPreset.angle_degrees = 41;
        layoutPreset.repeat.count = 2;
        layoutPreset.repeat.extra[1] = {15, 2, -7};
        loadedConfig.path.enabled = true;
        if (!editor::save_configuration(conf, layoutPreset) ||
            !editor::load_configuration(conf, loadedConfig) || loadedConfig.angle_degrees != 41 ||
            loadedConfig.repeat != layoutPreset.repeat || !loadedConfig.path.enabled ||
            designer::encode({design.name, loadedConfig.motif}) != json)
            return 101;
        PanelPattern draft;
        const auto exported = tmp.filePath("exported.layout.json");
        auto choose = [](QString name) {
            QTimer::singleShot(0, [name] {
                auto* dialog = editor::current.data();
                auto* picker = qobject_cast<QFileDialog*>(dialog);
                if (!picker)
                    std::abort();
                picker->setDirectory(QFileInfo(name).absolutePath());
                picker->selectFile(QFileInfo(name).fileName());
                dialog->done(QDialog::Accepted);
            });
        };
        for (bool commit : {false, true}) {
            QTimer::singleShot(0, [&] {
                auto* dialog = editor::current.data();
                choose(file);
                dialog->findChild<QPushButton*>("loadLayout")->click();
                if (dialog->findChild<QDoubleSpinBox*>("layoutAngle")->value() != 41)
                    std::abort();
                if (!commit) {
                    choose(exported);
                    dialog->findChild<QPushButton*>("saveLayout")->click();
                    dialog->reject();
                } else
                    dialog->findChild<QDialogButtonBox*>()->button(QDialogButtonBox::Ok)->click();
            });
            if (editor::edit_layout(draft, {}) != commit ||
                draft.angle_degrees != (commit ? 41 : 0))
                return 104;
        }
        if (!editor::load_configuration(exported.toStdWString(), loadedConfig) ||
            loadedConfig.repeat != layoutPreset.repeat || draft.repeat != layoutPreset.repeat)
            return 105;
        QFile invalid(file);
        if (!invalid.open(QIODevice::WriteOnly))
            return 102;
        invalid.write("{}");
        invalid.close();
        if (editor::load_configuration(conf, loadedConfig) || loadedConfig.angle_degrees != 41)
            return 103;
    }
    const auto path = tmp.filePath(QStringLiteral("\u03b1.tecton.json")).toStdWString();
    designer::Design loaded;
    if (!tmp.isValid() || !designer::save(path, design) || designer::save(path, {}) ||
        !designer::load(path, loaded) || designer::encode(loaded) != json)
        return 42;
    if (loaded.motif.elements.at(1).alternatives.at(0).materials.at(0) != 9 ||
        loaded.motif.elements.at(1).uv.vertices.at(0).y != .25)
        return 45;
    designer::Design plain;
    plain.name = L"Panel";
    plain.motif.elements.emplace_back();
    if (!designer::save(tmp.filePath("second.tecton.json").toStdWString(), plain))
        return 46;
    QFile badFile(tmp.filePath("bad.tecton.json"));
    if (!badFile.open(QIODevice::WriteOnly))
        return 47;
    badFile.write("{}");
    badFile.close();
    QTimer::singleShot(0, [] {
        auto* d = editor::current.data();
        auto* search = d->findChild<QLineEdit*>();
        auto* cards = d->findChild<QListWidget*>();
        auto* ok = d->findChild<QDialogButtonBox*>()->button(QDialogButtonBox::Ok);
        if (cards->count() != 2 || cards->item(0)->icon().isNull())
            std::abort();
        search->setText("missing");
        if (ok->isEnabled())
            std::abort();
        search->setText("second");
        if (!cards->currentItem()->text().startsWith("Panel"))
            std::abort();
        search->setText("mEsH");
        if (!ok->isEnabled() || !cards->currentItem()->text().startsWith("Relief"))
            std::abort();
        ok->click();
    });
    if (!designer::browse(plain, tmp.path().toStdWString(), 7) || designer::encode(plain) != json)
        return 48;
    const std::pair<std::wstring, std::wstring> corruptions[]{
        {L"\"weight\":3", L"\"weight\":-1"},
        {L"\"materials\":[9]", L"\"materials\":[65536]"},
        {L"[0,1,2]", L"[0,1,3]"},
        {L"\"version\":2", L"\"version\":4"},
        {L"\"id\":1", L"\"id\":0"},
        {L"[0,1,2,5]", L"[0,1,3,5]"},
        {L"\"angle\":0", L"\"angle\":999999"}};
    for (const auto& [part, replacement] : corruptions) {
        auto bad = json;
        bad.replace(bad.find(part), part.size(), replacement);
        if (designer::decode(bad.c_str(), loaded) || designer::encode(loaded) != json)
            return 43;
    }
    // Exercise the same nested library workflow used by the plugin, in a private folder.
    if (app.arguments().size() < 2 || !QDir(tmp.path()).mkdir("presets"))
        return 49;
    for (auto filename : {"ashlar.tecton.json", "relief.tecton.json", "mosaic.tecton.json"}) {
        if (!QFile::copy(QDir(app.arguments().at(1)).filePath(filename),
                         tmp.filePath(QString("presets/") + filename)))
            return 50;
    }
    QTimer::singleShot(0, [] {
        auto* d = editor::current.data();
        QTimer::singleShot(0, [] {
            auto* library = editor::current.data();
            auto* cards = library->findChild<QListWidget*>();
            if (cards->count() != 3)
                std::abort();
            library->findChild<QLineEdit*>()->setText("mosaic");
            if (cards->currentRow() < 0 || !cards->currentItem()->text().contains("Faceted"))
                std::abort();
            library->findChild<QDialogButtonBox*>()->button(QDialogButtonBox::Ok)->click();
        });
        d->findChild<QPushButton*>("Saved Patterns...")->click();
        if (d->findChild<QComboBox*>("variant")->count() != 2 ||
            d->findChild<QSpinBox*>("weight")->value() != 3)
            std::abort();
        d->findChild<QDialogButtonBox*>()->button(QDialogButtonBox::Ok)->click();
    });
    if (!designer::edit(plain, {}, capture, 71,
                        tmp.filePath("out/max2027/plugins/v9/TectonPattern.dlm").toStdWString()) ||
        plain.name != L"Faceted mosaic" ||
        plain.motif.elements.at(0).alternatives.at(0).uv.vertices.size() != 6)
        return 51;

    auto& mapped = plain.motif.elements[0];
    mapped.map(3) = mapped.uv;
    mapped.map(3).vertices[0].y = 5;
    auto multi = designer::encode(plain);
    designer::Design saved;
    if (multi.find(L"\"version\":3") == std::wstring::npos ||
        !designer::decode(multi.c_str(), saved) ||
        saved.motif.elements.at(0).map(3) != mapped.map(3) || designer::encode(saved) != multi)
        return 54;
    multi.replace(multi.find(L"\"version\":3"), 11, L"\"version\":2");
    if (designer::decode(multi.c_str(), saved))
        return 55;
    QFile huge(QString::fromStdWString(path));
    if (!huge.resize(designer::byte_limit + 1) || designer::load(path, loaded) ||
        designer::decode(nullptr, loaded) || designer::decode(L"{", loaded) ||
        designer::encode(loaded) != json)
        return 44;
    QTimer::singleShot(0, [] {
        auto* dialog = editor::current.data();
        if (!dialog)
            std::abort();
        auto* list = dialog->findChild<QListWidget*>();
        auto* filter = dialog->findChild<QLineEdit*>();
        auto* ok = dialog->findChild<QDialogButtonBox*>()->button(QDialogButtonBox::Ok);
        if (!list || !filter || list->count() != 20 || list->currentRow() != 1)
            std::abort();
        QTimer::singleShot(0, [] {
            auto* box = qobject_cast<QMessageBox*>(QApplication::activeModalWidget());
            if (!box || !box->text().contains("Mohammadreza Mohseni") ||
                !box->text().contains("Apache 2.0"))
                std::abort();
            box->accept();
        });
        auto* group = dialog->findChild<QDialogButtonBox*>();
        for (auto* button : group->buttons())
            if (group->buttonRole(button) == QDialogButtonBox::HelpRole)
                button->click();
        auto* family = dialog->findChild<QComboBox*>("patternFamily");
        auto* compact = dialog->findChild<QCheckBox*>("compactCards");
        auto* zoom = dialog->findChild<QCheckBox*>("sampleZoom");
        auto* sample = dialog->findChild<QLabel*>("patternSample");
        auto* count = dialog->findChild<QLabel*>("matchCount");
        if (!family || !compact || !zoom || !sample || !count || sample->pixmap().isNull())
            std::abort();
        const auto original = sample->pixmap().toImage();
        zoom->click();
        if (original == sample->pixmap().toImage())
            std::abort();
        zoom->click();
        compact->click();
        if (list->iconSize().width() != 96 || list->currentRow() != 1)
            std::abort();
        compact->click();
        family->setCurrentIndex(2);
        if (count->text() != "3 / 20" || list->currentRow() != 7)
            std::abort();
        filter->setText("bond");
        if (ok->isEnabled() || !sample->pixmap().isNull())
            std::abort();
        filter->clear();
        family->setCurrentIndex(0);
        list->setCurrentRow(9);
        std::vector<QImage> rendered;
        for (int i = 0; i < list->count(); ++i) {
            auto* item = list->item(i);
            auto image = item->icon().pixmap(144, 88).toImage();
            if (image.isNull() ||
                std::find(rendered.begin(), rendered.end(), image) != rendered.end())
                std::abort();
            rendered.push_back(image);
            filter->setText(item->text());
            if (!ok->isEnabled() || list->currentRow() != i || sample->pixmap().isNull())
                std::abort();
        }
        filter->setText("no matches");
        if (ok->isEnabled())
            std::abort();
        filter->setText("hErr");
        if (!ok->isEnabled() || list->currentRow() != 9)
            std::abort();
        ok->click();
    });
    if (gallery::choose(PatternId::half, 73) != PatternId::herringbone)
        return 1;
    QTimer::singleShot(0, [] { editor::current.data()->reject(); });
    if (gallery::choose(PatternId::aligned, 0) != PatternId::legacy)
        return 2;
    QTimer::singleShot(0, [] {
        auto* d = editor::current.data();
        auto* sample = d->findChild<QLabel*>("patternSample");
        if (!sample || !sample->pixmap().isNull() || sample->text().isEmpty())
            std::abort();
        d->findChild<QListWidget*>()->setCurrentRow(0);
        if (sample->pixmap().isNull())
            std::abort();
        d->reject();
    });
    if (gallery::choose(PatternId::herringbone, 1, {75, 120, 3, 45}) != PatternId::legacy)
        return 3;
    EdgeSettings edges;
    QTimer::singleShot(0, [] {
        auto* d = editor::current.data();
        auto* profile = d->findChild<QComboBox*>();
        auto* diagram = d->findChild<QLabel*>("section");
        auto before = diagram->pixmap().toImage();
        profile->setCurrentIndex(3);
        auto* segments = d->findChild<QSpinBox*>();
        segments->setValue(8);
        if (segments->isHidden() || before.isNull() || before == diagram->pixmap().toImage() ||
            d->findChild<QLabel*>("preview")->pixmap().isNull())
            std::abort();
        for (auto* box : d->findChildren<QCheckBox*>())
            box->click();
        d->accept();
    });
    if (!editor::edit_edges(edges) || !edges.bottom || !edges.smooth || !edges.explicit_normals ||
        edges.segments != 8)
        return 24;
    QTimer::singleShot(0, [] {
        auto* d = editor::current.data();
        d->findChild<QComboBox*>()->setCurrentIndex(0);
        if (!d->findChild<QSpinBox*>()->isHidden())
            std::abort();
        d->reject();
    });
    if (editor::edit_edges(edges) || edges.profile != EdgeProfile::round)
        return 25;
    PathSettings sweepSettings;
    sweepSettings.closed = true;
    editor::Scene pathScene;
    pathScene.options.gap_mm = 16;
    pathScene.options.thickness_mm = 90;
    pathScene.options.distribution.pattern = PatternId::half;
    QTimer::singleShot(0, [] {
        auto* dialog = editor::current.data();
        auto* picture = dialog->findChild<QLabel*>("preview");
        auto before = picture->pixmap().toImage();
        auto* radius = dialog->findChild<QDoubleSpinBox*>("Radius (mm)");
        if (!radius->isHidden() || before.isNull())
            std::abort();
        for (auto name : {"bend", "corner"}) {
            auto* combo = dialog->findChild<QComboBox*>(name);
            if (!combo || combo->count() != 3)
                std::abort();
            for (int i = 0; i < 3; ++i)
                if (combo->itemIcon(i).isNull())
                    std::abort();
        }
        dialog->findChild<QComboBox*>("corner")->setCurrentIndex(2);
        dialog->findChild<QComboBox*>("alignment")->setCurrentIndex(2);
        radius->setValue(340);
        dialog->findChild<QDoubleSpinBox*>("Loop seam (%)")->setValue(15);
        if (radius->isHidden() || picture->pixmap().isNull() ||
            picture->pixmap().toImage() == before)
            std::abort();
        auto* angle = dialog->findChild<QDoubleSpinBox*>("Minimum turn (deg)");
        auto* gap = dialog->findChild<QDoubleSpinBox*>("Corner joint (mm)");
        if (!angle->isHidden() || !gap->isHidden())
            std::abort();
        dialog->findChild<QComboBox*>("bend")->setCurrentIndex(1);
        dialog->findChild<QCheckBox*>("split")->click();
        angle->setValue(45);
        gap->setValue(12);
        if (angle->isHidden() || gap->isHidden() || picture->pixmap().isNull())
            std::abort();
        dialog->findChild<QComboBox*>("bend")->setCurrentIndex(2);
        if (picture->pixmap().isNull())
            std::abort();
        dialog->findChild<QComboBox*>("corner")->setCurrentIndex(0);
        if (!dialog->findChild<QLabel*>("summary")->text().contains("Corner joint bands"))
            std::abort();
        if (qEnvironmentVariableIsSet("TK_PATH_CAPTURE")) {
            dialog->adjustSize();
            QApplication::processEvents();
            if (!dialog->grab().save(qEnvironmentVariable("TK_PATH_CAPTURE")))
                std::abort();
        }
        for (auto name : {"bend", "corner"}) {
            auto* combo = dialog->findChild<QComboBox*>(name);
            if (!combo || combo->count() != 3)
                std::abort();
            for (int i = 0; i < 3; ++i)
                if (combo->itemIcon(i).isNull())
                    std::abort();
        }
        dialog->findChild<QComboBox*>("corner")->setCurrentIndex(2);
        dialog->accept();
    });
    if (!editor::edit_path(sweepSettings, pathScene) || !sweepSettings.enabled ||
        sweepSettings.seam != 15 || sweepSettings.join != Join::round ||
        sweepSettings.alignment != Alignment::right || !sweepSettings.split_corners ||
        sweepSettings.split_angle != 45 || sweepSettings.corner_gap != 12 ||
        sweepSettings.bend != Bend::chord)
        return 28;
    QTimer::singleShot(0, [] {
        auto* dialog = editor::current.data();
        dialog->findChild<QComboBox*>("corner")->setCurrentIndex(0);
        dialog->findChild<QComboBox*>("bend")->setCurrentIndex(0);
        dialog->reject();
    });
    if (editor::edit_path(sweepSettings) || sweepSettings.join != Join::round ||
        sweepSettings.bend != Bend::chord)
        return 29;
    Repeat cycle;
    editor::Scene live;
    live.rings = {{{0, 0}, {1200, 0}, {1200, 800}, {0, 800}}};
    live.options.width_mm = 220;
    live.options.depth_mm = 160;
    auto& scaleRow = live.options.stack.rows.emplace_back();
    scaleRow.scale.x = 20;
    QTimer::singleShot(0, [] {
        auto* d = editor::current.data();
        auto* summary = d->findChild<QLabel*>("summary");
        d->findChild<QPushButton*>("Overlaps")->click();
        if (!summary->text().contains("overlap pairs") || summary->text().contains("\n0 possible"))
            std::abort();
        auto* row = d->findChild<QDoubleSpinBox*>("rowPercent");
        row->setValue(20);
        row->setValue(25);
        auto* check = new QTimer(d);
        QObject::connect(check, &QTimer::timeout, d, [summary, d] {
            if (summary->text().contains("Fast draft"))
                d->setProperty("fastSeen", true);
        });
        check->start(10);
        QTimer::singleShot(500, d, [d, summary] {
            if (!d->property("fastSeen").toBool() || !summary->text().contains("overlap pairs"))
                std::abort();
            d->findChild<QPushButton*>("Manual")->click();
            d->findChild<QDoubleSpinBox*>("gapV")->setValue(12);
            d->findChild<QCheckBox*>("fit")->click();
            if (!summary->text().contains("Refresh"))
                std::abort();
            d->findChild<QPushButton*>("Refresh")->click();
            if (!summary->text().contains("triangles"))
                std::abort();
            d->accept();
        });
    });
    bool trim = false;
    if (!gallery::edit_repeat(cycle, trim, {PatternId::aligned, 0, 2200, 1600, 30, 0, 0}, 0,
                              nullptr, live) ||
        !cycle.fit || cycle.gap_v_mm != 12 || cycle.row_percent != 25)
        return 27;
    cycle = {};
    bool clip = false;
    const Lattice grid{PatternId::aligned, 0, 1800, 650, 85, 0, 0};
    QTimer::singleShot(0, [] {
        auto* d = editor::current.data();
        auto* table = d->findChild<QTableWidget*>();
        auto* preview = d->findChild<QLabel*>("preview");
        auto before = preview->pixmap().toImage();
        auto* ok = d->findChild<QDialogButtonBox*>()->button(QDialogButtonBox::Ok);
        d->findChild<QSpinBox*>("count")->setValue(3);
        d->findChild<QDoubleSpinBox*>("rise")->setValue(70000);
        if (ok->isEnabled() || table->isRowHidden(2) || !table->isRowHidden(3))
            std::abort();
        d->findChild<QDoubleSpinBox*>("rise")->setValue(10);
        if (before.isNull() || preview->pixmap().toImage() == before)
            std::abort();
        qobject_cast<QDoubleSpinBox*>(table->cellWidget(1, 0))->setValue(23);
        qobject_cast<QCheckBox*>(table->cellWidget(2, 3))->click();
        d->findChild<QCheckBox*>("clip")->click();
        ok->click();
    });
    if (!gallery::edit_repeat(cycle, clip, grid, 0) || cycle.count != 3 || cycle.step.z != 10 ||
        cycle.extra[1].x != 23 || !cycle.omit[2] || !clip)
        return 5;
    QTimer::singleShot(0, [] {
        auto* d = editor::current.data();
        d->findChild<QDialogButtonBox*>()->button(QDialogButtonBox::Reset)->click();
        if (d->findChild<QSpinBox*>("count")->value())
            std::abort();
        d->reject();
    });
    if (gallery::edit_repeat(cycle, clip, grid, 0) || cycle.count != 3 || !clip)
        return 6;
    editor::Scene scene;
    scene.rings = {{{0, 0}, {800, 0}, {800, 700}, {0, 700}},
                   {{200, 200}, {300, 200}, {300, 350}, {200, 350}}};
    scene.options.stack.rows.emplace_back().move = {210, 50, 0};
    QTimer::singleShot(0, [] {
        auto* d = editor::current.data();
        auto* image = d->findChild<QLabel*>("preview");
        auto* view = d->findChild<QPushButton*>("view");
        view->click();
        auto before = image->pixmap().toImage();
        d->findChild<QCheckBox*>("clip")->click();
        view->click();
        view->click();
        if (before.isNull() || image->pixmap().isNull() || before == image->pixmap().toImage())
            std::abort();
        d->reject();
    });
    if (gallery::edit_repeat(cycle, clip, grid, 0, nullptr, scene) || !clip)
        return 26;
    std::vector<editor::Row> rows;
    QTimer::singleShot(0, [] {
        auto* dialog = editor::current.data();
        auto click = [&](const char* name) { dialog->findChild<QPushButton*>(name)->click(); };
        auto* list = dialog->findChild<QListWidget*>();
        auto* ok = dialog->findChild<QDialogButtonBox*>()->button(QDialogButtonBox::Ok);
        auto* image = dialog->findChild<QLabel*>("preview");
        auto before = image->pixmap().toImage();
        auto* empty = dialog->findChild<QLabel*>("emptyLayers");
        auto* scroller = dialog->findChild<QScrollArea*>("layerBody");
        if (!empty || !empty->isVisible() || !scroller)
            std::abort();
        click("Random lift");
        QApplication::processEvents();
        if (empty->isVisible() || (dialog->screen()->availableGeometry().width() >= 1200 &&
                                   scroller->horizontalScrollBar()->maximum() > 0))
            std::abort();
        auto lifted = image->pixmap().toImage();
        click("Influence Weights");
        if (image->pixmap().isNull() || lifted == image->pixmap().toImage() ||
            !dialog->findChild<QLabel*>("summary")->text().contains("Layer 1"))
            std::abort();
        if (qEnvironmentVariableIsSet("TK_UI_CAPTURE")) {
            // Preserve the editor viewport. adjustSize() collapses its scroll area.
            QApplication::processEvents();
            if (!dialog->grab().save(qEnvironmentVariable("TK_UI_CAPTURE")))
                std::abort();
        }
        click("Influence Weights");
        if (before.isNull() || image->pixmap().isNull() || before == image->pixmap().toImage())
            std::abort();
        click("Remove");
        click("Add");
        auto* chance = dialog->findChild<QSpinBox*>("Chance (%)");
        if (list->count() != 1 || chance->value() != 100)
            std::abort();
        dialog->findChild<QComboBox*>("Source")->setCurrentIndex(5);
        if (ok->isEnabled())
            std::abort();
        chance->setValue(0);
        if (!ok->isEnabled())
            std::abort();
        dialog->findChild<QComboBox*>("Scene node")->setCurrentIndex(1);
        chance->setValue(80);
        click("Duplicate");
        chance->setValue(40);
        click("Up");
        if (list->currentRow() != 0 || chance->value() != 40)
            std::abort();
        click("Add");
        click("Remove");
        auto* high = dialog->findChild<QSpinBox*>("Falloff end (%)");
        high->setValue(0);
        if (ok->isEnabled())
            std::abort();
        high->setValue(100);
        if (list->count() != 2 || !ok->isEnabled())
            std::abort();
        ok->click();
    });
    if (!editor::edit(rows, {{42, L"Guide"}}) || rows.size() != 2 || rows[0].slot != 1 ||
        rows[1].slot != 0 || rows[0].chance != 40 || rows[1].chance != 80 || rows[0].handle != 42)
        return 3;
    QTimer::singleShot(0, [] {
        auto* dialog = editor::current.data();
        auto* add = dialog->findChild<QPushButton*>("Add");
        for (int i = 0; i < 14; ++i)
            add->click();
        if (add->isEnabled())
            std::abort();
        dialog->reject();
    });
    return !editor::edit(rows, {{42, L"Guide"}}) && rows.size() == 2 ? 0 : 4;
}
