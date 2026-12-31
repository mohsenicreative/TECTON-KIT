-- SPDX-FileCopyrightText: 2026 Mohammadreza Mohseni
-- SPDX-License-Identifier: Apache-2.0
-- TECTON KIT | Original author: Mohammadreza Mohseni
-- https://github.com/mohsenicreative/TECTON-KIT

(
    local folder = (dotNetClass "System.Environment").GetEnvironmentVariable "TK_TEST_DIR"
    if folder == undefined or objects.count != 0 do throw "Use the Batch runner"
    fileIn ((getFilenamePath (getSourceFileName())) + "..\\..\\scripts\\load-max2027.ms")
    if not (loadMaxFile (folder+"\\edges.max") quiet:true) do throw "Reload"
    local room=getNodeByName "TK_Edges"
    local pat=room.modifiers[1]
    local m=snapshotAsMesh room
    format "Rounded faces % status %\n" m.numfaces pat.lastEvaluation
    if pat.edgeProfile!=3 or pat.edgeSegments!=4 or not pat.explicitNormals or not pat.smoothEdges do throw "Settings"
    if m.numfaces!=3520 or pat.lastEvaluation<0 do throw "Round topology"
    for ch in #(1,4) do if (meshop.getNumMapFaces m ch)!=m.numfaces do throw "Mapping"
    for i=1 to m.numfaces do (
        if (getFaceMatID m i)!=(getFaceMatID m (1+44*((i-1)/44))) do throw "Material seam"
        if (getFaceSmoothGroup m i)==0 do throw "Missing smoothing"
    )
    if pat.normalBias!=8 do throw "Normal bias"
    format "TECTON_PASS edges-reopen faces=%\n" m.numfaces
)
