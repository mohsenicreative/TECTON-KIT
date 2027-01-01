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
    if not (loadMaxFile (folder+"\\performance.max") quiet:true) do throw "Load"
    local board=getNodeByName "TK_Work"
    local pat=board.modifiers[1]
    if pat.maximumPerformance do throw "Maximum must be opt-in after load"
    local boxes=snapshotAsMesh board
    if pat.viewportQuality!=2 or boxes.numfaces>240 or pat.workerCount!=4 or pat.proxyLimit!=20 do throw "Settings"
    local pieces=for n in objects where matchPattern n.name pattern:"Tecton Panel*" collect n
    if pieces.count!=6 do throw "Instance count"
    for item in pieces do if item.baseObject!=pieces[1].baseObject do throw "Lost instancing"
    pat.viewportQuality=0
    local fullMesh=snapshotAsMesh board
    if fullMesh.numfaces<=boxes.numfaces or pat.lastEvaluation<0 do throw "Full layout"
    format "TECTON_PASS performance-reopen full=% boxes=% shared=%\n" fullMesh.numfaces boxes.numfaces pieces.count
)
