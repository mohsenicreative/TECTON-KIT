// SPDX-FileCopyrightText: 2026 Mohammadreza Mohseni
// SPDX-License-Identifier: Apache-2.0
// TECTON KIT | Original author: Mohammadreza Mohseni
// https://github.com/mohsenicreative/TECTON-KIT

#pragma once
#include "editor.hpp"
#include <QWidget>
#include <tectonkit/generators/execution.hpp>
class QDialogButtonBox;
class QPushButton;
class QLabel;
class QTimer;
namespace tectonkit::editor {
std::function<void()> wire_preview(QDialogButtonBox*, const Scene&,
                                   std::function<bool(PanelPattern&)>);
class Preview final : public QWidget {
  public:
    explicit Preview(const Scene&, bool layers = false);
    void request(std::function<void()>);
    void draw(const PanelPattern&, const std::vector<Row>* rows = nullptr, int layer = 0);
    void clear(const QString&);

  private:
    const Scene& scene;
    QLabel *image, *stats, *legend = nullptr;
    bool plan = false, live = true;
    QTimer *timer, *fast;
    QPushButton *manual, *heat = nullptr, *overlaps;
    bool coarse = false;
    Inspection inspection;
    Execution fullRun, draftRun;
    int lastFullMs = 0;
    std::function<void()> refresh;
};
} // namespace tectonkit::editor
