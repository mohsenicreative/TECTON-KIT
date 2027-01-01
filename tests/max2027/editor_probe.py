# SPDX-FileCopyrightText: 2027 Mohammadreza Mohseni
# SPDX-License-Identifier: Apache-2.0
"""Exercise a real rollout in the test process without moving the desktop cursor."""

import os
from pathlib import Path
import time
import traceback

from PySide6 import QtCore, QtWidgets
from pymxs import runtime as rt


def probe(log):
    if not __debug__:
        raise RuntimeError("The editor test requires Python assertions")
    app = QtWidgets.QApplication.instance()
    if rt.objects.count != 1 or rt.selection[0].name != "TK_EditorProbe":
        raise RuntimeError("Expected the isolated editor fixture")
    def click_mode(title):
        handles = rt.execute(
            f'(for w in (windows.getChildrenHWND #max) where w[5]=="{title}" collect w[1])'
        )
        assert len(handles) == 1, (title, len(handles))
        rt.windows.sendMessage(handles[0], 0x00F5, 0, 0)
        app.processEvents()

    click_mode("Follow Path")
    assert rt.execute("$.modifiers[1].followSpline and not $.modifiers[1].conformMesh")
    click_mode("Project onto Mesh")
    assert rt.execute("$.modifiers[1].conformMesh and not $.modifiers[1].followSpline")
    rt.execute("max undo")
    assert rt.execute("$.modifiers[1].followSpline and not $.modifiers[1].conformMesh")
    click_mode("Fill Outline")
    assert rt.execute("not $.modifiers[1].followSpline and not $.modifiers[1].conformMesh")
    print("Placement switches and undo passed", file=log)
    # Match only the plug-in rollout in this application's main window.
    buttons = rt.execute(
        '(for w in (windows.getChildrenHWND #max) where w[5]=="Influence Layers..." collect w[1])'
    )
    if len(buttons) != 1:
        raise RuntimeError(f"Expected one layer button, found {len(buttons)}")
    errors = []
    steps = []

    def exercise():
        dialogs = [
            w for w in app.topLevelWidgets()
            if w.isVisible() and w.windowTitle() == "TECTON KIT — Influence Layers"
        ]
        if not dialogs:
            if time.monotonic() < deadline:
                QtCore.QTimer.singleShot(50, exercise)
            else:
                errors.append("Layer editor did not open")
            return
        d = dialogs[0]
        try:
            assert not d.isModal()
            weight = d.findChild(QtWidgets.QSpinBox, "Weight (%)")
            box = d.findChild(QtWidgets.QDialogButtonBox)
            apply = box.button(QtWidgets.QDialogButtonBox.StandardButton.Apply)
            if not steps:
                weight.setValue(65)
                apply.click()
                assert rt.execute("$.modifiers[1].layerLevel[1]") == 65, (
                    weight.value(), apply.isEnabled(), rt.execute("$.modifiers[1].layerLevel[1]"),
                    [label.text() for label in d.findChildren(QtWidgets.QLabel) if label.isVisible()])
                rt.execute("max undo")
                assert rt.execute("$.modifiers[1].layerLevel[1]") != 65
                weight.setValue(42)
                apply.click()
                assert rt.execute("$.modifiers[1].layerLevel[1]") != 42
                assert any("Frame or layers changed" in label.text()
                           for label in d.findChildren(QtWidgets.QLabel))
                steps.append("Undo conflict")
                QtCore.QTimer.singleShot(50, exercise)
                d.findChild(QtWidgets.QPushButton, "reloadLayers").click()
                return
            assert weight.value() == rt.execute("$.modifiers[1].layerLevel[1]")
            for value in range(16, 76):
                weight.setValue(value)
                apply.click()
                assert rt.execute("$.modifiers[1].layerLevel[1]") == value
                assert not apply.isEnabled() and d.isVisible()
            print("60 consecutive changes applied", file=log)
            rt.execute("sliderTime=10f")
            weight.setValue(20)
            apply.click()
            assert rt.execute("$.modifiers[1].layerLevel[1]") == 75
            steps.append("Reload and timeline conflict")
        except Exception:
            errors.append(traceback.format_exc())
        d.reject()

    deadline = time.monotonic() + 12
    QtCore.QTimer.singleShot(100, exercise)
    rt.windows.sendMessage(buttons[0], 0x00F5, 0, 0)  # BM_CLICK
    while len(steps) < 2 and not errors and time.monotonic() < deadline:
        app.processEvents()
        time.sleep(0.01)
    if errors or len(steps) != 2:
        raise RuntimeError(str(errors or steps))
    print(*steps, sep=chr(10), file=log)
    print("TECTON_PASS editor", file=log)


def run_isolated():
    try:
        with (folder / "result.txt").open("w") as report:
            try:
                probe(report)
            except Exception:
                traceback.print_exc(file=report)
    finally:
        (folder / "finished.txt").touch()


# Let the startup script finish its undo scope before simulating user edits.
folder = Path(os.environ["TK_NITROUS_DIR"])
if not (folder / "startup.ms").is_file() or rt.objects.count != 1 or rt.selection[0].name != "TK_EditorProbe":
    raise RuntimeError("Only run from the isolated editor launcher")
QtCore.QTimer.singleShot(500, run_isolated)
(folder / "scheduled.txt").touch()
