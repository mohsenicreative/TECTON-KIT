-- SPDX-FileCopyrightText: 2026 Mohammadreza Mohseni
-- SPDX-License-Identifier: Apache-2.0
-- TECTON KIT | Original author: Mohammadreza Mohseni
-- https://github.com/mohsenicreative/TECTON-KIT

(
    local folder = (dotNetClass "System.Environment").GetEnvironmentVariable "TK_TEST_DIR"
    if folder == undefined or objects.count != 0 do throw "Use the Batch runner"
    fileIn ((getFilenamePath (getSourceFileName())) + "..\\..\\scripts\\load-max2027.ms")
    local makePattern = globalVars.get #TectonPattern
    local mm = units.decodeValue "1mm"
    local labels = #("Aligned","Half","Third","Random","Quarter","Zigzag","Checker","Basket","Diagonal","Herringbone","Chevron","Hexagon","Fifth","Paired","Wave","Triple","Quad","Diamond","Triangles","Cross")
    local samples = #()
    local finish = standardMaterial diffuse:(color 96 193 184)
    for id = 0 to 19 do (
        local x = ((mod id 5)-2)*1500
        local y = (1.5-(floor (id/5.0)))*910
        local panel = rectangle name:("TK_"+labels[id+1]) width:(1390*mm) length:(790*mm) pos:([x,y,0]*mm)
        local pat = makePattern widthMM:190 depthMM:90 thicknessMM:32 gapMM:10 patternID:id patternSeed:73
        addModifier panel pat
        panel.material = finish
        local m = snapshotAsMesh panel
        format "ID % status %\n" id pat.lastEvaluation
        if pat.lastEvaluation != 0 or m.numfaces < 300 do throw "Gallery mesh"
        if id == 6 and m.numfaces != 336 do throw "Checker count"
        if id == 7 and m.numfaces != 672 do throw "Basket count"
        local verts = for i = 1 to m.numverts collect (getVert m i)
        for other in samples where other.count == verts.count do (
            local different = false
            for i = 1 to other.count while not different do (
                if distance (other[i]-other[1]) (verts[i]-verts[1]) > 0.05*mm do different = true
            )
            if not different do throw "Duplicate pattern"
        )
        append samples verts
        format "Pattern % faces %\n" labels[id+1] m.numfaces
    )
    local cam = targetCamera name:"TK_Camera" pos:([0,-1600,11000]*mm) target:(targetObject pos:[0,0,0])
    cam.fov = 40
    backgroundColor = color 24 31 39
    renderers.current = Default_Scanline_Renderer()
    if not (saveMaxFile (folder + "\\gallery.max") quiet:true) do throw "Gallery save"
    local img = render camera:cam outputSize:[2250,1200] outputFile:(folder+"\\gallery.png") vfb:false quiet:true
    if img == undefined do throw "Gallery render"
    local bg = (getPixels img [0,0] 1)[1]
    for row = 0 to 3 do for col = 0 to 4 do (
        local hits = 0
        for y = (row*300) to (row*300+299) by 10 do (
            local scan = getPixels img [col*450,y] 450
            for x = 1 to 450 by 10 where abs (scan[x].g-bg.g)>15 do hits+=1
        )
        if hits < 100 or hits >= 1350 do throw "Gallery frame"
    )
    close img
    format "TECTON_PASS gallery distinct=%\n" samples.count
)
