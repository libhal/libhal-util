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
    hal::inert_adc16 inert(hal::upercent16(0x1234));
    hal::adc16& adc = inert;

    // Exercise + Verify
    expect(that % 0x1234 == adc.read().value());
    expect(that % 0x1234 == adc.read().value());
  };
}

void inert_output_pin_test()
{
  using namespace boost::ut;

  "inert_output_pin defaults to low at first"_test = [] {
    // Setup
    hal::inert_output_pin inert;
    hal::output_pin& pin = inert;

    // Exercise + Verify
    expect(that % false == pin.level());
  };

  "inert_output_pin state is set by constructor"_test = [] {
    // Setup
    hal::inert_output_pin inert(true);
    hal::output_pin& pin = inert;

    // Exercise + Verify
    expect(that % true == pin.level());
  };

  "inert_output_pin returns the last level"_test = [] {
    // Setup
    hal::inert_output_pin inert;
    hal::output_pin& pin = inert;

    // Exercise + Verify
    pin.level(true);
    expect(that % true == pin.level());
    pin.level(false);
    expect(that % false == pin.level());
  };

  "inert_output_pin keeps its level when it's configured"_test = [] {
    // Setup
    hal::inert_output_pin inert;
    hal::output_pin& pin = inert;
    pin.level(true);

    // Exercise
    pin.configure({ .resistor = hal::pin_resistor::none, .open_drain = true });

    // Verify
    expect(that % true == pin.level());
  };
}

}  // namespace

int main()
{
  inert_adc_test();
  inert_output_pin_test();
}
