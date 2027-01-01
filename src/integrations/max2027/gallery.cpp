// SPDX-FileCopyrightText: 2026 Mohammadreza Mohseni
// SPDX-License-Identifier: Apache-2.0
// TECTON KIT | Original author: Mohammadreza Mohseni
// https://github.com/mohsenicreative/TECTON-KIT

#include "gallery.hpp"
#include "window.hpp"
#include <QApplication>
#include <QDialog>
#include <QDialogButtonBox>
#include <QLabel>
#include <QLineEdit>
#include <QListWidget>
#include <QMessageBox>
#include <QPainter>
#include <QPushButton>
#include <QVBoxLayout>
#include <array>
#include <tectonkit/generators/polygon.hpp>

namespace tectonkit::gallery {
namespace {
constexpr std::array names{L"Aligned",      L"Half bond",   L"Third bond",   L"Random rows",
                           L"Quarter bond", L"Zigzag rows", L"Checkerboard", L"Basket weave",
                           L"Diagonal",     L"Herringbone", L"Chevron",      L"Hexagon",
                           L"Fifth bond",   L"Paired rows", L"Wave bond",    L"Triple weave",
                           L"Quad weave",   L"Diamond",     L"Triangles",    L"Cross split"};
static_assert(names.size() == static_cast<std::size_t>(PatternId::alternating) + 1);
QIcon preview(PatternId id, int seed) {
    QPixmap image(288, 176);
    image.fill(QColor("#20262b"));
    QPainter painter(&image);
    painter.setRenderHint(QPainter::Antialiasing);
    painter.scale(0.4, 0.4);
    painter.setPen(Qt::NoPen);
    painter.setBrush(QColor("#72c8bb"));
    const Lattice grid{id, seed, id == PatternId::hexagon ? 1050 : 1800, 650, 85, 0, 0};
    polygon_layout(grid, {{0, 0}, {720, 440}}, 0, [&](const planar::Ring& ring, PanelKey) {
        QPolygonF poly;
        for (auto p : ring)
            poly << QPointF(p.x, 440 - p.y);
        painter.drawPolygon(poly);
        return true;
    });
    painter.end();
    return QIcon(image);
}
} // namespace
const wchar_t* label(PatternId id) noexcept {
    if (id == PatternId::motif)
        return L"Custom Pattern";
    const auto i = static_cast<std::size_t>(id);
    return i < names.size() ? names[i] : L"Select pattern";
}
PatternId choose(PatternId current, int seed) {
    QDialog dialog(QApplication::activeWindow());
    dialog.setWindowTitle("TECTON KIT — Built-in Patterns");
    dialog.resize(760, 590);
    auto* layout = new QVBoxLayout(&dialog);
    auto* filter = new QLineEdit;
    filter->setPlaceholderText("Search patterns");
    filter->setClearButtonEnabled(true);
    layout->addWidget(filter);
    auto* list = new QListWidget;
    list->setViewMode(QListView::IconMode);
    list->setMovement(QListView::Static);
    list->setResizeMode(QListView::Adjust);
    list->setIconSize({144, 88});
    list->setGridSize({172, 128});
    list->setUniformItemSizes(true);
    list->setSelectionMode(QAbstractItemView::SingleSelection);
    list->setStyleSheet("QListWidget::item { padding: 5px; border: 2px solid transparent; } "
                        "QListWidget::item:selected { border-color: #56bfae; }");
    for (std::size_t i = 0; i < names.size(); ++i) {
        const auto id = static_cast<PatternId>(i);
        auto* item =
            new QListWidgetItem(preview(id, seed), QString::fromWCharArray(names[i]), list);
        item->setData(Qt::UserRole, static_cast<int>(id));
        if (id == current)
            list->setCurrentItem(item);
    }
    layout->addWidget(list);
    auto* hint = new QLabel;
    layout->addWidget(hint);
    auto* buttons = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel);
    auto* apply = buttons->button(QDialogButtonBox::Ok);
    apply->setText("Apply Pattern");
    auto* about = buttons->addButton("About TECTON KIT", QDialogButtonBox::HelpRole);
    QObject::connect(about, &QPushButton::clicked, &dialog, [&dialog] {
        QMessageBox::about(&dialog, "About TECTON KIT",
                           "<b>TECTON KIT</b><br>Created by Mohammadreza Mohseni<br>"
                           "Copyright 2026 Mohammadreza Mohseni &middot; Apache 2.0<br><br>"
                           "Built with Qt and the Autodesk 3ds Max SDK.<br>"
                           "<a href=\"https://github.com/mohsenicreative/TECTON-KIT\">"
                           "Project and third-party notices</a>");
    });
    layout->addWidget(buttons);
    auto update = [=] {
        auto* item = list->currentItem();
        const bool visible = item && !item->isHidden();
        apply->setEnabled(visible);
        if (!visible) {
            hint->setText("No matching patterns");
            return;
        }
        switch (static_cast<PatternId>(item->data(Qt::UserRole).toInt())) {
        case PatternId::basket:
            hint->setText("The second dimension sets strip width. Two strips form a square.");
            break;
        case PatternId::basket3:
        case PatternId::basket4:
            hint->setText(
                "The second dimension sets strip width. Strips alternate direction by block.");
            break;
        case PatternId::diamond:
            hint->setText("Panel dimensions set the two diagonals.");
            break;
        case PatternId::triangles:
        case PatternId::alternating:
            hint->setText("Split each rectangular cell along a diagonal with a constant gap.");
            break;
        case PatternId::hexagon:
            hint->setText("Width sets the distance between parallel faces.");
            break;
        case PatternId::diagonal:
            hint->setText("Adds 45 degrees to the layout angle.");
            break;
        case PatternId::herringbone:
            hint->setText("Use a panel width at least as large as the second dimension.");
            break;
        default:
            hint->setText("Use the layout angle to rotate the entire pattern.");
            break;
        }
    };
    QObject::connect(list, &QListWidget::currentRowChanged, &dialog, update);
    QObject::connect(filter, &QLineEdit::textChanged, &dialog, [=](const QString& text) {
        int first = -1;
        for (int i = 0; i < list->count(); ++i) {
            auto* item = list->item(i);
            bool visible = item->text().contains(text.trimmed(), Qt::CaseInsensitive);
            item->setHidden(!visible);
            if (first < 0 && visible)
                first = i;
        }
        if (!list->currentItem() || list->currentItem()->isHidden())
            list->setCurrentRow(first);
        update();
    });
    QObject::connect(list, &QListWidget::itemDoubleClicked, &dialog, &QDialog::accept);
    QObject::connect(buttons, &QDialogButtonBox::accepted, &dialog, &QDialog::accept);
    QObject::connect(buttons, &QDialogButtonBox::rejected, &dialog, &QDialog::reject);
    update();
    if (tectonkit::editor::run(dialog) != QDialog::Accepted || !list->currentItem() ||
        list->currentItem()->isHidden())
        return PatternId::legacy;
    return static_cast<PatternId>(list->currentItem()->data(Qt::UserRole).toInt());
}
} // namespace tectonkit::gallery
