-- SPDX-FileCopyrightText: 2026 Mohammadreza Mohseni
-- SPDX-License-Identifier: Apache-2.0
-- TECTON KIT | Original author: Mohammadreza Mohseni
-- https://github.com/mohsenicreative/TECTON-KIT

(
    local folder = (dotNetClass "System.Environment").GetEnvironmentVariable "TK_TEST_DIR"
    if folder == undefined or objects.count != 0 do throw "Use the Batch runner"
    fileIn ((getFilenamePath (getSourceFileName())) + "..\\..\\scripts\\load-max2027.ms")
    local mm=units.decodeValue "1mm"
    local makePattern=globalVars.get #TectonPattern
    local target=rectangle name:"TK_Edges" width:(994*mm) length:(794*mm)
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
    if isProperty settings #objectSource do throw "Legacy controls"
    settings.edgeWidthMM=6
    settings.edgeProfile=1
    if (snapshotAsMesh target).numfaces!=1600 do throw "Chamfer"
    settings.edgeProfile=2
    settings.edgeDepthMM=3
    settings.edgeBottom=true
    if (snapshotAsMesh target).numfaces!=2240 do throw "Double bevel"
    settings.edgeBottom=false
    settings.edgeProfile=3
    settings.smoothEdges=true
    settings.explicitNormals=true
    settings.normalBias=8
    undo "Segments" on (settings.edgeSegments=6)
    if (snapshotAsMesh target).numfaces!=4800 do throw "Segments"
    max undo
    local dupe=copy target
    dupe.modifiers[1].edgeProfile=0
    if (snapshotAsMesh dupe).numfaces!=960 do throw "Clone"
    delete dupe
    local room=getNodeByName "TK_Edges"
    local pat=room.modifiers[1]
    local m=snapshotAsMesh room
    format "Rounded faces % status %\n" m.numfaces pat.lastEvaluation
    if pat.edgeProfile!=3 or pat.edgeSegments!=4 or not pat.explicitNormals or not pat.smoothEdges do throw "Settings"
    if m.numfaces!=3520 or pat.lastEvaluation<0 do throw "Round topology"
    for ch in #(1,4) do if (meshop.getNumMapFaces m ch)!=m.numfaces do throw "Mapping"
    for i=1 to m.numfaces do (
        if (getFaceMatID m i)!=(getFaceMatID m (1+44*((i-1)/44))) do throw "Material seam"
        if (getFaceSmoothGroup m i)==0 do throw "Missing smoothing"
    )
    if pat.normalBias!=8 do throw "Normal bias"
    local mat=multiMaterial numsubs:2
    mat[1]=standardMaterial diffuseMap:(checker color1:(color 24 118 130) color2:(color 68 178 180)) selfIllumAmount:32
    mat[2]=standardMaterial diffuseMap:(checker color1:(color 210 81 20) color2:(color 248 155 63)) selfIllumAmount:32
    room.material=mat
    local cam=targetCamera pos:([220,-1060,1250]*mm) target:(targetObject pos:[0,0,0])
    cam.fov=46
    renderers.current=Default_Scanline_Renderer()
    backgroundColor=black
    local img=render camera:cam outputSize:[800,640] outputFile:(folder+"\\edges.png") vfb:false quiet:true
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
    pat.normalBias=100
    local hard=render camera:cam outputSize:[800,640] vfb:false quiet:true
    local changed=0
    for y=0 to 639 by 2 do (
        local first=getPixels img [0,y] 800
        local second=getPixels hard [0,y] 800
        for x=1 to 800 by 2 do if abs(first[x].g-second[x].g)>1 do changed+=1
    )
    format "Normal bias changed % samples\n" changed
    close hard
    pat.normalBias=8
    close img
    if changed<100 do throw "Normal bias had no effect on shading"
    if warm<100 or cool<100 do throw "Missing material"
    if not (saveMaxFile (folder+"\\edges.max") quiet:true) do throw "Save"
    format "TECTON_PASS edges changed=% warm=% cool=%\n" changed warm cool
)
