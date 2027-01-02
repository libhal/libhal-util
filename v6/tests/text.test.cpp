// Copyright 2026 Khalil Estell and the libhal contributors
//
// Licensed under the Apache License, Version 2.0 (the "License");
// you may not use this file except in compliance with the License.
// You may obtain a copy of the License at
//
//      http://www.apache.org/licenses/LICENSE-2.0
//
// Unless required by applicable law or agreed to in writing, software
// distributed under the License is distributed on an "AS IS" BASIS,
// WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
// See the License for the specific language governing permissions and
// limitations under the License.

#include <boost/ut.hpp>

import std;

import hal;
import hal.util;

namespace {
using namespace std::literals;

void read_integer_test()
{
  using namespace boost::ut;

  "[success] read_integer() skips to the integer"_test = []() {
    // Exercise + Verify
    expect(hal::read_integer<int>("42"sv) == 42);
    expect(hal::read_integer<int>("speed: -15 mm/s"sv) == -15);
    expect(hal::read_integer<hal::u8>("+007,"sv) == hal::u8{ 7 });
    expect(hal::read_integer<int>("4.5"sv) == 4);
  };

  "[success] read_integer() reads the limits of each type"_test =
    []<typename T>() {
      // Setup
      auto const lowest = std::to_string(std::numeric_limits<T>::min());
      auto const highest = std::to_string(std::numeric_limits<T>::max());

      // Exercise + Verify
      expect(hal::read_integer<T>(lowest) == std::numeric_limits<T>::min());
      expect(hal::read_integer<T>(highest) == std::numeric_limits<T>::max());
      // Any number of zeros in front
      auto const sign = lowest.starts_with('-') ? "-"s : ""s;
      auto const digits = lowest.substr(sign.size());
      auto const zeros = std::string(40, '0');
      expect(hal::read_integer<T>(sign + zeros + digits) ==
             std::numeric_limits<T>::min());
      expect(hal::read_integer<T>(zeros + highest) ==
             std::numeric_limits<T>::max());
      expect(hal::read_integer<T>(zeros) == T{ 0 });
      // One digit more
      expect(hal::read_integer<T>(highest + "0") == std::nullopt);
    } |
    std::tuple<hal::i8,
               hal::u8,
               hal::i16,
               hal::u16,
               hal::i32,
               hal::u32,
               hal::i64,
               hal::u64>{};

  "[success] read_integer() knows which integers fit"_test = []<typename T>() {
    // Setup
    int wrong = 0;

    // Exercise
    for (int value = -1000; value <= 1000; value++) {
      auto const result = hal::read_integer<T>(std::to_string(value));
      auto const expected = std::in_range<T>(value)
                              ? std::optional<T>(static_cast<T>(value))
                              : std::nullopt;
      if (result != expected) {
        wrong++;
      }
    }

    // Verify
    expect(that % 0 == wrong);
  } | std::tuple<hal::i8, hal::u8>{};

  "[failure] read_integer() rejects an integer that doesn't fit"_test = []() {
    // Exercise + Verify
    expect(hal::read_integer<hal::u8>("256"sv) == std::nullopt);
    expect(hal::read_integer<hal::i8>("-129"sv) == std::nullopt);
    expect(hal::read_integer<hal::u32>("-1"sv) == std::nullopt);
  };

  "[failure] read_integer() rejects text that isn't an integer"_test = []() {
    // Exercise + Verify
    expect(hal::read_integer<int>(""sv) == std::nullopt);
    expect(hal::read_integer<int>("ERROR"sv) == std::nullopt);
    expect(hal::read_integer<int>("-"sv) == std::nullopt);
    expect(hal::read_integer<int>("- 42"sv) == std::nullopt);
  };

  "[success] read_integer() continues after the last one"_test = []() {
    // Setup
    std::istringstream stream("12-34,x,99999999999999999999,-3;");
    auto const chars = std::ranges::subrange(
      std::istreambuf_iterator<char>(stream), std::istreambuf_iterator<char>());

    // Exercise
    auto const first = hal::read_integer<int>(chars);
    auto const second = hal::read_integer<int>(chars);
    auto const too_long = hal::read_integer<int>(chars);
    auto const last = hal::read_integer<int>(chars);

    // Verify
    expect(first == 12);
    expect(second == -34);
    expect(too_long == std::nullopt);
    expect(last == -3);
  };
}

void read_until_test()
{
  using namespace boost::ut;

  "[success] read_until() returns the text before the ending"_test = []() {
    // Setup
    std::array<char, 16> buffer{};

    // Exercise + Verify
    expect(hal::read_until("speed:42"sv, ":", buffer) == "speed"sv);
    expect(hal::read_until("ready\r\nOK\r\n"sv, "\r\nOK", buffer) == "ready"sv);
    expect(hal::read_until(":42"sv, ":", buffer) == ""sv);
    expect(hal::read_until("42"sv, "", buffer) == ""sv);
  };

  "[success] read_until() finds an ending after part of itself"_test = []() {
    // Setup
    std::array<char, 16> buffer{};

    // Exercise + Verify
    expect(hal::read_until("\r\r\nOK"sv, "\r\nOK", buffer) == "\r"sv);
    expect(hal::read_until("aaab"sv, "aab", buffer) == "a"sv);
    expect(hal::read_until("ababac"sv, "abac", buffer) == "ab"sv);
  };

  "[success] read_until() stops at the first ending in any text"_test = []() {
    // Setup
    // Every text and ending of 'a' and 'b', up to 8 and 4 characters long
    auto const make = [](hal::usize p_length, unsigned p_bits) {
      std::string text;
      for (hal::usize i = 0; i < p_length; i++) {
        text += ((p_bits >> i) & 1U) != 0U ? 'b' : 'a';
      }
      return text;
    };
    std::array<char, 8> buffer{};
    int wrong = 0;

    // Exercise
    for (hal::usize size = 1; size <= 4; size++) {
      for (unsigned ending_bits = 0; ending_bits < (1U << size);
           ending_bits++) {
        auto const ending = make(size, ending_bits);
        for (unsigned bits = 0; bits < (1U << 8U); bits++) {
          auto const text = make(8, bits);
          auto const found = hal::read_until(text, ending, buffer);
          auto const position = text.find(ending);
          auto const expected = position == std::string::npos
                                  ? std::optional<std::string_view>{}
                                  : std::string_view(text).substr(0, position);
          if (found != expected) {
            wrong++;
          }
        }
      }
    }

    // Verify
    expect(that % 0 == wrong);
  };

  "[success] read_until() fills the whole buffer"_test = []() {
    // Setup
    std::array<char, 4> buffer{};

    // Exercise + Verify
    expect(hal::read_until("abc:"sv, ":", buffer) == "abc"sv);
  };

  "[failure] read_until() runs out of room or characters"_test = []() {
    // Setup
    std::array<char, 4> buffer{};

    // Exercise + Verify
    expect(hal::read_until("abcd:"sv, ":", buffer) == std::nullopt);
    expect(hal::read_until("abc"sv, ":", buffer) == std::nullopt);
    expect(hal::read_until("abc:"sv, ":", {}) == std::nullopt);
  };

  "[success] read_until() leaves the rest for the next read"_test = []() {
    // Setup
    std::istringstream stream("turn:-15}");
    auto const chars = std::ranges::subrange(
      std::istreambuf_iterator<char>(stream), std::istreambuf_iterator<char>());
    std::array<char, 16> buffer{};

    // Exercise
    auto const name = hal::read_until(chars, ":", buffer);
    auto const value = hal::read_integer<int>(chars);

    // Verify
    expect(name == "turn"sv);
    expect(value == -15);
  };
}
}  // namespace

int main()
{
  read_integer_test();
  read_until_test();
}
