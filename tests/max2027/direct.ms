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
    fn topArea m unitScale = (
        local area=0.0
        for i=1 to m.numfaces do (
            local f=getFace m i
            local a=getVert m f.x
            local b=getVert m f.y
            local c=getVert m f.z
            local n=cross (b-a) (c-a)
            if n.z>0 do area+=0.5*n.z
        )
        area/(unitScale*unitScale)
    )
    local board=mesh name:"TK_Direct" vertices:(for p in #([-1200,-800,0],[0,-800,600],[1200,-800,0],[-1200,800,0],[0,800,600],[1200,800,0]) collect (p*mm)) faces:#([1,2,5],[1,5,4],[2,3,6],[2,6,5])
    setFaceSelection board #{1}
    update board
    local pat=makePattern widthMM:2500 depthMM:1700 thicknessMM:25 gapMM:14 selectedFacesOnly:true conformMode:1 adaptiveProjection:true projectionSteps:2 alignToNormals:false projectionGuides:true
    addModifier board pat
    local cut=snapshotAsMesh board
    local area=topArea cut mm
    format "Triangle area % faces % status % placed % guides %\n" area cut.numfaces pat.lastEvaluation pat.projectionPlaced pat.guideLineCount
    if pat.lastEvaluation<0 or abs(area-960000)>4 or pat.projectionRefined!=0 or pat.guideLineCount<2 do throw "Direct triangle"
    pat.thicknessMM=30
    local thicker=snapshotAsMesh board
    if pat.projectionCacheHit!=1 do throw "Cache reuse"
    pat.preserveSurfaceJoints=true
    pat.conformMode=0
    local fitted=snapshotAsMesh board
    if pat.lastEvaluation<0 or pat.projectionCacheHit!=0 do throw "Plane fit"
    pat.selectedFacesOnly=false
    pat.conformMode=1
    pat.widthMM=3000
    local unfolded=snapshotAsMesh board
    if pat.lastEvaluation<0 or abs(board.max.z/mm-626.83)>0.1 do throw "Developed roof joints"
    pat.preserveSurfaceJoints=false
    pat.conformMode=1
    local ridge=snapshotAsMesh board
    format "Ridge faces % refined % top %\n" ridge.numfaces pat.projectionRefined (board.max.z/mm)
    if pat.projectionRefined!=1 or abs(board.max.z/mm-630)>0.05 do throw "Adaptive ridge"
    pat.projectionToleranceMM=800
    local coarse=snapshotAsMesh board
    if coarse.numfaces>=ridge.numfaces or pat.projectionRefined!=0 do throw "Tolerance"
    pat.projectionToleranceMM=1
    pat.widthMM=320
    pat.depthMM=190
    pat.uvMode[1]=1
    pat.uvMode[4]=2
    pat.explicitNormals=true
    pat.smoothEdges=true
    local finished=snapshotAsMesh board
    if pat.lastEvaluation<0 or pat.projectionPlaced<40 do throw "Final layout"
    for ch in #(1,4) do if (meshop.getNumMapFaces finished ch)!=finished.numfaces do throw "UVs"
    board.material=standardMaterial diffuse:(color 55 175 155) selfIllumAmount:22
    backgroundColor=black
    local cam=targetCamera pos:([2100,-3050,2400]*mm) target:(targetObject pos:([0,0,280]*mm))
    cam.fov=49
    renderers.current=Default_Scanline_Renderer()
    local img=render camera:cam outputSize:[840,680] outputFile:(folder+"\\direct.png") vfb:false quiet:true
    if img==undefined do throw "Render"
    local lit=0
    for y=0 to 679 by 8 do (
        local scan=getPixels img [0,y] 840
        for x=1 to 840 by 8 do if scan[x].g>scan[x].r+10 do lit+=1
    )
    close img
    if lit<300 do throw "Missing panels"
    setUserProp board "savedCount" finished.numfaces
    if not (saveMaxFile (folder+"\\direct.max") quiet:true) do throw "Save"
    pat.projectionGuides=false
    pat.proxyLimit=10
    pat.viewportQuality=3
    local sampleMesh=snapshotAsMesh board
    if pat.lastPreviewDetail!=3 or pat.lastEvaluation<0 or sampleMesh.numfaces>=finished.numfaces do throw "Sample geometry"
    if pat.refinementState!=1 do throw "Projection submission"
    for i=1 to 100 while pat.lastPreviewDetail==3 do (
        sleep 0.05
        windows.processPostedMessages()
        local pending=snapshotAsMesh board
    )
    if pat.refinementState!=2 or pat.projectionPlaced<1 do throw "Background projection"
    local refinedMesh=snapshotAsMesh board
    if pat.projectionCacheHit!=1 do throw "Background projection index reuse"
    if refinedMesh.numfaces!=finished.numfaces or refinedMesh.numverts!=finished.numverts do throw "Refined topology"
    for i=1 to finished.numverts do if (getVert finished i)!=(getVert refinedMesh i) do throw "Refined positions"
    for ch in #(1,4) do if (meshop.getNumMapFaces refinedMesh ch)!=finished.numfaces do throw "Refined maps"
    format "Progressive sample % refined %\n" sampleMesh.numfaces refinedMesh.numfaces
    local folded=mesh vertices:(for p in #([0,0,0],[0,50,0],[50,50,0],[50,100,0],[0,0,80],[0,50,80],[50,50,80],[50,100,80]) collect (p*mm)) faces:#([1,2,6],[1,6,5],[2,3,7],[2,7,6],[3,4,8],[3,8,7])
    local shared=makePattern widthMM:150 depthMM:80 thicknessMM:5 gapMM:2 preserveSurfaceJoints:true conformMode:1 projectionSteps:2
    shared.uvMode[1]=2
    shared.uvMode[4]=1
    addModifier folded shared
    shared.projectionSteps=0
    local wrap=snapshotAsMesh folded
    if shared.cornerSamples<4 or shared.cornerFallbacks!=0 or shared.maxCornerErrorMM>0.001 do throw "Fold residual"
    if wrap.numfaces<=12 do throw "Both folds must split the panel without subdivision"
    if shared.lastEvaluation<0 or shared.projectionPlaced!=1 do throw "Vertical multi-face sheet"
    for ch in #(1,4) do if (meshop.getNumMapFaces wrap ch)!=wrap.numfaces do throw "Fold UV coverage"
    local stacked=mesh vertices:(for p in #([0,0,0],[100,0,0],[0,100,0],[10,10,10],[20,10,10],[10,20,10]) collect (p*mm)) faces:#([1,2,3],[4,5,6])
    setFaceSelection stacked #{1}
    update stacked
    local collision=makePattern widthMM:100 depthMM:100 preserveSurfaceJoints:true
    addModifier stacked collision
    local blocked=stacked.max
    if collision.lastEvaluation!= -21 or collision.chartOverlapFaceA!=1 or collision.chartOverlapFaceB!=2 do throw "Unfolded overlap diagnostics"
    collision.selectedFacesOnly=true
    local fixedMesh=snapshotAsMesh stacked
    if collision.lastEvaluation<0 or collision.chartOverlapFaceA!=0 or fixedMesh.numfaces<8 do throw "Selected chart recovery"
    format "TECTON_PASS direct area=% ridge=% coarse=% final=% lit=%\n" area ridge.numfaces coarse.numfaces finished.numfaces lit
)
