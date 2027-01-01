// SPDX-FileCopyrightText: 2026 Mohammadreza Mohseni
// SPDX-License-Identifier: Apache-2.0
// TECTON KIT | Original author: Mohammadreza Mohseni
// https://github.com/mohsenicreative/TECTON-KIT

#pragma once
#include "visual.hpp"
#include <QDialog>
#include <QDialogButtonBox>
#include <QEventLoop>
#include <QLayout>
#include <QPointer>
#include <QPushButton>
#include <QTimer>
#include <QWindow>
#include <functional>
namespace tectonkit::editor {
// The host launches editors after its rollout command returns. Keep drafts on the
// calling stack while Max handles input. Never make the Max window modal.
inline QPointer<QDialog> current;
struct Session {
    std::function<bool()> valid;
    bool reload = false;
};
inline Session* session = nullptr;
inline int run(QDialog& dialog) {
    auto previous = current;
    current = &dialog;
    QEventLoop loop;
    QObject::connect(&dialog, &QDialog::finished, &loop, &QEventLoop::quit);
    auto* owner = dialog.parentWidget();
    if (owner) {
        auto* window = owner->window()->windowHandle();
        dialog.setParent(nullptr, Qt::Dialog);
        dialog.winId();
        dialog.windowHandle()->setTransientParent(window);
    }
    dialog.setWindowModality(Qt::NonModal);
    visual::style(dialog);
    QTimer watch;
    bool stale = false;
    auto* binding = previous ? nullptr : session;
    if (binding && dialog.layout()) {
        auto* reload = new QPushButton("Scene changed. Discard draft and reload", &dialog);
        reload->setObjectName("reloadDraft");
        reload->setAutoDefault(false);
        reload->hide();
        dialog.layout()->addWidget(reload);
        QObject::connect(reload, &QPushButton::clicked, &dialog, [&] {
            binding->reload = true;
            dialog.reject();
        });
        QObject::connect(&watch, &QTimer::timeout, &dialog, [&, reload] {
            if (binding->valid())
                return;
            watch.stop();
            stale = true;
            reload->show();
            for (auto* box : dialog.findChildren<QDialogButtonBox*>())
                for (auto* b : box->buttons())
                    if (box->buttonRole(b) == QDialogButtonBox::AcceptRole ||
                        box->buttonRole(b) == QDialogButtonBox::ApplyRole)
                        b->setEnabled(false);
        });
        watch.start(120);
    }
    dialog.show();
    if (dialog.isVisible())
        loop.exec();
    current = previous;
    return stale || (binding && !binding->valid()) ? int(QDialog::Rejected) : dialog.result();
}
} // namespace tectonkit::editor
