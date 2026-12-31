-- SPDX-FileCopyrightText: 2026 Mohammadreza Mohseni
-- SPDX-License-Identifier: Apache-2.0
-- TECTON KIT | Original author: Mohammadreza Mohseni
-- https://github.com/mohsenicreative/TECTON-KIT

(
    local folder = (dotNetClass "System.Environment").GetEnvironmentVariable "TK_TEST_DIR"
    if folder == undefined or objects.count != 0 do throw "Use the Batch runner"
    fileIn ((getFilenamePath (getSourceFileName())) + "..\\..\\scripts\\load-max2027.ms")
    if not (loadMaxFile (folder+"\\layers.max") quiet:true) do throw "Reload"
    local room = getNodeByName "TK_Stack"
    local pat = room.modifiers[1]
    local mm = units.decodeValue "1mm"
    if abs (room.max.z/mm-12.5)>0.02 or pat.layerMap[3]==undefined or pat.layerNode[2]!=(getNodeByName "TK_Pivot") do throw "Stack reload"
    delete pat.layerNode[5]
    local bad = room.max
    if pat.lastEvaluation != -14 do throw "Deleted camera"
    pat.layerMuted[5]=1
    if abs (room.max.z/mm-10)>0.02 do throw "Mute missing"
    format "TECTON_PASS layers-reopen z=%\n" (room.max.z/mm)
)