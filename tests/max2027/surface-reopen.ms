-- SPDX-FileCopyrightText: 2026 Mohammadreza Mohseni
-- SPDX-License-Identifier: Apache-2.0
-- TECTON KIT | Original author: Mohammadreza Mohseni
-- https://github.com/mohsenicreative/TECTON-KIT

(
    local folder = (dotNetClass "System.Environment").GetEnvironmentVariable "TK_TEST_DIR"
    if folder == undefined or objects.count != 0 do throw "Use the Batch runner"
    fileIn ((getFilenamePath (getSourceFileName())) + "..\\..\\scripts\\load-max2027.ms")
    if not (loadMaxFile (folder+"\\surface.max") quiet:true) do throw "Reload"
    local mm=units.decodeValue "1mm"
    local room=getNodeByName "TK_Surface"
    local pat=room.modifiers[1]
    local m=snapshotAsMesh room
    if pat.lastEvaluation<0 or pat.surfaceSeed!=71 or pat.uvMode[4]!=2 or pat.uvWidthMM[2]!=200 do throw "Surface settings"
    if not pat.weightedIDs or pat.materialWeights[2]!=1 or pat.uvJitter[1]!=[1,1,18] do throw "Surface options"
    if m.numfaces!=960 do throw "Panel count"
    for ch in #(1,2,4) do (
        if not (meshop.getMapSupport m ch) or (meshop.getNumMapVerts m ch)!=1921 do throw "Map count"
        if (meshop.getNumMapFaces m ch)!=m.numfaces do throw "Map faces"
    )
    if meshop.getMapSupport m 3 do throw "Inactive channel"
    local accent=0
    for i=1 to m.numfaces by 12 do (
        local id=getFaceMatID m i
        if id==2 then accent+=1 else if id!=1 do throw "ID range"
        for j=i to i+11 where (getFaceMatID m j)!=id do throw "Split material"
        local tri=meshop.getMapFace m 2 (i+2)
        local uv=meshop.getMapVert m 2 (tri.x as integer)
        local vertex=getVert m ((getFace m (i+2)).x as integer)
        if abs (uv.x-vertex.x/(mm*200))>0.001 or abs (uv.y-vertex.y/(mm*100))>0.001 do throw "Physical scale"
    )
    if accent<5 or accent>38 do throw "Weights"
    format "Channels 1 2 4, accent %\n" accent
    local tools=globalVars.get #TectonMotifs
    local boxNode=box width:10 length:15 height:4 mapCoords:true
    convertToMesh boxNode
    meshop.setNumMaps boxNode 5 keep:true
    meshop.setMapSupport boxNode 4 true
    meshop.setNumMapVerts boxNode 4 3
    meshop.setNumMapFaces boxNode 4 12
    meshop.setMapVert boxNode 4 1 [0.125,0.875,0]
    meshop.setMapVert boxNode 4 2 [1,0,0]
    meshop.setMapVert boxNode 4 3 [1,1,0]
    for i=1 to 12 do meshop.setMapFace boxNode 4 i [1,2,3]
    setFaceMatID boxNode 1 9
    update boxNode
    local raw=tools.capture boxNode
    if (findString raw "uvw4")==undefined do throw "Map capture"
    delete boxNode
    pat.motifData=raw
    pat.patternID=20
    local snapshot=snapshotAsMesh room
    if distance (meshop.getMapVert snapshot 4 2) [0.125,0.875,0]>0.0001 or (getFaceMatID snapshot 1)!=9 do throw "Preserve"
    pat.replaceUV=true
    pat.replaceIDs=true
    snapshot=snapshotAsMesh room
    if (getFaceMatID snapshot 1)>2 or (meshop.getMapVert snapshot 4 2)==[0.125,0.875,0] do throw "Replace"
    format "TECTON_PASS surface-reopen accent=%\n" accent
)
