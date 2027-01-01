-- SPDX-FileCopyrightText: 2026 Mohammadreza Mohseni
-- SPDX-License-Identifier: Apache-2.0
-- TECTON KIT | Original author: Mohammadreza Mohseni
-- https://github.com/mohsenicreative/TECTON-KIT

-- Run the native control with TECTON registered but no TECTON scene nodes.
(
    local folder = (dotNetClass "System.Environment").GetEnvironmentVariable "TK_TEST_DIR"
    if folder == undefined or objects.count != 0 do throw "Use the Batch runner"
    fileIn ((getFilenamePath (getSourceFileName())) + "..\\..\\scripts\\load-max2027.ms")
    local makePattern = globalVars.get #TectonPattern
    local unused = makePattern()
    if unused == undefined do throw "Pattern module not initialized"
    unused = undefined
    fileIn ((getFilenamePath (getSourceFileName())) + "control.ms")
    format "TECTON_PASS registered native box restored\n"
)
