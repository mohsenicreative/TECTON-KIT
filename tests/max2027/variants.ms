-- SPDX-FileCopyrightText: 2026 Mohammadreza Mohseni
-- SPDX-License-Identifier: Apache-2.0
-- TECTON KIT | Original author: Mohammadreza Mohseni
-- https://github.com/mohsenicreative/TECTON-KIT

(
    local folder = (dotNetClass "System.Environment").GetEnvironmentVariable "TK_TEST_DIR"
    if folder == undefined or objects.count != 0 do throw "Use the Batch runner"
    fileIn ((getFilenamePath (getSourceFileName())) + "..\\..\\scripts\\load-max2027.ms")
    if doesFileExist (folder+"\\v8.max") do (
        if not (loadMaxFile (folder+"\\v8.max") quiet:true) do throw "v8 load"
        if (snapshotAsMesh (getNodeByName "TK_Motif")).numfaces!=162 do throw "v8 build"
        format "Legacy v8 passed\n"
        resetMaxFile #noPrompt
    )
    local mm=units.decodeValue "1mm"
    local makePattern=globalVars.get #TectonPattern
    -- Capture a real procedural node and then an edited mesh. Neither is needed for placement.
    local modSample=makePattern() -- Resolve the deferred plug-in before requesting its interface.
    local tools=globalVars.get #TectonMotifs
    local source=box width:10 length:15 height:4 mapCoords:true
    local raw=tools.capture source
    if raw.count<100 do throw "Box conversion"
    convertToMesh source
    setFaceMatID source 1 7
    local corner=(getTVFace source 1).x as integer
    setTVert source corner [0.3125,0.875,0]
    update source
    raw=tools.capture source
    delete source
    local sample=rectangle width:(600*mm) length:(300*mm)
    modSample.patternID=20
    modSample.motifData=raw
    addModifier sample modSample
    local captured=snapshotAsMesh sample
    if captured.numfaces!=12 or (getFaceMatID captured 1)!=7 do throw "Material capture"
    local uv=(getTVFace captured 1).x as integer
    if distance (getTVert captured uv) [0.3125,0.875,0]>0.0001 do throw "UV capture"
    format "Source capture passed\n"
    delete sample
    local target=rectangle name:"TK_Mosaic" width:(1000*mm) length:(800*mm)
    local io=dotNetClass "System.IO.File"
    local dir=(getFilenamePath (getSourceFileName()))+"..\\..\\presets\\"
    local data=io.ReadAllText (dir+"mosaic.tecton.json")
    addModifier target (makePattern patternID:20 motifData:data patternSeed:71)
    local room=getNodeByName "TK_Mosaic"
    local pat=room.modifiers[1]
    local m=snapshotAsMesh room
    format "Faces % UV % status %\n" m.numfaces m.numtverts pat.lastEvaluation
    if m.numfaces!=480 or m.numtverts!=481 do throw "UV count"
    local accent=0
    for i=1 to m.numfaces by 6 do (
        local id=getFaceMatID m i
        if id==2 then accent+=1 else if id!=1 do throw "Material ID"
        for j=i to i+5 where (getFaceMatID m j)!=id do throw "Split variant"
        local base=getTVFace m i
        local side=getTVFace m (i+2)
        if base.x==side.x or distance (getTVert m (side.x as integer)) [0.125,0.25,0]>0.0001 do throw "UV seam"
    )
    if accent<5 or accent>40 do throw "Weighted selection"
    format "Accent count %\n" accent
    pat.patternSeed=72
    local changed=snapshotAsMesh room
    local different=false
    for i=1 to m.numfaces where (getFaceMatID m i)!=(getFaceMatID changed i) do different=true
    if not different do throw "Seed"
    pat.patternSeed=71
    local mat=multiMaterial numsubs:2
    mat[1]=standardMaterial diffuse:(color 32 156 168) selfIllumAmount:24
    mat[2]=standardMaterial diffuse:(color 248 116 38) selfIllumAmount:24
    room.material=mat
    local cam=freeCamera pos:([0,0,1800]*mm)
    cam.fov=34
    renderers.current=Default_Scanline_Renderer()
    backgroundColor=black
    local img=render camera:cam outputSize:[800,640] outputFile:(folder+"\\variants.png") vfb:false quiet:true
    if img==undefined do throw "Render"
    local warm=0
    local cool=0
    for y=0 to 639 by 10 do (
        local scan=getPixels img [0,y] 800
        for x=1 to 800 by 10 do (
            if scan[x].r>scan[x].b+20 do warm+=1
            if scan[x].b>scan[x].r+20 do cool+=1
        )
    )
    close img
    if warm<100 or cool<100 do throw "Missing material"
    if not (saveMaxFile (folder+"\\variants.max") quiet:true) do throw "Save"
    format "TECTON_PASS variants accent=% warm=% cool=%\n" accent warm cool
)
