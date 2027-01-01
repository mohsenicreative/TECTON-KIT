-- SPDX-FileCopyrightText: 2026 Mohammadreza Mohseni
-- SPDX-License-Identifier: Apache-2.0
-- TECTON KIT | Original author: Mohammadreza Mohseni
-- https://github.com/mohsenicreative/TECTON-KIT

(
    local folder = (dotNetClass "System.Environment").GetEnvironmentVariable "TK_TEST_DIR"
    if folder == undefined or objects.count != 0 do throw "Use the Batch runner"
    fileIn ((getFilenamePath (getSourceFileName())) + "..\\..\\scripts\\load-max2027.ms")
    local makePattern=globalVars.get #TectonPattern
    local mm=units.decodeValue "1mm"
    if not (loadMaxFile (folder+"\\conform.max") quiet:true) do throw "Load"
    local board=getNodeByName "TK_Conform"
    local pat=board.modifiers[1]
    local output=snapshotAsMesh board
    if pat.conformTarget!=(getNodeByName "TK_Target") or pat.conformMode!=1 or pat.projectionOffsetMM!=8 do throw "Persistence"
    if output.numfaces!=(getUserProp board "savedCount") or pat.lastEvaluation<0 do throw "Restored geometry"
    pat.selectedFacesOnly=true
    local subset=snapshotAsMesh board
    if subset.numfaces>=output.numfaces or pat.projectionFaces!=2 do throw "Restored face selection"
    local roof=pat.conformTarget
    setFaceSelection roof #{1..4}
    update roof
    local expanded=snapshotAsMesh board
    if pat.projectionFaces!=4 or expanded.numfaces!=output.numfaces do throw "Changed selection"
    setFaceSelection roof #{}
    update roof
    local noSelection=board.max
    if pat.lastEvaluation!= -21 do throw "Empty selection"
    pat.selectedFacesOnly=false
    pat.viewportDraft=true
    local draft=snapshotAsMesh board
    if draft.numfaces*4!=output.numfaces do throw "Draft detail"
    pat.viewportDraft=false
    delete pat.conformTarget
    local failed=board.max
    if pat.lastEvaluation!= -21 do throw "Deleted target"
    pat.conformMesh=false
    local planar=snapshotAsMesh board
    if pat.lastEvaluation<0 or abs(board.max.z/mm-25)>0.03 do throw "Recover"
    for axis in #(1,2) do (
        local vertical=splineShape()
        addNewSpline vertical
        for p in #([0,0,0],[100,0,0],[100,80,0],[0,80,0]) do (
            local q=if axis==1 then [10,p.x,p.y] else [p.y,10,p.x]
            addKnot vertical 1 #corner #line (q*mm)
        )
        close vertical 1
        updateShape vertical
        local verts=for p in #([-10,-10,0],[110,-10,0],[110,90,0],[-10,90,0]) collect (
            local q=if axis==1 then [20,p.x,p.y] else [p.y,20,p.x]
            q*mm
        )
        local sheet=mesh vertices:verts faces:#([1,2,3],[1,3,4])
        sheet.scale=if axis==1 then [2,1,1] else [1,2,1]
        local panels=makePattern patternPlane:axis thicknessMM:5 conformMesh:true conformTarget:sheet projectionOffsetMM:3
        addModifier vertical panels
        local extent=if axis==1 then [5,100,80] else [80,5,100]
        if distance ((vertical.max-vertical.min)/mm) extent>0.02 or abs(vertical.min[axis]/mm-43)>0.02 do throw "Projection plane or target scale"
        delete vertical
        delete sheet
    )
    format "TECTON_PASS conform-reopen faces=% selected=%\n" output.numfaces subset.numfaces
)
