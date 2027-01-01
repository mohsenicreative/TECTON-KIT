-- SPDX-FileCopyrightText: 2026 Mohammadreza Mohseni
-- SPDX-License-Identifier: Apache-2.0
-- TECTON KIT | Original author: Mohammadreza Mohseni
-- https://github.com/mohsenicreative/TECTON-KIT

(
    local folder = (dotNetClass "System.Environment").GetEnvironmentVariable "TK_TEST_DIR"
    if folder == undefined or objects.count != 0 do throw "Use the Batch runner"
    fileIn ((getFilenamePath (getSourceFileName())) + "..\\..\\scripts\\load-max2027.ms")
    local makePattern=globalVars.get #TectonPattern
    if not (loadMaxFile (folder+"\\direct.max") quiet:true) do throw "Load"
    local board=getNodeByName "TK_Direct"
    local pat=board.modifiers[1]
    local output=snapshotAsMesh board
    if output.numfaces!=(getUserProp board "savedCount") or pat.lastEvaluation<0 do throw "Restored geometry"
    if not pat.adaptiveProjection or not pat.projectionGuides or pat.guideLineCount<2 do throw "Restored settings"
    pat.selectedFacesOnly=true
    local selectedMesh=snapshotAsMesh board
    if selectedMesh.numfaces>=output.numfaces or pat.projectionFaces!=1 do throw "Selected faces"
    local oldType=units.SystemType
    local oldScale=units.SystemScale
    local failure=undefined
    local target
    try (
        for unitType in #(#Millimeters,#Inches) do (
            units.SystemType=unitType
            units.SystemScale=1.0
            local mm=units.decodeValue "1mm"
            target=mesh vertices:(for p in #([0,0,0],[100,0,0],[0,80,0]) collect (p*mm)) faces:#([1,2,3])
            local layout=rectangle width:(100*mm) length:(80*mm) pos:([50,40,0]*mm)
            local clip=makePattern widthMM:120 depthMM:100 conformMesh:true conformTarget:target clipTargetBoundary:true conformMode:1 projectionSteps:0
            addModifier layout clip
            local triangle=snapshotAsMesh layout
            format "Intersection mm=% eval=% faces=% placed=%\n" mm clip.lastEvaluation triangle.numfaces clip.projectionPlaced
            if clip.lastEvaluation<0 or triangle.numfaces!=8 or clip.projectionPlaced!=1 do throw "Spline and target intersection"
            delete layout
            delete target
        )
    ) catch (failure=getCurrentException())
    units.SystemType=oldType
    units.SystemScale=oldScale
    if failure!=undefined do throw failure
    local mm=units.decodeValue "1mm"
    target=mesh vertices:(for p in #([0,0,0],[100,0,0],[0,80,0]) collect (p*mm)) faces:#([1,2,3])
    convertToPoly target
    local polyMod=makePattern widthMM:120 depthMM:100
    addModifier target polyMod
    local polygonMesh=snapshotAsMesh target
    if polyMod.lastEvaluation<0 or polygonMesh.numfaces<8 do throw "Editable Poly input"
    format "TECTON_PASS direct-reopen faces=% selected=% poly=%\n" output.numfaces selectedMesh.numfaces polygonMesh.numfaces
)
