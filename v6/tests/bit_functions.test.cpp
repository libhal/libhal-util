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

import hal.util;

namespace {

void bit_clear_test()
{
  using namespace boost::ut;

  "hal::bit clear() increment (0)"_test = []() {
    hal::bit_value<std::uint32_t> control_register = 0x0;
    expect(that % 0x0000'0000 ==
           control_register.clear<hal::bit_mask::from(0)>().to<std::uint32_t>());
    expect(that % 0x0000'0000 ==
           control_register.clear<hal::bit_mask::from(1)>().to<std::uint32_t>());
    expect(that % 0x0000'0000 ==
           control_register.clear<hal::bit_mask::from(2)>().to<std::uint32_t>());
  };

  "hal::bit clear() increment (1)"_test = []() {
    hal::bit_value<std::uint32_t> control_register = 0x1;
    expect(that % 0x0000'0000 ==
           control_register.clear<hal::bit_mask::from(0)>().to<std::uint32_t>());
    expect(that % 0x0000'0000 ==
           control_register.clear<hal::bit_mask::from(0)>().to<std::uint32_t>());
    expect(that % 0x0000'0000 ==
           control_register.clear<hal::bit_mask::from(0)>().to<std::uint32_t>());
  };

  "hal::bit clear() increment (2)"_test = []() {
    hal::bit_value<std::uint32_t> control_register = 0x2;
    expect(that % 0x0000'0002 ==
           control_register.clear<hal::bit_mask::from(0)>().to<std::uint32_t>());
    expect(that % 0x0000'0000 ==
           control_register.clear<hal::bit_mask::from(1)>().to<std::uint32_t>());
    expect(that % 0x0000'0000 ==
           control_register.clear<hal::bit_mask::from(2)>().to<std::uint32_t>());
  };

  "hal::bit clear() increment (10)"_test = []() {
    hal::bit_value<std::uint32_t> control_register = 0xA;
    expect(that % 0x0000'000A ==
           control_register.clear<hal::bit_mask::from(0)>().to<std::uint32_t>());
    expect(that % 0x0000'0008 ==
           control_register.clear<hal::bit_mask::from(1)>().to<std::uint32_t>());
    expect(that % 0x0000'0008 ==
           control_register.clear<hal::bit_mask::from(2)>().to<std::uint32_t>());
  };

  "hal::bit clear() increment upper half (0x1'FFFF)"_test = []() {
    hal::bit_value<std::uint32_t> control_register = 0x1'FFFF;
    expect(that % 0x0000'FFFF ==
           control_register.clear<hal::bit_mask::from(16)>().to<std::uint32_t>());
    expect(that % 0x0000'FFFF ==
           control_register.clear<hal::bit_mask::from(17)>().to<std::uint32_t>());
    expect(that % 0x0000'FFFF ==
           control_register.clear<hal::bit_mask::from(18)>().to<std::uint32_t>());
  };

  "hal::bit clear() increment lower half (0xFFFF'FFFF)"_test = []() {
    hal::bit_value<std::uint32_t> control_register = 0xFFFF'FFFF;
    expect(that % 0xFFFF'FFFE ==
           control_register.clear<hal::bit_mask::from(0)>().to<std::uint32_t>());
    expect(that % 0xFFFF'FFFC ==
           control_register.clear<hal::bit_mask::from(1)>().to<std::uint32_t>());
    expect(that % 0xFFFF'FFF8 ==
           control_register.clear<hal::bit_mask::from(2)>().to<std::uint32_t>());
  };

  "hal::bit clear() increment upper half (0xFFFF'FFFF)"_test = []() {
    hal::bit_value<std::uint32_t> control_register = 0xFFFF'FFFF;
    expect(that % 0xFFFE'FFFF ==
           control_register.clear<hal::bit_mask::from(16)>().to<std::uint32_t>());
    expect(that % 0xFFFC'FFFF ==
           control_register.clear<hal::bit_mask::from(17)>().to<std::uint32_t>());
    expect(that % 0xFFF8'FFFF ==
           control_register.clear<hal::bit_mask::from(18)>().to<std::uint32_t>());
  };

  "hal::bit clear() multiple bits (0xFFFF'FFFF)"_test = []() {
    hal::bit_value<std::uint32_t> control_register = 0xFFFF'FFFF;
    expect(that % 0xFFFF'FF00 ==
           control_register.clear<hal::bit_mask::from(0, 7)>()
             .to<std::uint32_t>());
    expect(that % 0xFFE1'FF00 ==
           control_register.clear<hal::bit_mask::from(17, 20)>()
             .to<std::uint32_t>());
    expect(that % 0xE001'FF00 ==
           control_register.clear<hal::bit_mask::from(21, 28)>()
             .to<std::uint32_t>());
  };
}

void bit_extract_test()
{
  using namespace boost::ut;

  "hal::bit extract() single input increment(0)"_test = []() {
    std::uint32_t control_register = 0x0123'ABCD;
    constexpr auto extract_mask = hal::bit_mask::from(0);
    auto const extracted = hal::bit_extract<extract_mask>(control_register);
    expect(that % 0x1 == extracted);
  };

  "hal::bit extract() single input increment(4)"_test = []() {
    std::uint32_t control_register = 0x0123'ABCD;
    constexpr auto extract_mask = hal::bit_mask::from(4);
    auto const extracted = hal::bit_extract<extract_mask>(control_register);
    expect(that % 0x0 == extracted);
  };

  "hal::bit extract() single input increment(8)"_test = []() {
    std::uint32_t control_register = 0x0123'ABCD;
    constexpr auto extract_mask = hal::bit_mask::from(8);
    auto const extracted = hal::bit_extract<extract_mask>(control_register);
    expect(that % 0x1 == extracted);
  };

  "hal::bit extract() double input increment(0)"_test = []() {
    std::uint32_t control_register = 0x0123'ABCD;
    constexpr auto extract_mask = hal::bit_mask::from(0, 1);
    auto const extracted = hal::bit_extract<extract_mask>(control_register);
    expect(that % 0x1 == extracted);
  };

  "hal::bit extract() double input increment(4)"_test = []() {
    std::uint32_t control_register = 0x0123'ABCD;
    constexpr auto extract_mask = hal::bit_mask::from(0, 3);
    auto const extracted = hal::bit_extract<extract_mask>(control_register);
    expect(that % 0xD == extracted);
  };

  "hal::bit extract() double input increment(8)"_test = []() {
    std::uint32_t control_register = 0x0123'ABCD;
    constexpr auto extract_mask = hal::bit_mask::from(0, 7);
    auto const extracted = hal::bit_extract<extract_mask>(control_register);
    expect(that % 0xCD == extracted);
  };

  "hal::bit extract() double input increment(4,7)"_test = []() {
    std::uint32_t control_register = 0x0123'ABCD;
    constexpr auto extract_mask = hal::bit_mask::from(4, 7);
    auto const extracted = hal::bit_extract<extract_mask>(control_register);
    expect(that % 0xC == extracted);
  };

  "hal::bit extract() double input increment(8,15)"_test = []() {
    std::uint32_t control_register = 0x0123'ABCD;
    constexpr auto extract_mask = hal::bit_mask::from(8, 15);
    auto const extracted = hal::bit_extract<extract_mask>(control_register);
    expect(that % 0xAB == extracted);
  };

  "hal::bit extract() double input upper half"_test = []() {
    std::uint32_t control_register = 0x0123'ABCD;
    constexpr auto extract_mask = hal::bit_mask::from(16, 23);
    auto const extracted = hal::bit_extract<extract_mask>(control_register);
    expect(that % 0x23 == extracted);
  };

  "hal::bit extract() double input out of range"_test = []() {
    std::uint32_t control_register = 0x0123'ABCD;
    constexpr auto extract_mask = hal::bit_mask::from(24, 39);
    auto const extracted = hal::bit_extract<extract_mask>(control_register);
    expect(that % 0x0001 == extracted);
  };
}

void bit_insert_test()
{
  using namespace boost::ut;

  "hal::bit insert single input increment (0)"_test = []() {
    hal::bit_value<std::uint32_t> control_register = 0x0;
    static constexpr auto insert_mask = hal::bit_mask::from(0);
    expect(that % 0x0000'0001 ==
           control_register.insert<insert_mask>(0xFFFFUL).to<std::uint32_t>());
  };

  "hal::bit insert single input increment (1)"_test = []() {
    hal::bit_value<std::uint32_t> control_register = 0x0;
    static constexpr auto insert_mask = hal::bit_mask::from(1);
    expect(that % 0x0000'0002 ==
           control_register.insert<insert_mask>(0xFFFFUL).to<std::uint32_t>());
  };

  "hal::bit insert single input increment (16)"_test = []() {
    hal::bit_value<std::uint32_t> control_register = 0x0;
    static constexpr auto insert_mask = hal::bit_mask::from(16);
    expect(that % 0x0001'0000 ==
           control_register.insert<insert_mask>(0xFFFFUL).to<std::uint32_t>());
  };

  "hal::bit insert double input increment (0)"_test = []() {
    hal::bit_value<std::uint32_t> control_register = 0xFFFF'FFFF;
    static constexpr auto insert_mask = hal::bit_mask::from(0, 15);
    expect(that % 0xFFFF'ABCD ==
           control_register.insert<insert_mask>(0xABCDUL).to<std::uint32_t>());
  };

  "hal::bit insert double input increment (1)"_test = []() {
    hal::bit_value<std::uint32_t> control_register = 0xFFFF'FFFF;
    static constexpr auto insert_mask = hal::bit_mask::from(1, 15);
    expect(that % 0xFFFF'579B ==
           control_register.insert<insert_mask>(0xABCDUL).to<std::uint32_t>());
  };

  "hal::bit insert double input increment (16)"_test = []() {
    hal::bit_value<std::uint32_t> control_register = 0xFFFF'FFFF;
    static constexpr auto insert_mask = hal::bit_mask::from(16, 31);
    expect(that % 0xABCD'FFFF ==
           control_register.insert<insert_mask>(0xABCDUL).to<std::uint32_t>());
  };

  "hal::bit insert double input increment out of range"_test = []() {
    hal::bit_value<std::uint32_t> control_register = 0xFFFF'FFFF;
    static constexpr auto insert_mask = hal::bit_mask::from(27, 42);
    expect(that % 0x6FFF'FFFF ==
           control_register.insert<insert_mask>(0xABCDUL).to<std::uint32_t>());
  };
}

void bit_set_test()
{
  using namespace boost::ut;

  "hal::bit set() increment (0)"_test = []() {
    hal::bit_value<std::uint32_t> control_register = 0x0;
    expect(that % 0x0000'0001 ==
           control_register.set<hal::bit_mask::from(0)>().to<std::uint32_t>());
    expect(that % 0x0000'0003 ==
           control_register.set<hal::bit_mask::from(1)>().to<std::uint32_t>());
    expect(that % 0x0000'0007 ==
           control_register.set<hal::bit_mask::from(2)>().to<std::uint32_t>());
  };

  "hal::bit set() increment (1)"_test = []() {
    hal::bit_value<std::uint32_t> control_register = 0x1;
    expect(that % 0x0000'0001 ==
           control_register.set<hal::bit_mask::from(0)>().to<std::uint32_t>());
    expect(that % 0x0000'0003 ==
           control_register.set<hal::bit_mask::from(1)>().to<std::uint32_t>());
    expect(that % 0x0000'0007 ==
           control_register.set<hal::bit_mask::from(2)>().to<std::uint32_t>());
  };

  "hal::bit set() increment (2)"_test = []() {
    hal::bit_value<std::uint32_t> control_register = 0x2;
    expect(that % 0x0000'0003 ==
           control_register.set<hal::bit_mask::from(0)>().to<std::uint32_t>());
    expect(that % 0x0000'0003 ==
           control_register.set<hal::bit_mask::from(1)>().to<std::uint32_t>());
    expect(that % 0x0000'0007 ==
           control_register.set<hal::bit_mask::from(2)>().to<std::uint32_t>());
  };

  "hal::bit set() increment (10)"_test = []() {
    hal::bit_value<std::uint32_t> control_register = 0xA;
    expect(that % 0x0000'000B ==
           control_register.set<hal::bit_mask::from(0)>().to<std::uint32_t>());
    expect(that % 0x0000'000B ==
           control_register.set<hal::bit_mask::from(1)>().to<std::uint32_t>());
    expect(that % 0x0000'000F ==
           control_register.set<hal::bit_mask::from(2)>().to<std::uint32_t>());
  };

  "hal::bit set() increment upper half (0x1'FFFF)"_test = []() {
    hal::bit_value<std::uint32_t> control_register = 0x1'FFFF;
    expect(that % 0x0001'FFFF ==
           control_register.set<hal::bit_mask::from(16)>().to<std::uint32_t>());
    expect(that % 0x0003'FFFF ==
           control_register.set<hal::bit_mask::from(17)>().to<std::uint32_t>());
    expect(that % 0x0007'FFFF ==
           control_register.set<hal::bit_mask::from(18)>().to<std::uint32_t>());
  };
}

void bit_toggle_test()
{
  using namespace boost::ut;

  "hal::bit toggle() increment (0)"_test = []() {
    hal::bit_value<std::uint32_t> control_register = 0x0;
    expect(that % 0x0000'0001 ==
           control_register.toggle<hal::bit_mask::from(0)>()
             .to<std::uint32_t>());
    expect(that % 0x0000'0003 ==
           control_register.toggle<hal::bit_mask::from(1)>()
             .to<std::uint32_t>());
    expect(that % 0x0000'0007 ==
           control_register.toggle<hal::bit_mask::from(2)>()
             .to<std::uint32_t>());
  };

  "hal::bit toggle() alternate (0)"_test = []() {
    hal::bit_value<std::uint32_t> control_register = 0x0;
    expect(that % 0x0000'0001 ==
           control_register.toggle<hal::bit_mask::from(0)>()
             .to<std::uint32_t>());
    expect(that % 0x0000'0000 ==
           control_register.toggle<hal::bit_mask::from(0)>()
             .to<std::uint32_t>());
    expect(that % 0x0000'0001 ==
           control_register.toggle<hal::bit_mask::from(0)>()
             .to<std::uint32_t>());
  };

  "hal::bit toggle() increment (1)"_test = []() {
    hal::bit_value<std::uint32_t> control_register = 0x1;
    expect(that % 0x0000'0000 ==
           control_register.toggle<hal::bit_mask::from(0)>()
             .to<std::uint32_t>());
    expect(that % 0x0000'0002 ==
           control_register.toggle<hal::bit_mask::from(1)>()
             .to<std::uint32_t>());
    expect(that % 0x0000'0006 ==
           control_register.toggle<hal::bit_mask::from(2)>()
             .to<std::uint32_t>());
  };

  "hal::bit toggle() alternate (1)"_test = []() {
    hal::bit_value<std::uint32_t> control_register = 0x1;
    expect(that % 0x0000'0000 ==
           control_register.toggle<hal::bit_mask::from(0)>()
             .to<std::uint32_t>());
    expect(that % 0x0000'0001 ==
           control_register.toggle<hal::bit_mask::from(0)>()
             .to<std::uint32_t>());
    expect(that % 0x0000'0000 ==
           control_register.toggle<hal::bit_mask::from(0)>()
             .to<std::uint32_t>());
  };

  "hal::bit toggle() increment (2)"_test = []() {
    hal::bit_value<std::uint32_t> control_register = 0x2;
    expect(that % 0x0000'0003 ==
           control_register.toggle<hal::bit_mask::from(0)>()
             .to<std::uint32_t>());
    expect(that % 0x0000'0001 ==
           control_register.toggle<hal::bit_mask::from(1)>()
             .to<std::uint32_t>());
    expect(that % 0x0000'0005 ==
           control_register.toggle<hal::bit_mask::from(2)>()
             .to<std::uint32_t>());
  };

  "hal::bit toggle() alternate (2)"_test = []() {
    hal::bit_value<std::uint32_t> control_register = 0x2;
    expect(that % 0x0000'0003 ==
           control_register.toggle<hal::bit_mask::from(0)>()
             .to<std::uint32_t>());
    expect(that % 0x0000'0002 ==
           control_register.toggle<hal::bit_mask::from(0)>()
             .to<std::uint32_t>());
    expect(that % 0x0000'0003 ==
           control_register.toggle<hal::bit_mask::from(0)>()
             .to<std::uint32_t>());
  };

  "hal::bit toggle() increment (10)"_test = []() {
    hal::bit_value<std::uint32_t> control_register = 0xA;
    expect(that % 0x0000'000B ==
           control_register.toggle<hal::bit_mask::from(0)>()
             .to<std::uint32_t>());
    expect(that % 0x0000'0009 ==
           control_register.toggle<hal::bit_mask::from(1)>()
             .to<std::uint32_t>());
    expect(that % 0x0000'000D ==
           control_register.toggle<hal::bit_mask::from(2)>()
             .to<std::uint32_t>());
  };

  "hal::bit toggle() alternate (10)"_test = []() {
    hal::bit_value<std::uint32_t> control_register = 0xA;
    expect(that % 0x0000'000B ==
           control_register.toggle<hal::bit_mask::from(0)>()
             .to<std::uint32_t>());
    expect(that % 0x0000'000A ==
           control_register.toggle<hal::bit_mask::from(0)>()
             .to<std::uint32_t>());
    expect(that % 0x0000'000B ==
           control_register.toggle<hal::bit_mask::from(0)>()
             .to<std::uint32_t>());
  };

  "hal::bit toggle() increment upper half (0x1'FFFF)"_test = []() {
    hal::bit_value<std::uint32_t> control_register = 0x1'FFFF;
    expect(that % 0x0000'FFFF ==
           control_register.toggle<hal::bit_mask::from(16)>()
             .to<std::uint32_t>());
    expect(that % 0x0002'FFFF ==
           control_register.toggle<hal::bit_mask::from(17)>()
             .to<std::uint32_t>());
    expect(that % 0x0006'FFFF ==
           control_register.toggle<hal::bit_mask::from(18)>()
             .to<std::uint32_t>());
  };

  "hal::bit toggle() alternate upper half (0x1'FFFF)"_test = []() {
    hal::bit_value<std::uint32_t> control_register = 0x1'FFFF;
    expect(that % 0x0000'FFFF ==
           control_register.toggle<hal::bit_mask::from(16)>()
             .to<std::uint32_t>());
    expect(that % 0x0001'FFFF ==
           control_register.toggle<hal::bit_mask::from(16)>()
             .to<std::uint32_t>());
    expect(that % 0x0000'FFFF ==
           control_register.toggle<hal::bit_mask::from(16)>()
             .to<std::uint32_t>());
  };

  "hal::bit toggle() increment lower half (0xFFFF'FFFF)"_test = []() {
    hal::bit_value<std::uint32_t> control_register = 0xFFFF'FFFF;
    expect(that % 0xFFFF'FFFE ==
           control_register.toggle<hal::bit_mask::from(0)>()
             .to<std::uint32_t>());
    expect(that % 0xFFFF'FFFC ==
           control_register.toggle<hal::bit_mask::from(1)>()
             .to<std::uint32_t>());
    expect(that % 0xFFFF'FFF8 ==
           control_register.toggle<hal::bit_mask::from(2)>()
             .to<std::uint32_t>());
  };

  "hal::bit toggle() alternate lower half (0xFFFF'FFFF)"_test = []() {
    hal::bit_value<std::uint32_t> control_register = 0xFFFF'FFFF;
    expect(that % 0xFFFF'FFFE ==
           control_register.toggle<hal::bit_mask::from(0)>()
             .to<std::uint32_t>());
    expect(that % 0xFFFF'FFFF ==
           control_register.toggle<hal::bit_mask::from(0)>()
             .to<std::uint32_t>());
    expect(that % 0xFFFF'FFFE ==
           control_register.toggle<hal::bit_mask::from(0)>()
             .to<std::uint32_t>());
  };

  "hal::bit toggle() increment upper half (0xFFFF'FFFF)"_test = []() {
    hal::bit_value<std::uint32_t> control_register = 0xFFFF'FFFF;
    expect(that % 0xFFFE'FFFF ==
           control_register.toggle<hal::bit_mask::from(16)>()
             .to<std::uint32_t>());
    expect(that % 0xFFFC'FFFF ==
           control_register.toggle<hal::bit_mask::from(17)>()
             .to<std::uint32_t>());
    expect(that % 0xFFF8'FFFF ==
           control_register.toggle<hal::bit_mask::from(18)>()
             .to<std::uint32_t>());
  };

  "hal::bit toggle() alternate upper half (0xFFFF'FFFF)"_test = []() {
    hal::bit_value<std::uint32_t> control_register = 0xFFFF'FFFF;
    expect(that % 0xFFFE'FFFF ==
           control_register.toggle<hal::bit_mask::from(16)>()
             .to<std::uint32_t>());
    expect(that % 0xFFFF'FFFF ==
           control_register.toggle<hal::bit_mask::from(16)>()
             .to<std::uint32_t>());
    expect(that % 0xFFFE'FFFF ==
           control_register.toggle<hal::bit_mask::from(16)>()
             .to<std::uint32_t>());
  };
}

void bit_mask_shift_test()
{
  using namespace boost::ut;

  "hal::bit_mask shift right"_test = []() {
    constexpr auto mask1 = hal::bit_mask::from(0, 7);
    constexpr auto mask2 = mask1 << 8U;
    constexpr auto mask3 = mask2 << 8U;
    constexpr auto mask4 = mask3 << 8U;

    expect(that % 0 == mask1.position);
    expect(that % 8 == mask1.width);

    expect(that % 8 == mask2.position);
    expect(that % 8 == mask2.width);

    expect(that % 16 == mask3.position);
    expect(that % 8 == mask3.width);

    expect(that % 24 == mask4.position);
    expect(that % 8 == mask4.width);
  };

  "hal::bit_mask left right"_test = []() {
    // Setup
    constexpr auto mask1 = hal::bit_mask::from(23, 26);

    // Exercise
    constexpr auto mask2 = mask1 >> 5U;
    constexpr auto mask3 = mask2 >> 5U;
    constexpr auto mask4 = mask3 >> 5U;

    constexpr auto mask5 = mask4 >> 7U;
    // Exercise: shifting position 8 back 8 bits should result in position 0
    constexpr auto mask6 = mask4 >> 8U;
    // Exercise: saturating subtraction due to underflow should have position 0
    constexpr auto mask7 = mask4 >> 12U;

    // Verify
    expect(that % 23 == mask1.position);
    expect(that % 4 == mask1.width);

    expect(that % 18 == mask2.position);
    expect(that % 4 == mask2.width);

    expect(that % 13 == mask3.position);
    expect(that % 4 == mask3.width);

    expect(that % 8 == mask4.position);
    expect(that % 4 == mask4.width);

    expect(that % 1 == mask5.position);
    expect(that % 4 == mask5.width);

    expect(that % 0 == mask6.position);
    expect(that % 4 == mask6.width);

    expect(that % 0 == mask7.position);
    expect(that % 4 == mask7.width);
  };
}

void sign_extend_test()
{
  using namespace boost::ut;

  "hal::sign_extend() keeps positive values"_test = []() {
    expect(that % 7 == hal::sign_extend<4>(std::uint8_t{ 0b0111 }));
    expect(that % 2'047 == hal::sign_extend<12>(std::uint16_t{ 0x7FF }));
    expect(that % 0 == hal::sign_extend<12>(std::uint16_t{ 0 }));
  };

  "hal::sign_extend() extends negative values"_test = []() {
    expect(that % -8 == hal::sign_extend<4>(std::uint8_t{ 0b1000 }));
    expect(that % -1 == hal::sign_extend<4>(std::uint8_t{ 0b1111 }));
    // Types smaller than int are promoted before shifting.
    expect(that % -2'048 == hal::sign_extend<12>(std::uint16_t{ 0x800 }));
    expect(that % -1 == hal::sign_extend<24>(std::uint32_t{ 0xFF'FFFF }));
  };

  "hal::sign_extend() ignores bits above the field"_test = []() {
    expect(that % 7 == hal::sign_extend<4>(std::uint8_t{ 0xF7 }));
    expect(that % -8 == hal::sign_extend<4>(std::uint8_t{ 0x58 }));
  };

  "hal::sign_extend() handles a 1-bit field"_test = []() {
    expect(that % 0 == hal::sign_extend<1>(std::uint32_t{ 0 }));
    expect(that % -1 == hal::sign_extend<1>(std::uint32_t{ 1 }));
  };

  "hal::sign_extend() handles a field as wide as the type"_test = []() {
    expect(that % -1 == hal::sign_extend<32>(std::uint32_t{ 0xFFFF'FFFF }));
    expect(that % std::numeric_limits<std::int64_t>::min() ==
           hal::sign_extend<64>(std::uint64_t{ 1 } << 63U));
  };

  "hal::sign_extend() reaches both ends of a 56-bit field"_test = []() {
    constexpr auto sign_bit = std::uint64_t{ 1 } << 55U;
    expect(that % static_cast<std::int64_t>(sign_bit - 1U) ==
           hal::sign_extend<56>(sign_bit - 1U));
    expect(that % -static_cast<std::int64_t>(sign_bit) ==
           hal::sign_extend<56>(sign_bit));
    // -36,000, as 7 bytes
    expect(that % -36'000 ==
           hal::sign_extend<56>(std::uint64_t{ 0xFF'FFFF'FFFF'7360 }));
  };

  "hal::sign_extend() returns the signed type of its input"_test = []() {
    static_assert(
      std::is_same_v<std::int8_t,
                     decltype(hal::sign_extend<4>(std::uint8_t{}))>);
    static_assert(
      std::is_same_v<std::int64_t,
                     decltype(hal::sign_extend<56>(std::uint64_t{}))>);
    static_assert(hal::sign_extend<4>(std::uint8_t{ 0b1000 }) == -8);
  };
}

}  // namespace

int main()
{
  bit_clear_test();
  bit_extract_test();
  bit_insert_test();
  bit_set_test();
  bit_toggle_test();
  bit_mask_shift_test();
  sign_extend_test();
}
