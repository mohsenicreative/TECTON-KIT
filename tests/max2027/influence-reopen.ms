-- SPDX-FileCopyrightText: 2026 Mohammadreza Mohseni
-- SPDX-License-Identifier: Apache-2.0
-- TECTON KIT | Original author: Mohammadreza Mohseni
-- https://github.com/mohsenicreative/TECTON-KIT

(
    local folder = (dotNetClass "System.Environment").GetEnvironmentVariable "TK_TEST_DIR"
    if folder == undefined or objects.count != 0 do throw "Use the Batch runner"
    fileIn ((getFilenamePath (getSourceFileName())) + "..\\..\\scripts\\load-max2027.ms")
    if not (loadMaxFile (folder + "\\fields.max") quiet:true) do throw "Field reload"
    local room = getNodeByName "TK_Field"
    local pat = room.modifiers[1]
    local mm = units.decodeValue "1mm"
    if pat.objectSource != (getNodeByName "TK_Pivot") or pat.splineSource != (getNodeByName "TK_Guide") or pat.imageSource == undefined do throw "Reference persistence"
    local surface = snapshotAsMesh room
    if abs ((getVert surface 10).z/mm-2.5)>0.02 do throw "Reload height"
    delete pat.objectSource
    if abs ((getVert (snapshotAsMesh room) 10).z/mm-5)>0.02 do throw "Deleted source"
    pat.splineSource = undefined
    pat.imageSource = undefined
    if abs ((getVert (snapshotAsMesh room) 10).z/mm-20)>0.02 do throw "Clear fields"
    format "TECTON_PASS influence-reopen restored=%\n" room.name
)
