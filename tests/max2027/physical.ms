-- SPDX-FileCopyrightText: 2026 Mohammadreza Mohseni
-- SPDX-License-Identifier: Apache-2.0
-- TECTON KIT | Original author: Mohammadreza Mohseni
-- https://github.com/mohsenicreative/TECTON-KIT

(
    local folder = (dotNetClass "System.Environment").GetEnvironmentVariable "TK_TEST_DIR"
    if folder == undefined or objects.count != 0 do throw "Use the Batch runner"
    fileIn ((getFilenamePath (getSourceFileName())) + "..\\..\\scripts\\load-max2027.ms")
    local makeGrid = globalVars.get #TectonPanelGrid
    local oldType = units.SystemType
    local oldScale = units.SystemScale
    format "Original units % %\n" oldType oldScale
    local failure = undefined
    try (
        for test in #(#(#Millimeters,1.0,1.0),#(#Centimeters,1.0,10.0),#(#Meters,1.0,1000.0),#(#Inches,1.0,25.4),#(#Feet,1.0,304.8),#(#Centimeters,2.5,25.0)) do (
            units.SystemType = test[1]
            units.SystemScale = test[2]
            local g = makeGrid columns:4 rows:3 widthMM:400 depthMM:250 thicknessMM:45 gapMM:20
            local sizeMM = (g.max - g.min) * test[3]
            format "Measured % % -> % mm\n" units.SystemType units.SystemScale sizeMM
            if distance sizeMM [1660,790,45] > 0.01 do throw "Physical size changed"
            delete g
        )
    ) catch (failure = getCurrentException())
    units.SystemType = oldType
    units.SystemScale = oldScale
    if failure != undefined do throw failure
    if units.SystemType != oldType or units.SystemScale != oldScale do throw "Unit restore failed"
    local mm = units.decodeValue "1mm"
    local obj = makeGrid name:"TK_Physical" columns:4 rows:3 widthMM:400 depthMM:250 thicknessMM:45 gapMM:20
    obj.pos = [-830,-395,0]*mm
    obj.material = standardMaterial diffuse:(color 85 170 195)
    local cam = targetCamera name:"TK_View" pos:([1480,-2450,2150]*mm) target:(targetObject pos:([0,0,20]*mm))
    cam.fov = 36
    renderers.current = Default_Scanline_Renderer()
    backgroundColor = color 28 32 39
    if not (saveMaxFile (folder + "\\physical.max") quiet:true) do throw "Save failed"
    format "TECTON_PASS physical restored=% %\n" units.SystemType units.SystemScale
)
