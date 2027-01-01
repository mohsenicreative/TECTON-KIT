-- SPDX-FileCopyrightText: 2026 Mohammadreza Mohseni
-- SPDX-License-Identifier: Apache-2.0
-- TECTON KIT | Original author: Mohammadreza Mohseni
-- https://github.com/mohsenicreative/TECTON-KIT

(
    local folder = (dotNetClass "System.Environment").GetEnvironmentVariable "TK_TEST_DIR"
    if folder == undefined or objects.count != 0 do throw "Use the Batch runner"
    fileIn ((getFilenamePath (getSourceFileName())) + "..\\..\\scripts\\load-max2027.ms")
    local newPattern = globalVars.get #TectonPattern
    local oldType = units.SystemType
    local oldScale = units.SystemScale
    local failure = undefined
    try (
        for test in #(#(#Millimeters,1.0,1.0),#(#Centimeters,1.0,10.0),#(#Meters,1.0,1000.0),#(#Inches,1.0,25.4),#(#Feet,1.0,304.8),#(#Centimeters,2.5,25.0)) do (
            units.SystemType = test[1]
            units.SystemScale = test[2]
            local unitRoom = rectangle width:(100/test[3]) length:(80/test[3])
            local pat = newPattern widthMM:30 depthMM:80 thicknessMM:5 gapMM:2 minimumCutMM:4.1
            addModifier unitRoom pat
            if distance ((unitRoom.max-unitRoom.min)*test[3]) [94,80,5] > 0.02 do throw "Cut size in scene units"
            if pat.lastEvaluation != 1 do throw "Cut feedback"
            pat.minimumCutMM = 4
            if distance ((unitRoom.max-unitRoom.min)*test[3]) [100,80,5] > 0.02 do throw "Threshold equality"
            pat.minimumCutMM = 31
            if abs (unitRoom.max.z*test[3]) > 0.02 do throw "Empty pattern must preserve input"
            if pat.lastEvaluation != -7 do throw "Empty feedback"
            pat.minimumCutMM = 0
            if abs (unitRoom.max.z*test[3]-5) > 0.02 do throw "Recovery"
            if pat.lastEvaluation != 0 do throw "Recovery feedback"
            pat.uvMode[1]=1
            pat.uvWidthMM[1]=50
            pat.uvHeightMM[1]=20
            local projected=snapshotAsMesh unitRoom
            for i=3 to projected.numfaces by 12 do (
                local verts=getFace projected i
                local tex=getTVFace projected i
                for j=1 to 3 do (
                    local pt=(getVert projected (verts[j] as integer))*test[3]
                    local uv=getTVert projected (tex[j] as integer)
                    if distance uv [pt.x/50,pt.y/20,0]>0.0001 do throw "Physical UV scale"
                )
            )
            delete unitRoom
        )
    ) catch (failure = getCurrentException())
    units.SystemType = oldType
    units.SystemScale = oldScale
    if failure != undefined do throw failure
    format "Six physical scales, UV mapping and cut recovery passed\n"
    local mm = units.decodeValue "1mm"
    for axis in #(1,2) do (
        local vertical = splineShape()
        addNewSpline vertical
        for p in #([0,0,0],[100,0,0],[100,80,0],[0,80,0]) do (
            local q = if axis == 1 then [10,p.x,p.y] else [p.y,10,p.x]
            addKnot vertical 1 #corner #line (q*mm)
        )
        close vertical 1
        updateShape vertical
        local panels = newPattern patternPlane:axis thicknessMM:5
        addModifier vertical panels
        local extent = if axis == 1 then [5,100,80] else [80,5,100]
        if distance ((vertical.max-vertical.min)/mm) extent > 0.02 do throw "Plane orientation"
        delete vertical
    )
    format "YZ and ZX passed\n"
    local source = rectangle width:(800*mm) length:(500*mm)
    addModifier source (newPattern thicknessMM:35)
    if abs (source.max.z/mm - 35) > 0.02 do throw "Rectangle input"
    source.baseObject.width = 1200*mm
    if abs ((source.max.x-source.min.x)/mm - 1200) > 0.02 do throw "Source update"
    source.baseObject.cornerRadius = 50*mm
    if abs (source.max.z/mm) > 0.02 do throw "Curved outline should pass through"
    if source.modifiers[1].lastEvaluation != -2 do throw "Curve feedback"
    source.baseObject.cornerRadius = 0
    if abs (source.max.z/mm - 35) > 0.02 do throw "Recovery after unsupported input"
    format "Rectangle, source edits and curved-input recovery passed\n"
    delete source
    local room = splineShape name:"TK_Pattern"
    local rings = #(#([0,0,10],[3000,0,10],[3000,1200,10],[1900,1200,10],[1900,2100,10],[0,2100,10]),#([650,450,10],[1150,450,10],[1150,950,10],[650,950,10]))
    for ring in rings do (
        addNewSpline room
        local idx = numSplines room
        for p in ring do addKnot room idx #corner #line (p*mm)
        close room idx
    )
    updateShape room
    local layoutMod = newPattern widthMM:4000 depthMM:4000 thicknessMM:40 gapMM:10
    addModifier room layoutMod
    local m = snapshotAsMesh room
    format "Initial pattern % faces % vertices\n" m.numfaces m.numverts
    if m.numfaces == 0 or distance room.max ([3000,2100,50]*mm) > 0.02*mm do throw "Pattern size"
    local area = 0.0
    for i = 1 to m.numfaces where (getFaceNormal m i).z > 0.99 do (
        local tri = getFace m i
        local a = getVert m (tri.x as integer)
        local b = getVert m (tri.y as integer)
        local c = getVert m (tri.z as integer)
        area += (length (cross (b-a) (c-a))) / (2*mm*mm)
    )
    format "Top area % mm2\n" area
    if abs (area - 5060000.0) > 2.0 do throw "Concavity or hole"
    layoutMod.widthMM = 500
    layoutMod.depthMM = 250
    local straight = (snapshotAsMesh room).numfaces
    layoutMod.stagger = true
    local shifted = (snapshotAsMesh room).numfaces
    format "Straight % staggered %\n" straight shifted
    if straight <= m.numfaces or shifted == straight do throw "Layout edit"
    undo "Change pattern height" on (layoutMod.thicknessMM = 80)
    if abs (room.max.z/mm - 90) > 0.02 do throw "Height change"
    max undo
    if abs (room.max.z/mm - 50) > 0.02 do throw "Undo pattern"
    local dup = copy room
    dup.modifiers[1].thicknessMM = 65
    if abs (dup.max.z/mm - 75) > 0.02 or layoutMod.thicknessMM != 40 do throw "Independent clone"
    delete dup
    local cam = targetCamera name:"Pattern_Camera" pos:([5100,-3700,5500]*mm) target:(targetObject pos:([1450,950,0]*mm))
    cam.fov = 36
    room.material = standardMaterial diffuse:(color 208 153 96)
    backgroundColor = color 28 32 39
    renderers.current = Default_Scanline_Renderer()
    local path = folder + "\\outline.max"
    if not (saveMaxFile path quiet:true) do throw "Save pattern"
    format "Stage reset\n"
    resetMaxFile #noPrompt
    format "Stage reload\n"
    if not (loadMaxFile path quiet:true) do throw "Reload pattern"
    format "Stage check persistence\n"
    local restored = getNodeByName "TK_Pattern"
    if classOf restored.modifiers[1] != newPattern or (snapshotAsMesh restored).numfaces != shifted do throw "Persistence"
    format "Stage render\n"
    local img = render camera:(getNodeByName "Pattern_Camera") outputSize:[960,640] outputFile:(folder+"\\pattern.png") vfb:false quiet:true
    if img == undefined do throw "Render"
    format "Stage close render\n"
    close img
    format "Stage edit restored pattern\n"
    restored.modifiers[1].stagger = false
    if (snapshotAsMesh restored).numfaces != straight do throw "Edit after reload"
    local pat = restored.modifiers[1]
    pat.originUMM = -75
    pat.originVMM = 45
    pat.minimumCutMM = 50
    pat.stagger = true
    local count = (snapshotAsMesh restored).numfaces
    if count == shifted or count < 12 do throw "Pattern controls"
    if not (saveMaxFile (folder + "\\pattern.max") quiet:true) do throw "Pattern save"
    pat.patternID = 0
    local aligned = (snapshotAsMesh restored).numfaces
    undo "Choose bond" on (pat.patternID = 1)
    if (snapshotAsMesh restored).numfaces != count do throw "Half bond"
    max undo
    if pat.patternID != 0 or (snapshotAsMesh restored).numfaces != aligned do throw "Pattern undo"
    pat.patternID = 2
    local thirds = snapshotAsMesh restored
    pat.patternID = 3
    pat.patternSeed = 73
    local full = snapshotAsMesh restored
    if full.numfaces == 0 or thirds.numfaces == 0 do throw "Missing bond mesh"
    pat.densityPercent = 0
    if abs (restored.max.z/mm - 10) > 0.02 or pat.lastEvaluation != -7 do throw "Zero density"
    pat.densityPercent = 65
    pat.heightVariationPercent = 75
    local partial = snapshotAsMesh restored
    if partial.numfaces <= 0 or partial.numfaces >= full.numfaces do throw "Density"
    local varied = false
    for i = 1 to partial.numverts do (
        local z = (getVert partial i).z/mm
        if z > 50.02 or z < 9.98 do throw "Height bounds"
        if z > 10.02 and z < 49.98 do varied = true
    )
    if not varied do throw "Height variation"
    pat.patternSeed = 74
    local changed = snapshotAsMesh restored
    if changed.numverts == partial.numverts and (getVert changed 2) == (getVert partial 2) do throw "Seed change"
    pat.patternSeed = 73
    local replay = snapshotAsMesh restored
    if replay.numverts != partial.numverts do throw "Seed replay count"
    for i = 1 to partial.numverts where (getVert partial i) != (getVert replay i) do throw "Seed replay vertex"
    if not (saveMaxFile (folder + "\\distributed.max") quiet:true) do throw "Distribution save"
    local resultImage = render camera:(getNodeByName "Pattern_Camera") outputSize:[640,400] outputFile:(folder+"\\distributed.png") vfb:false quiet:true
    if resultImage == undefined do throw "Distribution render"
    close resultImage
    format "Distribution full=% partial=% third=%\n" full.numfaces partial.numfaces thirds.numfaces
    format "TECTON_PASS pattern topArea=% faces=%\n" area shifted
)
