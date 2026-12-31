-- SPDX-FileCopyrightText: 2026 Mohammadreza Mohseni
-- SPDX-License-Identifier: Apache-2.0
-- TECTON KIT | Original author: Mohammadreza Mohseni
-- https://github.com/mohsenicreative/TECTON-KIT

(
    local folder = (dotNetClass "System.Environment").GetEnvironmentVariable "TK_TEST_DIR"
    if folder == undefined or objects.count != 0 do throw "Use the Batch runner"
    fileIn ((getFilenamePath (getSourceFileName())) + "..\\..\\scripts\\load-max2027.ms")
    if not (loadMaxFile (folder+"\\motif.max") quiet:true) do throw "Reload"
    local room=getNodeByName "TK_Motif"
    local pat=room.modifiers[1]
    if pat.motifData.count<131072 do throw "Truncated design"
    if pat.patternID!=20 or (findString pat.motifData "Pyramid relief")==undefined do throw "Design"
    if (snapshotAsMesh room).numfaces!=162 or pat.lastEvaluation<0 do throw "Rebuild"
    pat.patternID=0
    local a=snapshotAsMesh room
    pat.patternID=20
    if (snapshotAsMesh room).numfaces!=162 do throw "Reselect"
    format "TECTON_PASS motif-reopen faces=162\n"
)
