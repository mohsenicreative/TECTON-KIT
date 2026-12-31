-- SPDX-FileCopyrightText: 2026 Mohammadreza Mohseni
-- SPDX-License-Identifier: Apache-2.0
-- TECTON KIT | Original author: Mohammadreza Mohseni
-- https://github.com/mohsenicreative/TECTON-KIT

(
    local folder = (dotNetClass "System.Environment").GetEnvironmentVariable "TK_TEST_DIR"
    if folder == undefined or objects.count != 0 do throw "Use the Batch runner"
    fileIn ((getFilenamePath (getSourceFileName())) + "..\\..\\scripts\\load-max2027.ms")
    if not (loadMaxFile (folder+"\\path.max") quiet:true) do throw "Load"
    format "Loaded path scene\n"
    local wall=getNodeByName "TK_Loop"
    local pat=wall.modifiers[1]
    local m=snapshotAsMesh wall
    if pat.lastEvaluation<0 or not pat.followSpline or pat.pathSeamPercent!=12 or not pat.pathUnwrapped do throw "Settings"
    if m.numfaces!=(getUserProp wall "savedCount") or pat.guideLineCount<100 do throw "Rebuild"
    for ch in #(1,4) do if (meshop.getNumMapFaces m ch)!=m.numfaces do throw "UVs"
    format "Reopened path % faces\n" m.numfaces
    pat.pathToleranceMM=0.25
    local fine=snapshotAsMesh wall
    if fine.numfaces<=m.numfaces do throw "Tolerance"
    format "Finer path % faces\n" fine.numfaces
    wall.baseObject.radius*=1.25
    local resized=snapshotAsMesh wall
    if resized.numfaces==fine.numfaces or pat.lastEvaluation<0 do throw "Curve edit"
    format "TECTON_PASS path-reopen restored=% fine=% resized=%\n" m.numfaces fine.numfaces resized.numfaces
)
