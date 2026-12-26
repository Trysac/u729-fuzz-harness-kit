// The main of a harness built without libFuzzer: replays every file or folder given as an argument.
#include <cstddef>
#include <cstdint>
#include <exception>
#include <filesystem>
#include <iostream>
#include <ranges>
#include <span>
#include <vector>

#include "fuzzkit/replay.hpp"

// The harness defines it; the name and the C linkage are libFuzzer's.
extern "C" int LLVMFuzzerTestOneInput(const std::uint8_t* data, std::size_t size);

int main(int argc, char** argv) {
  try {
    const std::span<char*> arguments(argv, static_cast<std::size_t>(argc));
    std::vector<std::filesystem::path> paths;
    for (const char* argument : arguments | std::views::drop(1)) {
      paths.emplace_back(argument);
    }
    return fuzzkit::replay_driver(LLVMFuzzerTestOneInput, paths);
  } catch (const std::exception& error) {
    std::cerr << error.what() << '\n';
    return 1;
  }
}
