// Copyright 2024 - 2025 Khalil Estell and the libhal contributors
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

void multiply_test()
{
  using namespace boost::ut;

  "hal::multiply()"_test = [] {
    "Zero"_test = [] { expect(that % 0 == hal::multiply(0, 0).value()); };
    "One"_test = [] { expect(that % 1 == hal::multiply(1, 1).value()); };
    "Boundaries"_test = [] {
      expect(that % 4294967295UL == hal::multiply(1UL, 4294967295UL).value());
      expect(that % -2147483647L == hal::multiply(-1LL, 2147483647LL).value());
      expect(that % 2147483648L == hal::multiply(-1LL, -2147483648LL).value());
    };
    "Exceptions"_test = [] {
      expect(!hal::multiply(hal::u32{ 5U }, hal::u32{ 4294967295U }));
      expect(!hal::multiply(hal::u32{ 4L }, hal::u32{ 1073741824L }));
    };
    "Standard Usage"_test = [] {
      expect(that % 75 == hal::multiply(15, 5).value());
      expect(that % -100 == hal::multiply(-10, 10).value());
      expect(that % -4 == hal::multiply(2, -2).value());
      expect(that % -1016379 == hal::multiply(-17, 59787).value());
    };
  };
}

void distance_test()
{
  using namespace boost::ut;

  "hal::distance()"_test = [] {
    "Zero"_test = [] { expect(that % 0 == hal::distance(0, 0)); };
    "One"_test = [] { expect(that % 1 == hal::distance(0, 1)); };
    "Boundaries"_test = [] {
      expect(
        that % hal::u32{ 4294967294UL } ==
        hal::distance(hal::u32{ 1UL }, std::numeric_limits<hal::u32>::max()));
      expect(that % hal::u32{ 4294967295UL } ==
             hal::distance(std::numeric_limits<std::int32_t>::min(),
                           std::numeric_limits<std::int32_t>::max()));
    };
    "Standard Usage"_test = [] {
      expect(that % 10 == hal::distance(15, 5));
      expect(that % 20 == hal::distance(-10, 10));
      expect(that % 4 == hal::distance(2, -2));
      expect(that % 59804 == hal::distance(-17, 59787));
      expect(that % 221200 == hal::distance(222323, 1123));
    };
  };
}

void equals_test()
{
  using namespace boost::ut;

  "hal::equals()"_test = [] {
    "zero"_test = [] { expect(hal::equals(0.0f, (0.1f - 0.1f), 0.000001f)); };
    "one"_test = [] { expect(hal::equals(1.0f, (0.5f + 0.5f), 0.000001f)); };
    "boundaries"_test = [] {
      expect(hal::equals(std::numeric_limits<float>::max(),
                         std::numeric_limits<float>::max(),
                         0.000001f));
    };
    "standard"_test = [] {
      expect(hal::equals(0.3f, (0.15f + 0.15f), 0.000001f));
    };
    "standard double"_test = [] {
      expect(hal::equals(0.3, (0.15 + 0.15), 0.000001f));
    };
    "standard default epsilon"_test = [] {
      expect(hal::equals(0.3f, (0.15f + 0.15f)));
    };
    "standard default epsilon not equal"_test = [] {
      expect(false == hal::equals(0.3f, 0.4f));
    };
    "standard not equal"_test = [] {
      expect(false == hal::equals(0.3f, 0.4f, 0.000001f));
    };
    "standard not equal"_test = [] {
      expect(false == hal::equals(0.3001f, 0.3002f, 0.000001f));
    };
  };
}

