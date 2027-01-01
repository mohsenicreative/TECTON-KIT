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
    if not (loadMaxFile (folder+"\\bending.max") quiet:true) do throw "Load"
    local elbow=getNodeByName "TK_Elbow"
    local control=elbow.modifiers[1]
    if control.pathBendMode!=2 or not control.pathSplitCorners or control.pathJointMM!=12 or control.pathSplitAngle!=45 do throw "Settings"
    if (snapshotAsMesh elbow).numfaces!=24 do throw "Joint reload"
    local wall=getNodeByName "TK_Rigid"
    local pat=wall.modifiers[1]
    local m=snapshotAsMesh wall
    if m.numfaces!=(getUserProp wall "savedCount") or pat.lastEvaluation<0 do throw "Fitted reload"
    pat.pathBendMode=0
    if (snapshotAsMesh wall).numfaces<=m.numfaces do throw "Switch to flexible"
    format "TECTON_PASS bending-reopen fitted=%\n" m.numfaces
)
