#include <catch2/catch_test_macros.hpp>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <string>

#include "process.hpp"

namespace {

constexpr const char* kModule = "cmake/fuzzkit.cmake";

ProcessResult configure(const std::string& compiler) {
  return run_process(CMAKE_PROGRAM, {"-DFUZZKIT_LIBFUZZER=ON", "-DCMAKE_CXX_COMPILER_ID=" + compiler, "-P", kModule});
}

}  // namespace

TEST_CASE("FUZZKIT_LIBFUZZER=ON stops the configuration of another compiler", "[build]") {
  const auto result = configure("GNU");
  CHECK(result.status != 0);
  CHECK(result.output.find("libFuzzer needs Clang") != std::string::npos);
}

TEST_CASE("FUZZKIT_LIBFUZZER=ON is accepted with Clang and adds the sanitizer", "[build]") {
  CHECK(configure("Clang").status == 0);
  std::ifstream input(kModule, std::ios::binary);
  const std::string text{std::istreambuf_iterator<char>(input), std::istreambuf_iterator<char>()};
  CHECK(text.find("-fsanitize=fuzzer") != std::string::npos);
}
