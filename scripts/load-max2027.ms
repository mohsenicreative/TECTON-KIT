-- SPDX-FileCopyrightText: 2026 Mohammadreza Mohseni
-- SPDX-License-Identifier: Apache-2.0
-- TECTON KIT | Original author: Mohammadreza Mohseni
-- https://github.com/mohsenicreative/TECTON-KIT

-- Session-only registration. Leave existing classes intact in an open Max process.
(
    if (maxVersion())[1] != 29000 do throw "TECTON KIT requires 3ds Max 2027"
    local dir = (getFilenamePath (getSourceFileName())) + "..\\out\\max2027\\plugins\\v40"
    dir = (pathConfig.convertPathToAbsolute dir) + "\\"
    for entry in #(#(#TectonPanelGrid,"TectonPanelGrid.dlo"),#(#TectonPattern,"TectonPattern.dlm")) do (
        if not (globalVars.isGlobal entry[1]) then (
            if not (doesFileExist (dir + entry[2])) do throw ("Build missing module " + entry[2])
            loadDllsFromDir dir entry[2]
            scanForNewPlugins()
            if not (globalVars.isGlobal entry[1]) do throw ("Registration failed for " + entry[2])
            format "Loaded % from %\n" entry[1] dir
        ) else format "% already registered. Restart Max to refresh this module.\n" entry[1]
    )
)
