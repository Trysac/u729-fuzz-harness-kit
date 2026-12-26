#include <catch2/catch_test_macros.hpp>
#include <catch2/generators/catch_generators.hpp>
#include <catch2/matchers/catch_matchers_exception.hpp>
#include <cstddef>
#include <sstream>
#include <string>
#include <vector>

#include "fuzzkit/dictionary.hpp"

using fuzzkit::DictionaryError;

TEST_CASE("encode_token quotes string and escapes double quote", "[dictionary]") {
  const std::string token = "a\"b";
  const auto line = fuzzkit::encode_token(token);
  CHECK(line == R"("a\"b")");
}

TEST_CASE("encode_token outputs hex for byte 0x01", "[dictionary]") {
  const std::string token(1, static_cast<char>(0x01));
  const auto line = fuzzkit::encode_token(token);
  CHECK(line == R"("\x01")");
}

TEST_CASE("decode_line returns original tokens", "[dictionary]") {
  const auto bytes1 = fuzzkit::decode_line(R"("a\"b")", 0);
  REQUIRE(bytes1.size() == 3);
  CHECK(bytes1.at(0) == std::byte{'a'});
  CHECK(bytes1.at(1) == std::byte{'"'});
  CHECK(bytes1.at(2) == std::byte{'b'});

  const auto bytes2 = fuzzkit::decode_line(R"("\x01")", 1);
  REQUIRE(bytes2.size() == 1);
  CHECK(bytes2.at(0) == std::byte{0x01});
}

TEST_CASE("decode_line throws on line without quotes", "[dictionary]") {
  CHECK_THROWS_AS(fuzzkit::decode_line("not a token", 3), DictionaryError);
  try {
    (void)fuzzkit::decode_line("not a token", 3);
    FAIL("expected exception");
  } catch (const DictionaryError& e) {
    CHECK(e.line_number() == 3);
  }
}

TEST_CASE("decode_line rejects invalid hex token", "[dictionary]") {
  CHECK_THROWS_AS(fuzzkit::decode_line(R"("\x0")", 2), DictionaryError);
  CHECK_THROWS_AS(fuzzkit::decode_line(R"("\xGG")", 2), DictionaryError);
  CHECK_THROWS_AS(fuzzkit::decode_line(R"(\x01)", 2), DictionaryError);
}

TEST_CASE("decode_line rejects malformed quoted lines", "[dictionary]") {
  const auto* const line = GENERATE("", "  ", R"(")", R"("open)", R"("a"b")", R"("end\")", R"("\n")", R"(word "a")");
  CHECK_THROWS_AS(fuzzkit::decode_line(line, 0), DictionaryError);
}

TEST_CASE("decode_line ignores the entry name and trailing white space", "[dictionary]") {
  const std::vector<std::byte> expected = {std::byte{'G'}, std::byte{'I'}, std::byte{'F'}};
  CHECK(fuzzkit::decode_line("magic=\"GIF\" \r", 0) == expected);
}

TEST_CASE("every byte value survives a write and a read in one token", "[dictionary]") {
  std::string token;
  std::vector<std::byte> expected;
  for (int value = 0; value < 256; ++value) {
    token += static_cast<char>(static_cast<unsigned char>(value));
    expected.push_back(static_cast<std::byte>(value));
  }
  CHECK(fuzzkit::decode_line(fuzzkit::encode_token(token), 0) == expected);
}

TEST_CASE("parse_dictionary reads multiple lines", "[dictionary]") {
  std::istringstream input("# words\n\"hello\"\n\n\"\\x41\\x42\"\n");
  const auto tokens = fuzzkit::parse_dictionary(input);
  REQUIRE(tokens.size() == 2);
  CHECK(tokens.at(0).size() == 5);
  CHECK(tokens.at(1).size() == 2);
}

TEST_CASE("parse_dictionary counts skipped lines when it reports an error", "[dictionary]") {
  std::istringstream input("# words\n\nbroken\n");
  try {
    (void)fuzzkit::parse_dictionary(input);
    FAIL("expected exception");
  } catch (const DictionaryError& e) {
    CHECK(e.line_number() == 2);
  }
}
