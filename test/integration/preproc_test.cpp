#include <gmock/gmock.h>
#include <gtest/gtest.h>
#include <rapidjson/document.h>

#include <filesystem>
#include <map>
#include <string>
#include <string_view>

#include "project.hpp"

using bilog::test::ok;
using bilog::test::Project;
using bilog::test::read_file;
using bilog::test::run;

namespace {

rapidjson::Document parse(const std::string& json) {
  rapidjson::Document doc;
  doc.Parse(json.c_str());
  return doc;
}

/// Tag name to ID, from a schema's {"tags": {ID: name}}.
std::map<std::string, std::string> tag_ids(const std::string& schema) {
  std::map<std::string, std::string> ids;
  auto doc = parse(schema);
  for (const auto& entry : doc["tags"].GetObject()) {
    ids[entry.value.GetString()] = entry.name.GetString();
  }
  return ids;
}

}  // namespace

// A second run over sources it already rewrote changes neither them nor the schema.
TEST(Preproc, Idempotent) {
  Project project("single_file");
  const auto source = project.dir() / "main.cpp";
  const auto original = read_file(source);

  ASSERT_TRUE(ok(project.preprocess()));
  const auto rewritten = read_file(source);
  const auto schema = read_file(project.schema());
  ASSERT_NE(rewritten, original);

  ASSERT_TRUE(ok(project.preprocess()));
  EXPECT_EQ(read_file(source), rewritten);
  // The entries may come in another order, their content must not change.
  const auto again = read_file(project.schema());
  EXPECT_TRUE(parse(again) == parse(schema)) << "first:\n" << schema << "\nsecond:\n" << again;
}

// Adding a field to a call keeps the ID of every tag the schema already has.
TEST(Preproc, StableIds) {
  Project project("single_file");
  ASSERT_TRUE(ok(project.preprocess()));
  const auto before = tag_ids(read_file(project.schema()));

  const auto source = project.dir() / "main.cpp";
  auto code = read_file(source);
  const std::string field = R"(.cs("node:", "stage1"))";
  const auto at = code.find(field);
  ASSERT_NE(at, std::string::npos);
  code.insert(at + field.size(), R"(.i("count:", 1U))");
  bilog::test::write_file(source, code);

  ASSERT_TRUE(ok(project.preprocess()));
  auto after = tag_ids(read_file(project.schema()));
  EXPECT_EQ(after.erase("count:"), 1U);
  EXPECT_EQ(after, before);
}

// preproc refuses input it cannot turn into a schema, and says why.
TEST(Preproc, Reject) {
  auto check = [](std::string_view name,
                  std::string_view file,
                  std::string_view content,
                  std::string_view error) {
    SCOPED_TRACE(name);
    const auto dir = bilog::test::temp_path("reject");
    std::filesystem::create_directories(dir);
    bilog::test::write_file(dir / file, content);

    const auto output = run({PREPROC, "-i", dir, "-o", dir / "schema.json"});
    std::filesystem::remove_all(dir);
    EXPECT_EQ(output.code, 1);
    EXPECT_THAT(output.err, testing::HasSubstr(std::string(error)));
  };

  check("missing .write()",
        "main.cpp",
        R"(
#include "bilog/bilog.hpp"
void f() {
  bilog::log<>().info("oops").i("n:", 1U);
})",
        "chain missing .write()");
  check("no C++ files",
        "notes.md",
        R"(
#include "bilog/bilog.hpp"
void f() {
  bilog::log<>().info("oops").i("n:", 1U).write();
})",
        "No C++ source files found");
}
