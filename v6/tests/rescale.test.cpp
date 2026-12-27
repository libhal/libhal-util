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
using hal::rescale;
using hal::scale;

// Integers: an ADC reading onto a servo pulse
static_assert(rescale(scale{ 0, 0, 4095 }, { 1000, 2000 }) == 1000);
static_assert(rescale(scale{ 4095, 0, 4095 }, { 1000, 2000 }) == 2000);
static_assert(rescale(scale{ 2048, 0, 4095 }, { 1000, 2000 }) == 1500);
// Rounds to the nearest: 1 of 3 onto 0 to 10 is 3.33, 2 of 3 is 6.67
static_assert(rescale(scale{ 1, 3 }, { 0, 10 }) == 3);
static_assert(rescale(scale{ 2, 3 }, { 0, 10 }) == 7);
// Clamped to the scale, so always within the range
static_assert(rescale(scale{ 5000, 0, 4095 }, { 1000, 2000 }) == 2000);
static_assert(rescale(scale{ 10, 100, 200 }, { 1000, 2000 }) == 1000);

// A reversed range flips the direction, at both ends and the middle
static_assert(rescale(scale{ 0, 100 }, { 100, 0 }) == 100);
static_assert(rescale(scale{ 100, 100 }, { 100, 0 }) == 0);
static_assert(rescale(scale{ 25, 100 }, { 100, 0 }) == 75);
static_assert(rescale(scale{ 50, 100 }, { 100, 0 }) == 50);
static_assert(rescale(scale{ 250, 100 }, { 100, 0 }) == 0);
static_assert(rescale(scale{ 1, 3 }, { 10, 0 }) == 7);

