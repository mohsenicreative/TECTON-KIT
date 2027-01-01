-- SPDX-FileCopyrightText: 2026 Mohammadreza Mohseni
-- SPDX-License-Identifier: Apache-2.0
-- TECTON KIT | Original author: Mohammadreza Mohseni
-- https://github.com/mohsenicreative/TECTON-KIT

(
    local folder = (dotNetClass "System.Environment").GetEnvironmentVariable "TK_TEST_DIR"
    if folder == undefined or objects.count != 0 do throw "Use the Batch runner"
    fileIn ((getFilenamePath (getSourceFileName())) + "..\\..\\scripts\\load-max2027.ms")
    if not (loadMaxFile (folder+"\\inspection.max") quiet:true) do throw "Reload"
    local room=getNodeByName "TK_Inspection"
    local pat=room.modifiers[1]
    if not pat.checkPanels or not pat.resolvePanels or pat.panelClearanceMM!=5 or pat.minimumVolumeCM3!=120 do throw "Cleanup settings"
    if (snapshotAsMesh room).numfaces!=96 do throw "Cleanup after reload"
    pat.resolvePanels=false
    pat.checkPanels=false
    local result=snapshotAsMesh room
    if result.numfaces!=192 or not pat.fitPanels or pat.gapVMM!=40 or pat.guideSlot!=2 do throw "Spacing and guides"
    if pat.overlapPairs!=12 or pat.guideLineCount<84 do throw "Rebuilt diagnostics"
    pat.guideSlot=0
    local clean=snapshotAsMesh room
    if pat.guideLineCount!=0 or pat.overlapPairs!= -1 or clean.numfaces!=192 do throw "Clear"
    format "TECTON_PASS inspection-reopen faces=%\n" clean.numfaces
)
