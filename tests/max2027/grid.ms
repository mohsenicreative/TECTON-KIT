-- SPDX-FileCopyrightText: 2026 Mohammadreza Mohseni
-- SPDX-License-Identifier: Apache-2.0
-- TECTON KIT | Original author: Mohammadreza Mohseni
-- https://github.com/mohsenicreative/TECTON-KIT

(
    if (maxVersion())[1] != 29000 do throw "Expected Max 2027"
    local env = dotNetClass "System.Environment"
    if (env.GetEnvironmentVariable "TK_TEST_DIR") == undefined or objects.count != 0 do throw "Run only in an empty Batch test process"
    if globalVars.isGlobal #TectonPanelGrid do throw "TectonPanelGrid already present before test"
    fileIn ((getFilenamePath (getSourceFileName())) + "..\\..\\scripts\\load-max2027.ms")
    local makeGrid = globalVars.get #TectonPanelGrid
    local obj = makeGrid name:"TK_Smoke"
    local mm = units.decodeValue "1mm"
    local m = snapshotAsMesh obj
    format "Default mesh % verts % faces, mm=%\n" m.numverts m.numfaces mm
    if m.numverts != 48 or m.numfaces != 72 do throw "Default grid size"
    local ids = makeGrid.classID
    if ids[1] != 165398483 or ids[2] != 1636630749 do throw "Unexpected class ID"
    if distance (getVert m 47) ([1806,603,20]*mm) > (0.01*mm) do throw "Physical size"
    for f = 1 to m.numfaces do (
        if getFaceMatID m f != 1 do throw "Material ID"
        local origin = getVert m (1 + 8 * (floor ((f-1)/12.0) as integer))
        local center = origin + [300,150,10]*mm
        local tri = getFace m f
        if (dot (getFaceNormal m f) ((getVert m (tri.x as integer)) - center)) <= 0 do throw "Winding"
    )
    obj.columns = 4
    obj.rows = 3
    obj.widthMM = 100
    obj.depthMM = 80
    obj.thicknessMM = 12
    obj.gapMM = 2
    obj.pos = [12,34,56]
    m = snapshotAsMesh obj
    if m.numfaces != 144 do throw "Parameter invalidation"
    if distance obj.max (obj.pos + [406,244,12]*mm) > (0.02*mm) do throw "Transformed bounds"
    format "Geometry passed\n"
    local other = copy obj
    other.columns = 1
    if obj.columns != 4 or (snapshotAsMesh other).numfaces != 36 do throw "Copy isolation"
    local linked = instance obj
    linked.rows = 2
    if obj.rows != 2 or (snapshotAsMesh obj).numfaces != 96 do throw "Instance update"
    delete other
    delete linked
    local path = (env.GetEnvironmentVariable "TK_TEST_DIR") + "\\grid.max"
    if not (saveMaxFile path quiet:true) do throw "Save"
    resetMaxFile #noPrompt
    if not (loadMaxFile path quiet:true) do throw "Reload"
    local restored = getNodeByName "TK_Smoke"
    if classOf restored != makeGrid or restored.widthMM != 100 or (snapshotAsMesh restored).numfaces != 96 do throw "Restored object"
    undo "Change grid" on (restored.columns = 5)
    if (snapshotAsMesh restored).numfaces != 120 do throw "Edit after reload"
    max undo
    if (snapshotAsMesh restored).numfaces != 96 do throw "Undo"
    max redo
    if (snapshotAsMesh restored).numfaces != 120 do throw "Redo"
    format "Undo and redo passed\n"
    local animated = makeGrid()
    with animate on (
        at time 0f animated.rows = 2
        at time 10f animated.rows = 4
    )
    at time 10f (if (snapshotAsMesh animated).numfaces != 144 do throw "End frame")
    at time 0f (if (snapshotAsMesh animated).numfaces != 72 do throw "Start frame")
    format "Animation passed\n"
    addModifier restored (Edit_Mesh())
    restored.baseObject.columns = 4
    if (snapshotAsMesh restored).numfaces != 96 do throw "Modifier evaluation"
    local large = makeGrid columns:128 rows:128 widthMM:10000 depthMM:10000 gapMM:1
    if (snapshotAsMesh large).numfaces != 196608 do throw "Maximum grid"
    large.columns = 1
    large.rows = 1
    if (snapshotAsMesh large).numfaces != 12 do throw "Shrink grid"
    format "TECTON_PASS grid restored=% faces=%\n" restored.name (snapshotAsMesh restored).numfaces
)
