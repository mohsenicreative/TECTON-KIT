// SPDX-FileCopyrightText: 2026 Mohammadreza Mohseni
// SPDX-License-Identifier: Apache-2.0
// TECTON KIT | Original author: Mohammadreza Mohseni
// https://github.com/mohsenicreative/TECTON-KIT

#pragma once
#include "visual.hpp"
#include <QDialog>
#include <QEventLoop>
#include <QPointer>
#include <QTimer>
#include <QWindow>
namespace tectonkit::editor {
// The host launches editors after its rollout command returns. Keep drafts on the
// calling stack while Max handles input. Never make the Max window modal.
inline QPointer<QDialog> current;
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
    dialog.show();
    if (dialog.isVisible())
        loop.exec();
    current = previous;
    return dialog.result();
}
} // namespace tectonkit::editor
