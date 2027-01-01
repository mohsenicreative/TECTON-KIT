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
    local wall=rectangle name:"TK_Wall" width:(4000*mm) length:(2600*mm)
    local pat=makePattern widthMM:4000 depthMM:2600 thicknessMM:40 gapMM:5
    addModifier wall pat
    if pat.openingType.count!=16 do throw "Opening slots"
    pat.openingType[1]=1
    pat.openingUMM[1]=300
    pat.openingType[2]=2
    pat.openingUMM[2]=1600
    pat.openingVMM[2]=900
    pat.openingHeightMM[2]=1200
    pat.openingClearanceMM=10
    pat.boundaryClearanceMM=20
    local m=snapshotAsMesh wall
    format "Flat % status %\n" m.numfaces pat.lastEvaluation
    if pat.lastEvaluation<0 or abs ((wall.max.x-wall.min.x)/mm-3960)>0.1 do throw "Inset"
    fn topArea m mm = (
        local total=0.
        for i=1 to m.numfaces where (getFaceNormal m i).z>0.99 do total+=meshop.getFaceArea m #{i}
        total/(mm*mm)
    )
    local expected=3960.*2560-920*2090-920*1220
    if abs ((topArea m mm)-expected)>10 do throw "Clearances"
    undo "Overlap" on (pat.openingUMM[2]=500)
    local bad=wall.max
    if pat.lastEvaluation!= -20 do throw "Overlapping cuts"
    max undo
    local profile=rectangle name:"TK_Profile" width:(400*mm) length:(500*mm)
    pat.openingUMM[3]=3000
    pat.openingVMM[3]=700
    pat.openingNode[3]=profile
    pat.openingType[3]=3
    if abs ((topArea (snapshotAsMesh wall) mm)-(expected-420*520))>10 do throw "Spline"
    profile.width=500*mm
    if abs ((topArea (snapshotAsMesh wall) mm)-(expected-520*520))>10 do throw "Spline edit"
    local arcWall=circle name:"TK_Bent" radius:(1200*mm)
    local bent=copy pat
    -- The 900 mm door crosses the reserved joint on the 1,200 mm radius loop.
    bent.openingUMM[1]=7200
    bent.followSpline=true
    bent.pathHeightMM=2600
    bent.widthMM=350
    bent.depthMM=180
    bent.uvMode[1]=2
    bent.edgeProfile=3
    bent.edgeSegments=4
    addModifier arcWall bent
    local full=snapshotAsMesh arcWall
    format "Curved % status %\n" full.numfaces bent.lastEvaluation
    if bent.lastEvaluation<0 or full.numfaces<1000 or (meshop.getNumMapFaces full 1)!=full.numfaces do throw "Curved openings"
    bent.openingUMM[2]=300
    local conflict=arcWall.max
    if bent.lastEvaluation!= -20 do throw "Wrapped opening collision"
    bent.openingUMM[2]=1600
    bent.pathSeamPercent=17
    local shifted=snapshotAsMesh arcWall
    if bent.lastEvaluation<0 or shifted.numfaces<1000 do throw "Seam shift"
    bent.pathSeamPercent=0
    if (snapshotAsMesh arcWall).numfaces!=full.numfaces do throw "Seam recovery"
    bent.viewportDraft=true
    local draft=snapshotAsMesh arcWall
    format "Draft % status %\n" draft.numfaces bent.lastEvaluation
    if draft.numfaces>=full.numfaces or bent.lastEvaluation<0 do throw "Draft detail"
    hide wall
    hide profile
    local cam=targetCamera pos:([3600,-5800,3800]*mm) target:(targetObject pos:([0,0,1200]*mm))
    renderers.current=Default_Scanline_Renderer()
    local a=render camera:cam outputSize:[480,360] vfb:false quiet:true
    bent.viewportDraft=false
    local b=render camera:cam outputSize:[480,360] vfb:false quiet:true
    local changed=0
    local lit=0
    for y=0 to 359 do (
        local x1=getPixels a [0,y] 480
        local x2=getPixels b [0,y] 480
        for x=1 to 480 do (
            if x1[x].value>5 do lit+=1
            if x1[x].r!=x2[x].r or x1[x].g!=x2[x].g or x1[x].b!=x2[x].b do changed+=1
        )
    )
    close a
    close b
    format "Render % lit % changed\n" lit changed
    if lit<100 or changed>0 do throw "Draft affected render"
    setUserProp arcWall "fullFaces" full.numfaces
    if not (saveMaxFile (folder+"\\openings.max") quiet:true) do throw "Save"
    format "TECTON_PASS openings full=% draft=% changed=%\n" full.numfaces draft.numfaces changed
)
