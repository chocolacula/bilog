#include <gmock/gmock.h>
#include <gtest/gtest.h>

#include <memory>
#include <string>
#include <string_view>
#include <vector>

#include "project.hpp"

using bilog::test::ok;
using bilog::test::Project;
using bilog::test::read_file;
using bilog::test::run;
using testing::HasSubstr;

// The single_file project is preprocessed, built and run once, every test
// formats the log it wrote.
class Postproc : public testing::Test {
 protected:
  static inline std::unique_ptr<Project> project_;

  static void SetUpTestSuite() {
    project_ = std::make_unique<Project>("single_file");
    ASSERT_TRUE(ok(project_->preprocess()));
    ASSERT_TRUE(ok(project_->build()));
    ASSERT_TRUE(ok(project_->run_app()));
  }

  static void TearDownTestSuite() {
    project_.reset();
  }
};

// Without -o, postproc prints the same log it would write to a file.
TEST_F(Postproc, Stdout) {
  const auto file = project_->dir() / "stdout.log";
  ASSERT_TRUE(ok(project_->postprocess(file)));
  const auto written = read_file(file);
  ASSERT_FALSE(written.empty());

  const auto printed = project_->postprocess();
  ASSERT_TRUE(ok(printed));
  EXPECT_EQ(printed.out, written);
}

// An empty binary log formats to an empty file.
TEST_F(Postproc, EmptyLog) {
  const auto empty = project_->dir() / "empty.bin";
  bilog::test::write_file(empty, "");
  const auto file = project_->dir() / "empty.log";

  const auto output = run({POSTPROC, "-s", project_->schema(), "-i", empty, "-o", file});
  ASSERT_TRUE(ok(output));
  EXPECT_EQ(read_file(file), "");
  EXPECT_THAT(output.out, HasSubstr("Formatted 0 log entries"));
}

// postproc refuses to run without what it needs, and says why.
TEST_F(Postproc, Reject) {
  auto check =
      [](std::string_view name, const std::vector<std::string>& args, std::string_view error) {
        SCOPED_TRACE(name);
        std::vector<std::string> argv = {POSTPROC};
        argv.insert(argv.end(), args.begin(), args.end());

        const auto output = run(argv);
        EXPECT_EQ(output.code, 1);
        EXPECT_THAT(output.err, HasSubstr(std::string(error)));
      };
  check("missing input",  //
        {"-s", project_->schema(), "-i", project_->dir() / "none.bin"},
        "Failed to open");
  check("missing arguments",  //
        {},
        "Required arguments missing: input, schema");
}
