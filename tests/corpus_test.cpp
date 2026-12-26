#include <catch2/catch_test_macros.hpp>
#include <catch2/generators/catch_generators.hpp>
#include <cstddef>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <string>
#include <vector>

#include "fuzzkit/corpus.hpp"

namespace fs = std::filesystem;

namespace {

fs::path create_temp_dir() {
  static int counter = 0;
  ++counter;
  const auto tmp = fs::temp_directory_path() / ("fuzzkit_test_" + std::to_string(counter));
  fs::create_directories(tmp);
  return tmp;
}

void write_file(const fs::path& path, const std::string& content) {
  std::ofstream out(path, std::ios::binary);
  out << content;
}

}  // namespace

TEST_CASE("deduplicate removes equal content and names by hash", "[corpus]") {
  const auto dir = create_temp_dir();
  const auto a = dir / "a";
  const auto b = dir / "b";
  write_file(a, "same content");
  write_file(b, "same content");

  fuzzkit::deduplicate(dir);

  std::vector<fs::path> files;
  for (const auto& entry : fs::directory_iterator(dir)) {
    files.push_back(entry.path());
  }
  REQUIRE(files.size() == 1);
  const std::string hash = fuzzkit::hash_file(files.at(0));
  CHECK(files.at(0).filename() == hash);

  fs::remove_all(dir);
}

TEST_CASE("deduplicate keeps the content when a new duplicate arrives after the first run", "[corpus]") {
  const auto dir = create_temp_dir();
  write_file(dir / "b", "same content");
  fuzzkit::deduplicate(dir);
  const std::string name = fs::directory_iterator(dir)->path().filename().string();
  write_file(dir / "0", "same content");
  write_file(dir / "z", "same content");

  fuzzkit::deduplicate(dir);

  CHECK(std::distance(fs::directory_iterator(dir), fs::directory_iterator{}) == 1);
  REQUIRE(fs::exists(dir / name));
  CHECK(fuzzkit::hash_file(dir / name) == name);

  fs::remove_all(dir);
}

TEST_CASE("deduplicate never overwrites a different file that has the hash as its name", "[corpus]") {
  const auto dir = create_temp_dir();
  write_file(dir / "sample", "content");
  const std::string name = fuzzkit::hash_file(dir / "sample");
  fs::create_directories(dir / name);
  CHECK_THROWS(fuzzkit::deduplicate(dir));
  CHECK(fs::exists(dir / "sample"));

  fs::remove_all(dir);
}

TEST_CASE("deduplicate two runs give same names", "[corpus]") {
  const auto dir1 = create_temp_dir();
  const auto dir2 = create_temp_dir();
  write_file(dir1 / "a", "content");
  write_file(dir2 / "a", "content");

  fuzzkit::deduplicate(dir1);
  fuzzkit::deduplicate(dir2);

  const auto file1 = *fs::directory_iterator(dir1);
  const auto file2 = *fs::directory_iterator(dir2);
  CHECK(file1.path().filename() == file2.path().filename());

  fs::remove_all(dir1);
  fs::remove_all(dir2);
}

TEST_CASE("hash_bytes deterministic", "[corpus]") {
  const std::vector<std::byte> data = {std::byte{0x01}, std::byte{0x02}};
  const auto hash1 = fuzzkit::hash_bytes(data);
  const auto hash2 = fuzzkit::hash_bytes(data);
  CHECK(hash1 == hash2);
  CHECK(hash1.size() == 16);
}
