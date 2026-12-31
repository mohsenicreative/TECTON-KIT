-- SPDX-FileCopyrightText: 2026 Mohammadreza Mohseni
-- SPDX-License-Identifier: Apache-2.0
-- TECTON KIT | Original author: Mohammadreza Mohseni
-- https://github.com/mohsenicreative/TECTON-KIT

(
    if (maxVersion())[1] != 29000 do throw "Expected Max 2027"
    if globalVars.isGlobal #IObjectDemoFactory do throw "Sample already present before test"
    loadDllsFromDir (((dotNetClass "System.Environment").GetEnvironmentVariable "TK_PLUGIN_DIR") + "\\") "fp_basics.gup"
    scanForNewPlugins()
    local factory = globalVars.get #IObjectDemoFactory
    local demo = factory.Create()
    local result = demo.Yammer()
    if result != "Hello world" do throw "Unexpected sample result"
    format "TECTON_PASS sample Yammer=%\n" result
)
