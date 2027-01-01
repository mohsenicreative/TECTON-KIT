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
    for axis in #(1,2) do (
        local vertical=splineShape()
        addNewSpline vertical
        for p in #([0,0,0],[100,0,0],[100,80,0]) do (
            local q=if axis==1 then [10,p.x,p.y] else [p.y,10,p.x]
            addKnot vertical 1 #corner #line (q*mm)
        )
        updateShape vertical
        local panels=makePattern patternPlane:axis thicknessMM:10 widthMM:200 depthMM:200 followSpline:true pathHeightMM:70
        addModifier vertical panels
        local extent=if axis==1 then [70,105,85] else [85,70,105]
        if distance ((vertical.max-vertical.min)/mm) extent>0.02 or panels.lastEvaluation<0 do throw "Path axis"
        panels.patternPlane=0
        local bad=vertical.max
        if panels.lastEvaluation!= -19 do throw "Reject wrong plane"
        delete vertical
    )
    format "Path YZ and ZX axes passed\n"
    local openShape=splineShape name:"TK_Elbow"
    addNewSpline openShape
    for p in #([0,0,0],[1200,0,0],[1200,800,0]) do addKnot openShape 1 #corner #line (p*mm)
    updateShape openShape
    local control=makePattern widthMM:2100 depthMM:800 thicknessMM:80 gapMM:10
    control.followSpline=true
    control.pathHeightMM=800
    addModifier openShape control
    local first=snapshotAsMesh openShape
    format "Miter faces % status % bounds % %\n" first.numfaces control.lastEvaluation (openShape.min/mm) (openShape.max/mm)
    if first.numfaces<=12 or abs(openShape.max.z/mm-800)>0.1 do throw "Open path"
    control.pathAlignment=1
    if abs(openShape.min.y/mm)>0.1 do throw "Left alignment"
    control.reversePath=true
    if abs(openShape.min.y/mm+80)>0.1 do throw "Reverse"
    control.pathAlignment=0
    control.reversePath=false
    control.pathOffsetMM=15
    if abs(openShape.min.y/mm+55)>0.1 do throw "Offset"
    control.pathOffsetMM=0
    control.pathRadiusMM=300
    control.pathCorner=1
    local bevel=snapshotAsMesh openShape
    control.pathCorner=2
    local rounded=snapshotAsMesh openShape
    format "Bevel % round %\n" bevel.numfaces rounded.numfaces
    if bevel.numfaces<=first.numfaces or rounded.numfaces<=bevel.numfaces do throw "Corners"
    control.pathHeightMM=0
    local stale=openShape.max
    if control.lastEvaluation!= -19 do throw "Bad path height"
    control.pathHeightMM=800
    if (snapshotAsMesh openShape).numfaces!=rounded.numfaces do throw "Recovery"
    delete openShape

    local wall=circle name:"TK_Loop" radius:(1400*mm)
    local pat=makePattern widthMM:490 depthMM:200 thicknessMM:110 gapMM:12
    pat.followSpline=true
    pat.pathHeightMM=1472
    pat.fitPanels=true
    pat.pathToleranceMM=1.5
    addModifier wall pat
    local curved=snapshotAsMesh wall
    format "Curve faces % status %\n" curved.numfaces pat.lastEvaluation
    if curved.numfaces<1600 or pat.lastEvaluation<0 do throw "Circle"
    undo "Move seam" on (pat.pathSeamPercent=20)
    local shifted=snapshotAsMesh wall
    if distance (getVert curved 1) (getVert shifted 1)<mm*500 do throw "Seam"
    max undo
    if (getVert (snapshotAsMesh wall) 1)!=(getVert curved 1) do throw "Undo"
    local marker=point name:"TK_PathPivot" pos:([1400,0,736]*mm)
    pat.layerType[1]=6
    pat.layerNode[1]=marker
    pat.layerRadiusMM[1]=3000
    pat.layerProjection[1]=3
    pat.layerMoveMM[1]=[0,0,80]
    pat.guideSlot=1
    local developed=snapshotAsMesh wall
    pat.pathUnwrapped=false
    local spatial=snapshotAsMesh wall
    if developed.numverts!=spatial.numverts do throw "Mapping topology"
    local changed=0
    for i=1 to spatial.numverts by 13 do if distance (getVert developed i) (getVert spatial i)>mm do changed+=1
    format "Different influence samples %\n" changed
    if changed<5 do throw "Unwrapped distance"
    pat.pathUnwrapped=true
    pat.pathSeamPercent=12
    pat.edgeProfile=1
    pat.edgeWidthMM=6
    pat.smoothEdges=true
    pat.explicitNormals=true
    pat.uvMode[1]=1
    pat.uvMode[4]=2
    pat.weightedIDs=true
    pat.materialIDs[1]=1
    pat.materialIDs[2]=2
    pat.materialWeights[1]=4
    pat.materialWeights[2]=1
    local finished=snapshotAsMesh wall
    format "Finished faces % status %\n" finished.numfaces pat.lastEvaluation
    for ch in #(1,4) do if (meshop.getNumMapFaces finished ch)!=finished.numfaces do throw "UVs"
    pat.panelCacheMB=64
    local warmPath=snapshotAsMesh wall
    pat.panelCacheMB=65
    local cachedPath=snapshotAsMesh wall
    format "Swept reuse % cache KiB %\n" pat.sweptPanelsReused pat.panelCacheKB
    if pat.sweptPanelsReused<1 or cachedPath.numfaces!=finished.numfaces or cachedPath.numverts!=finished.numverts do throw "Swept reuse"
    for i=1 to finished.numverts do if (getVert finished i)!=(getVert cachedPath i) do throw "Cached path positions"
    for i=1 to finished.numfaces do (
        if (getFace cachedPath i)!=(getFace finished i) or (getFaceMatID cachedPath i)!=(getFaceMatID finished i) do throw "Cached path attributes"
        for ch in #(1,4) do if (meshop.getMapFace cachedPath ch i)!=(meshop.getMapFace finished ch i) do throw "Cached path UV indices"
    )
    local duplicate=copy wall
    duplicate.modifiers[1].reversePath=true
    if pat.reversePath do throw "Clone"
    delete duplicate
    local mat=multiMaterial numsubs:2
    mat[1]=standardMaterial diffuse:(color 59 159 168) selfIllumAmount:18
    mat[2]=standardMaterial diffuse:(color 232 146 69) selfIllumAmount:18
    wall.material=mat
    local cam=targetCamera pos:([3200,-4900,3700]*mm) target:(targetObject pos:([0,0,720]*mm))
    cam.fov=35
    renderers.current=Default_Scanline_Renderer()
    backgroundColor=color 18 23 30
    local img=render camera:cam outputSize:[840,680] outputFile:(folder+"\\path.png") vfb:false quiet:true
    if img==undefined do throw "Render"
    local warm=0
    local cool=0
    for y=0 to 679 by 8 do (
        local scan=getPixels img [0,y] 840
        for x=1 to 840 by 8 do (
            if scan[x].r>scan[x].b+20 do warm+=1
            if scan[x].b>scan[x].r+20 do cool+=1
        )
    )
    close img
    if warm<100 or cool<100 do throw "Material render"
    setUserProp wall "savedCount" finished.numfaces
    if not (saveMaxFile (folder+"\\path.max") quiet:true) do throw "Save"
    pat.proxyLimit=10
    pat.viewportQuality=3
    local sampleMesh=snapshotAsMesh wall
    if pat.lastPreviewDetail!=3 or pat.lastEvaluation<0 or sampleMesh.numfaces>=finished.numfaces do throw "Sample geometry"
    local tools19=globalVars.get #TectonMotifs
    if not (tools19.refinePreview pat) do throw "Refine"
    local refinedMesh=snapshotAsMesh wall
    if refinedMesh.numfaces!=finished.numfaces or refinedMesh.numverts!=finished.numverts do throw "Refined topology"
    for i=1 to finished.numverts do if (getVert finished i)!=(getVert refinedMesh i) do throw "Refined positions"
    for ch in #(1,4) do if (meshop.getNumMapFaces refinedMesh ch)!=finished.numfaces do throw "Refined maps"
    format "Progressive sample % refined %\n" sampleMesh.numfaces refinedMesh.numfaces
    format "TECTON_PASS path faces=% warm=% cool=%\n" finished.numfaces warm cool
)
