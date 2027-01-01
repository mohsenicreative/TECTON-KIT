-- SPDX-FileCopyrightText: 2026 Mohammadreza Mohseni
-- SPDX-License-Identifier: Apache-2.0
-- TECTON KIT | Original author: Mohammadreza Mohseni
-- https://github.com/mohsenicreative/TECTON-KIT

(
    local folder = (dotNetClass "System.Environment").GetEnvironmentVariable "TK_TEST_DIR"
    if folder == undefined or objects.count != 0 do throw "Use the Batch runner"
    fileIn ((getFilenamePath (getSourceFileName())) + "..\\..\\scripts\\load-max2027.ms")
    local mm = units.decodeValue "1mm"
    local makePattern = globalVars.get #TectonPattern
    -- Compare one changed texel against a fresh evaluation in a separate layout.
    local patch=rectangle width:(4000*mm) length:(2500*mm)
    local field=makePattern widthMM:95 depthMM:95 thicknessMM:10 gapMM:5 viewportQuality:0
    addModifier patch field
    field.layerType[1]=4
    field.layerMoveMM[1]=[0,0,50]
    fn makeField name changed=(
        local image=bitmap 17 13 color:black filename:name
        if changed do setPixels image [8,6] #(white)
        save image
        close image
        bitmapTexture filename:name
    )
    field.layerMap[1]=makeField (folder+"\\plain.png") false
    local initial=snapshotAsMesh patch
    field.layerMap[1]=makeField (folder+"\\pulse.png") true
    local moved=snapshotAsMesh patch
    format "Bitmap kept % generated % pages %\n" field.fieldSamplesReused field.panelsBuilt field.assemblyPagesReused
    if initial.numfaces!=12000 or moved.numfaces!=12000 or field.fieldSamplesReused<950 or field.panelsBuilt<1 or field.assemblyPagesReused<1 do throw "Bitmap incremental update"
    -- Reject an unresolved file even if Max can supply a placeholder image.
    local goodMap=field.layerMap[1]
    field.layerMap[1]=bitmapTexture filename:(folder+"\\absent.png")
    local broken=patch.max
    if field.lastEvaluation!=-14 or field.lastLayerIssue!=1 do throw "Missing bitmap diagnostic"
    field.layerMuted[1]=1
    if (snapshotAsMesh patch).numfaces!=12000 or field.lastLayerIssue!=0 do throw "Mute unresolved bitmap"
    field.layerMap[1]=goodMap
    field.layerMuted[1]=0
    local recovered=snapshotAsMesh patch
    if recovered.numverts!=moved.numverts or field.lastLayerIssue!=0 do throw "Bitmap relink"
    for v=1 to moved.numverts do if (getVert moved v)!=(getVert recovered v) do throw "Relink parity"
    field.panelCacheMB=0
    local reference=snapshotAsMesh patch
    if reference.numverts!=moved.numverts or patch.max.z/mm<20 do throw "Bitmap height"
    for v=1 to moved.numverts do if (getVert moved v)!=(getVert reference v) do throw "Bitmap stale point"
    delete patch
    local room = rectangle name:"TK_Stack" width:(280*mm) length:(60*mm) pos:([500,300,0]*mm)
    local pat = makePattern widthMM:80 depthMM:60 thicknessMM:20 gapMM:20
    addModifier room pat
    format "Defaults % % % %\n" pat.layerChance[16] pat.layerHigh[1] pat.layerRadiusMM[2] pat.layerScale[1]
    if pat.layerChance[16]!=100 or pat.layerHigh[1]!=100 do throw "Tab defaults"
    local draft = makePattern()
    draft.layerType[1]=3
    draft.layerMoveMM[1]=[0,0,25]
    if not ((globalVars.get #TectonMotifs).copyLayers draft pat) do throw "Editor write"
    if room.max.z/mm <=20 or pat.layerMoveMM[1].z!=25 do throw "Editor output"
    max undo
    if pat.layerType[1]!=0 do throw "Editor undo"
    max redo
    if pat.layerType[1]!=3 or pat.layerMoveMM[1].z!=25 or room.max.z/mm<=20 do throw "Editor redo"
    max undo
    if pat.layerType[1]!=0 do throw "Editor undo again"
    pat.layerType[1]=1
    pat.layerScale[1]=[0,0,-50]
    format "Scaled % status %\n" (room.max.z/mm) pat.lastEvaluation
    if abs (room.max.z/mm-10)>0.02 do throw "Scale"
    undo "Layer edit" on (pat.layerMoveMM[1]=[0,0,30])
    if abs (room.max.z/mm-40)>0.02 do throw "Move"
    max undo
    if abs (room.max.z/mm-10)>0.02 do throw "Undo"
    max redo
    if abs (room.max.z/mm-40)>0.02 do throw "Redo"
    pat.layerMoveMM[1]=[20,0,0]
    room.rotation = angleaxis 90 [0,0,1]
    local localX = room.max.x/mm
    pat.layerWorld[1]=1
    if abs (room.max.x/mm-localX-20)>0.02 do throw "World frame"
    pat.layerMoveMM[1]=[0,0,0]
    pat.layerWorld[1]=0
    room.rotation = quat 0 0 0 1
    pat.layerType[2]=6
    pat.layerChance[2]=0
    if abs (room.max.z/mm-10)>0.02 do throw "Zero chance"
    pat.layerChance[2]=100
    local bad = room.max
    if pat.lastEvaluation != -14 do throw "Missing source"
    local pivot = point name:"TK_Pivot" pos:([400,300,80]*mm)
    pat.layerNode[2]=pivot
    pat.layerRadiusMM[2]=95
    pat.layerSelection[2]=1
    if abs (room.max.x/mm-440)>0.02 do throw "Pivot"
    pivot.pos=[600,300,0]*mm
    if abs (room.min.x/mm-560)>0.02 do throw "Moved pivot"
    pat.layerMuted[2]=1
    pat.layerType[3]=4
    pat.layerMap[3]=bitmapTexture filename:(folder+"\\gradient.png")
    pat.layerSelection[3]=1
    if abs (room.min.x/mm-460)>0.02 do throw "Bitmap"
    pat.layerMuted[3]=1
    local guide = splineShape name:"TK_Path"
    addNewSpline guide
    for p in #([0,-90,0],[0,90,0]) do addKnot guide 1 #corner #line (p*mm)
    updateShape guide
    guide.pos=[500,300,0]*mm
    pat.layerType[4]=5
    pat.layerNode[4]=guide
    pat.layerSelection[4]=1
    pat.layerRadiusMM[4]=80
    if abs (room.min.x/mm-460)>0.02 or abs (room.max.x/mm-540)>0.02 do throw "Guide"
    local cam = freeCamera name:"TK_Camera" pos:([500,300,100]*mm)
    pat.layerType[5]=7
    pat.layerNode[5]=cam
    pat.layerRadiusMM[5]=200
    pat.layerMoveMM[5]=[0,0,20]
    format "Camera % status %\n" (room.max.z/mm) pat.lastEvaluation
    if abs (room.max.z/mm-20)>0.02 do throw "Camera"
    cam.pos.z=150*mm
    if abs (room.max.z/mm-15)>0.02 do throw "Camera move"
    pat.layerOrder[1]=6
    if abs (room.max.z/mm-12.5)>0.02 do throw "Order"
    pat.layerSolo[2]=1
    if abs (room.max.z/mm-12.5)>0.02 do throw "Muted solo"
    pat.layerSolo[2]=0
    pat.layerSolo[1]=1
    if abs (room.max.x/mm-640)>0.02 do throw "Solo"
    pat.layerSolo[1]=0
    animate on (at time 10f (cam.pos.z=100*mm))
    at time 10f (if abs (room.max.z/mm-15)>0.02 do throw "Animated depth")
    at time 0f (if abs (room.max.z/mm-12.5)>0.02 do throw "Time replay")
    cam.fov=60
    room.material=standardMaterial diffuse:white selfIllumAmount:100
    backgroundColor=black
    renderers.current=Default_Scanline_Renderer()
    local img=render camera:cam outputSize:[128,128] outputFile:(folder+"\\layers.png") vfb:false quiet:true
    if img==undefined do throw "Stack render"
    local centerPx=(getPixels img [64,64] 1)[1]
    local edgePx=(getPixels img [1,1] 1)[1]
    close img
    if centerPx.r-edgePx.r<50 do throw "Stack coverage"
    local probe=makePattern()
    for i=1 to 5 do (
        local one=copy pat
        for j=1 to 5 where i!=j do one.layerType[j]=0
        local singleResult=(globalVars.get #TectonMotifs).copyLayers one (makePattern())
        format "Editor row % saved %\n" i singleResult
        if not singleResult do throw "Individual editor source"
    )
    if not ((globalVars.get #TectonMotifs).copyLayers pat probe) do throw "Editor references"
    if probe.layerNode[4]!=guide or probe.layerNode[2]!=pivot or probe.layerNode[5]!=cam or probe.layerMap[3]==undefined do throw "Editor sources"
    probe.layerNode[4]=room
    if ((globalVars.get #TectonMotifs).copyLayers probe pat) do throw "Cycle accepted"
    if pat.layerNode[4]!=guide or abs (room.max.z/mm-12.5)>0.02 do throw "Cycle rollback"
    local other = copy room
    other.modifiers[1].layerMuted[1]=1
    if abs (other.max.z/mm-25)>0.02 or abs (room.max.z/mm-12.5)>0.02 do throw "Clone"
    -- Share one modifier between separate base objects. Alternate evaluation
    -- order while the same world-space reference moves between them.
    local leftBoard=rectangle name:"TK_Left" width:(80*mm) length:(60*mm)
    local rightBoard=rectangle name:"TK_Right" width:(80*mm) length:(60*mm) pos:([500,0,0]*mm)
    local driver=point name:"TK_Driver" pos:[0,0,0]
    local shared=makePattern widthMM:80 depthMM:60 thicknessMM:10 gapMM:2
    shared.layerType[1]=6
    shared.layerNode[1]=driver
    shared.layerRadiusMM[1]=100
    shared.layerMoveMM[1]=[0,0,30]
    addModifier leftBoard shared
    addModifier rightBoard shared
    if leftBoard.modifiers[1]!=rightBoard.modifiers[1] do throw "Expected shared modifier"
    animate on (at time 10f (driver.pos=[500,0,0]*mm))
    for pass=1 to 20 do (
        at time 10f (if abs(rightBoard.max.z/mm-40)>0.02 or abs(leftBoard.max.z/mm-10)>0.02 do throw "Instance end")
        at time 0f (if abs(leftBoard.max.z/mm-40)>0.02 or abs(rightBoard.max.z/mm-10)>0.02 do throw "Instance start")
    )
    local primary=rectangle name:"TK_Source" width:(400*mm) length:(400*mm)
    local follower=rectangle name:"TK_Follower" width:(400*mm) length:(400*mm)
    local master=makePattern widthMM:95 depthMM:95 thicknessMM:10 gapMM:5
    local peer=makePattern widthMM:95 depthMM:95 thicknessMM:10 gapMM:5
    addModifier primary master
    addModifier follower peer
    master.layerType[1]=1
    master.layerMoveMM[1]=[0,0,15]
    peer.layerType[1]=1
    peer.layerMoveMM[1]=[0,0,5]
    peer.layerSource=primary
    if abs(follower.max.z/mm-25)>0.02 do throw "Link"
    master.layerMoveMM[1]=[0,0,35]
    if abs(follower.max.z/mm-45)>0.02 do throw "Live link"
    if not (saveMaxFile (folder+"\\layers.max") quiet:true) do throw "Save"
    format "TECTON_PASS layers z=%\n" (room.max.z/mm)
)