target("integration_test")
  add_files("integration/*_test.cpp")
  add_includedirs(".")
  add_deps("bilog", "preproc", "postproc")
  add_packages("rapidjson")
  on_config(function (target)
    local function define(name, file)
      return format('%s="%s"', name, path.unix(path.absolute(file, os.projectdir())))
    end
    target:add("defines",
      define("PREPROC", target:dep("preproc"):targetfile()),
      define("POSTPROC", target:dep("postproc"):targetfile()),
      define("BILOG_ROOT", os.projectdir()))
  end)
