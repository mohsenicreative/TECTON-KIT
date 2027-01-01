-- SPDX-FileCopyrightText: 2026 Mohammadreza Mohseni
-- SPDX-License-Identifier: Apache-2.0
-- TECTON KIT | Original author: Mohammadreza Mohseni
-- https://github.com/mohsenicreative/TECTON-KIT

(
    local folder = (dotNetClass "System.Environment").GetEnvironmentVariable "TK_TEST_DIR"
    if folder == undefined or objects.count != 0 do throw "Use the Batch runner"
    fileIn ((getFilenamePath (getSourceFileName())) + "..\\..\\scripts\\load-max2027.ms")
    if doesFileExist (folder+"\\v6.max") do (
        if not (loadMaxFile (folder+"\\v6.max") quiet:true) do throw "v6 load"
        local old = getNodeByName "TK_Stack"
        local oldMM = units.decodeValue "1mm"
        if old.modifiers[1].repeatCount!=0 or old.modifiers[1].clipAfter or abs (old.max.z/oldMM-12.5)>0.02 do throw "v6 compatibility"
        format "Legacy v6 height passed\n"
        resetMaxFile #noPrompt
    )
    local makePattern = globalVars.get #TectonPattern
    local mm = units.decodeValue "1mm"
    local room = splineShape name:"TK_Repeat"
    for ring in #(#([0,0,0],[1000,0,0],[1000,800,0],[0,800,0]),#([200,250,0],[800,250,0],[800,550,0],[200,550,0])) do (
        addNewSpline room
        local idx = numSplines room
        for p in ring do addKnot room idx #corner #line (p*mm)
        close room idx
    )
    updateShape room
    local pat = makePattern widthMM:180 depthMM:180 thicknessMM:50 gapMM:20
    addModifier room pat
    if pat.repeatCount!=0 or pat.clipAfter or pat.repeatExtraMM[16]!=[0,0,0] do throw "Defaults"
    pat.repeatCount=2
    pat.repeatStepMM=[20,10,70]
    pat.repeatExtraMM[2]=[5,-2,10]
    format "Repeat max % status %\n" (room.max/mm) pat.lastEvaluation
    if abs (room.max.z/mm-130)>0.02 do throw "Repeat elevation"
    local original=snapshotAsMesh room
    local found=false
    for i=1 to original.numverts where distance ((getVert original i)/mm) [25,208,80]<0.02 do found=true
    if not found do throw "UVW offsets"
    undo "Skip step" on (pat.repeatOmit[2]=1)
    if abs (room.max.z/mm-50)>0.02 do throw "Skip"
    max undo
    if abs (room.max.z/mm-130)>0.02 do throw "Undo"
    pat.repeatCount=3
    pat.repeatStepMM=[90000,0,0]
    local bad=room.max
    if pat.lastEvaluation != -15 do throw "Invalid repeat"
    pat.repeatStepMM=[15,-9,30]
    pat.repeatAxis=2
    pat.repeatPhase= -1
    pat.repeatOmit[3]=1
    pat.layerType[1]=1
    pat.layerMoveMM[1]=[120,35,10]
    pat.layerTurn[1]=[17,23,11]
    pat.layerScale[1]=[15,-10,20]
    if room.max.x/mm < 1000 do throw "Legacy overhang"
    pat.clipAfter=true
    pat.patternAngle=12
    pat.depthMM=95
    for id=0 to 19 do (
        pat.patternID=id
        local meshA=snapshotAsMesh room
        format "Clipped % faces % status %\n" id meshA.numfaces pat.lastEvaluation
        if pat.patternID!=id or pat.lastEvaluation<0 or meshA.numfaces<12 do throw "Clipped pattern"
        for i=1 to meshA.numverts do (
            local v=(getVert meshA i)/mm
            if v.x< -0.02 or v.y< -0.02 or v.x>1000.02 or v.y>800.02 do throw "Outside"
            if v.x>200.02 and v.x<799.98 and v.y>250.02 and v.y<549.98 do throw "Inside hole"
        )
    )
    room.material=standardMaterial diffuse:(color 96 193 184) selfIllumAmount:70
    local cam=freeCamera pos:([500,400,1700]*mm)
    cam.fov=40
    renderers.current=Default_Scanline_Renderer()
    backgroundColor=black
    local img=render camera:cam outputSize:[800,640] outputFile:(folder+"\\repeat.png") vfb:false quiet:true
    if img==undefined do throw "Render"
    local hits=0
    for y=0 to 639 by 10 do (
        local scan=getPixels img [0,y] 800
        for x=1 to 800 by 10 where scan[x].g>30 do hits+=1
    )
    if hits<100 or (getPixels img [400,320] 1)[1].g>10 do throw "Render coverage"
    close img
    if not (saveMaxFile (folder+"\\repeat.max") quiet:true) do throw "Save"
    format "TECTON_PASS repeat hits=% faces=%\n" hits (snapshotAsMesh room).numfaces
)
