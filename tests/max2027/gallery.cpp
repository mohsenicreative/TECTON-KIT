// SPDX-FileCopyrightText: 2026 Mohammadreza Mohseni
// SPDX-License-Identifier: Apache-2.0
// TECTON KIT | Original author: Mohammadreza Mohseni
// https://github.com/mohsenicreative/TECTON-KIT

#include "gallery.hpp"
#include "designer.hpp"
#include "editor.hpp"
#include <QApplication>
#include <QCheckBox>
#include <QComboBox>
#include <QDialog>
#include <QDialogButtonBox>
#include <QDir>
#include <QDoubleSpinBox>
#include <QFile>
#include <QLabel>
#include <QLineEdit>
#include <QListWidget>
#include <QMessageBox>
#include <QMouseEvent>
#include <QPushButton>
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
    designer::Design design;
    design.motif.elements.emplace_back().size.y = 56.123456;
    QTimer::singleShot(0, [] {
        auto* d = qobject_cast<QDialog*>(QApplication::activeModalWidget());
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
        if (list->currentRow() != 1 || list->count() != 2 || !ok->isEnabled() ||
            d->findChild<QLabel*>("motifPreview")->pixmap().isNull())
            std::abort();
        ok->click();
    });
    auto capture = [](unsigned handle, Element& e) {
        e.mesh.vertices = {{0, 0, 0}, {1, 0, 0}, {0, 1, 1}};
        e.mesh.triangles = {{0, 1, 2}};
        e.visible = {5};
        return handle == 42;
    };
    if (!designer::edit(design, {{42, L"Test"}}, capture, 7) || design.motif.width != 780 ||
        design.motif.elements[0].size.y != 56.123456 || design.motif.elements.size() != 2 ||
        design.motif.elements[1].size.x != 120 ||
        design.motif.elements[1].visible != std::vector<std::uint8_t>{5})
        return 40;
    const auto json = designer::encode(design);
    QTimer::singleShot(0, [] {
        auto* d = qobject_cast<QDialog*>(QApplication::activeModalWidget());
        d->findChild<QListWidget*>()->setCurrentRow(1);
        d->findChild<QPushButton*>("Convert to panel")->click();
        d->reject();
    });
    if (designer::edit(design, {}, capture, 7) || designer::encode(design) != json || json.empty())
        return 41;
    QTemporaryDir tmp;
    const auto path = tmp.filePath(QStringLiteral("\u03b1.tecton.json")).toStdWString();
    designer::Design loaded;
    if (!tmp.isValid() || !designer::save(path, design) || designer::save(path, {}) ||
        !designer::load(path, loaded) || designer::encode(loaded) != json)
        return 42;
    const std::pair<std::wstring, std::wstring> corruptions[]{
        {L"\"version\":1", L"\"version\":2"},
        {L"\"id\":1", L"\"id\":0"},
        {L"[0,1,2,5]", L"[0,1,3,5]"},
        {L"\"angle\":0", L"\"angle\":999999"}};
    for (const auto& [part, replacement] : corruptions) {
        auto bad = json;
        bad.replace(bad.find(part), part.size(), replacement);
        if (designer::decode(bad.c_str(), loaded) || designer::encode(loaded) != json)
            return 43;
    }
    QFile huge(QString::fromStdWString(path));
    if (!huge.resize(designer::byte_limit + 1) || designer::load(path, loaded) ||
        designer::decode(nullptr, loaded) || designer::decode(L"{", loaded) ||
        designer::encode(loaded) != json)
        return 44;
    QTimer::singleShot(0, [] {
        auto* dialog = qobject_cast<QDialog*>(QApplication::activeModalWidget());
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
        std::vector<QImage> rendered;
        for (int i = 0; i < list->count(); ++i) {
            auto* item = list->item(i);
            auto image = item->icon().pixmap(144, 88).toImage();
            if (image.isNull() ||
                std::find(rendered.begin(), rendered.end(), image) != rendered.end())
                std::abort();
            rendered.push_back(image);
            filter->setText(item->text());
            if (!ok->isEnabled() || list->currentRow() != i)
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
    QTimer::singleShot(0,
                       [] { qobject_cast<QDialog*>(QApplication::activeModalWidget())->reject(); });
    if (gallery::choose(PatternId::aligned, 0) != PatternId::legacy)
        return 2;
    Repeat cycle;
    bool clip = false;
    const Lattice grid{PatternId::aligned, 0, 1800, 650, 85, 0, 0};
    QTimer::singleShot(0, [] {
        auto* d = qobject_cast<QDialog*>(QApplication::activeModalWidget());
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
        auto* d = qobject_cast<QDialog*>(QApplication::activeModalWidget());
        d->findChild<QDialogButtonBox*>()->button(QDialogButtonBox::Reset)->click();
        if (d->findChild<QSpinBox*>("count")->value())
            std::abort();
        d->reject();
    });
    if (gallery::edit_repeat(cycle, clip, grid, 0) || cycle.count != 3 || !clip)
        return 6;
    std::vector<editor::Row> rows;
    QTimer::singleShot(0, [] {
        auto* dialog = qobject_cast<QDialog*>(QApplication::activeModalWidget());
        auto click = [&](const char* name) { dialog->findChild<QPushButton*>(name)->click(); };
        auto* list = dialog->findChild<QListWidget*>();
        auto* ok = dialog->findChild<QDialogButtonBox*>()->button(QDialogButtonBox::Ok);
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
    if (!editor::edit(rows, {{42, L"Guide"}}, true) || rows.size() != 2 || rows[0].slot != 1 ||
        rows[1].slot != 0 || rows[0].chance != 40 || rows[1].chance != 80 || rows[0].handle != 42)
        return 3;
    QTimer::singleShot(0, [] {
        auto* dialog = qobject_cast<QDialog*>(QApplication::activeModalWidget());
        auto* add = dialog->findChild<QPushButton*>("Add");
        for (int i = 0; i < 14; ++i)
            add->click();
        if (add->isEnabled())
            std::abort();
        dialog->reject();
    });
    return !editor::edit(rows, {{42, L"Guide"}}, false) && rows.size() == 2 ? 0 : 4;
}
