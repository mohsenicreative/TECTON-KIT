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
    if not (loadMaxFile (folder+"\\openings.max") quiet:true) do throw "Load"
    local wall=getNodeByName "TK_Bent"
    local pat=wall.modifiers[1]
    local m=snapshotAsMesh wall
    if pat.openingNode[3]!=(getNodeByName "TK_Profile") or pat.openingClearanceMM!=10 or pat.boundaryClearanceMM!=20 do throw "References"
    if m.numfaces!=(getUserProp wall "fullFaces") or pat.lastEvaluation<0 do throw "Regeneration"
    if pat.openingUMM[1]!=7200 do throw "Lost wrap coordinate"
    pat.openingType[1]=0
    if (snapshotAsMesh wall).numfaces==m.numfaces do throw "Remove door"
    format "TECTON_PASS openings-reopen faces=%\n" m.numfaces
)