// Into another type, named
static_assert(rescale<hal::i16>(scale{ 0, 4095 }, { -90, 90 }) == -90);
static_assert(rescale<hal::i16>(scale{ 4095, 4095 }, { -90, 90 }) == 90);
static_assert(rescale<hal::i16>(scale{ 2048, 4095 }, { -90, 90 }) == 0);
static_assert(rescale<hal::i16>(scale{ 0, 4095 }, { 90, -90 }) == 90);
static_assert(rescale<hal::u8>(scale{ 50, 100 }, { 0, 255 }) == 128);
// Signed and 32-bit scales, including bounds that wrap when cast
static_assert(rescale(scale<hal::i16>{ 0, -100, 100 }, { -1000, 1000 }) == 0);
static_assert(rescale(scale<hal::i16>{ -32'768, -32'768, 32'767 },
                      { -32'768, 32'767 }) == -32'768);
static_assert(rescale(scale<hal::i16>{ 32'767, -32'768, 32'767 },
                      { 32'767, -32'768 }) == -32'768);
static_assert(rescale(scale<hal::u32>{ 1'000'000, 4'000'000 }, { 0, 1'000 }) ==
              250);
static_assert(rescale(scale<hal::u32>{ 4'294'967'295U, 4'294'967'295U },
                      { 0, 4'294'967'295U }) == 4'294'967'295U);
static_assert(rescale(scale<hal::i32>{ -1, -3, 1 }, { 0, 100 }) == 50);

// Mixed integers and floats
// 1.5 of 3.0 onto 0 to 4095 is exactly 2047.5, which rounds away from zero
static_assert(rescale<hal::u16>(scale<float>{ 1.5f, 0.0f, 3.0f },
                                { 0, 4095 }) == 2048);
static_assert(rescale<hal::i16>(scale<float>{ 1.5f, 0.0f, 3.0f },
                                { 0, -4095 }) == -2048);
static_assert(rescale<float>(scale{ 2048, 0, 4096 }, { 0.0f, 1.0f }) == 0.5f);

// A scale that isn't increasing gives the start of the range
static_assert(rescale(scale{ 5, 5, 5 }, { 1, 2 }) == 1);
static_assert(rescale(scale{ 5, 10, 0 }, { 1, 2 }) == 1);
// A range with one end point gives that point
static_assert(rescale(scale{ 3, 10 }, { 7, 7 }) == 7);

// The result type defaults to the scale's
static_assert(
  std::is_same_v<decltype(rescale(scale{ 1, 2 }, { 0, 10 })), hal::u16>);
static_assert(
  std::is_same_v<decltype(rescale<hal::i16>(scale{ 1, 2 }, { 0, 10 })),
                 hal::i16>);

// Percentages: 0%, 100%, and the two values nearest to the middle
static_assert(rescale(hal::upercent16(0), { 1000, 2000 }) == 1000);
static_assert(rescale(hal::upercent16(65'535), { 1000, 2000 }) == 2000);
static_assert(rescale(hal::upercent16(32'767), { 0, 270 }) == 135);
static_assert(rescale(hal::upercent16(32'768), { 0, 270 }) == 135);
// The full range gives back the value
static_assert(rescale(hal::upercent16(12'345), { 0, 65'535 }) == 12'345);
// Reversed, and into another type
static_assert(rescale(hal::upercent16(0.25f), { 100, 0 }) == 75);
static_assert(rescale<hal::i16>(hal::upercent16(0), { -90, 90 }) == -90);
static_assert(rescale<hal::i16>(hal::upercent16(65'535), { -90, 90 }) == 90);
static_assert(rescale<float>(hal::upercent16(65'535), { 0.0f, 3.3f }) == 3.3f);
// 8 and 32-bit percentages
static_assert(rescale(hal::upercent8(255), { 10, 20 }) == 20);
static_assert(rescale(hal::upercent32(0.5f), { 0, 3'300'000 }) == 1'650'000);
// The same result as a scale that ends at 65,535
static_assert(rescale(hal::upercent16(54'321), { 0, 6'600 }) ==
              rescale(scale{ 54'321, 65'535 }, { 0, 6'600 }));
static_assert(
  std::is_same_v<decltype(rescale(hal::upercent16(0), { 0, 10 })), hal::u16>);

// 64-bit integers don't compile, as the range or the percentage
template<class Out, class From>
concept can_rescale =
  requires(From p_from) { rescale<Out>(p_from, { Out(0), Out(1) }); };
static_assert(can_rescale<hal::u32, scale<hal::u16>>);
static_assert(can_rescale<double, scale<hal::u16>>);
static_assert(not can_rescale<hal::u64, scale<hal::u16>>);
static_assert(can_rescale<hal::u32, hal::upercent16>);
static_assert(can_rescale<double, hal::upercent16>);
static_assert(not can_rescale<hal::i64, hal::upercent16>);
static_assert(not can_rescale<hal::u16, hal::upercent<hal::u64>>);

void rescale_test()
{
  using namespace boost::ut;

  "hal::rescale() with floating point"_test = []() {
    "standard usage"_test = []() {
      expect(that % 50.0 ==
             rescale(scale<double>{ 5.0, 0.0, 10.0 }, { 0.0, 100.0 }));
      expect(that % 0.0 ==
             rescale(scale<double>{ 5.0, 0.0, 10.0 }, { -100.0, 100.0 }));
      expect(that % 50.0 ==
             rescale(scale<double>{ -5.0, -10.0, 0.0 }, { 0.0, 100.0 }));
      expect(that % 25.0 ==
             rescale(scale<double>{ -75.0, -100.0, 0.0 }, { 0.0, 100.0 }));
      expect(that % -175.0 ==
             rescale(scale<double>{ -75.0, -100.0, 0.0 }, { -200.0, -100.0 }));
      expect(that % 10.0 ==
             rescale(scale<double>{ 0.0, -10.0, 10.0 }, { 10.0, 10.0 }));
      expect(that % 0.0 ==
             rescale(scale<double>{ 0.0, -1.0, 1.0 }, { -1.0, 1.0 }));
    };

    "reversed"_test = []() {
      expect(that % 75.0 ==
             rescale(scale<double>{ 2.5, 0.0, 10.0 }, { 100.0, 0.0 }));
      expect(that % 100.0 ==
             rescale(scale<double>{ -1.0, 0.0, 10.0 }, { 100.0, 0.0 }));
    };

    "boundaries"_test = []() {
      constexpr auto min = double{ std::numeric_limits<std::int32_t>::min() };
      constexpr auto max = double{ std::numeric_limits<std::int32_t>::max() };

      expect(hal::equals(
        0.0, rescale(scale<double>{ 0.0, min, max }, { min, max })));
      expect(hal::equals(
        0.5, rescale(scale<double>{ 0.0, min, max }, { 0.0, 1.0 })));
      expect(hal::equals(
        max, rescale(scale<double>{ 1338.0, 1337.0, 1338.0 }, { min, max })));
      expect(hal::equals(
        min, rescale(scale<double>{ 1337.0, 1337.0, 1338.0 }, { min, max })));
    };

    "NaN gives the start of the range"_test = []() {
      // Setup
      float volatile nan = std::numeric_limits<float>::quiet_NaN();

      // Exercise + Verify
      expect(that % 3.0f ==
             rescale(scale<float>{ nan, 0.0f, 1.0f }, { 3.0f, 9.0f }));
      expect(that % 7 ==
             rescale<hal::u16>(scale<float>{ nan, 0.0f, 1.0f }, { 7, 9 }));
    };
  };

  "hal::rescale() with a percentage at run time"_test = []() {
    // Setup
    hal::u16 volatile reading = 0x8000;

    // Exercise
    auto const degrees = rescale(hal::upercent16(reading), { 0, 270 });
    auto const reversed = rescale(hal::upercent16(reading), { 270, 0 });

    // Verify
    expect(that % 135 == degrees);
    expect(that % 135 == reversed);
  };

  "hal::rescale() with integers at run time"_test = []() {
    // Setup
    hal::u16 volatile value = 1024;
    hal::u16 volatile upper = 4095;

    // Exercise
    auto const pulse = rescale(scale{ value, upper }, { 1000, 2000 });
    auto const reversed = rescale(scale{ value, upper }, { 2000, 1000 });

    // Verify
    expect(that % 1250 == pulse);
    expect(that % 1750 == reversed);
  };
}
}  // namespace

int main()
{
  rescale_test();
}
