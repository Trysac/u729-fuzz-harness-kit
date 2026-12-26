#include "fuzzkit/reader.hpp"

#include <algorithm>
#include <cstddef>
#include <span>
#include <string>
#include <vector>

namespace fuzzkit {

Reader::Reader(std::span<const std::byte> data) : data_(data) {}

Reader::Reader(std::string_view data) : data_(std::as_bytes(std::span<const char>(data.data(), data.size()))) {}

std::vector<std::byte> Reader::read_bytes(std::size_t max_bytes) {
  if (position_ >= data_.size()) {
    exhausted_ = true;
    return {};
  }
  const std::size_t count = std::min(max_bytes, data_.size() - position_);
  const std::span<const std::byte> chunk = data_.subspan(position_, count);
  std::vector<std::byte> result(chunk.begin(), chunk.end());
  position_ += count;
  return result;
}

std::string Reader::read_string(std::size_t max_bytes) {
  const auto bytes = read_bytes(max_bytes);
  std::string result;
  result.reserve(bytes.size());
  for (const std::byte b : bytes) {
    result.push_back(static_cast<char>(std::to_integer<unsigned char>(b)));
  }
  return result;
}

}  // namespace fuzzkit
