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
    local room=rectangle name:"TK_Inspection" width:(1000*mm) length:(800*mm)
    local pat=makePattern widthMM:240 depthMM:190 gapMM:20 thicknessMM:50
    addModifier room pat
    pat.gapVMM=40
    pat.fitPanels=true
    local plain=snapshotAsMesh room
    if plain.numfaces!=192 or pat.guideLineCount!=0 or pat.overlapPairs!= -1 do throw "Fit"
    undo "Shift rows" on (pat.rowOffsetPercent=50)
    if (snapshotAsMesh room).numfaces!=216 do throw "Offset"
    max undo
    pat.layerType[1]=1
    pat.layerScale[1]=[20,0,0]
    local unmarked=snapshotAsMesh room
    pat.guideSlot=1
    local marked=snapshotAsMesh room
    format "Fitted % guides % pairs %\n" marked.numfaces pat.guideLineCount pat.overlapPairs
    if pat.guideLineCount!=36 or pat.overlapPairs!=12 do throw "Overlap scan"
    if marked.numverts!=unmarked.numverts do throw "Overlay topology"
    for i=1 to marked.numverts do if (getVert marked i)!=(getVert unmarked i) do throw "Overlay changed output"
    pat.guideSlot=0
    pat.checkPanels=true
    if (snapshotAsMesh room).numfaces!=192 or pat.overlapPairs!=12 or pat.selfIntersectingPanels!=0 do throw "Independent check"
    if pat.conflictEdgeCount<3 do throw "Missing face edges"
    pat.resolvePanels=true
    if (snapshotAsMesh room).numfaces!=96 do throw "Resolve overlaps"
    pat.layerScale[1]=[0,0,0]
    pat.panelClearanceMM=21
    if (snapshotAsMesh room).numfaces!=96 do throw "Joint clearance"
    pat.panelClearanceMM=0
    pat.resolvePanels=false
    pat.checkPanels=false
    pat.layerScale[1]=[20,0,0]
    pat.guideSlot=1
    local cam=targetCamera pos:([0,-850,1500]*mm) target:(targetObject pos:[0,0,0])
    cam.fov=45
    room.material=standardMaterial diffuse:(color 34 180 140) selfIllumAmount:50
    renderers.current=Default_Scanline_Renderer()
    backgroundColor=black
    local guided=render camera:cam outputSize:[320,240] vfb:false quiet:true
    pat.guideSlot=0
    local clearView=render camera:cam outputSize:[320,240] vfb:false quiet:true
    local lit=0
    for y=0 to 239 by 5 do (
        local a=getPixels guided [0,y] 320
        local b=getPixels clearView [0,y] 320
        for x=1 to 320 by 5 do (
            if abs(a[x].g-b[x].g)>0.01 do throw "Guide leaked into render"
            if a[x].g>20 do lit+=1
        )
    )
    close guided
    close clearView
    if lit<100 do throw "Empty render"
    format "Guide render matched, % lit samples\n" lit
    local helper=point pos:[0,0,0]
    pat.layerType[2]=6
    pat.layerNode[2]=helper
    pat.layerMoveMM[2]=[0,0,25]
    pat.layerRadiusMM[2]=400
    pat.guideSlot=2
    local first=snapshotAsMesh room
    if pat.guideLineCount<84 do throw "Radius guide"
    pat.layerRadiusMM[2]=800
    local second=snapshotAsMesh room
    format "Cache hits %\n" pat.guideCacheHits
    if pat.guideCacheHits<16 do throw "Reusing distance"
    if (getVert first 1)==(getVert second 1) do throw "Falloff update"
    helper.pos=[2000,0,0]*mm
    if abs(room.max.z/mm-50)>0.01 do throw "Cache invalidation"
    pat.checkPanels=true
    pat.panelClearanceMM=5
    pat.minimumVolumeCM3=120
    pat.resolvePanels=true
    if (snapshotAsMesh room).numfaces!=96 do throw "Pre-save cleanup"
    if not (saveMaxFile (folder+"\\inspection.max") quiet:true) do throw "Save"
    format "TECTON_PASS inspection guides=% pairs=%\n" pat.guideLineCount pat.overlapPairs
)
