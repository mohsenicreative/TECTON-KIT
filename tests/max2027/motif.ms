-- SPDX-FileCopyrightText: 2026 Mohammadreza Mohseni
-- SPDX-License-Identifier: Apache-2.0
-- TECTON KIT | Original author: Mohammadreza Mohseni
-- https://github.com/mohsenicreative/TECTON-KIT

(
    local folder = (dotNetClass "System.Environment").GetEnvironmentVariable "TK_TEST_DIR"
    if folder == undefined or objects.count != 0 do throw "Use the Batch runner"
    fileIn ((getFilenamePath (getSourceFileName())) + "..\\..\\scripts\\load-max2027.ms")
    if doesFileExist (folder+"\\v7.max") do (
        if not (loadMaxFile (folder+"\\v7.max") quiet:true) do throw "v7 load"
        local old = getNodeByName "TK_Repeat"
        if old.modifiers[1].patternID!=19 or not old.modifiers[1].clipAfter or (snapshotAsMesh old).numfaces!=2660 do throw "v7 geometry"
        format "Legacy v7 passed\n"
        resetMaxFile #noPrompt
    )
    local makePattern = globalVars.get #TectonPattern
    local mm=units.decodeValue "1mm"
    local room=rectangle name:"TK_Motif" width:(900*mm) length:(600*mm)
    local pat=makePattern patternID:20
    addModifier room pat
    local bounds=room.max
    if pat.lastEvaluation!= -16 do throw "Missing design"
    local io=dotNetClass "System.IO.File"
    local dir=(getFilenamePath (getSourceFileName()))+"..\\..\\presets\\"
    pat.motifData=io.ReadAllText (dir+"ashlar.tecton.json")
    local a=snapshotAsMesh room
    if a.numfaces<12 or pat.lastEvaluation<0 do throw "Ashlar"
    pat.patternSeed=423
    local b=snapshotAsMesh room
    if distance (getVert a 1) (getVert b 1)<0.00001*mm do throw "Seed variation"
    pat.motifData=io.ReadAllText (dir+"relief.tecton.json")
    -- Exercise storage beyond 64 KiB, including fresh-process reload.
    local padding=" "
    for i=1 to 17 do padding+=padding
    pat.motifData=padding+pat.motifData
    if pat.motifData.count<131072 do throw "Truncated design"
    local m=snapshotAsMesh room
    format "Relief faces % max % status %\n" m.numfaces (room.max/mm) pat.lastEvaluation
    if m.numfaces!=162 or abs (room.max.z/mm-65)>0.02 do throw "Relief"
    undo "Bad motif" on (pat.motifData="{}")
    bounds=room.max
    if pat.lastEvaluation!= -16 do throw "Bad design"
    max undo
    if (snapshotAsMesh room).numfaces!=162 do throw "Undo"
    local other=copy room
    other.modifiers[1].patternAngle=31
    other.modifiers[1].clipAfter=true
    other.modifiers[1].repeatCount=2
    other.modifiers[1].repeatStepMM=[20,0,75]
    if other.max.z/mm<90 or pat.patternAngle!=0 do throw "Clone"
    delete other
    room.material=standardMaterial diffuse:(color 96 193 184) selfIllumAmount:20
    local cam=freeCamera pos:([0,0,1500]*mm)
    cam.fov=38
    renderers.current=Default_Scanline_Renderer()
    backgroundColor=black
    local img=render camera:cam outputSize:[800,640] outputFile:(folder+"\\motif.png") vfb:false quiet:true
    if img==undefined do throw "Render"
    local hits=0
    for y=0 to 639 by 10 do (
        local scan=getPixels img [0,y] 800
        for x=1 to 800 by 10 where scan[x].g>30 do hits+=1
    )
    if hits<100 do throw "Render coverage"
    close img
    if not (saveMaxFile (folder+"\\motif.max") quiet:true) do throw "Save"
    local savedFaces=(snapshotAsMesh room).numfaces
    -- Exercise destruction of the modifier while Batch is still evaluating the test.
    resetMaxFile #noPrompt
    if objects.count!=0 do throw "Motif teardown"
    format "TECTON_PASS motif hits=% faces=%\n" hits savedFaces
)
