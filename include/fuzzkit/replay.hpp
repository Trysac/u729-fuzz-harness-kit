/// @file
/// @brief Replay driver for running fuzz targets on saved inputs.
#pragma once

#include <cstdint>
#include <filesystem>
#include <functional>
#include <iostream>
#include <vector>

namespace fuzzkit {

/// @brief Signature of a libFuzzer-style entry point.
using FuzzCallback = std::function<int(const std::uint8_t* data, std::size_t size)>;

/// @brief Runs a callback over all files under the given paths.
/// @param callback The fuzz target function (LLVMFuzzerTestOneInput).
/// @param paths Files or directories to process.
/// @param out Stream for the summary line (defaults to std::cout).
/// @return 0 on success, 2 if any path is missing.
/// @details Recursively reads every regular file, passes its bytes to the callback, and prints
///          `ran <count> inputs` after processing all files.
int replay_driver(const FuzzCallback& callback, const std::vector<std::filesystem::path>& paths,
                  std::ostream& out = std::cout);

}  // namespace fuzzkit
