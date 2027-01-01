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
    local openShape=splineShape name:"TK_Elbow"
    addNewSpline openShape
    for p in #([0,0,0],[1200,0,0],[1200,800,0]) do addKnot openShape 1 #corner #line (p*mm)
    updateShape openShape
    local control=makePattern widthMM:2100 depthMM:800 thicknessMM:80 gapMM:10
    control.followSpline=true
    control.pathHeightMM=800
    addModifier openShape control
    if control.pathBendMode!=0 or control.pathSplitCorners or control.pathJointMM!=0 do throw "Defaults"
    local flex=snapshotAsMesh openShape
    undo "Rigid" on (control.pathBendMode=1)
    local rigid=snapshotAsMesh openShape
    if rigid.numfaces!=12 or abs((openShape.max.x-openShape.min.x)/mm-2000)>0.1 do throw "Rigid dimensions"
    max undo
    if (snapshotAsMesh openShape).numfaces!=flex.numfaces do throw "Bend undo"
    max redo
    control.pathBendMode=2
    local chord=snapshotAsMesh openShape
    if chord.numfaces!=12 or openShape.max.z/mm<799.9 or openShape.max.y/mm<800 do throw "Chord fit"
    control.pathSplitCorners=true
    control.pathJointMM=12
    control.pathSplitAngle=45
    local pieces=snapshotAsMesh openShape
    if pieces.numfaces!=24 do throw "Split"
    local nearest=1e9
    for i=1 to pieces.numverts do (
        local a=(getVert pieces i)/mm
        if a.x<1155 do for j=1 to pieces.numverts do (
            local b=(getVert pieces j)/mm
            if b.x>1155 do nearest=amin nearest (distance a b)
        )
    )
    format "Measured corner gap % mm\n" nearest
    if abs(nearest-12)>0.02 do throw "Inside gap"
    control.pathSplitAngle=110
    if (snapshotAsMesh openShape).numfaces!=12 do throw "Threshold"
    control.pathSplitAngle=45
    control.pathBendMode=3
    local bad=openShape.max
    if control.lastEvaluation!= -19 do throw "Reject invalid placement"
    control.pathBendMode=2
    hide openShape
    local wall=circle name:"TK_Rigid" radius:(1400*mm)
    local pat=makePattern widthMM:520 depthMM:200 thicknessMM:60 gapMM:15 followSpline:true pathHeightMM:1500
    addModifier wall pat
    local flexible=snapshotAsMesh wall
    pat.pathBendMode=1
    local flat=snapshotAsMesh wall
    if flat.numfaces>=flexible.numfaces or pat.lastEvaluation<0 do throw "Curve detail"
    pat.pathBendMode=2
    pat.uvMode[1]=1
    pat.uvMode[4]=2
    pat.smoothEdges=true
    pat.explicitNormals=true
    pat.edgeProfile=1
    pat.openingType[1]=2
    pat.openingUMM[1]=600
    pat.openingVMM[1]=200
    pat.openingHeightMM[1]=850
    local finished=snapshotAsMesh wall
    if pat.lastEvaluation<0 do throw "Opening"
    for ch in #(1,4) do if (meshop.getNumMapFaces finished ch)!=finished.numfaces do throw "UVs"
    local duplicate=copy wall
    duplicate.modifiers[1].pathBendMode=1
    if pat.pathBendMode!=2 do throw "Clone"
    delete duplicate
    wall.material=standardMaterial diffuse:(color 59 159 168) selfIllumAmount:18
    backgroundColor=black
    local cam=targetCamera pos:([3200,-4900,3700]*mm) target:(targetObject pos:([0,0,720]*mm))
    cam.fov=35
    renderers.current=Default_Scanline_Renderer()
    local img=render camera:cam outputSize:[840,680] outputFile:(folder+"\\bending.png") vfb:false quiet:true
    if img==undefined do throw "Render"
    local lit=0
    for y=0 to 679 by 8 do (
        local scan=getPixels img [0,y] 840
        for x=1 to 840 by 8 do if scan[x].g>scan[x].r+10 do lit+=1
    )
    close img
    if lit<300 do throw "Missing panels"
    setUserProp wall "savedCount" finished.numfaces
    if not (saveMaxFile (folder+"\\bending.max") quiet:true) do throw "Save"
    format "TECTON_PASS bending flexible=% rigid=% fitted=% joint=% lit=%\n" flexible.numfaces flat.numfaces finished.numfaces nearest lit
)