void divide_test()
{
  using namespace boost::ut;
  using hal::rounding;

  "hal::divide()"_test = [] {
    "Exact division doesn't round"_test = [] {
      expect(that % 4U ==
             hal::divide<rounding::floor, hal::u32>({ .num = 12U, .den = 3U }));
      expect(that % 4U ==
             hal::divide<rounding::ceil, hal::u32>({ .num = 12U, .den = 3U }));
      expect(that % 4U ==
             hal::divide<rounding::round, hal::u32>({ .num = 12U, .den = 3U }));
      expect(that % -4 ==
             hal::divide<rounding::ceil, hal::i32>({ .num = 12, .den = -3 }));
      expect(that % 0 ==
             hal::divide<rounding::floor, hal::i32>({ .num = 0, .den = -3 }));
    };

    "floor rounds toward negative infinity"_test = [] {
      expect(that % 3 ==
             hal::divide<rounding::floor, hal::i32>({ .num = 7, .den = 2 }));
      expect(that % -4 ==
             hal::divide<rounding::floor, hal::i32>({ .num = -7, .den = 2 }));
      expect(that % -4 ==
             hal::divide<rounding::floor, hal::i32>({ .num = 7, .den = -2 }));
      expect(that % 3 ==
             hal::divide<rounding::floor, hal::i32>({ .num = -7, .den = -2 }));
      expect(that % 0U ==
             hal::divide<rounding::floor, hal::u32>({ .num = 3U, .den = 4U }));
    };

    "ceil rounds toward positive infinity"_test = [] {
      expect(that % 4 ==
             hal::divide<rounding::ceil, hal::i32>({ .num = 7, .den = 2 }));
      expect(that % -3 ==
             hal::divide<rounding::ceil, hal::i32>({ .num = -7, .den = 2 }));
      expect(that % -3 ==
             hal::divide<rounding::ceil, hal::i32>({ .num = 7, .den = -2 }));
      expect(that % 4 ==
             hal::divide<rounding::ceil, hal::i32>({ .num = -7, .den = -2 }));
      expect(that % 4U ==
             hal::divide<rounding::ceil, hal::u32>({ .num = 10U, .den = 3U }));
      expect(that % 1U ==
             hal::divide<rounding::ceil, hal::u32>({ .num = 1U, .den = 7U }));
    };

    "round goes to the nearest integer"_test = [] {
      expect(that % 2 ==
             hal::divide<rounding::round, hal::i32>({ .num = 7, .den = 3 }));
      expect(that % 3 ==
             hal::divide<rounding::round, hal::i32>({ .num = 8, .den = 3 }));
      expect(that % 1 ==
             hal::divide<rounding::round, hal::i32>({ .num = 10, .den = 7 }));
      expect(that % 1 ==
             hal::divide<rounding::round, hal::i32>({ .num = 3, .den = 4 }));
      expect(that % 0 ==
             hal::divide<rounding::round, hal::i32>({ .num = 1, .den = 3 }));
      expect(that % -2 ==
             hal::divide<rounding::round, hal::i32>({ .num = -7, .den = 3 }));
      expect(that % -2 ==
             hal::divide<rounding::round, hal::i32>({ .num = 7, .den = -3 }));
    };

    "round takes a half to the even neighbor"_test = [] {
      expect(that % 0 ==
             hal::divide<rounding::round, hal::i32>({ .num = 1, .den = 2 }));
      expect(that % 2 ==
             hal::divide<rounding::round, hal::i32>({ .num = 3, .den = 2 }));
      expect(that % 2 ==
             hal::divide<rounding::round, hal::i32>({ .num = 5, .den = 2 }));
      expect(that % 4 ==
             hal::divide<rounding::round, hal::i32>({ .num = 7, .den = 2 }));
      expect(that % -2 ==
             hal::divide<rounding::round, hal::i32>({ .num = -5, .den = 2 }));
      expect(that % -2 ==
             hal::divide<rounding::round, hal::i32>({ .num = 5, .den = -2 }));
      expect(that % 2 ==
             hal::divide<rounding::round, hal::i32>({ .num = -5, .den = -2 }));
      expect(that % -4 ==
             hal::divide<rounding::round, hal::i32>({ .num = -7, .den = 2 }));
      expect(that % 2U ==
             hal::divide<rounding::round, hal::u32>({ .num = 10U, .den = 4U }));
      expect(that % 4U ==
             hal::divide<rounding::round, hal::u32>({ .num = 14U, .den = 4U }));
    };

    "Doesn't overflow at the limits"_test = [] {
      constexpr auto max32 = std::numeric_limits<hal::u32>::max();
      constexpr auto max64 = std::numeric_limits<hal::u64>::max();
      constexpr auto min32 = std::numeric_limits<hal::i32>::min();
      constexpr auto max_signed = std::numeric_limits<hal::i32>::max();
      expect(that % 0x8000'0000U == hal::divide<rounding::ceil, hal::u32>(
                                      { .num = max32, .den = 2U }));
      expect(that % 1U == hal::divide<rounding::ceil, hal::u32>(
                            { .num = max32, .den = max32 }));
      expect(that % 0x8000'0000U == hal::divide<rounding::round, hal::u32>(
                                      { .num = max32, .den = 2U }));
      expect(
        that % 0x8000'0000'0000'0000ULL ==
        hal::divide<rounding::ceil, hal::u64>({ .num = max64, .den = 2U }));
      expect(that % 1 == hal::divide<rounding::round, hal::i32>(
                           { .num = min32, .den = min32 }));
      expect(that % min32 == hal::divide<rounding::floor, hal::i32>(
                               { .num = min32, .den = 1 }));
      expect(that % -1 == hal::divide<rounding::round, hal::i32>(
                            { .num = max_signed, .den = min32 }));
      expect(that % 0 == hal::divide<rounding::ceil, hal::i32>(
                           { .num = max_signed, .den = min32 }));
    };

    "ceil of zero is zero"_test = [] {
      expect(that % 0U ==
             hal::divide<rounding::ceil, hal::u32>({ .num = 0U, .den = 3U }));
      expect(that % 0ULL ==
             hal::divide<rounding::ceil, hal::u64>({ .num = 0U, .den = 3U }));
      expect(that % hal::u8{ 0 } ==
             hal::divide<rounding::ceil, hal::u8>({ .num = 0, .den = 3 }));
      static_assert(
        hal::divide<rounding::ceil, hal::u32>({ .num = 0U, .den = 3U }) == 0U);
    };

    "Works for a narrow type"_test = [] {
      expect(that % hal::u8{ 128 } ==
             hal::divide<rounding::ceil, hal::u8>({ .num = 255, .den = 2 }));
    };

    "Takes a narrower operand"_test = [] {
      hal::u64 const cycles = 0x1'0000'0001;
      hal::u32 const max_count = 0x0100'0000;
      expect(that % 257ULL == hal::divide<rounding::ceil, hal::u64>(
                                { .num = cycles, .den = max_count }));
    };

    "A denominator of 0 divides by 1"_test = [] {
      // A variable, so the call isn't a constant expression, where a
      // denominator of 0 is a compile error.
      hal::u32 zero = 0;
      expect(that % 7U ==
             hal::divide<rounding::ceil, hal::u32>({ .num = 7U, .den = zero }));
      hal::i32 signed_zero = 0;
      expect(that % -7 == hal::divide<rounding::floor, hal::i32>(
                            { .num = -7, .den = signed_zero }));
    };

    "Is usable in constant expressions"_test = [] {
      static_assert(
        hal::divide<rounding::ceil, hal::u32>({ .num = 10U, .den = 3U }) == 4U);
      static_assert(
        hal::divide<rounding::floor, hal::i32>({ .num = -7, .den = 2 }) == -4);
      static_assert(
        hal::divide<rounding::round, hal::i32>({ .num = -5, .den = 2 }) == -2);
    };
  };
}

