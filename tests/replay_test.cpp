#include <catch2/catch_test_macros.hpp>
#include <cstddef>
#include <cstdint>
#include <filesystem>
#include <fstream>
#include <sstream>
#include <string>
#include <vector>

#include "fuzzkit/replay.hpp"
#include "process.hpp"

namespace fs = std::filesystem;

namespace {

fs::path create_temp_dir() {
  static int counter = 0;
  ++counter;
  const auto tmp = fs::temp_directory_path() / ("fuzzkit_replay_" + std::to_string(counter));
  fs::create_directories(tmp);
  return tmp;
}

void write_file(const fs::path& path, const std::string& content) {
  std::ofstream out(path, std::ios::binary);
  out << content;
}

int LLVMFuzzerTestOneInput(const std::uint8_t* data, std::size_t size) {
  (void)data;
  (void)size;
  return 0;
}

}  // namespace

TEST_CASE("replay_driver runs LLVMFuzzerTestOneInput over files and folders", "[replay]") {
  const auto dir = create_temp_dir();
  write_file(dir / "f1", "data1");
  write_file(dir / "f2", "data2");
  write_file(dir / "f3", "data3");

  std::ostringstream out;
  const int ret = fuzzkit::replay_driver(LLVMFuzzerTestOneInput, {dir}, out);
  CHECK(ret == 0);
  CHECK(out.str() == "ran 3 inputs\n");

  fs::remove_all(dir);
}

TEST_CASE("replay_driver runs over files and prints count", "[replay]") {
  const auto dir = create_temp_dir();
  write_file(dir / "f1", "data1");
  write_file(dir / "f2", "data2");
  write_file(dir / "f3", "data3");

  int calls = 0;
  const auto callback = [&](const std::uint8_t* data, std::size_t size) -> int {
    (void)data;
    (void)size;
    ++calls;
    return 0;
  };

  std::ostringstream out;
  const int ret = fuzzkit::replay_driver(callback, {dir}, out);
  CHECK(ret == 0);
  CHECK(calls == 3);
  CHECK(out.str() == "ran 3 inputs\n");

  fs::remove_all(dir);
}

TEST_CASE("replay_driver returns 2 for missing path", "[replay]") {
  const auto missing = fs::temp_directory_path() / "definitely_missing";
  const auto callback = [](const std::uint8_t* data, std::size_t size) -> int {
    (void)data;
    (void)size;
    return 0;
  };
  std::ostringstream out;
  const int ret = fuzzkit::replay_driver(callback, {missing}, out);
  CHECK(ret == 2);
}

TEST_CASE("the replay command runs on a folder and exits 0", "[replay][process]") {
  const auto dir = create_temp_dir();
  write_file(dir / "f1", "data1");
  write_file(dir / "f2", "data2");
  write_file(dir / "f3", "data3");

  const auto result = run_process(PLANTED_DEFECT_PROGRAM, {dir.string()});
  CHECK(exit_code(result.status) == 0);
  CHECK(result.output.find("ran 3 inputs") != std::string::npos);

  fs::remove_all(dir);
}

TEST_CASE("the replay command exits 2 for a missing path", "[replay][process]") {
  const auto missing = fs::temp_directory_path() / "fuzzkit_missing_replay_path";
  fs::remove_all(missing);

  const auto result = run_process(PLANTED_DEFECT_PROGRAM, {missing.string()});
  CHECK(exit_code(result.status) == 2);
  CHECK(result.output.find("path not found") != std::string::npos);
}
