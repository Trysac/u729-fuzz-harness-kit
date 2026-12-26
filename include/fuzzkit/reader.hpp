/// @file
/// @brief Typed input reader for fuzzing.
#pragma once

#include <cstddef>
#include <cstdint>
#include <iterator>
#include <span>
#include <stdexcept>
#include <string>
#include <type_traits>
#include <vector>

namespace fuzzkit {

/// @brief Reads bytes sequentially, providing little-endian typed reads and bounded chunks.
class Reader {
 public:
  /// @brief Constructs a reader over raw bytes.
  /// @param data The input buffer; must remain valid for the reader's lifetime.
  explicit Reader(std::span<const std::byte> data);

  /// @brief Constructs a reader over a string's bytes.
  /// @param data The input string; must remain valid for the reader's lifetime.
  explicit Reader(std::string_view data);

  /// @brief Copies a reader (shares the same underlying buffer).
  Reader(const Reader&) = default;
  /// @brief Assigns from another reader.
  /// @return Reference to this reader.
  Reader& operator=(const Reader&) = default;
  /// @brief Moves a reader.
  Reader(Reader&&) = default;
  /// @brief Move-assigns from another reader.
  /// @return Reference to this reader.
  Reader& operator=(Reader&&) = default;
  /// @brief Destroys the reader.
  ~Reader() = default;

  /// @brief Reads an integral value in little-endian order.
  /// @tparam T Integral type.
  /// @return The value; 0 if insufficient bytes remain.
  /// @details If not enough bytes remain, sets exhausted() to true and does not advance.
  template <typename T>
    requires std::is_integral_v<T>
  [[nodiscard]] T read() {
    constexpr std::size_t size = sizeof(T);
    if (position_ + size > data_.size()) {
      exhausted_ = true;
      return T{};
    }
    std::uint64_t value = 0;
    const std::span<const std::byte> chunk = data_.subspan(position_, size);
    std::size_t shift = 0;
    for (const std::byte byte : chunk) {
      value |= static_cast<std::uint64_t>(std::to_integer<unsigned char>(byte)) << shift;
      shift += 8;
    }
    position_ += size;
    return static_cast<T>(value);
  }

  /// @brief Reads at most @p max_bytes bytes.
  /// @param max_bytes Maximum number of bytes to consume.
  /// @return Consumed bytes (could be empty if none remain).
  [[nodiscard]] std::vector<std::byte> read_bytes(std::size_t max_bytes);

  /// @brief Reads at most @p max_bytes bytes and returns them as a string.
  /// @param max_bytes Maximum string length.
  /// @return Consumed bytes as a string.
  [[nodiscard]] std::string read_string(std::size_t max_bytes);

  /// @brief Picks an element from a container using remaining input as an index.
  /// @param container Non-empty container.
  /// @return Reference to the chosen element.
  /// @throws std::invalid_argument if the container is empty.
  template <typename Container>
  [[nodiscard]] const Container::value_type& pick(const Container& container) {
    if (container.empty()) {
      throw std::invalid_argument("cannot pick from an empty container");
    }
    const std::size_t index = read<std::size_t>() % container.size();
    auto it = container.begin();
    std::advance(it, static_cast<std::ptrdiff_t>(index));
    return *it;
  }

  /// @brief Whether all input has been consumed (or an attempted read past the end occurred).
  /// @return True once an attempted read past the end has occurred.
  [[nodiscard]] bool exhausted() const noexcept { return exhausted_; }

  /// @brief Number of unconsumed bytes.
  /// @return The count of bytes not yet consumed.
  [[nodiscard]] std::size_t remaining() const noexcept { return data_.size() - position_; }

 private:
  std::span<const std::byte> data_;
  std::size_t position_ = 0;
  bool exhausted_ = false;
};

}  // namespace fuzzkit
