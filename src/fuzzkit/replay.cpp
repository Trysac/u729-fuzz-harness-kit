#include "fuzzkit/replay.hpp"

#include <cstdint>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <iterator>
#include <string>
#include <vector>

namespace fuzzkit {

int replay_driver(const FuzzCallback& callback, const std::vector<std::filesystem::path>& paths, std::ostream& out) {
  for (const auto& path : paths) {
    if (!std::filesystem::exists(path)) {
      std::cerr << "path not found: " << path << '\n';
      return 2;
    }
  }

  std::size_t count = 0;
  for (const auto& path : paths) {
    if (std::filesystem::is_directory(path)) {
      for (const auto& entry : std::filesystem::recursive_directory_iterator(path)) {
        if (entry.is_regular_file()) {
          std::ifstream file(entry.path(), std::ios::binary);
          std::vector<std::uint8_t> data((std::istreambuf_iterator<char>(file)), std::istreambuf_iterator<char>());
          callback(data.data(), data.size());
          ++count;
        }
      }
    } else {
      std::ifstream file(path, std::ios::binary);
      std::vector<std::uint8_t> data((std::istreambuf_iterator<char>(file)), std::istreambuf_iterator<char>());
      callback(data.data(), data.size());
      ++count;
    }
  }

  out << "ran " << count << " inputs\n";
  return 0;
}

}  // namespace fuzzkit
