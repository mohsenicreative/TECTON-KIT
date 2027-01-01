-- SPDX-FileCopyrightText: 2026 Mohammadreza Mohseni
-- SPDX-License-Identifier: Apache-2.0
-- TECTON KIT | Original author: Mohammadreza Mohseni
-- https://github.com/mohsenicreative/TECTON-KIT

(
    local folder = (dotNetClass "System.Environment").GetEnvironmentVariable "TK_TEST_DIR"
    if folder == undefined or objects.count != 0 do throw "Use the Batch runner"
    fileIn ((getFilenamePath (getSourceFileName())) + "..\\..\\scripts\\load-max2027.ms")
    if not (loadMaxFile (folder+"\\variants.max") quiet:true) do throw "Reload"
    local room=getNodeByName "TK_Mosaic"
    local pat=room.modifiers[1]
    local m=snapshotAsMesh room
    format "Faces % UV % status %\n" m.numfaces m.numtverts pat.lastEvaluation
    if m.numfaces!=480 or m.numtverts!=481 do throw "UV count"
    local accent=0
    for i=1 to m.numfaces by 6 do (
        local id=getFaceMatID m i
        if id==2 then accent+=1 else if id!=1 do throw "Material ID"
        for j=i to i+5 where (getFaceMatID m j)!=id do throw "Split variant"
        local base=getTVFace m i
        local side=getTVFace m (i+2)
        if base.x==side.x or distance (getTVert m (side.x as integer)) [0.125,0.25,0]>0.0001 do throw "UV seam"
    )
    if accent<5 or accent>40 do throw "Weighted selection"
    format "Accent count %\n" accent
    if room.material.numsubs!=2 do throw "Material reload"
    resetMaxFile #noPrompt
    if objects.count!=0 do throw "Scene teardown"
    format "TECTON_PASS variants-reopen accent=%\n" accent
)
