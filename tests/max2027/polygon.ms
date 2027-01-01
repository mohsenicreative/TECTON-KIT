-- SPDX-FileCopyrightText: 2026 Mohammadreza Mohseni
-- SPDX-License-Identifier: Apache-2.0
-- TECTON KIT | Original author: Mohammadreza Mohseni
-- https://github.com/mohsenicreative/TECTON-KIT

(
    local folder = (dotNetClass "System.Environment").GetEnvironmentVariable "TK_TEST_DIR"
    if folder == undefined or objects.count != 0 do throw "Use the Batch runner"
    fileIn ((getFilenamePath (getSourceFileName())) + "..\\..\\scripts\\load-max2027.ms")
    local makePattern = globalVars.get #TectonPattern
    local mm = units.decodeValue "1mm"
    local room = splineShape name:"TK_Polygon"
    local rings = #(
        #([0,0,0],[3000,0,0],[3000,2400,0],[1500,1500,0],[0,2400,0]),
        #([600,600,0],[1200,600,0],[900,1200,0])
    )
    for ring in rings do (
        addNewSpline room
        local idx = numSplines room
        for p in ring do addKnot room idx #corner #line (p*mm)
        close room idx
    )
    updateShape room
    local pat = makePattern widthMM:4000 depthMM:4000 thicknessMM:40 gapMM:12
    addModifier room pat
    local m = snapshotAsMesh room
    local area = 0.0
    for i = 1 to m.numfaces where (getFaceNormal m i).z>0.99 do (
        local face = getFace m i
        local a = getVert m (face.x as integer)
        local b = getVert m (face.y as integer)
        local c = getVert m (face.z as integer)
        area += length (cross (b-a) (c-a))/(2*mm*mm)
    )
    format "Polygon area % status %\n" area pat.lastEvaluation
    if abs (area-5670000.0)>2 do throw "Polygon clipping"
    pat.widthMM = 370
    pat.depthMM = 110
    for id = 0 to 19 do (
        pat.patternID = id
        for angle in #(0.0,17.25,-37.5,90.0) do (
            pat.patternAngle = angle
            local surface = snapshotAsMesh room
            format "ID % angle % faces % status %\n" id angle surface.numfaces pat.lastEvaluation
            if pat.lastEvaluation < 0 or surface.numfaces < 100 do throw "Angle evaluation"
        )
    )
    pat.patternID = 9
    pat.patternAngle = 17.25
    local count = (snapshotAsMesh room).numfaces
    undo "Rotate" on (pat.patternAngle = 41)
    if (snapshotAsMesh room).numfaces == count do throw "Rotation edit"
    max undo
    if (snapshotAsMesh room).numfaces != count do throw "Undo rotation"
    room.material = standardMaterial diffuse:(color 190 146 110)
    local cam = targetCamera name:"TK_View" pos:([1500,-1800,4850]*mm) target:(targetObject pos:([1500,1150,0]*mm))
    cam.fov = 42
    backgroundColor = color 24 31 39
    renderers.current = Default_Scanline_Renderer()
    if not (saveMaxFile (folder+"\\polygon.max") quiet:true) do throw "Polygon save"
    local img = render camera:cam outputSize:[1080,810] outputFile:(folder+"\\polygon.png") vfb:false quiet:true
    if img == undefined do throw "Render"
    close img
    resetMaxFile #noPrompt
    if objects.count!=0 do throw "Polygon teardown"
    format "TECTON_PASS polygon area=% faces=%\n" area count
)
