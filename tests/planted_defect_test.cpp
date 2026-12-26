#include <catch2/catch_test_macros.hpp>
#include <filesystem>
#include <fstream>
#include <string>

#include "process.hpp"

namespace fs = std::filesystem;

namespace {

std::string write_input(const std::string& name, const std::string& content) {
  const auto path = fs::temp_directory_path() / name;
  std::ofstream(path, std::ios::binary) << content;
  return path.string();
}

}  // namespace

TEST_CASE("a planted defect in a separate process exits non-zero", "[process]") {
  const auto crash = write_input("fuzzkit_crash_input", "BUG!");
  const auto good = write_input("fuzzkit_good_input", "fine");

  const auto crashed = run_process(PLANTED_DEFECT_PROGRAM, {crash});
  CHECK(crashed.status != 0);
  CHECK(crashed.output.find("the two versions differ") != std::string::npos);

  const auto passed = run_process(PLANTED_DEFECT_PROGRAM, {good});
  CHECK(passed.status == 0);

  fs::remove(crash);
  fs::remove(good);
}
