-- SPDX-FileCopyrightText: 2026 Mohammadreza Mohseni
-- SPDX-License-Identifier: Apache-2.0
-- TECTON KIT | Original author: Mohammadreza Mohseni
-- https://github.com/mohsenicreative/TECTON-KIT

(
    local folder = (dotNetClass "System.Environment").GetEnvironmentVariable "TK_TEST_DIR"
    if folder == undefined or objects.count != 0 do throw "Use the Batch runner"
    fileIn ((getFilenamePath (getSourceFileName())) + "..\\..\\scripts\\load-max2027.ms")
    if not (loadMaxFile (folder+"\\repeat.max") quiet:true) do throw "Reload"
    local room=getNodeByName "TK_Repeat"
    local pat=room.modifiers[1]
    if pat.patternID!=19 or pat.repeatCount!=3 or pat.repeatAxis!=2 or pat.repeatPhase!= -1 or not pat.clipAfter do throw "Repeat state"
    if pat.repeatStepMM!=[15,-9,30] or pat.repeatExtraMM[2]!=[5,-2,10] or pat.repeatOmit[3]!=1 do throw "Offset state"
    local m=snapshotAsMesh room
    if m.numfaces<12 or pat.lastEvaluation<0 do throw "Rebuild"
    pat.clipAfter=false
    if (snapshotAsMesh room).numfaces==m.numfaces do throw "Edit after reload"
    format "TECTON_PASS repeat-reopen faces=%\n" m.numfaces
)
