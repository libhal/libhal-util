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
import hal.util;

namespace {
/// A message built in a loop, as a static_assert message would be
consteval hal::inplace_string<32> pins_message()
{
  hal::inplace_string<32> text("pins:");
  for (int const pin : { 6, 7, 15 }) {
    text.append(" PA").append_number(pin);
  }
  return text;
}

// A built message compiles as a static_assert message, with the C++26
// extension warning turned off
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wc++26-extensions"
static_assert(pins_message() == "pins: PA6 PA7 PA15", pins_message());
#pragma GCC diagnostic pop

void inplace_string_test()
{
  using namespace boost::ut;

  "hal::inplace_string"_test = [] {
    "starts empty"_test = [] {
      // Setup + Exercise
      constexpr hal::inplace_string<8> text;

      // Verify
      static_assert(text.empty());
      static_assert(text.size() == 0);
      static_assert(text.capacity() == 8);
      expect(that % '\0' == text.data()[0]);
    };

    "appends text and characters"_test = [] {
      // Setup
      hal::inplace_string<16> text("TIM");

      // Exercise
      text.push_back('3').append(" CH1");

      // Verify
      expect(text == "TIM3 CH1");
      expect(that % 8 == text.size());
      expect(that % '\0' == text.data()[8]);
      expect(not text.truncated());
    };

    "appends numbers in decimal"_test = [] {
      // Setup
      hal::inplace_string<64> text;

      // Exercise
      text.append_number(0)
        .push_back(' ')
        .append_number(-42)
        .push_back(' ')
        .append_number(std::numeric_limits<std::int64_t>::min())
        .push_back(' ')
        .append_number(std::numeric_limits<std::uint64_t>::max());

      // Verify
      expect(text == "0 -42 -9223372036854775808 18446744073709551615");
    };

    "drops text past the capacity"_test = [] {
      // Setup
      hal::inplace_string<5> text("hello");

      // Exercise
      text.append(" world").append_number(123);

      // Verify
      expect(text == "hello");
      expect(text.truncated());
      expect(that % '\0' == text.data()[5]);
    };

    "fills exactly to the capacity without truncating"_test = [] {
      // Setup + Exercise
      hal::inplace_string<4> text("ab");
      text.append_number(12);

      // Verify
      expect(text == "ab12");
      expect(not text.truncated());
    };

    "builds at compile time"_test = [] {
      // Setup + Exercise
      constexpr auto text = pins_message();

      // Verify
      static_assert(text.view() == "pins: PA6 PA7 PA15");
      expect(text == "pins: PA6 PA7 PA15");
    };
  };
}
}  // namespace

int main()
{
  inplace_string_test();
}
