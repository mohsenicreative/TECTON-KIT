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
    local tools=globalVars.get #TectonMotifs
    local board=rectangle name:"TK_Work" width:(2000*mm) length:(1200*mm)
    local pat=makePattern widthMM:95 depthMM:95 gapMM:5 thicknessMM:18 workerCount:4 repeatCount:4 edgeProfile:1
    addModifier board pat
    local fullMesh=snapshotAsMesh board
    format "full % status % workers % built % reused %\n" fullMesh.numfaces pat.lastEvaluation pat.lastWorkerCount pat.panelsBuilt pat.panelsReused
    if pat.lastEvaluation<0 or fullMesh.numfaces<2880 or pat.panelCacheKB<1 do throw "Generation"
    pat.repeatExtraMM[2]=[0,0,25]
    local changed=snapshotAsMesh board
    format "partial % workers % built % reused % KB %\n" changed.numfaces pat.lastWorkerCount pat.panelsBuilt pat.panelsReused pat.panelCacheKB
    if pat.panelsBuilt==0 or pat.panelsReused==0 or abs(board.max.z/mm-43)>0.02 do throw "Incremental"
    if not (tools.clearCaches pat) or pat.panelCacheKB!=0 do throw "Clear"
    pat.workerCount=1
    local serial=snapshotAsMesh board
    if serial.numfaces!=changed.numfaces or pat.lastWorkerCount!=1 do throw "Serial"
    for i=1 to serial.numverts do if (getVert serial i)!=(getVert changed i) do throw "Parity"
    pat.panelCacheMB=0
    pat.workerCount=4
    local noCache=snapshotAsMesh board
    if pat.panelsReused!=0 or pat.panelCacheKB!=0 or pat.lastWorkerCount!=4 do throw "Workers"
    pat.panelCacheMB=16
    pat.pauseGeneration=true
    local paused=board.max
    if pat.lastEvaluation!= -23 do throw "Pause"
    pat.pauseGeneration=false
    pat.viewportQuality=1
    pat.proxyLimit=500
    local reduced=snapshotAsMesh board
    if pat.lastPreviewDetail!=1 or reduced.numfaces>=serial.numfaces do throw "Adaptive draft"
    pat.proxyLimit=20
    local boxes=snapshotAsMesh board
    if pat.lastPreviewDetail!=2 or boxes.numfaces>240 or boxes.numfaces<12 do throw "Adaptive boxes"
    pat.viewportQuality=2
    local forced=snapshotAsMesh board
    if forced.numfaces!=boxes.numfaces do throw "Forced boxes"
    board.material=standardMaterial diffuse:(color 65 160 185) selfIllumAmount:15
    local cam=targetCamera pos:([1000,-1900,2400]*mm) target:(targetObject pos:[0,0,0])
    cam.fov=49
    backgroundColor=black
    renderers.current=Default_Scanline_Renderer()
    local a=render camera:cam outputSize:[480,360] vfb:false quiet:true
    pat.viewportQuality=0
    local b=render camera:cam outputSize:[480,360] vfb:false quiet:true
    pat.viewportQuality=3
    local partialMesh=snapshotAsMesh board
    if partialMesh.numfaces>=serial.numfaces do throw "Progressive before render"
    local progressiveRender=render camera:cam outputSize:[480,360] vfb:false quiet:true
    pat.viewportQuality=0
    local diff=0
    local lit=0
    for y=0 to 359 do (
        local line1=getPixels a [0,y] 480
        local line2=getPixels b [0,y] 480
        local line3=getPixels progressiveRender [0,y] 480
        for x=1 to 480 do (
            if line3[x].r!=line2[x].r or line3[x].g!=line2[x].g or line3[x].b!=line2[x].b do throw "Sample leaked into render"
            if line1[x].value>5 do lit+=1
            if line1[x].r!=line2[x].r or line1[x].g!=line2[x].g or line1[x].b!=line2[x].b do diff+=1
        )
    )
    close a
    close b
    close progressiveRender
    format "Render lit % change %\n" lit diff
    if lit<100 or diff!=0 do throw "Proxy leaked into render"
    local cpuCount=(dotNetClass "System.Environment").ProcessorCount
    local expected=amax 1 (cpuCount-1)
    local wide=rectangle width:(3200*mm) length:(3000*mm)
    local fast=makePattern widthMM:95 depthMM:95 gapMM:5 edgeProfile:1 panelCacheMB:0
    addModifier wide fast
    local autoMesh=snapshotAsMesh wide
    local autoCount=fast.lastWorkerCount
    format "Logical % auto % faces %\n" cpuCount autoCount autoMesh.numfaces
    if fast.maximumPerformance or fast.workerCount!=0 or autoCount!=(amin 60 expected) do throw "Auto CPU budget"
    fast.workerCount=4096
    local capped=snapshotAsMesh wide
    if fast.lastWorkerCount!=autoCount do throw "Custom exceeded reserve"
    fast.maximumPerformance=true
    local high=snapshotAsMesh wide
    format "Maximum %\n" fast.lastWorkerCount
    if fast.lastWorkerCount!=(amin 60 cpuCount) or high.numfaces!=autoMesh.numfaces do throw "Maximum"
    for i=1 to high.numverts do if (getVert high i)!=(getVert autoMesh i) do throw "Maximum parity"
    fast.maximumPerformance=false
    fast.workerCount=0
    fast.panelCacheMB=16
    fast.proxyLimit=2000
    fast.viewportQuality=3
    local withinBudget=snapshotAsMesh wide
    if fast.lastPreviewDetail!=0 or withinBudget.numfaces!=autoMesh.numfaces do throw "Unnecessary refinement"
    if not (tools.clearCaches fast) do throw "Clear before sample"
    fast.proxyLimit=96
    local sampled=snapshotAsMesh wide
    format "Sample % mode % built %\n" sampled.numfaces fast.lastPreviewDetail fast.panelsBuilt
    if fast.lastPreviewDetail!=3 or sampled.numfaces<12 or sampled.numfaces>=high.numfaces or fast.panelsBuilt>96 do throw "Progressive sample"
    if not (tools.refinePreview fast) do throw "Request refinement"
    local fine=snapshotAsMesh wide
    format "Refined % reused %\n" fine.numfaces fast.panelsReused
    if fast.lastPreviewDetail!=0 or fine.numfaces!=high.numfaces or fast.panelsReused<1 do throw "Progressive refinement"
    for i=1 to high.numverts do if (getVert high i)!=(getVert fine i) do throw "Progressive parity"
    fast.thicknessMM=30
    local newSample=snapshotAsMesh wide
    if fast.lastPreviewDetail!=3 or newSample.numfaces!=sampled.numfaces do throw "Edit restart"
    fast.thicknessMM=40
    local latest=snapshotAsMesh wide
    sleep 0.5
    windows.processPostedMessages()
    local settled=snapshotAsMesh wide
    format "Settled % mode %\n" settled.numfaces fast.lastPreviewDetail
    if fast.lastPreviewDetail!=0 or settled.numfaces!=high.numfaces or abs(wide.max.z/mm-40)>0.02 do throw "Automatic refinement"
    fast.thicknessMM=45
    local pending=snapshotAsMesh wide
    delete wide
    sleep 0.5
    windows.processPostedMessages()
    local small=rectangle name:"TK_Bake" width:(300*mm) length:(200*mm) pos:([350,500,110]*mm)
    local other=makePattern widthMM:95 depthMM:95 gapMM:5 thicknessMM:10 viewportQuality:2 proxyLimit:1
    addModifier small other
    small.material=board.material
    local before=objects.count
    local made=tools.bakeInstances small
    format "Baked % from % objects to %\n" made before objects.count
    if made!=6 or objects.count!=before+6 do throw "Bake"
    local pieces=for n in objects where matchPattern n.name pattern:"Tecton Panel*" collect n
    if pieces.count!=6 do throw "Names"
    for item in pieces do (
        if item.baseObject!=pieces[1].baseObject or item.material!=small.material do throw "Instances"
        if abs(item.min.z/mm-110)>0.02 or abs(item.max.z/mm-120)>0.02 do throw "Instance transform"
    )
    if distance pieces[1].pos pieces[2].pos<90*mm do throw "Coincident"
    pat.viewportQuality=2
    pat.maximumPerformance=true
    if not (saveMaxFile (folder+"\\performance.max") quiet:true) do throw "Save"
    local source=box width:10 length:15 height:4 mapCoords:true
    convertToMesh source
    setFaceMatID source 1 7
    local corner=(getTVFace source 1).x as integer
    setTVert source corner [0.3125,0.875,0]
    update source
    local raw=tools.capture source
    local tile=rectangle width:(1200*mm) length:(600*mm)
    local custom=makePattern patternID:20
    custom.motifData=raw
    addModifier tile custom
    local beforeCapture=objects.count
    local countMade=tools.bakeInstances tile
    format "Captured instances %\n" countMade
    if countMade!=4 do throw "Captured bake"
    local copies=for n in objects where matchPattern n.name pattern:"Tecton Panel*" and (findItem pieces n)==0 collect n
    if copies.count!=4 do throw "Captured count"
    for item in copies do (
        if item.baseObject!=copies[1].baseObject do throw "Captured sharing"
        local bakedMesh=snapshotAsMesh item
        if bakedMesh.numfaces!=12 or (getFaceMatID bakedMesh 1)!=7 do throw "Captured material"
        local uv=(getTVFace bakedMesh 1).x as integer
        if distance (getTVert bakedMesh uv) [0.3125,0.875,0]>0.0001 do throw "Captured UV"
    )
    max undo
    if objects.count!=beforeCapture or not (isValidNode tile) do throw "Bake undo"
    for item in copies do if isValidNode item do throw "Undo left a baked node"
    max redo
    local restored=for n in objects where matchPattern n.name pattern:"Tecton Panel*" and (findItem pieces n)==0 collect n
    if restored.count!=4 do throw "Bake redo"
    for item in restored do if item.baseObject!=restored[1].baseObject do throw "Redo lost sharing"
    format "TECTON_PASS performance full=% draft=% boxes=% changed=% baked=%\n" serial.numfaces reduced.numfaces boxes.numfaces diff made
)
