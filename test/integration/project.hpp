#pragma once

#include <fcntl.h>
#include <gtest/gtest.h>
#include <sys/wait.h>
#include <unistd.h>

#include <cerrno>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <string>
#include <string_view>
#include <system_error>
#include <utility>
#include <vector>

#include "test_utils.hpp"

namespace bilog::test {

/// The command line, exit code and output of a finished command.
struct Output {
  std::string command;
  int code = 0;
  std::string out;
  std::string err;
};

inline std::string read_file(const std::filesystem::path& path) {
  std::ifstream in(path, std::ios::binary);
  return {std::istreambuf_iterator<char>(in), std::istreambuf_iterator<char>()};
}

/// Runs `argv` in `cwd`, or in the current directory when `cwd` is empty, and
/// waits for it to finish. A program that cannot be started exits with 127.
inline Output run(std::vector<std::string> argv, const std::filesystem::path& cwd = {}) {
  Output result;
  for (const auto& arg : argv) {
    result.command += (result.command.empty() ? "" : " ") + arg;
  }

  // Files, not pipes: a child that fills one pipe while the parent reads the
  // other would block both.
  const auto out_path = temp_path("stdout");
  const auto err_path = temp_path("stderr");

  // Built before fork, the child only calls async-signal-safe functions.
  std::vector<char*> args;
  args.reserve(argv.size() + 1);
  for (auto& arg : argv) {
    args.push_back(arg.data());
  }
  args.push_back(nullptr);

  const pid_t pid = fork();
  if (pid < 0) {
    result.code = 127;
    result.err = std::strerror(errno);
    return result;
  }
  if (pid == 0) {
    const int out = open(out_path.c_str(), O_WRONLY | O_CREAT | O_TRUNC, 0644);
    const int err = open(err_path.c_str(), O_WRONLY | O_CREAT | O_TRUNC, 0644);
    if (out < 0 || err < 0 || dup2(out, STDOUT_FILENO) < 0 || dup2(err, STDERR_FILENO) < 0) {
      _exit(127);
    }
    if (!cwd.empty() && chdir(cwd.c_str()) != 0) {
      _exit(127);
    }
    execvp(args[0], args.data());
    _exit(127);
  }

  int status = 0;
  waitpid(pid, &status, 0);
  result.code = WIFEXITED(status) ? WEXITSTATUS(status) : 128 + WTERMSIG(status);
  result.out = read_file(out_path);
  result.err = read_file(err_path);

  std::error_code ignored;
  std::filesystem::remove(out_path, ignored);
  std::filesystem::remove(err_path, ignored);
  return result;
}

/// Passes if the command exited with 0, otherwise reports it with its stderr.
inline testing::AssertionResult ok(const Output& output) {
  if (output.code == 0) {
    return testing::AssertionSuccess();
  }
  return testing::AssertionFailure()
         << output.command << "\nexited with " << output.code << ", stderr:\n"
         << output.err;
}

/// A copy of one project from test/data in its own temporary directory.
class Project {
  std::filesystem::path dir_;

 public:
  /// Copies test/data/`name`.
  explicit Project(std::string_view name) : dir_(temp_path(std::string(name).c_str())) {
    std::filesystem::copy(std::filesystem::path(BILOG_ROOT) / "test" / "data" / name,
                          dir_,
                          std::filesystem::copy_options::recursive);
  }

  /// Removes the copy.
  ~Project() {
    std::error_code ignored;
    std::filesystem::remove_all(dir_, ignored);
  }

  Project(const Project&) = delete;
  Project& operator=(const Project&) = delete;

  std::filesystem::path dir() const {
    return dir_;
  }
  std::filesystem::path schema() const {
    return dir_ / "schema.json";
  }
  std::filesystem::path log() const {
    return dir_ / "log.bin";
  }

  /// Runs preproc over the copy, which rewrites its sources and writes schema().
  Output preprocess() const {
    return run({PREPROC, "-i", dir_, "-o", schema()});
  }

  /// Builds the copy's `app` with xmake.
  Output build() const {
    return run({"env", "BILOG_ROOT=" BILOG_ROOT, "xmake", "build", "-y", "app"}, dir_);
  }

  /// Runs the built `app` inside the copy, which writes log().
  Output run_app() const {
    return run({dir_ / "build" / "app"}, dir_);
  }

  /// Formats log() with postproc into `out`, or to stdout when `out` is empty.
  Output postprocess(const std::filesystem::path& out = {}) const {
    std::vector<std::string> argv = {POSTPROC, "-s", schema(), "-i", log()};
    if (!out.empty()) {
      argv.insert(argv.end(), {"-o", out});
    }
    return run(std::move(argv));
  }
};

}  // namespace bilog::test
