-- SPDX-FileCopyrightText: 2026 Mohammadreza Mohseni
-- SPDX-License-Identifier: Apache-2.0
-- TECTON KIT | Original author: Mohammadreza Mohseni
-- https://github.com/mohsenicreative/TECTON-KIT

-- Interactive fixture for a fresh 3ds Max 2027 session.
(
    if objects.count != 0 or maxFileName != "" do throw "Use a new empty scene"
    fileIn ((getFilenamePath (getSourceFileName())) + "load-max2027.ms")
    local newPattern = globalVars.get #TectonPattern
    local mm = units.decodeValue "1mm"
    local room = splineShape name:"TK_Desktop_Pattern"
    local rings = #(
        #([0,0,0],[3200,0,0],[3200,1300,0],[2000,1300,0],[2000,2100,0],[0,2100,0]),
        #([450,450,0],[950,450,0],[950,950,0],[450,950,0]),
        #([2300,350,0],[2800,350,0],[2800,950,0],[2300,950,0])
    )
    for ring in rings do (
        addNewSpline room
        local idx = numSplines room
        for p in ring do addKnot room idx #corner #line (p*mm)
        close room idx
    )
    updateShape room
    room.wirecolor = color 109 185 185
    addModifier room (newPattern widthMM:500 depthMM:250 thicknessMM:40 gapMM:12 stagger:false)
    select room
    max modify mode
    modPanel.setCurrentObject room.modifiers[1]
    viewport.setType #view_top
    viewport.setRenderLevel #smoothhighlights
    max zoomext sel
    redrawViews()
)
