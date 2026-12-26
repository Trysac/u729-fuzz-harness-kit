#include <catch2/catch_test_macros.hpp>
#include <cstddef>
#include <cstdint>
#include <filesystem>
#include <fstream>
#include <span>
#include <sstream>
#include <string>
#include <vector>

#include "fuzzkit/replay.hpp"
#include "fuzzkit/templates.hpp"

namespace fs = std::filesystem;

namespace {

fs::path create_temp_dir() {
  static int counter = 0;
  ++counter;
  const auto tmp = fs::temp_directory_path() / ("fuzzkit_templates_" + std::to_string(counter));
  fs::create_directories(tmp);
  return tmp;
}

void write_file(const fs::path& path, const std::string& content) {
  std::ofstream out(path, std::ios::binary);
  out << content;
}

}  // namespace

TEST_CASE("parser harness runs on seed corpus", "[templates]") {
  const auto dir = create_temp_dir();
  write_file(dir / "seed1", "hello");
  write_file(dir / "seed2", "world");

  int count = 0;
  const auto parser = [&](std::span<const std::byte> input) {
    (void)input;
    ++count;
  };
  const auto harness = fuzzkit::make_parser_harness(parser);

  std::ostringstream out;
  const int ret = fuzzkit::replay_driver(harness, {dir}, out);
  CHECK(ret == 0);
  CHECK(count == 2);
  CHECK(out.str() == "ran 2 inputs\n");

  fs::remove_all(dir);
}

TEST_CASE("round trip harness runs without crashes", "[templates]") {
  const auto dir = create_temp_dir();
  write_file(dir / "seed", "abc");

  const auto decode = [](std::span<const std::byte> bytes) {
    std::string s;
    s.reserve(bytes.size());
    for (const std::byte b : bytes) {
      s += static_cast<char>(std::to_integer<unsigned char>(b));
    }
    return s;
  };
  const auto encode = [](const std::string& s) {
    std::vector<std::byte> out;
    out.reserve(s.size());
    for (const char c : s) {
      out.push_back(static_cast<std::byte>(static_cast<unsigned char>(c)));
    }
    return out;
  };
  const auto harness = fuzzkit::make_round_trip_harness(decode, encode);

  std::ostringstream out;
  const int ret = fuzzkit::replay_driver(harness, {dir}, out);
  CHECK(ret == 0);
  CHECK(out.str() == "ran 1 inputs\n");

  fs::remove_all(dir);
}

TEST_CASE("comparison harness runs both versions", "[templates]") {
  const auto dir = create_temp_dir();
  write_file(dir / "seed", "data");

  int old_calls = 0;
  int new_calls = 0;
  const auto old_func = [&](std::span<const std::byte> input) {
    (void)input;
    ++old_calls;
    return std::vector<std::byte>{};
  };
  const auto new_func = [&](std::span<const std::byte> input) {
    (void)input;
    ++new_calls;
    return std::vector<std::byte>{};
  };
  const auto harness = fuzzkit::make_comparison_harness(old_func, new_func);

  std::ostringstream out;
  const int ret = fuzzkit::replay_driver(harness, {dir}, out);
  CHECK(ret == 0);
  CHECK(old_calls == 1);
  CHECK(new_calls == 1);
  CHECK(out.str() == "ran 1 inputs\n");

  fs::remove_all(dir);
}
