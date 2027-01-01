# SPDX-FileCopyrightText: 2027 Mohammadreza Mohseni
# SPDX-License-Identifier: Apache-2.0
"""Exercise a real rollout in the test process without moving the desktop cursor."""

import ctypes
import os
from pathlib import Path
import time
import traceback

from PySide6 import QtCore, QtWidgets, QtGui
from pymxs import runtime as rt


def check_card(hwnd, name, selected):
    # Ask just the native button to paint into an in-memory bitmap, even when
    # Max is hidden. No screen capture or desktop input.
    from ctypes import wintypes as w
    user, gdi = ctypes.windll.user32, ctypes.windll.gdi32
    rect = w.RECT()
    assert user.GetClientRect(w.HWND(hwnd), ctypes.byref(rect))
    width, height = rect.right, rect.bottom
    assert 0 < width <= 2048 and 0 < height <= 2048
    info = (ctypes.c_int32 * 11)(40, width, -height, 1 | (32 << 16))
    bits = ctypes.c_void_p()
    gdi.CreateCompatibleDC.restype = gdi.CreateDIBSection.restype = ctypes.c_void_p
    gdi.SelectObject.restype = ctypes.c_void_p
    dc = w.HDC(gdi.CreateCompatibleDC(None))
    assert dc
    try:
        bitmap = w.HBITMAP(gdi.CreateDIBSection(dc, info, 0, ctypes.byref(bits), None, 0))
        assert bitmap
        previous = w.HGDIOBJ(gdi.SelectObject(dc, bitmap))
        try:
            user.SendMessageW(w.HWND(hwnd), 0x0318, dc, 4)  # WM_PRINTCLIENT, PRF_CLIENT
            gdi.GdiFlush()
            data = ctypes.string_at(bits, width * height * 4)
            image = QtGui.QImage(data, width, height, QtGui.QImage.Format_RGB32)
            image.save(str(folder / (name + ".png")))
            colors = {image.pixelColor(x, y).name() for y in range(height)
                      for x in range(0, width, 2)}
            assert ("#194843" if selected else "#202930") in colors, (name, len(colors))
            assert "#80d6c1" in colors, name
        finally:
            gdi.SelectObject(dc, previous)
            gdi.DeleteObject(bitmap)
    finally:
        gdi.DeleteDC(dc)


