set_languages("c++23")

add_rules("mode.debug")
set_defaultmode("debug")

includes(path.join(os.getenv("BILOG_ROOT") or "BILOG_ROOT is unset", "bilog"))

-- The binary has the same path on every platform.
target("app")
  set_kind("binary")
  set_targetdir("build")
  add_files("**.cpp")
  add_includedirs(".")
  add_deps("bilog")