/// Values that stress a divide: the ends of the type, around zero, and
/// around multiples of the denominator
template<std::integral T, auto Denominator>
std::vector<T> edge_values()
{
  constexpr auto denominator = static_cast<T>(Denominator);
  std::vector<T> values{ std::numeric_limits<T>::min(),
                         static_cast<T>(std::numeric_limits<T>::min() + 1),
                         std::numeric_limits<T>::max(),
                         static_cast<T>(std::numeric_limits<T>::max() - 1),
                         0,
                         1,
                         denominator,
                         static_cast<T>(denominator - 1),
                         static_cast<T>(denominator + 1),
                         static_cast<T>(denominator / 2),
                         static_cast<T>((denominator / 2) + 1) };
  if constexpr (std::is_signed_v<T>) {
    values.push_back(-1);
    values.push_back(static_cast<T>(-denominator));
    values.push_back(static_cast<T>(-(denominator / 2)));
    values.push_back(static_cast<T>(-((denominator / 2) + 1)));
  }
  if constexpr (sizeof(T) == sizeof(hal::u64)) {
    // Around 2^32, where a numerator stops fitting in 32 bits
    constexpr auto boundary = static_cast<T>(hal::u64{ 1 } << 32U);
    for (int offset = -2; offset <= 2; offset++) {
      auto const value = static_cast<T>(boundary + static_cast<T>(offset));
      values.push_back(value);
      if constexpr (std::is_signed_v<T>) {
        values.push_back(static_cast<T>(-value));
      }
    }
  }
  // Four denominators wide, where the remainder matters most
  constexpr T small_range = (denominator <= (std::numeric_limits<T>::max() / 4))
                              ? static_cast<T>(denominator * 4)
                              : std::numeric_limits<T>::max();
  // Pseudo-random values across the whole range (64-bit LCG, Knuth's MMIX)
  hal::u64 state = 0x2545'F491'4F6C'DD1D;
  for (int i = 0; i < 20'000; i++) {
    state = (state * 6'364'136'223'846'793'005U) + 1'442'695'040'888'963'407U;
    values.push_back(static_cast<T>(state));
    values.push_back(static_cast<T>(static_cast<T>(state) % small_range));
    if constexpr (sizeof(T) == sizeof(hal::u64)) {
      // Numerators that fit in 32 bits, as most readings do
      auto const narrow = static_cast<T>(state >> 32U);
      values.push_back(narrow);
      if constexpr (std::is_signed_v<T>) {
        values.push_back(static_cast<T>(-narrow));
      }
    }
  }
  return values;
}

