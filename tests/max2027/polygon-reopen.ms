-- SPDX-FileCopyrightText: 2026 Mohammadreza Mohseni
-- SPDX-License-Identifier: Apache-2.0
-- TECTON KIT | Original author: Mohammadreza Mohseni
-- https://github.com/mohsenicreative/TECTON-KIT

(
    local folder = (dotNetClass "System.Environment").GetEnvironmentVariable "TK_TEST_DIR"
    if folder == undefined or objects.count != 0 do throw "Use the Batch runner"
    fileIn ((getFilenamePath (getSourceFileName())) + "..\\..\\scripts\\load-max2027.ms")
    if not (loadMaxFile (folder+"\\polygon.max") quiet:true) do throw "Reopen polygon"
    local room = getNodeByName "TK_Polygon"
    local pat = room.modifiers[1]
    local count = (snapshotAsMesh room).numfaces
    if pat.patternID != 9 or pat.patternAngle != 17.25 or count<100 do throw "Angle persistence"
    pat.patternID = 11
    if (snapshotAsMesh room).numfaces == count or pat.lastEvaluation < 0 do throw "Reopened hexagon"
    local previous = folder+"\\v4.max"
    if doesFileExist previous do (
        if not (loadMaxFile previous quiet:true) do throw "v4 load"
        local basket = getNodeByName "TK_Basket"
        if basket.modifiers[1].patternAngle != 0 or (snapshotAsMesh basket).numfaces != 672 do throw "v4 defaults"
        format "Legacy v4 passed\n"
    )
    resetMaxFile #noPrompt
    if objects.count!=0 do throw "Scene teardown"
    format "TECTON_PASS polygon-reopen faces=%\n" count
)
