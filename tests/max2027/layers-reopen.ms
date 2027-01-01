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
    local leftBoard=getNodeByName "TK_Left"
    local rightBoard=getNodeByName "TK_Right"
    if leftBoard.modifiers[1]!=rightBoard.modifiers[1] do throw "Instance reload"
    at time 10f (if abs(leftBoard.max.z/mm-10)>0.02 or abs(rightBoard.max.z/mm-40)>0.02 do throw "Animation reload")
    undo "Remove camera" on (delete pat.layerNode[5])
    local bad = room.max
    if pat.lastEvaluation != -14 or pat.lastLayerIssue!=5 do throw "Deleted camera"
    max undo
    if abs(room.max.z/mm-12.5)>0.02 or pat.lastLayerIssue!=0 do throw "Undo deletion"
    max redo
    bad=room.max
    if pat.lastEvaluation != -14 or pat.lastLayerIssue!=5 do throw "Redo deletion"
    pat.layerMuted[5]=1
    if abs (room.max.z/mm-10)>0.02 do throw "Mute missing"
    local primary=getNodeByName "TK_Source"
    local follower=getNodeByName "TK_Follower"
    local peer=follower.modifiers[1]
    if peer.layerSource!=primary or abs(follower.max.z/mm-45)>0.02 do throw "Shared layers reopen"
    undo "Detach layers" on (peer.layerSource=undefined)
    if abs(follower.max.z/mm-15)>0.02 do throw "Restore local layers"
    max undo
    if abs(follower.max.z/mm-45)>0.02 do throw "Undo restore local layers"
    format "TECTON_PASS layers-reopen z=%\n" (room.max.z/mm)
)