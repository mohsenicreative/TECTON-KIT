-- SPDX-FileCopyrightText: 2026 Mohammadreza Mohseni
-- SPDX-License-Identifier: Apache-2.0
-- TECTON KIT | Original author: Mohammadreza Mohseni
-- https://github.com/mohsenicreative/TECTON-KIT

(
    local folder = (dotNetClass "System.Environment").GetEnvironmentVariable "TK_TEST_DIR"
    if folder == undefined or objects.count != 0 do throw "Use the Batch runner"
    fileIn ((getFilenamePath (getSourceFileName())) + "..\\..\\scripts\\load-max2027.ms")
    local makeGrid = globalVars.get #TectonPanelGrid
    if not (loadMaxFile (folder + "\\physical.max") quiet:true) do throw "Reopen failed"
    local obj = getNodeByName "TK_Physical"
    local cam = getNodeByName "TK_View"
    if classOf obj != makeGrid or obj.gapMM != 20 or (snapshotAsMesh obj).numfaces != 144 do throw "Invalid reopened object"
    local mm = units.decodeValue "1mm"
    if distance ((obj.max-obj.min)/mm) [1660,790,45] > 0.01 do throw "Reopened dimensions"
    local fullCoverage = 0
    for count in #(4,2) do (
        obj.columns = count
        if (snapshotAsMesh obj).numfaces != count*36 do throw "Post-load edit"
        local path = folder + "\\grid-" + (count as string) + ".png"
        local img = render camera:cam outputSize:[960,640] outputFile:path vfb:false quiet:true
        if img == undefined do throw "No render"
        close img
        local frame = openBitmap path
        if frame.width != 960 or frame.height != 640 do throw "Incorrect render size"
        local bg = (getPixels frame [0,0] 1)[1]
        local coverage = 0
        for y = 0 to 639 by 8 do (
            local scan = getPixels frame [0,y] 960
            for x = 1 to 960 by 8 where (abs (scan[x].g - bg.g)) > 15 do coverage += 1
        )
        close frame
        format "Columns % foreground samples % of 9600\n" count coverage
        if coverage < 200 or coverage > 9000 do throw "Empty or unframed render"
        if count == 4 then fullCoverage = coverage
        else if coverage >= (fullCoverage * 0.8) do throw "Edit did not shrink visible geometry"
    )
    format "TECTON_PASS reopen renderer=%\n" (classOf renderers.current)
)
