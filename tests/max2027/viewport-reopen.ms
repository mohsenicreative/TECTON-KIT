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
    local tools=globalVars.get #TectonMotifs
    if not (loadMaxFile (folder+"\\viewport.max") quiet:true) do throw "Load"
    local board=getNodeByName "TK_Nitrous"
    local pat=board.modifiers[1]
    local output=snapshotAsMesh board
    if pat.viewportQuality!=4 or pat.lodPixels!=480 or pat.detailCacheMB!=7 or not pat.backgroundRefinement do throw "Settings"
    if pat.previewSegments!=1152 or output.numfaces!=19200 or abs(board.max.z/mm-45)>0.01 do throw "Geometry"
    local segments=pat.previewSegments
    local faces=output.numfaces
    -- Release the disposable preview before the host starts unloading plug-ins.
    resetMaxFile #noPrompt
    if objects.count!=0 do throw "Viewport teardown"
    format "TECTON_PASS viewport-reopen faces=% segments=%\n" faces segments
)
