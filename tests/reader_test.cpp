#include <catch2/catch_test_macros.hpp>
#include <catch2/generators/catch_generators.hpp>
#include <catch2/matchers/catch_matchers_exception.hpp>
#include <cstddef>
#include <cstdint>
#include <sstream>
#include <stdexcept>
#include <string>
#include <vector>

#include "fuzzkit/reader.hpp"

using fuzzkit::Reader;

TEST_CASE("Reader over bytes 01 02 03 04 reads little-endian uint16", "[reader]") {
  const std::string hex = "01 02 03 04";
  std::istringstream stream(hex);
  std::vector<std::byte> data;
  unsigned int value = 0;
  while (stream >> std::hex >> value) {
    data.push_back(static_cast<std::byte>(value));
  }
  REQUIRE(data.size() == 4);
  Reader reader(data);
  CHECK(reader.read<std::uint16_t>() == 0x0201);
  CHECK_FALSE(reader.exhausted());
}

TEST_CASE("Reader returns 0 and sets exhausted on short read", "[reader]") {
  const std::vector<std::byte> data = {std::byte{0x01}};
  Reader reader(data);
  CHECK(reader.read<std::uint32_t>() == 0);
  CHECK(reader.exhausted());
  CHECK(reader.remaining() == 1);  // did not advance
}

TEST_CASE("Reader read_bytes respects max and returns available", "[reader]") {
  const std::vector<std::byte> data = {std::byte{0x01}, std::byte{0x02}, std::byte{0x03}};
  Reader reader(data);
  auto bytes = reader.read_bytes(2);
  REQUIRE(bytes.size() == 2);
  CHECK(bytes.at(0) == std::byte{0x01});
  CHECK(bytes.at(1) == std::byte{0x02});
  CHECK(reader.remaining() == 1);
  bytes = reader.read_bytes(5);
  REQUIRE(bytes.size() == 1);
  CHECK(bytes.at(0) == std::byte{0x03});
  CHECK(reader.remaining() == 0);
  bytes = reader.read_bytes(1);
  CHECK(bytes.empty());
  CHECK(reader.exhausted());
}

TEST_CASE("Reader read_string returns bounded string", "[reader]") {
  const std::string input = "hello";
  Reader reader(input);
  const auto str = reader.read_string(3);
  CHECK(str == "hel");
  CHECK(reader.remaining() == 2);
}

TEST_CASE("Reader pick throws on empty container", "[reader]") {
  const std::vector<std::byte> data = {std::byte{0x01}};
  Reader reader(data);
  const std::vector<int> empty;
  CHECK_THROWS_MATCHES(reader.pick(empty), std::invalid_argument,
                       Catch::Matchers::Message("cannot pick from an empty container"));
}

TEST_CASE("Reader pick selects element by remaining input", "[reader]") {
  const std::vector<std::byte> data = {
      std::byte{0x02}, std::byte{0x00}, std::byte{0x00}, std::byte{0x00},
      std::byte{0x00}, std::byte{0x00}, std::byte{0x00}, std::byte{0x00},
  };
  Reader reader(data);
  const std::vector<int> container = {10, 20, 30};
  const int& chosen = reader.pick(container);
  CHECK(chosen == 30);
}

TEST_CASE("Reader property: never reads out of bounds", "[reader][property]") {
  const auto sizes = GENERATE(0, 1, 2, 3, 7, 8, 15, 16, 100);
  const std::vector<std::byte> data(static_cast<std::size_t>(sizes));
  Reader reader(data);
  // Try reading various types repeatedly until exhausted
  while (!reader.exhausted()) {
    const auto before = reader.remaining();
    (void)reader.read<std::uint8_t>();
    (void)reader.read<std::uint16_t>();
    (void)reader.read<std::uint64_t>();
    const auto after = reader.remaining();
    CHECK(after <= before);
  }
}
