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
    local roof=mesh name:"TK_Target" vertices:(for p in #([-1200,-800,0],[0,-800,600],[1200,-800,0],[-1200,800,0],[0,800,600],[1200,800,0]) collect (p*mm)) faces:#([1,2,5],[1,5,4],[2,3,6],[2,6,5])
    roof.pos=[200,0,100]*mm
    setFaceSelection roof #{1,2}
    update roof
    local board=rectangle name:"TK_Conform" width:(2000*mm) length:(1200*mm) pos:([200,0,0]*mm)
    local pat=makePattern widthMM:240 depthMM:190 thicknessMM:25 gapMM:14
    addModifier board pat
    pat.conformMesh=true
    local failed=board.max
    if pat.lastEvaluation!= -21 do throw "Missing target"
    pat.conformTarget=roof
    pat.smoothTargetNormals=false
    local rigid=snapshotAsMesh board
    format "Rigid: % status % placed % faces % missed % max %\n" rigid.numfaces pat.lastEvaluation pat.projectionPlaced pat.projectionFaces pat.projectionMissed (board.max.z/mm)
    if pat.lastEvaluation<0 or pat.projectionFaces!=4 or board.max.z/mm<600 do throw "Rigid target"
    local total=pat.projectionPlaced
    pat.selectedFacesOnly=true
    local selectedMesh=snapshotAsMesh board
    if pat.projectionFaces!=2 or pat.projectionPlaced>=total or pat.projectionMissed==0 do throw "Face selection"
    pat.selectedFacesOnly=false
    pat.projectionReachMM=10
    failed=board.max
    if pat.lastEvaluation!= -22 or pat.projectionDistant!=total do throw "Reach"
    pat.projectionReachMM=1500
    pat.conformMode=1
    pat.alignToNormals=false
    pat.projectionOffsetMM=8
    pat.projectionSteps=1
    local bent=snapshotAsMesh board
    if bent.numfaces!=rigid.numfaces*4 do throw "Deformation topology"
    for i=1 to bent.numverts do (
        local v=(getVert bent i)/mm
        local d=v.z-(708-0.5*abs(v.x-200))
        if d< -0.03 or d>25.03 do throw "Projected position"
    )
    local z=board.max.z
    roof.pos.z+=40*mm
    if abs((board.max.z-z)/mm-40)>0.03 do throw "Target movement"
    pat.alignToNormals=true
    pat.smoothTargetNormals=true
    pat.uvMode[1]=1
    pat.uvMode[4]=2
    pat.explicitNormals=true
    pat.smoothEdges=true
    local finished=snapshotAsMesh board
    if pat.lastEvaluation<0 do throw "Shading"
    for ch in #(1,4) do if (meshop.getNumMapFaces finished ch)!=finished.numfaces do throw "UVs"
    local duplicate=copy board
    duplicate.modifiers[1].projectionSteps=0
    if pat.projectionSteps!=1 do throw "Clone"
    delete duplicate
    hide roof
    board.material=standardMaterial diffuse:(color 55 175 155) selfIllumAmount:22
    backgroundColor=black
    local cam=targetCamera pos:([2100,-3050,2400]*mm) target:(targetObject pos:([200,0,450]*mm))
    cam.fov=39
    renderers.current=Default_Scanline_Renderer()
    local img=render camera:cam outputSize:[840,680] outputFile:(folder+"\\conform.png") vfb:false quiet:true
    if img==undefined do throw "Render"
    local lit=0
    for y=0 to 679 by 8 do (
        local scan=getPixels img [0,y] 840
        for x=1 to 840 by 8 do if scan[x].g>scan[x].r+10 do lit+=1
    )
    close img
    if lit<300 do throw "Missing panels"
    setUserProp board "savedCount" finished.numfaces
    if not (saveMaxFile (folder+"\\conform.max") quiet:true) do throw "Save"
    format "TECTON_PASS conform panels=% rigid=% deform=% lit=%\n" total rigid.numfaces finished.numfaces lit
)
