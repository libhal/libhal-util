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

import hal;
import hal.util;

namespace {

void inert_adc_test()
{
  using namespace boost::ut;

  "inert_adc16 reads its value every time"_test = [] {
    // Setup
    hal::inert_adc16 inert(0x1234);
    hal::adc16& adc = inert;

    // Exercise + Verify
    expect(that % 0x1234 == adc.read());
    expect(that % 0x1234 == adc.read());
  };

  "inert_adc24 reads its value every time"_test = [] {
    // Setup
    hal::inert_adc24 inert(0x12'3456);
    hal::adc24& adc = inert;

    // Exercise + Verify
    expect(that % 0x12'3456 == adc.read());
    expect(that % 0x12'3456 == adc.read());
  };

  "inert_adc24 saturates values above 24 bits"_test = [] {
    // Setup
    hal::inert_adc24 inert(0xFFFF'FFFF);
    hal::adc24& adc = inert;

    // Exercise
    auto const value = adc.read();

    // Verify
    expect(that % hal::inert_adc24::max == value);
    expect(that % 0xFF'FFFF == value);
  };
}

}  // namespace

int main()
{
  inert_adc_test();
}