/// Checks the constant divide against the run-time one for every mode
template<std::integral T, auto Denominator>
void matches_runtime_divide()
{
  using namespace boost::ut;
  using hal::rounding;
  constexpr auto denominator = static_cast<T>(Denominator);
  int mismatches = 0;
  for (T const value : edge_values<T, Denominator>()) {
    hal::division<T> const terms{ .num = value, .den = denominator };
    if ((hal::divide<rounding::floor, Denominator>(value) !=
         hal::divide<rounding::floor, T>(terms)) or
        (hal::divide<rounding::ceil, Denominator>(value) !=
         hal::divide<rounding::ceil, T>(terms)) or
        (hal::divide<rounding::round, Denominator>(value) !=
         hal::divide<rounding::round, T>(terms))) {
      mismatches++;
    }
  }
  expect(that % 0 == mismatches) << "denominator" << Denominator;
}

void divide_by_constant_test()
{
  using namespace boost::ut;
  using hal::rounding;

  "hal::divide<Mode, Denominator>()"_test = [] {
    "matches the run-time divide for i64"_test = [] {
      matches_runtime_divide<hal::i64, 1>();
      matches_runtime_divide<hal::i64, 2>();
      matches_runtime_divide<hal::i64, 3>();
      matches_runtime_divide<hal::i64, 7>();
      matches_runtime_divide<hal::i64, 10>();
      matches_runtime_divide<hal::i64, 641>();
      matches_runtime_divide<hal::i64, 10'000>();
      matches_runtime_divide<hal::i64, 1'000'000>();
      matches_runtime_divide<hal::i64, 1'048'576>();
      // Either side of 2^32, where the remainder stops fitting in 32 bits
      matches_runtime_divide<hal::i64, 4'294'967'295>();
      matches_runtime_divide<hal::i64, 4'294'967'297>();
      matches_runtime_divide<hal::i64, 999'999'999'989>();
      matches_runtime_divide<hal::i64, 4'611'686'018'427'387'905>();
      matches_runtime_divide<hal::i64, std::numeric_limits<hal::i64>::max()>();
    };

    "matches the run-time divide for u64"_test = [] {
      matches_runtime_divide<hal::u64, 3U>();
      matches_runtime_divide<hal::u64, 10'000U>();
      matches_runtime_divide<hal::u64, 6'000'000U>();
      matches_runtime_divide<hal::u64, 4'294'967'295U>();
      matches_runtime_divide<hal::u64, (hal::u64{ 1 } << 63U) - 1U>();
    };

    "matches the run-time divide for 32-bit types"_test = [] {
      matches_runtime_divide<hal::i32, 10'000>();
      matches_runtime_divide<hal::u32, 7U>();
    };

    "rounds like the run-time divide"_test = [] {
      // 0.5 rounds to even: 15,000 / 10,000 is 2, 25,000 / 10,000 is 2
      expect(that % 2 ==
             hal::divide<rounding::round, 10'000>(hal::i64{ 15'000 }));
      expect(that % 2 ==
             hal::divide<rounding::round, 10'000>(hal::i64{ 25'000 }));
      expect(that % -2 ==
             hal::divide<rounding::round, 10'000>(hal::i64{ -15'000 }));
      expect(that % -4 == hal::divide<rounding::floor, 2>(hal::i64{ -7 }));
      expect(that % -3 == hal::divide<rounding::ceil, 2>(hal::i64{ -7 }));
    };

    "Is usable in constant expressions"_test = [] {
      static_assert(hal::divide<rounding::round, 10'000>(
                      hal::i64{ 123'456'789'012 }) == 12'345'679);
      static_assert(hal::divide<rounding::floor, 3>(hal::i64{ -10 }) == -4);
      static_assert(hal::divide<rounding::ceil, 7U>(hal::u64{ 50 }) == 8U);
    };
  };
}

}  // namespace

int main()
{
  multiply_test();
  distance_test();
  equals_test();
  divide_test();
  divide_by_constant_test();
}
