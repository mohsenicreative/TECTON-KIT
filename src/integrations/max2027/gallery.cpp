// SPDX-FileCopyrightText: 2026 Mohammadreza Mohseni
// SPDX-License-Identifier: Apache-2.0
// TECTON KIT | Original author: Mohammadreza Mohseni
// https://github.com/mohsenicreative/TECTON-KIT

#include "gallery.hpp"
#include "preview.hpp"
#include "window.hpp"
#include <QApplication>
#include <QCheckBox>
#include <QComboBox>
#include <QDialog>
#include <QDialogButtonBox>
#include <QFrame>
#include <QLabel>
#include <QLineEdit>
#include <QListWidget>
#include <QMessageBox>
#include <QPainter>
#include <QPushButton>
#include <QVBoxLayout>
#include <array>
#include <cmath>
#include <tectonkit/generators/polygon.hpp>

namespace tectonkit::gallery {
namespace {
constexpr std::array names{L"Aligned",      L"Half bond",   L"Third bond",   L"Random rows",
                           L"Quarter bond", L"Zigzag rows", L"Checkerboard", L"Basket weave",
                           L"Diagonal",     L"Herringbone", L"Chevron",      L"Hexagon",
                           L"Fifth bond",   L"Paired rows", L"Wave bond",    L"Triple weave",
                           L"Quad weave",   L"Diamond",     L"Triangles",    L"Cross split"};
static_assert(names.size() == static_cast<std::size_t>(PatternId::alternating) + 1);
// Stable PatternId order, independent of filtering or tile size.
constexpr std::array families{1, 1, 1, 1, 1, 1, 4, 2, 3, 3, 3, 4, 1, 1, 1, 2, 2, 4, 4, 4};
static_assert(families.size() == names.size());
QPixmap swatch(PatternId id, int seed, Sample sample, bool detail = false, bool zoom = false) {
    if (!(sample.width >= 1 && sample.width <= 10000 && sample.depth >= 1 &&
          sample.depth <= 10000 && sample.joint >= .1 && sample.joint <= 1000 &&
          std::abs(sample.angle) <= 360000))
        return {};
    auto ticks = [](double value) { return std::llround(value * planar::ticks_per_mm); };
    const Lattice grid{id, seed, ticks(sample.width), ticks(sample.depth), ticks(sample.joint),
                       0,  0};
    if (id == PatternId::herringbone && grid.width < grid.depth)
        return {};
    QPixmap image(detail ? QSize(560, 420) : QSize(288, 176));
    image.fill(QColor("#15262d"));
    QPainter painter(&image);
    painter.setRenderHint(QPainter::Antialiasing);
    const auto dimension = strips(id)                 ? sample.depth * strips(id)
                           : id == PatternId::hexagon ? sample.width
                                                      : std::max(sample.width, sample.depth);
    const double span = (dimension + sample.joint) * (zoom ? 2.1 : 4.1);
    const double scale = image.width() / span;
    std::size_t count = 0;
    const bool ok =
        polygon_layout(grid, {{0, 0}, {span, image.height() / scale}}, sample.angle,
                       [&](const planar::Ring& ring, PanelKey key) {
                           if (++count > 2048)
                               return false;
                           QPolygonF polygon;
                           for (auto pt : ring)
                               polygon << QPointF(pt.x * scale, image.height() - pt.y * scale);
                           const int tone = int((key.row * 7 + key.column * 3) % 5);
                           QLinearGradient grad(polygon.boundingRect().topLeft(),
                                                polygon.boundingRect().bottomRight());
                           grad.setColorAt(0, QColor("#9ae2d1").darker(113 + tone * 6));
                           grad.setColorAt(1, QColor("#56aa9c").darker(115 + tone * 6));
                           painter.setPen(QPen(QColor("#18353a"), detail ? 1.6 : 1.0));
                           painter.setBrush(grad);
                           painter.drawPolygon(polygon);
                           return true;
                       });
    painter.end();
    if (!ok || !count)
        return {};
    image.setDevicePixelRatio(2);
    return image;
}
QIcon preview(PatternId id, int seed) {
    return QIcon(swatch(id, seed, {id == PatternId::hexagon ? 105. : 180., 65., 6., 0.}));
}
} // namespace
const wchar_t* label(PatternId id) noexcept {
    if (id == PatternId::motif)
        return L"Custom Pattern";
    const auto i = static_cast<std::size_t>(id);
    return i < names.size() ? names[i] : L"Select pattern";
}
PatternId choose(PatternId current, int seed, Sample sample, const editor::Scene& scene) {
    QDialog dialog(QApplication::activeWindow());
    dialog.setWindowTitle("TECTON KIT — Built-in Patterns");
    dialog.resize(904, 656);
    auto* layout = new QVBoxLayout(&dialog);
    auto* filter = new QLineEdit;
    filter->setPlaceholderText("Search patterns");
    filter->setClearButtonEnabled(true);
    auto* toolbar = new QHBoxLayout;
    filter->setProperty("tkSearch", true);
    filter->setAccessibleName("Search built-in patterns");
    toolbar->addWidget(filter, 1);
    auto* family = new QComboBox;
    family->setObjectName("patternFamily");
    family->setAccessibleName("Pattern family");
    family->addItems({"All families", "Rows & bonds", "Weaves", "Angled", "Geometric"});
    toolbar->addWidget(family);
    auto* compact = new QCheckBox("Compact");
    compact->setObjectName("compactCards");
    toolbar->addWidget(compact);
    auto* total = new QLabel;
    total->setObjectName("matchCount");
    toolbar->addWidget(total);
    layout->addLayout(toolbar);
    auto* body = new QHBoxLayout;
    layout->addLayout(body, 1);
    auto* list = new QListWidget;
    list->setViewMode(QListView::IconMode);
    list->setMovement(QListView::Static);
    list->setResizeMode(QListView::Adjust);
    list->setIconSize({144, 88});
    const auto metrics = list->fontMetrics();
    const int tileWidth = std::max(172, metrics.horizontalAdvance("Checkerboard") + 20);
    const int tileHeight = 88 + metrics.lineSpacing() + 18;
    list->setGridSize({tileWidth, tileHeight});
    list->setUniformItemSizes(true);
    list->setSelectionMode(QAbstractItemView::SingleSelection);
    list->setProperty("tkCards", true);
    list->setVerticalScrollMode(QAbstractItemView::ScrollPerPixel);
    list->setMinimumSize(190, 200);
    QObject::connect(compact, &QCheckBox::toggled, &dialog, [=](bool small) {
        list->setIconSize(small ? QSize(96, 59) : QSize(144, 88));
        list->setGridSize(small ? QSize(std::max(128, tileWidth - 24), tileHeight - 29)
                                : QSize(tileWidth, tileHeight));
        if (list->currentItem())
            list->scrollToItem(list->currentItem());
    });
    for (std::size_t i = 0; i < names.size(); ++i) {
        const auto id = static_cast<PatternId>(i);
        auto* item =
            new QListWidgetItem(preview(id, seed), QString::fromWCharArray(names[i]), list);
        item->setData(Qt::UserRole, static_cast<int>(id));
        if (id == current)
            list->setCurrentItem(item);
    }
    body->addWidget(list, 1);
    auto* panel = new QFrame;
    auto* details = new QVBoxLayout(panel);
    details->setContentsMargins(8, 8, 8, 8);
    body->addWidget(panel);
    auto* title = new QLabel;
    auto font = title->font();
    font.setBold(true);
    font.setPixelSize(std::max(20, title->fontMetrics().height()));
    title->setFont(font);
    details->addWidget(title);
    auto* sampleImage = new QLabel;
    sampleImage->setObjectName("patternSample");
    sampleImage->setFixedSize(280, 210);
    sampleImage->setAlignment(Qt::AlignCenter);
    sampleImage->setWordWrap(true);
    details->addWidget(sampleImage);
    auto* zoom = new QCheckBox("Zoom in");
    zoom->setObjectName("sampleZoom");
    details->addWidget(zoom);
    auto* info = new QLabel;
    info->setObjectName("sampleSize");
    info->setWordWrap(true);
    info->setFixedWidth(280);
    details->addSpacing(8);
    details->addWidget(info);
    auto* hint = new QLabel;
    hint->setWordWrap(true);
    hint->setFixedWidth(280);
    hint->setMinimumHeight(hint->fontMetrics().lineSpacing() * 3);
    details->addWidget(hint);
    details->addStretch();
    auto* note = new QLabel("Base layout only. Uses settings from when you opened the browser.");
    note->setFixedWidth(280);
    note->setWordWrap(true);
    details->addWidget(note);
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
    auto wire = editor::wire_preview(buttons, scene, [list](PanelPattern& g) {
        auto* item = list->currentItem();
        if (!item || item->isHidden())
            return false;
        g.distribution.pattern = static_cast<PatternId>(item->data(Qt::UserRole).toInt());
        g.motif = {};
        return true;
    });
    auto update = [=] {
        wire();
        auto* item = list->currentItem();
        const bool visible = item && !item->isHidden();
        apply->setEnabled(visible);
        if (!visible) {
            title->setText("No matches");
            info->clear();
            sampleImage->clear();
            zoom->setEnabled(false);
            hint->setText("Clear the search or select All families.");
            return;
        }
        auto id = static_cast<PatternId>(item->data(Qt::UserRole).toInt());
        title->setText(item->text());
        zoom->setEnabled(true);
        auto image = swatch(id, seed, sample, true, zoom->isChecked());
        if (image.isNull())
            sampleImage->setText(
                "Sample unavailable. Check dimensions or use Zoom in for dense patterns.");
        else
            sampleImage->setPixmap(image);
        auto sizes = strips(id) ? QString("Strip width  %1 mm").arg(sample.depth)
                     : id == PatternId::hexagon
                         ? QString("Across flats  %1 mm").arg(sample.width)
                         : QString("%1 × %2 mm").arg(sample.width).arg(sample.depth);
        info->setText(
            sizes +
            QString("\nJoint  %1 mm     ·     Angle  %2°").arg(sample.joint).arg(sample.angle));
        switch (id) {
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
            hint->setText("Width must equal or exceed depth or course height.");
            break;
        case PatternId::half:
        case PatternId::third:
        case PatternId::quarter:
        case PatternId::fifth: {
            const int n = id == PatternId::half      ? 2
                          : id == PatternId::third   ? 3
                          : id == PatternId::quarter ? 4
                                                     : 5;
            hint->setText(QString("Shift each row by 1/%1 of the panel and joint pitch.").arg(n));
            break;
        }
        case PatternId::random_rows:
            hint->setText("Change Seed to vary the starting point of each row.");
            break;
        case PatternId::checker:
            hint->setText("Leave alternating cells open.");
            break;
        default:
            hint->setText("Use the layout angle to rotate the entire pattern.");
            break;
        }
    };
    QObject::connect(list, &QListWidget::currentRowChanged, &dialog, update);
    QObject::connect(zoom, &QCheckBox::toggled, &dialog, update);
    auto refilter = [=] {
        int first = -1, matches = 0;
        const auto query = filter->text().trimmed();
        for (int i = 0; i < list->count(); ++i) {
            auto* item = list->item(i);
            bool visible =
                (!family->currentIndex() || families[std::size_t(i)] == family->currentIndex()) &&
                item->text().contains(query, Qt::CaseInsensitive);
            item->setHidden(!visible);
            if (visible) {
                ++matches;
                if (first < 0)
                    first = i;
            }
        }
        total->setText(QString("%1 / %2").arg(matches).arg(list->count()));
        if (!list->currentItem() || list->currentItem()->isHidden())
            list->setCurrentRow(first);
        update();
    };
    QObject::connect(filter, &QLineEdit::textChanged, &dialog, refilter);
    QObject::connect(family, &QComboBox::currentIndexChanged, &dialog, refilter);
    QObject::connect(list, &QListWidget::itemDoubleClicked, &dialog, &QDialog::accept);
    QObject::connect(buttons, &QDialogButtonBox::accepted, &dialog, &QDialog::accept);
    QObject::connect(buttons, &QDialogButtonBox::rejected, &dialog, &QDialog::reject);
    refilter();
    if (tectonkit::editor::run(dialog) != QDialog::Accepted || !list->currentItem() ||
        list->currentItem()->isHidden())
        return PatternId::legacy;
    return static_cast<PatternId>(list->currentItem()->data(Qt::UserRole).toInt());
}
} // namespace tectonkit::gallery
