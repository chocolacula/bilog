if has_config("bench") then
  add_requires("spdlog v1.17.0")
end

target("file_bench")
  add_files("file_bench.cpp")
  add_deps("bilog")
  add_packages("spdlog")

target("ringbuff_bench")
  add_files("ringbuff_bench.cpp")
  add_deps("bilog")
  add_packages("spdlog")
