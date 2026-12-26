#include "fuzzkit/corpus.hpp"

#include <cstdint>
#include <fstream>
#include <iomanip>
#include <sstream>
#include <stdexcept>
#include <string>
#include <vector>

namespace fuzzkit {

namespace {

constexpr std::uint64_t kFnvOffset = 0xcbf29ce484222325ULL;
constexpr std::uint64_t kFnvPrime = 0x100000001b3ULL;

std::string format_hash(std::uint64_t hash) {
  std::ostringstream oss;
  oss << std::hex << std::setw(16) << std::setfill('0') << hash;
  return oss.str();
}

}  // namespace

std::string hash_bytes(std::span<const std::byte> data) {
  std::uint64_t hash = kFnvOffset;
  for (const std::byte byte : data) {
    hash ^= std::to_integer<std::uint64_t>(byte);
    hash *= kFnvPrime;
  }
  return format_hash(hash);
}

std::string hash_file(const std::filesystem::path& file) {
  std::ifstream in(file, std::ios::binary);
  if (!in) {
    throw std::runtime_error("cannot open file for hashing: " + file.string());
  }
  std::vector<std::byte> buffer;
  char c = 0;
  while (in.get(c)) {
    buffer.push_back(static_cast<std::byte>(static_cast<unsigned char>(c)));
  }
  return hash_bytes(buffer);
}

void deduplicate(const std::filesystem::path& directory) {
  if (!std::filesystem::exists(directory) || !std::filesystem::is_directory(directory)) {
    throw std::runtime_error("not a directory: " + directory.string());
  }

  std::vector<std::filesystem::path> files;
  for (const auto& entry : std::filesystem::directory_iterator(directory)) {
    if (entry.is_regular_file()) {
      files.push_back(entry.path());
    }
  }

  for (const auto& file : files) {
    const std::string hash = hash_file(file);
    const std::filesystem::path target = directory / hash;
    if (file == target) {
      continue;
    }
    if (!std::filesystem::exists(target)) {
      std::filesystem::rename(file, target);
      continue;
    }
    if (std::filesystem::equivalent(file, target)) {
      continue;  // the same file, seen through a case-insensitive file system
    }
    if (hash_file(target) != hash) {
      throw std::runtime_error("name already taken by different content: " + target.string());
    }
    std::filesystem::remove(file);
  }
}

}  // namespace fuzzkit
