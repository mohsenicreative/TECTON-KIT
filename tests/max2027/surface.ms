-- SPDX-FileCopyrightText: 2026 Mohammadreza Mohseni
-- SPDX-License-Identifier: Apache-2.0
-- TECTON KIT | Original author: Mohammadreza Mohseni
-- https://github.com/mohsenicreative/TECTON-KIT

(
    local folder = (dotNetClass "System.Environment").GetEnvironmentVariable "TK_TEST_DIR"
    if folder == undefined or objects.count != 0 do throw "Use the Batch runner"
    fileIn ((getFilenamePath (getSourceFileName())) + "..\\..\\scripts\\load-max2027.ms")
    if doesFileExist (folder+"\\v9.max") do (
        if not (loadMaxFile (folder+"\\v9.max") quiet:true) do throw "v9 load"
        local old=getNodeByName "TK_Mosaic"
        local previous=snapshotAsMesh old
        if old.modifiers[1].uvMode[1]!=0 or previous.numfaces!=480 or previous.numtverts!=481 do throw "v9 migration"
        format "Legacy v9 passed\n"
        resetMaxFile #noPrompt
    )
    local mm=units.decodeValue "1mm"
    local makePattern=globalVars.get #TectonPattern
    local target=rectangle name:"TK_Surface" width:(994*mm) length:(794*mm)
    local settings=makePattern widthMM:94 depthMM:94 gapMM:6 thicknessMM:16
    addModifier target settings
    local initial=snapshotAsMesh target
    format "Defaults % faces % UV % id %\n" settings.uvWidthMM[1] initial.numfaces initial.numtverts settings.materialIDs[1]
    if initial.numtverts!=0 or settings.weightedIDs do throw "Defaults"
    settings.weightedIDs=true
    local bounds=target.max
    if settings.lastEvaluation!= -17 do throw "Reject zero weights"
    settings.materialIDs[1]=1
    settings.materialIDs[2]=2
    settings.materialWeights[1]=3
    settings.materialWeights[2]=1
    settings.uvMode[1]=2
    settings.uvMode[2]=1
    settings.uvMode[4]=2
    settings.uvWidthMM[1]=76
    settings.uvHeightMM[1]=76
    settings.uvWidthMM[2]=200
    settings.uvHeightMM[2]=100
    settings.uvAngle[4]=90
    settings.uvOffset[1]=[0,0,45]
    settings.uvJitter[1]=[1,1,18]
    settings.surfaceSeed=71
    local room=getNodeByName "TK_Surface"
    local pat=room.modifiers[1]
    local m=snapshotAsMesh room
    if pat.lastEvaluation<0 or pat.surfaceSeed!=71 or pat.uvMode[4]!=2 or pat.uvWidthMM[2]!=200 do throw "Surface settings"
    if not pat.weightedIDs or pat.materialWeights[2]!=1 or pat.uvJitter[1]!=[1,1,18] do throw "Surface options"
    if m.numfaces!=960 do throw "Panel count"
    for ch in #(1,2,4) do (
        if not (meshop.getMapSupport m ch) or (meshop.getNumMapVerts m ch)!=1921 do throw "Map count"
        if (meshop.getNumMapFaces m ch)!=m.numfaces do throw "Map faces"
    )
    if meshop.getMapSupport m 3 do throw "Inactive channel"
    local accent=0
    for i=1 to m.numfaces by 12 do (
        local id=getFaceMatID m i
        if id==2 then accent+=1 else if id!=1 do throw "ID range"
        for j=i to i+11 where (getFaceMatID m j)!=id do throw "Split material"
        local tri=meshop.getMapFace m 2 (i+2)
        local uv=meshop.getMapVert m 2 (tri.x as integer)
        local vertex=getVert m ((getFace m (i+2)).x as integer)
        if abs (uv.x-vertex.x/(mm*200))>0.001 or abs (uv.y-vertex.y/(mm*100))>0.001 do throw "Physical scale"
    )
    if accent<5 or accent>38 do throw "Weights"
    format "Channels 1 2 4, accent %\n" accent
    undo "Reseed" on (pat.surfaceSeed=72)
    local changed=snapshotAsMesh room
    if (getTVert changed 2)==(getTVert m 2) or (meshop.getMapVert changed 2 2)!=(meshop.getMapVert m 2 2) do throw "Seed independence"
    max undo
    if (getTVert (snapshotAsMesh room) 2)!=(getTVert m 2) do throw "Undo"
    local dup=copy room
    dup.modifiers[1].uvMode[4]=0
    if pat.uvMode[4]!=2 do throw "Clone"
    delete dup
    local mat=multiMaterial numsubs:2
    mat[1]=standardMaterial diffuseMap:(checker color1:(color 24 118 130) color2:(color 68 178 180)) selfIllumAmount:32
    mat[2]=standardMaterial diffuseMap:(checker color1:(color 210 81 20) color2:(color 248 155 63)) selfIllumAmount:32
    room.material=mat
    pat.viewportQuality=4
    local cached=snapshotAsMesh room
    for f=1 to m.numfaces where (getFaceMatID cached f)!=(getFaceMatID m f) do throw "Nitrous material ID"
    for channel in #(1,2,4) do (
        for f=1 to m.numfaces where (meshop.getMapFace cached channel f)!=(meshop.getMapFace m channel f) do throw "Nitrous map face"
        for v=1 to (meshop.getNumMapVerts m channel) where (meshop.getMapVert cached channel v)!=(meshop.getMapVert m channel v) do throw "Nitrous map vertex"
    )
    pat.viewportQuality=0
    local cam=freeCamera pos:([0,0,1800]*mm)
    cam.fov=34
    renderers.current=Default_Scanline_Renderer()
    backgroundColor=black
    local img=render camera:cam outputSize:[800,640] outputFile:(folder+"\\surface.png") vfb:false quiet:true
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
    if not (saveMaxFile (folder+"\\surface.max") quiet:true) do throw "Save"
    format "TECTON_PASS surface accent=% warm=% cool=%\n" accent warm cool
)
