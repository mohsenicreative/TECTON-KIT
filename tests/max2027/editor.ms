-- SPDX-FileCopyrightText: 2027 Mohammadreza Mohseni
-- SPDX-License-Identifier: Apache-2.0
-- Run only through scripts/test-nitrous.ps1 -Editor in a disposable Max process.
(
    local folder=(dotNetClass "System.Environment").GetEnvironmentVariable "TK_NITROUS_DIR"
    if folder==undefined or objects.count!=0 do throw "Expected an isolated test session"
    local here=getFilenamePath (getSourceFileName())
    fileIn (here+"..\\..\\scripts\\load-max2027.ms")
    local mm=units.decodeValue "1mm"
    local makePattern=globalVars.get #TectonPattern
    local board=rectangle name:"TK_EditorProbe" width:(400*mm) length:(400*mm)
    local layout=makePattern widthMM:95 depthMM:95 gapMM:5
    addModifier board layout
    layout.layerType[1]=1
    layout.layerMoveMM[1]=[0,0,10]
    select board
    max modify mode
    modPanel.setCurrentObject layout
    completeRedraw()
    windows.processPostedMessages()
    python.ExecuteFile (here+"editor_probe.py")
    -- Exit from Max after Python and Qt have returned control to the host.
    if not (doesFileExist (folder+"\\scheduled.txt")) do throw "Editor probe was not scheduled"
    global tkProbeTimer=dotNetObject "System.Windows.Forms.Timer"
    fn pollEditor sender args = (
        local root=(dotNetClass "System.Environment").GetEnvironmentVariable "TK_NITROUS_DIR"
        if root!=undefined and doesFileExist (root+"\\finished.txt") do (
            sender.Stop()
            sender.Dispose()
            quitMAX #noPrompt exitCode:0
        )
    )
    tkProbeTimer.interval=500
    dotNet.addEventHandler tkProbeTimer "Tick" pollEditor
    tkProbeTimer.Start()
    true
)
