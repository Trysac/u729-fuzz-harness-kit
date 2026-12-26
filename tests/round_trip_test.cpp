#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers_exception.hpp>
#include <string>
#include <vector>

#include "fuzzkit/round_trip.hpp"

TEST_CASE("round_trip calls failure handler on mismatch", "[round_trip]") {
  const int value = 42;
  const auto encode = [](int v) { return std::vector<int>{v}; };
  const auto decode = [](const std::vector<int>& v) { return v.front() + 1; };  // corrupts
  bool called = false;
  std::string message;
  const auto on_failure = [&](std::string_view msg) {
    called = true;
    message = std::string(msg);
  };
  fuzzkit::round_trip(value, encode, decode, on_failure);
  CHECK(called);
  CHECK(message == "round trip mismatch");
}

TEST_CASE("round_trip does not call handler on success", "[round_trip]") {
  const int value = 42;
  const auto encode = [](int v) { return std::vector<int>{v}; };
  const auto decode = [](const std::vector<int>& v) { return v.front(); };
  bool called = false;
  const auto on_failure = [&](std::string_view msg) {
    (void)msg;
    called = true;
  };
  fuzzkit::round_trip(value, encode, decode, on_failure);
  CHECK_FALSE(called);
}
