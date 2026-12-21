#include <gtest/gtest.h>
#include <rapidjson/document.h>

#include <string_view>

#include "project.hpp"

using bilog::test::ok;
using bilog::test::Project;
using bilog::test::read_file;

// preproc scans every file of a project and gives each tag one ID, however many
// calls and files use it.
TEST(Full, Schema) {
  Project project("multi_file");
  ASSERT_TRUE(ok(project.preprocess()));

  rapidjson::Document schema;
  schema.Parse(read_file(project.schema()).c_str());
  ASSERT_FALSE(schema.HasParseError());

  // One event per bilog::log() call.
  EXPECT_EQ(schema["events"].MemberCount(), 4U);

  auto check = [&](std::string_view name, std::string_view tag) {
    SCOPED_TRACE(name);
    int count = 0;
    for (const auto& entry : schema["tags"].GetObject()) {
      if (entry.value.GetString() == tag) {
        ++count;
      }
    }
    EXPECT_EQ(count, 1);
  };
  check("used once", "port:");
  check("used in both files", "node:");
  check("string value used in both files", "stage1");
}

// preproc, the build, the app and postproc together reproduce what the app logged.
TEST(Full, RoundTrip) {
  Project project("multi_file");
  ASSERT_TRUE(ok(project.preprocess()));
  ASSERT_TRUE(ok(project.build()));
  ASSERT_TRUE(ok(project.run_app()));

  const auto output = project.dir() / "output.log";
  ASSERT_TRUE(ok(project.postprocess(output)));
  EXPECT_EQ(read_file(output), read_file(project.dir() / "expected.log"));
}