def probe(log):
    if not __debug__:
        raise RuntimeError("The editor test requires Python assertions")
    app = QtWidgets.QApplication.instance()
    if rt.objects.count != 1 or rt.selection[0].name != "TK_EditorProbe":
        raise RuntimeError("Expected the isolated editor fixture")

    def controls(title):
        return rt.execute(
            f'(for w in (windows.getChildrenHWND #max) where w[5]=="{title}" collect w[1])'
        )

    # Test each child's visibility bit, independent of collapsed rollout parents.
    get_style = ctypes.windll.user32.GetWindowLongW
    get_style.argtypes = [ctypes.c_void_p, ctypes.c_int]

    def shown(title):
        return any(get_style(handle, -16) & 0x10000000 for handle in controls(title))

    def wait_for(predicate, context):
        until = time.monotonic() + 3
        while not predicate():
            if time.monotonic() > until:
                raise RuntimeError(f"Placement did not refresh for {context}")
            app.processEvents()
            time.sleep(0.02)

    def card(title):
        # The status heading also displays the active mode.
        handles = [h for h in controls(title) if get_style(h, -16) & 0xF == 0xB]
        assert len(handles) == 1, (title, len(handles))
        return handles[0]

    def click_mode(title):
        rt.windows.sendMessage(card(title), 0x00F5, 0, 0)
        app.processEvents()

    wait_for(lambda: shown("Depth (mm)") and not shown("Tolerance (mm)"), "outline")
    check_card(card("Fill Outline"), "outline", True)
    check_card(card("Follow Path"), "idle", False)
    click_mode("Follow Path")
    wait_for(lambda: shown("Height (mm)") and shown("Tolerance (mm)"), "wall")
    assert rt.execute("$.modifiers[1].followSpline and not $.modifiers[1].conformMesh")
    check_card(card("Follow Path"), "path", True)
    click_mode("Project onto Mesh")
    wait_for(lambda: shown("Selected Faces Only") and not shown("Tolerance (mm)"), "projection")
    check_card(card("Project onto Mesh"), "projection", True)
    assert rt.execute("$.modifiers[1].conformMesh and not $.modifiers[1].followSpline")
    rt.execute("max undo")
    assert rt.execute("$.modifiers[1].followSpline and not $.modifiers[1].conformMesh")
    click_mode("Fill Outline")
    assert rt.execute("not $.modifiers[1].followSpline and not $.modifiers[1].conformMesh")
    wait_for(lambda: shown("Depth (mm)") and not shown("Selected Faces Only"), "reset")
    print("Placement switches, contextual dimensions and undo passed", file=log)
    # Match only the plug-in rollout in this application's main window.
    buttons = rt.execute(
        '(for w in (windows.getChildrenHWND #max) where w[5]=="Influence Layers..." collect w[1])'
    )
    if len(buttons) != 1:
        raise RuntimeError(f"Expected one layer button, found {len(buttons)}")
    errors = []
    steps = []

    def browse():
        dialogs = [w for w in app.topLevelWidgets()
                   if w.isVisible() and w.windowTitle() == "TECTON KIT — Built-in Patterns"]
        if not dialogs:
            if time.monotonic() < deadline:
                QtCore.QTimer.singleShot(50, browse)
            else:
                errors.append("Built-in patterns did not open")
            return
        d = dialogs[0]
        try:
            assert not d.isModal()
            cards = d.findChild(QtWidgets.QListWidget)
            assert cards.count() == 20
            cards.setCurrentRow(9)
            wait_for(lambda: rt.execute("$.modifiers[1].draftLineCount") > 0, "gallery wire")
            sample = d.findChild(QtWidgets.QLabel, "patternSample")
            assert not sample.pixmap().isNull()
            assert "95 × 38 mm" in d.findChild(QtWidgets.QLabel, "sampleSize").text()
            assert d.grab().save(str(folder / "gallery.png"))
            d.findChild(QtWidgets.QComboBox, "patternFamily").setCurrentIndex(3)
            assert d.findChild(QtWidgets.QLabel, "matchCount").text() == "3 / 20"
            d.findChild(QtWidgets.QCheckBox, "compactCards").click()
            assert cards.currentRow() == 9
            d.findChild(QtWidgets.QDialogButtonBox).button(
                QtWidgets.QDialogButtonBox.StandardButton.Ok).click()
            return
        except Exception:
            errors.append(traceback.format_exc())
        d.reject()

    rt.execute("$.modifiers[1].depthMM=38")
    snapshot = rt.execute("$.modifiers[1].patternID")
    deadline = time.monotonic() + 12
    QtCore.QTimer.singleShot(100, browse)
    rt.windows.sendMessage(controls("Built-in Patterns...")[0], 0x00F5, 0, 0)
    wait_for(lambda: errors or rt.execute("$.modifiers[1].patternID") == 9, "gallery")
    if errors:
        raise RuntimeError(errors)
    rt.execute("max undo")
    assert rt.execute("$.modifiers[1].patternID") == snapshot
    rt.execute("$.modifiers[1].depthMM=95")
    print("Pattern gallery preview, filter, selection and undo passed", file=log)

    mod = rt.execute("$.modifiers[1]")
    initial = (mod.originUMM, mod.originVMM, mod.patternAngle)
    rt.completeRedraw()

    rt.execute("viewport.setType #view_top; max zoomext sel; completeRedraw()")

    def viewport_drag(start, finish, cancel=False):
        hwnd = rt.execute("viewport.getHWnd()")

        def pixel(pt):
            xy = rt.execute(f'(gw.setTransform (matrix3 1); gw.wTransPoint ([{pt[0]},{pt[1]},0]*(units.decodeValue "1mm")))')
            # MAXScript returns logical coordinates. Win32 messages carry client pixels.
            scale = ctypes.windll.user32.GetDpiForWindow(ctypes.c_void_p(hwnd)) / 96
            return (round(xy.x * scale) & 65535) | ((round(xy.y * scale) & 65535) << 16)

        first, last = pixel(start), pixel(finish)
        rt.windows.sendMessage(hwnd, 0x201, 1, first)
        rt.windows.sendMessage(hwnd, 0x200, 5, last)
        rt.windows.sendMessage(hwnd, 0x204 if cancel else 0x202, 0, last)

    def studio(action):
        dialogs = [w for w in app.topLevelWidgets()
                   if w.isVisible() and w.windowTitle().endswith("Layout Studio")]
        if not dialogs:
            if time.monotonic() < deadline:
                QtCore.QTimer.singleShot(50, lambda: studio(action))
            else:
                errors.append("Layout Studio did not open")
            return
        d = dialogs[0]
        try:
            u, v, a = [d.findChild(QtWidgets.QDoubleSpinBox, "layout" + key)
                       for key in ("U", "V", "Angle")]
            if action == "reload":
                assert u.value() == 71
                d.reject()
                steps.append(action)
                return
            if action == "cancel":
                arm = d.findChild(QtWidgets.QPushButton, "armLayout")
                arm.click()
                assert arm.isChecked()
                viewport_drag((0, 0), (30, -20))
                assert (u.value(), v.value()) == (30, -20), (u.value(), v.value())
                viewport_drag((90, -20), (30, 40))
                assert a.value() == 90, a.value()
                viewport_drag((30, -20), (10, 10), True)
                assert (u.value(), v.value()) == (30, -20)
                rt.completeRedraw()
                assert d.grab().save(str(folder / "authoring.png"))
                rt.execute("""(
                    local img = gw.getViewportDib()
                    img.filename = (dotNetClass "System.IO.Path").Combine ((dotNetClass "System.Environment").GetEnvironmentVariable "TK_NITROUS_DIR") "viewport.png"
                    save img
                    close img
                )""")
                arm.click()
                print("Viewport origin, rotation and rollback passed", file=log)
            u.setValue(24)
            v.setValue(-15)
            a.setValue(30)
            assert (mod.originUMM, mod.originVMM, mod.patternAngle) == initial
            if action == "cancel":
                wait_for(lambda: mod.draftLineCount > 0, "wire")
                rt.completeRedraw()
                print("Draft lines and draws", mod.draftLineCount, mod.draftDrawCount, file=log)
                assert 0 < mod.draftLineCount <= 8192 and mod.draftDrawCount > 0
                assert d.grab().save(str(folder / "studio.png"))
                d.findChild(QtWidgets.QCheckBox, "liveWire").click()
                assert mod.draftLineCount == 0
                d.reject()
            elif action == "external":
                mod.originUMM = 71
                reload_button = d.findChild(QtWidgets.QPushButton, "reloadDraft")
                wait_for(reload_button.isVisible, "stale draft")
                assert mod.draftLineCount == 0
                QtCore.QTimer.singleShot(150, lambda: studio("reload"))
                reload_button.click()
                return
            else:
                d.accept()
            steps.append(action)
            return
        except Exception:
            errors.append(traceback.format_exc())
        d.reject()

    def canvas():
        dialogs = [w for w in app.topLevelWidgets()
                   if w.isVisible() and w.findChild(QtWidgets.QDoubleSpinBox, "sizeU")]
        if not dialogs:
            if time.monotonic() < deadline:
                QtCore.QTimer.singleShot(50, canvas)
            else:
                errors.append("Pattern Editor did not open")
            return
        d = dialogs[0]
        try:
            d.findChild(QtWidgets.QDoubleSpinBox, "sizeU").setValue(72)
            wait_for(lambda: mod.draftLineCount > 0, "motif wire")
            steps.append("canvas")
        except Exception:
            errors.append(traceback.format_exc())
        d.reject()

    deadline = time.monotonic() + 12
    QtCore.QTimer.singleShot(150, canvas)
    rt.windows.sendMessage(controls("Pattern Editor...")[0], 0x00F5, 0, 0)
    wait_for(lambda: errors or steps, "canvas")
    if errors:
        raise RuntimeError(errors)
    assert mod.draftLineCount == 0 and mod.patternID == snapshot
    steps.clear()
    print("Built-in and custom draft wires passed", file=log)
    for action in ("cancel", "apply", "external"):
        deadline = time.monotonic() + 12
        QtCore.QTimer.singleShot(150, lambda: studio(action))
        rt.windows.sendMessage(controls("Layout Studio...")[0], 0x00F5, 0, 0)
        wait_for(lambda: errors or steps, action)
        if errors:
            raise RuntimeError(errors)
        steps.clear()
        assert mod.draftLineCount == 0
        if action == "apply":
            assert (mod.originUMM, mod.originVMM, mod.patternAngle) == (24, -15, 30)
            rt.execute("max undo")
        if action == "external":
            assert mod.originUMM == 71
            mod.originUMM = initial[0]
        assert (mod.originUMM, mod.originVMM, mod.patternAngle) == initial
    print("Layout Studio overlay, cancel, apply, undo and stale reload passed", file=log)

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
                source = d.findChild(QtWidgets.QComboBox, "Source")
                radius = d.findChild(QtWidgets.QDoubleSpinBox, "influenceRadius")
                handle = d.findChild(QtWidgets.QPushButton, "armRadius")
                old_radius = radius.value()
                source.setCurrentIndex(1)
                radius.setValue(60)
                handle.click()
                assert handle.isChecked()
                viewport_drag((60, 0), (110, 0))
                assert radius.value() == 110, radius.value()
                assert mod.layerType[0] == 1
                wait_for(lambda: mod.draftLineCount > 0, "grid preview")
                assert d.grab().save(str(folder / "influence.png"))
                radius.setValue(old_radius)
                source.setCurrentIndex(0)
                assert not handle.isChecked()
                print("Grid period drag and disarm passed", file=log)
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
    def reach():
        dialogs = [w for w in app.topLevelWidgets()
                   if w.isVisible() and w.windowTitle().endswith("Influence Layers")]
        if not dialogs:
            if time.monotonic() < deadline:
                QtCore.QTimer.singleShot(50, reach)
            else:
                errors.append("Influence Layers did not open")
            return
        d = dialogs[0]
        try:
            radius = d.findChild(QtWidgets.QDoubleSpinBox, "influenceRadius")
            handle = d.findChild(QtWidgets.QPushButton, "armRadius")
            assert radius.value() == 60
            handle.click()
            assert handle.isChecked()
            viewport_drag((80, 0), (120, 0))
            assert radius.value() == 100, radius.value()
            falloff = d.findChild(QtWidgets.QCheckBox, "armFalloff")
            falloff.click()
            viewport_drag((120, 0), (95, 0))
            viewport_drag((20, 0), (45, 0))
            lo = d.findChild(QtWidgets.QSpinBox, "Falloff start (%)")
            hi = d.findChild(QtWidgets.QSpinBox, "Falloff end (%)")
            assert (lo.value(), hi.value()) == (25, 75), (lo.value(), hi.value())
            d.findChild(QtWidgets.QPushButton, "Influence Weights").click()
            wait_for(lambda: mod.draftLineCount > 0, "heatmap")
            rt.completeRedraw()
            assert mod.draftDrawCount > 0 and mod.draftLineCount <= 8192
            assert d.grab().save(str(folder / "falloff.png"))
            print("Falloff and heatmap", kind, lo.value(), hi.value(), file=log)
            assert rt.execute("$.modifiers[1].layerRadiusMM[1]") == 60
            steps.append("reach")
        except Exception:
            errors.append(traceback.format_exc())
        d.reject()

    for kind in (6, 5):
        rt.execute("""(
            local board = $TK_EditorProbe
            local pat = board.modifiers[1]
            local mm = units.decodeValue "1mm"
            local source = if KIND == 6 then point pos:([20,0,0]*mm) else (
                local guide = splineShape()
                addNewSpline guide
                addKnot guide 1 #corner #line ([20,0,0]*mm)
                addKnot guide 1 #corner #line ([20,100,0]*mm)
                updateShape guide
                guide
            )
            if KIND == 6 then (
                board.rotation = angleaxis 90 [0,0,1]
                pat.layerWorld[1] = 1
            ) else (
                board.rotation = angleaxis 0 [0,0,1]
                pat.layerWorld[1] = 0
            )
            pat.layerType[1] = KIND
            pat.layerNode[1] = source
            pat.layerRadiusMM[1] = 60
            select board
            modPanel.setCurrentObject pat
            completeRedraw()
        )""".replace("KIND", str(kind)))
        steps.clear()
        deadline = time.monotonic() + 12
        QtCore.QTimer.singleShot(150, reach)
        rt.windows.sendMessage(controls("Influence Layers...")[0], 0x00F5, 0, 0)
        wait_for(lambda: errors or steps, "reach")
        if errors:
            raise RuntimeError(errors)
        assert mod.draftLineCount == 0
    print("Helper pivot and spline radius drags passed", file=log)
    # Reusing a path modifier on mesh input must use direct coverage.
    rt.execute("""(
        local roof = plane width:100 length:100 widthsegs:1 lengthsegs:1
        local cover = TectonPattern followSpline:true
        addModifier roof cover
        select roof
        modPanel.setCurrentObject cover
        completeRedraw()
    )""")
    wait_for(lambda: shown("Cover Mesh Faces") and shown("Selected Faces Only")
             and not shown("Follow Path"), "direct mesh")
    assert rt.execute("$.modifiers[1].lastEvaluation >= 0 and (snapshotAsMesh $).numfaces > 2")
    print("Direct mesh placement passed", file=log)

    def mesh_preview():
        dialogs = [w for w in app.topLevelWidgets()
                   if w.isVisible() and w.windowTitle().endswith("Layout Studio")]
        if not dialogs:
            if time.monotonic() < deadline:
                QtCore.QTimer.singleShot(50, mesh_preview)
            else:
                errors.append("Mesh preview did not open")
            return
        d = dialogs[0]
        try:
            assert mod.lastEvaluation >= 0, (direct, mod.lastEvaluation)
            assert any(label.text() == "Mesh Projection" for label in d.findChildren(QtWidgets.QLabel))
            d.findChild(QtWidgets.QDoubleSpinBox, "layoutAngle").setValue(12)
            wait_for(lambda: mod.draftLineCount > 0, "projected draft")
            rt.completeRedraw()
            assert mod.draftDrawCount > 0
            steps.append("wire")
        except Exception:
            errors.append(traceback.format_exc())
        d.reject()

    for direct in (True, False):
        if not direct:
            rt.execute("""(
                local surface = mesh vertices:#([-75,-75,0],[75,-75,0],[75,75,0],[-75,75,0]) faces:#([1,2,3],[1,3,4])
                rotate surface (angleaxis 15 [1,0,0])
                local boundary = convertToSplineShape (rectangle width:100 length:100)
                local cover = TectonPattern()
                addModifier boundary cover
                cover.followSpline = false
                cover.conformMesh = true
                local initial = boundary.max
                cover.conformTarget = surface
                cover.smoothTargetNormals = false
                if (snapshotAsMesh boundary).numfaces < 1 do throw "Expected projection"
                select boundary
                modPanel.setCurrentObject cover
                completeRedraw()
            )""")
        mod = rt.execute("$.modifiers[1]")
        steps.clear()
        deadline = time.monotonic() + 12
        QtCore.QTimer.singleShot(150, mesh_preview)
        rt.windows.sendMessage(controls("Layout Studio...")[0], 0x00F5, 0, 0)
        wait_for(lambda: errors or steps, "mesh draft")
        if errors:
            raise RuntimeError(errors)
        assert mod.draftLineCount == 0 and mod.patternAngle == 0
    print("Direct and tilted target previews passed", file=log)
    rt.execute("""(
        local board = $
        board.name = "TK_Primary"
        local other = rectangle name:"TK_Other" width:200 length:200
        local shared = rectangle name:"TK_Shared" width:200 length:200
        local plain = box name:"TK_Plain"
        local second = TectonPattern()
        addModifier other second
        addModifier shared second
        second.followSpline = false
        second.conformMesh = false
        second.originUMM = 40
        second.patternAngle = 15
        second.widthMM = 202
        second.patternSeed = 123
        second.patternID = 1
        board.modifiers[1].patternID = 0
        board.modifiers[1].widthMM = 300
        board.modifiers[1].patternSeed = 21
        select board
        modPanel.setCurrentObject board.modifiers[1]
        completeRedraw()
    )""")
    peer = rt.execute("$TK_Other.modifiers[1]")

    def group_edit():
        dialogs = [w for w in app.topLevelWidgets()
                   if w.isVisible() and w.windowTitle().endswith("Layout Studio")]
        if not dialogs:
            if time.monotonic() < deadline:
                QtCore.QTimer.singleShot(50, group_edit)
            else:
                errors.append("Group layout editor did not open")
            return
        d = dialogs[0]
        try:
            scope = d.findChild(QtWidgets.QComboBox, "layoutScope")
            scope.setCurrentIndex(1 if operation == "match" else 2)
            rt.execute("select #($TK_Other,$TK_Shared,$TK_Plain)")
            d.findChild(QtWidgets.QPushButton, "captureSelection").click()
            status = d.findChild(QtWidgets.QLabel, "scopeStatus")
            assert "2 modifiers" in status.text() and "1 skipped" in status.text(), status.text()
            d.findChild(QtWidgets.QDoubleSpinBox, "layoutU").setValue(25)
            d.findChild(QtWidgets.QDoubleSpinBox, "layoutAngle").setValue(30)
            if operation == "stale":
                peer.originUMM = 70
            if operation == "overflow":
                d.findChild(QtWidgets.QDoubleSpinBox, "layoutU").setValue(100000)
            if operation == "match":
                for option in ("syncPattern", "syncSize", "syncDistribution"):
                    d.findChild(QtWidgets.QCheckBox, option).click()
                d.findChild(QtWidgets.QComboBox, "layerSharing").setCurrentIndex(1)
                preview = d.findChild(QtWidgets.QLabel, "groupPreview")
                wait_for(lambda: preview.isVisible(), "selection preview")
                print(preview.text(), peer.lastEvaluation, mod.lastEvaluation, file=log)
                rt.completeRedraw()
                assert "3 / 3" in preview.text(), preview.text()
                assert peer.groupPreviewDraws > 0 and mod.groupPreviewDraws > 0
                assert (peer.widthMM, peer.patternSeed, peer.patternID) == (202, 123, 1)
                assert d.grab().save(str(folder / "selection.png"))
            d.findChild(QtWidgets.QDialogButtonBox).button(
                QtWidgets.QDialogButtonBox.StandardButton.Ok).click()
            if operation in ("stale", "overflow"):
                expected = "changed" if operation == "stale" else "range"
                assert d.isVisible() and expected in status.text(), status.text()
                d.reject()
            steps.append(operation)
            return
        except Exception:
            errors.append(traceback.format_exc())
        d.reject()

    for operation in ("relative", "match", "overflow", "stale"):
        rt.execute("select $TK_Primary; modPanel.setCurrentObject $.modifiers[1]; completeRedraw()")
        steps.clear()
        deadline = time.monotonic() + 12
        QtCore.QTimer.singleShot(150, group_edit)
        rt.windows.sendMessage(controls("Layout Studio...")[0], 0x00F5, 0, 0)
        wait_for(lambda: errors or steps, "multi-edit")
        if errors:
            raise RuntimeError(errors)
        if operation in ("stale", "overflow"):
            assert (mod.originUMM, peer.originUMM) == (0, 70 if operation == "stale" else 40)
        else:
            if operation == "match":
                assert (peer.widthMM, peer.patternSeed, peer.patternID) == (300, 21, 0)
                assert rt.execute("$TK_Other.modifiers[1].layerSource == $TK_Primary")
                assert peer.groupPreviewDraws == 0
            actual = (mod.originUMM, mod.patternAngle, peer.originUMM, peer.patternAngle)
            assert actual == ((25, 30, 65, 45) if operation == "relative" else (25, 30, 25, 30)), actual
            rt.execute("max undo")
            assert (mod.originUMM, mod.patternAngle, peer.originUMM, peer.patternAngle) == (0, 0, 40, 15)
            assert (peer.widthMM, peer.patternSeed, peer.patternID) == (202, 123, 1)
            assert peer.layerSource is None
        print("Selection", operation, "passed", file=log)
    rt.execute("""(
        local mm=units.decodeValue "1mm"
        local leftBoard=rectangle name:"TK_LeftTile" width:(400*mm) length:(400*mm)
        local rightBoard=rectangle name:"TK_RightTile" width:(400*mm) length:(400*mm) pos:[400*mm,0,0]
        rightBoard.rotation=angleaxis 90 [0,0,1]
        leftBoard.transform=matrix3 1
        rightBoard.pos=[400*mm,0,0]
        local first=TectonPattern widthMM:95 depthMM:95 gapMM:5
        local second=TectonPattern widthMM:55 depthMM:55 gapMM:5
        addModifier leftBoard first
        addModifier rightBoard second
        for obj in #(leftBoard,rightBoard) do (
            obj.modifiers[1].followSpline=false
            obj.modifiers[1].conformMesh=false
            obj.modifiers[1].patternID=0
            obj.modifiers[1].originUMM=0
            obj.modifiers[1].originVMM=0
            obj.modifiers[1].patternAngle=0
            local force=obj.max
        )
        select leftBoard
        modPanel.setCurrentObject first
        completeRedraw()
    )""")
    mod = rt.execute("$TK_LeftTile.modifiers[1]")
    peer = rt.execute("$TK_RightTile.modifiers[1]")

    def align():
        dialogs = [w for w in app.topLevelWidgets()
                   if w.isVisible() and w.windowTitle().endswith("Layout Studio")]
        if not dialogs:
            if time.monotonic() < deadline:
                QtCore.QTimer.singleShot(50, align)
            else:
                errors.append("Alignment dialog did not open")
            return
        d = dialogs[0]
        try:
            d.findChild(QtWidgets.QComboBox, "layoutScope").setCurrentIndex(3)
            rt.execute("select $TK_RightTile")
            d.findChild(QtWidgets.QPushButton, "captureSelection").click()
            d.findChild(QtWidgets.QDoubleSpinBox, "layoutU").setValue(25)
            info = d.findChild(QtWidgets.QLabel, "groupPreview")
            wait_for(lambda: info.isVisible(), "alignment preview")
            assert "2 / 2" in info.text(), info.text()
            d.findChild(QtWidgets.QDialogButtonBox).button(
                QtWidgets.QDialogButtonBox.StandardButton.Ok).click()
            assert not d.isVisible()
            steps.append("aligned")
            return
        except Exception:
            errors.append(traceback.format_exc())
        d.reject()

    steps.clear()
    deadline = time.monotonic() + 12
    QtCore.QTimer.singleShot(150, align)
    rt.windows.sendMessage(controls("Layout Studio...")[0], 0x00F5, 0, 0)
    wait_for(lambda: errors or steps, "alignment")
    if errors:
        raise RuntimeError(errors)
    # World corners (-200,-200) and (600,-200) differ by 800 mm.
    actual = (peer.originUMM, peer.originVMM, peer.patternAngle, peer.widthMM)
    assert all(abs(x-y)<0.01 for x,y in zip(actual, (-775,0,-90,95))), actual
    rt.execute("max undo")
    assert mod.originUMM == 0 and peer.widthMM == 55
    print("Rotated adjacent outlined surfaces aligned and undone", file=log)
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
