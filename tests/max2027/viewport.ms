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
    local board=rectangle name:"TK_Nitrous" width:(3200*mm) length:(3000*mm)
    local pat=makePattern widthMM:95 depthMM:95 gapMM:5 edgeProfile:1 proxyLimit:96
    addModifier board pat
    local fullMesh=snapshotAsMesh board
    fn identical a b=(
        if a.numfaces!=b.numfaces or a.numverts!=b.numverts do throw "Topology"
        for i=1 to a.numverts do if (getVert a i)!=(getVert b i) do throw "Positions"
        for i=1 to a.numfaces do if (getFace a i)!=(getFace b i) do throw "Indices"
    )
    pat.viewportQuality=4
    pat.lodPixels=4096
    local preview=snapshotAsMesh board
    identical fullMesh preview
    redrawViews()
    format "LOD mode % segments % uploaded % draws %\n" pat.lastPreviewDetail pat.previewSegments pat.uploadedSegments pat.previewDraws
    if pat.lastPreviewDetail!=4 or pat.previewSegments!=1152 do throw "Preview buffers"
    local cam=targetCamera pos:([1000,-1900,3800]*mm) target:(targetObject pos:[0,0,0])
    cam.fov=49
    board.material=standardMaterial diffuse:(color 65 160 185) selfIllumAmount:40
    renderers.current=Default_Scanline_Renderer()
    backgroundColor=black
    local lodRender=render camera:cam outputSize:[320,240] vfb:false quiet:true
    pat.viewportQuality=0
    local referenceRender=render camera:cam outputSize:[320,240] vfb:false quiet:true
    local lit=0
    for y=0 to 239 do (
        local a=getPixels lodRender [0,y] 320
        local b=getPixels referenceRender [0,y] 320
        for x=1 to 320 do (
            if a[x].value>5 do lit+=1
            if a[x].r!=b[x].r or a[x].g!=b[x].g or a[x].b!=b[x].b do throw "Nitrous render mismatch"
        )
    )
    close lodRender
    close referenceRender
    if lit<100 do throw "Empty render"
    pat.viewportQuality=4
    local clone=copy board
    identical (snapshotAsMesh clone) fullMesh
    convertToMesh clone
    identical (snapshotAsMesh clone) fullMesh
    delete clone
    if not (tools.clearCaches pat) do throw "Cold cache"
    pat.viewportQuality=3
    local sampleMesh=snapshotAsMesh board
    format "Sample % state %\n" sampleMesh.numfaces pat.refinementState
    if pat.refinementState!=1 or sampleMesh.numfaces>=fullMesh.numfaces do throw "Background submission"
    fn settle obj mod1=(
        for i=1 to 100 while mod1.lastPreviewDetail==3 do (
            sleep 0.05
            windows.processPostedMessages()
            local current=snapshotAsMesh obj
        )
        if mod1.lastPreviewDetail!=0 do throw "Refinement timeout"
        snapshotAsMesh obj
    )
    local built=settle board pat
    identical fullMesh built
    format "Completed state % reused %\n" pat.refinementState pat.panelsReused
    if pat.refinementState!=2 or pat.panelsReused!=96 do throw "Background publication"
    for h in #(15,25,35,45) do (
        pat.thicknessMM=h
        local draft=snapshotAsMesh board
    )
    local lastMesh=settle board pat
    if pat.refinementState!=2 or abs(board.max.z/mm-45)>0.01 do throw "Stale edit"
    pat.panelCacheMB=0
    local uncached=snapshotAsMesh board
    identical lastMesh (settle board pat)
    if pat.refinementState!=2 or pat.panelsReused!=0 do throw "Uncached refinement"
    pat.layerType[1]=1
    pat.layerMoveMM[1]=[0,0,30]
    local layered=snapshotAsMesh board
    pat.layerMoveMM[1]=[0,0,17]
    layered=snapshotAsMesh board
    layered=settle board pat
    if pat.refinementState!=2 or abs(board.max.z/mm-62)>0.01 do throw "Layer snapshot"
    pat.layerType[1]=0
    local profile=rectangle width:(400*mm) length:(500*mm)
    pat.openingUMM[1]=800
    pat.openingVMM[1]=700
    pat.openingNode[1]=profile
    pat.openingType[1]=3
    local cut=snapshotAsMesh board
    profile.width=600*mm
    cut=snapshotAsMesh board
    cut=settle board pat
    if pat.refinementState!=2 or cut.numfaces>=fullMesh.numfaces do throw "Cutout snapshot"
    pat.backgroundRefinement=false
    local cutSync=snapshotAsMesh board
    identical cut (settle board pat)
    pat.openingType[1]=0
    pat.openingNode[1]=undefined
    delete profile
    local foreground=snapshotAsMesh board
    if pat.refinementState!=0 do throw "Disabled background"
    identical lastMesh (settle board pat)
    pat.backgroundRefinement=true
    local pending=snapshotAsMesh board
    pat.viewportQuality=4
    pat.detailCacheMB=7
    pat.lodPixels=480
    identical lastMesh (snapshotAsMesh board)
    if pat.refinementState!=0 do throw "Cancelled job"
    if not (saveMaxFile (folder+"\\viewport.max") quiet:true) do throw "Save"
    format "TECTON_PASS viewport full=% sample=% segments=% uploaded=% draws=%\n" fullMesh.numfaces sampleMesh.numfaces pat.previewSegments pat.uploadedSegments pat.previewDraws
)
