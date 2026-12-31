-- SPDX-FileCopyrightText: 2026 Mohammadreza Mohseni
-- SPDX-License-Identifier: Apache-2.0
-- TECTON KIT | Original author: Mohammadreza Mohseni
-- https://github.com/mohsenicreative/TECTON-KIT

(
    local folder = (dotNetClass "System.Environment").GetEnvironmentVariable "TK_TEST_DIR"
    if folder == undefined or objects.count != 0 do throw "Use the Batch runner"
    fileIn ((getFilenamePath (getSourceFileName())) + "..\\..\\scripts\\load-max2027.ms")
    if not (loadMaxFile (folder + "\\pattern.max") quiet:true) do throw "Fresh load"
    local room = getNodeByName "TK_Floor"
    local pat = room.modifiers[1]
    if pat.originUMM != -75 or pat.originVMM != 45 or pat.minimumCutMM != 50 or not pat.stagger do throw "Pattern persistence"
    local count = (snapshotAsMesh room).numfaces
    pat.originUMM = 0
    pat.originVMM = 0
    pat.minimumCutMM = 0
    if count < 12 or (snapshotAsMesh room).numfaces == count do throw "Fresh edit"
    if not (loadMaxFile (folder + "\\distributed.max") quiet:true) do throw "Distribution reload"
    room = getNodeByName "TK_Floor"
    pat = room.modifiers[1]
    if pat.patternID != 3 or pat.patternSeed != 73 or pat.densityPercent != 65 or pat.heightVariationPercent != 75 do throw "Distribution persistence"
    local partial = (snapshotAsMesh room).numfaces
    pat.densityPercent = 100
    if partial < 12 or (snapshotAsMesh room).numfaces <= partial do throw "Distribution edit"
    local v3 = folder + "\\v3.max"
    if doesFileExist v3 do (
        if not (loadMaxFile v3 quiet:true) do throw "v3 load"
        room = getNodeByName "TK_Floor"
        pat = room.modifiers[1]
        if pat.objectSource != undefined or pat.splineSource != undefined or pat.imageSource != undefined or (snapshotAsMesh room).numfaces != 516 do throw "v3 defaults"
        format "Legacy v3 passed\n"
    )
    local previous = folder + "\\previous.max"
    if doesFileExist previous do (
        if not (loadMaxFile previous quiet:true) do throw "v2 load"
        room = getNodeByName "TK_Floor"
        pat = room.modifiers[1]
        if pat.patternID != -1 or pat.densityPercent != 100 or pat.heightVariationPercent != 0 or (snapshotAsMesh room).numfaces != 864 do throw "v2 defaults"
        format "Legacy v2 passed\n"
    )
    local legacy = folder + "\\legacy.max"
    if doesFileExist legacy do (
        if not (loadMaxFile legacy quiet:true) do throw "Legacy load"
        room = getNodeByName "TK_Floor"
        pat = room.modifiers[1]
        if pat.originUMM != 0 or pat.originVMM != 0 or pat.minimumCutMM != 0 or pat.patternPlane != 0 or (snapshotAsMesh room).numfaces != 928 do throw "Legacy defaults"
        format "Legacy v1 passed\n"
    )
    format "TECTON_PASS pattern-reopen faces=%\n" count
)
