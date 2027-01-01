-- SPDX-FileCopyrightText: 2026 Mohammadreza Mohseni
-- SPDX-License-Identifier: Apache-2.0
-- TECTON KIT | Original author: Mohammadreza Mohseni
-- https://github.com/mohsenicreative/TECTON-KIT

-- Match the Batch plugin configuration and scene lifecycle without loading TECTON KIT.
(
    local folder = (dotNetClass "System.Environment").GetEnvironmentVariable "TK_TEST_DIR"
    if folder == undefined or objects.count != 0 do throw "Use the Batch runner"
    local registered = (dotNetClass "System.Environment").GetEnvironmentVariable "TK_PLUGIN_DIR"
    if registered == undefined or registered == "" do (
        if (globalVars.isGlobal #TectonPattern) or (globalVars.isGlobal #TectonPanelGrid) do throw "Contaminated control"
    )
    local subject = box name:"TK_Control" width:80 length:50 height:20
    local cam = targetCamera pos:[120,-150,130] target:(targetObject pos:[0,0,10])
    renderers.current = Default_Scanline_Renderer()
    local frame = render camera:cam outputWidth:64 outputHeight:64 vfb:false
    if frame == undefined do throw "Control render failed"
    close frame
    local path = folder + "\\control.max"
    if not (saveMaxFile path quiet:true) do throw "Control save failed"
    resetMaxFile #noPrompt
    if not (loadMaxFile path quiet:true) do throw "Control reload failed"
    if (getNodeByName "TK_Control") == undefined do throw "Missing control box"
    format "TECTON_PASS control native box restored\n"
)
