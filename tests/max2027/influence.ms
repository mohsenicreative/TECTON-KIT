-- SPDX-FileCopyrightText: 2026 Mohammadreza Mohseni
-- SPDX-License-Identifier: Apache-2.0
-- TECTON KIT | Original author: Mohammadreza Mohseni
-- https://github.com/mohsenicreative/TECTON-KIT

(
    local folder = (dotNetClass "System.Environment").GetEnvironmentVariable "TK_TEST_DIR"
    if folder == undefined or objects.count != 0 do throw "Use the Batch runner"
    fileIn ((getFilenamePath (getSourceFileName())) + "..\\..\\scripts\\load-max2027.ms")
    local makePattern = globalVars.get #TectonFloor
    local mm = units.decodeValue "1mm"
    local room = rectangle name:"TK_Field" width:(280*mm) length:(60*mm) pos:([500,300,0]*mm)
    local pat = makePattern widthMM:80 depthMM:60 thicknessMM:20 gapMM:20
    addModifier room pat
    local pivot = point name:"TK_Pivot" pos:([400,300,200]*mm)
    pat.objectRadiusMM = 95
    pat.objectSource = pivot
    format "Object X bounds % % status %\n" (room.min.x/mm) (room.max.x/mm) pat.lastEvaluation
    if abs (room.max.x/mm-440)>0.02 or (snapshotAsMesh room).numfaces != 12 do throw "Projected pivot"
    pivot.pos = [600,300,0]*mm
    if abs (room.min.x/mm-560)>0.02 do throw "Moved pivot"
    pat.objectDensity = -100
    if (snapshotAsMesh room).numfaces != 24 do throw "Inverted pivot"
    pat.objectDensity = 0
    pat.objectHeight = 100
    pat.objectRadiusMM = 200
    local meshA = snapshotAsMesh room
    if abs ((getVert meshA 10).z/mm-10)>0.02 do throw "Half height"
    format "Pivot falloff passed\n"
    pat.objectHeight = 0
    local guide = splineShape name:"TK_Guide"
    addNewSpline guide
    for p in #([0,-90,0],[0,90,0]) do addKnot guide 1 #corner #line (p*mm)
    updateShape guide
    guide.pos = [500,300,10]*mm
    format "Guide bounds % %\n" guide.min guide.max
    pat.splineRadiusMM = 95
    pat.splineSource = pivot
    local invalidBounds = room.max
    if pat.lastEvaluation != -11 do throw "Invalid spline diagnostic"
    pat.splineSource = guide
    format "Spline X bounds % % status %\n" (room.min.x/mm) (room.max.x/mm) pat.lastEvaluation
    if abs (room.min.x/mm-460)>0.02 or (snapshotAsMesh room).numfaces != 12 do throw "Spline source"
    guide.pos = [400,300,0]*mm
    if abs (room.max.x/mm-440)>0.02 do throw "Moved spline"
    pat.splineDensity = 0
    pat.splineHeight = 100
    pat.splineRadiusMM = 200
    local meshB = snapshotAsMesh room
    if abs ((getVert meshB 10).z/mm-10)>0.02 do throw "Spline height"
    pat.splineHeight = 0
    format "Spline falloff passed\n"
    local path = folder + "\\gradient.png"
    pat.imageDensity = 0
    pat.imageHeight = 100
    pat.imageSource = checker()
    local badMapBounds = room.max
    if pat.lastEvaluation != -12 do throw "Invalid bitmap diagnostic"
    pat.imageSource = bitmapTexture filename:path
    local meshC = snapshotAsMesh room
    format "Bitmap status % faces %\n" pat.lastEvaluation meshC.numfaces
    if meshC.numfaces != 36 do throw "Bitmap read"
    local heights = for i in #(2,10,18) collect ((getVert meshC i).z/mm)
    format "Heights %\n" heights
    if abs (heights[1]-0.1)>0.02 or abs (heights[2]-10)>0.02 or abs (heights[3]-20)>0.02 do throw "Bitmap heights"
    pat.imageDensity = 100
    if room.min.x/mm < 450 or abs (room.max.x/mm-640)>0.02 do throw "Bitmap density"
    pat.imageDensity = -100
    if room.max.x/mm > 550 or abs (room.min.x/mm-360)>0.02 do throw "Inverse map"
    pat.imageDensity = 0
    pat.objectHeight = 100
    pat.splineHeight = 100
    local combined = snapshotAsMesh room
    if abs ((getVert combined 10).z/mm-2.5)>0.02 do throw "Field combination"
    for choice in #(4,5,6,7) do (
        pat.patternID = choice
        local mosaic = snapshotAsMesh room
        format "Pattern % faces %\n" choice mosaic.numfaces
        if pat.patternID != choice or mosaic.numfaces < 12 or pat.lastEvaluation < 0 do throw "Expanded pattern"
        if choice == 6 and mosaic.numfaces != 24 do throw "Checker"
        if choice == 7 and mosaic.numfaces != 36 do throw "Weave"
    )
    pat.patternID = 0
    if not (saveMaxFile (folder + "\\fields.max") quiet:true) do throw "Field save"
    format "TECTON_PASS influence height=%\n" ((getVert combined 10).z/mm)
)
