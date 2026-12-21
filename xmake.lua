set_xmakever("3.0.0")

set_project("bilog")
set_version("0.2.0")

set_languages("c++23")
set_warnings("all")

add_rules("mode.debug", "mode.release")
add_rules("plugin.compile_commands.autoupdate", { outputdir = "build" })

includes("xmake/*.lua")
add_rules("mode.fuzz", "fuzz", "test", "bench", "sanitize", "coverage")

add_requires("rapidjson 2025.02.05", "tclap v1.2.5")

includes("bilog", "preproc", "postproc", "examples", "bench", "test")
