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
import scatter_span;

namespace {

/// Stands in for a vendor SDK call
hal::u16 vendor_adc_read()
{
  return 0x0ABC;
}

/// The issue's pattern: a static adapter handed out as a static_ref
hal::static_ref<hal::adc16> battery_adc()
{
  static hal::lambda_adc16 adc(
    [] { return static_cast<hal::u16>(vendor_adc_read() << 4U); });
  return adc;
}

void lambda_adc_test()
{
  using namespace boost::ut;

  "lambda_adc16 reads what the callable returns"_test = [] {
    // Setup
    hal::u16 level = 0x8000;
    hal::lambda_adc16 inner([&level] { return level; });
    hal::adc16& adc = inner;

    // Exercise + Verify
    expect(that % 0x8000 == adc.read());
    level = 0x4000;
    expect(that % 0x4000 == adc.read());
  };

  "a mutable lambda gives a sequence"_test = [] {
    // Setup
    hal::lambda_adc16 inner(
      [next = hal::u16{ 0 }]() mutable { return next++; });
    hal::adc16& adc = inner;

    // Exercise + Verify
    expect(that % 0 == adc.read());
    expect(that % 1 == adc.read());
    expect(that % 2 == adc.read());
  };

  "a static adapter works through a static_ref"_test = [] {
    // Exercise
    auto const sample = battery_adc()->read();

    // Verify
    expect(that % 0xABC0 == sample);
  };

  "lambda_dac16 passes the level to the callable"_test = [] {
    // Setup
    hal::u16 written = 0;
    hal::lambda_dac16 inner(
      [&written](hal::upercent16 p_level) { written = p_level.value(); });
    hal::dac16& dac = inner;

    // Exercise
    dac.write(hal::upercent16(hal::u16{ 0xC000 }));

    // Verify
    expect(that % 0xC000 == written);
  };

  "lambda_adc24 saturates values above 24 bits"_test = [] {
    // Setup
    hal::u32 level = 0x12'3456;
    hal::lambda_adc24 inner([&level] { return level; });
    hal::adc24& adc = inner;

    // Exercise + Verify
    expect(that % 0x12'3456 == adc.read());
    level = 0xFFFF'FFFF;
    expect(that % 0xFF'FFFF == adc.read());
  };

  "exceptions from the callable pass through"_test = [] {
    // Setup
    hal::lambda_adc16 inner([]() -> hal::u16 { throw hal::io_error(nullptr); });
    hal::adc16& adc = inner;

    // Exercise + Verify
    expect(throws<hal::io_error>([&adc] { std::ignore = adc.read(); }));
  };
}

void lambda_output_test()
{
  using namespace boost::ut;

  "lambda_i2c passes each transaction to the callable"_test = [] {
    // Setup
    hal::byte address = 0;
    hal::usize bytes_out = 0;
    hal::lambda_i2c inner([&](hal::byte p_address,
                              mem::scatter_span<hal::byte const> p_data_out,
                              mem::scatter_span<hal::byte> p_data_in) {
      address = p_address;
      bytes_out = static_cast<hal::usize>(std::ranges::distance(p_data_out));
      for (auto& byte : p_data_in) {
        byte = 0xA5;
      }
    });
    hal::i2c& bus = inner;
    std::array<hal::byte, 2> const command{ 0x01, 0x02 };
    std::array<hal::byte, 3> reply{};
    mem::scatter_array<hal::byte const, 1> out{ command };
    mem::scatter_array<hal::byte, 1> in{ reply };

    // Exercise
    bus.transaction(0x42, out, in);

    // Verify
    expect(that % 0x42 == address);
    expect(that % 2 == bytes_out);
    expect(std::ranges::all_of(reply, [](hal::byte p) { return p == 0xA5; }));
  };

  "lambda_motor passes the power to the callable"_test = [] {
    // Setup
    hal::spercent16 written{};
    hal::lambda_motor inner(
      [&written](hal::spercent16 p_power) { written = p_power; });
    hal::motor& motor = inner;

    // Exercise
    motor.power(-0.5f);

    // Verify
    expect(that % -16'384 == written.value());
  };
}

void lambda_sensor_test()
{
  using namespace boost::ut;
  using mp_units::si::unit_symbols::mA;

  "single-value sensors read what the callable returns"_test = [] {
    // Setup
    hal::lambda_current_sensor current(
      [] { return hal::microamperes{ 1'500 * mA }; });
    hal::lambda_volt_sensor volts(
      [] { return hal::microvolts{ 3, hal::microvolts::unit }; });
    hal::lambda_distance_sensor distance(
      [] { return hal::micrometers{ 4, hal::micrometers::unit }; });
    hal::lambda_angular_velocity_sensor speed([] {
      return hal::microdegrees_per_second{ 5,
                                           hal::microdegrees_per_second::unit };
    });
    hal::lambda_temperature_sensor temperature(
      [] { return hal::nanokelvin{ 6, hal::nanokelvin::unit }; });

    // Exercise
    hal::microamperes const amps = current.read();
    hal::microvolts const voltage = volts.read();
    hal::micrometers const length = distance.read();
    hal::microdegrees_per_second const rate = speed.read();
    hal::nanokelvin const kelvin = temperature.read();

    // Verify
    expect(that % 1'500'000 == amps.numerical_value_in(amps.unit));
    expect(that % 3 == voltage.numerical_value_in(voltage.unit));
    expect(that % 4 == length.numerical_value_in(length.unit));
    expect(that % 5 == rate.numerical_value_in(rate.unit));
    expect(that % 6 == kelvin.numerical_value_in(kelvin.unit));
  };

  "three-axis sensors read what the callable returns"_test = [] {
    // Setup
    hal::lambda_accelerometer accel([] {
      return hal::accelerometer::read_t{
        .x = { 1, hal::micro_gravity::unit },
        .y = { 2, hal::micro_gravity::unit },
        .z = { 3, hal::micro_gravity::unit },
      };
    });
    hal::lambda_gyroscope gyro([] {
      return hal::gyroscope::read_t{
        .x = { 4, hal::microdegrees_per_second::unit },
        .y = { 5, hal::microdegrees_per_second::unit },
        .z = { 6, hal::microdegrees_per_second::unit },
      };
    });
    hal::lambda_magnetometer compass([] {
      return hal::magnetometer::read_t{
        .x = { 7, hal::nanoteslas::unit },
        .y = { 8, hal::nanoteslas::unit },
        .z = { 9, hal::nanoteslas::unit },
      };
    });

    // Exercise
    auto const a = accel.read();
    auto const g = gyro.read();
    auto const m = compass.read();

    // Verify
    expect(that % 3 == a.z.numerical_value_in(a.z.unit));
    expect(that % 5 == g.y.numerical_value_in(g.y.unit));
    expect(that % 7 == m.x.numerical_value_in(m.x.unit));
  };

  "lambda_rotation_sensor reads the count and keeps the scale"_test = [] {
    // Setup
    hal::lambda_rotation_sensor inner([] { return hal::i64{ -2'048 }; },
                                      { .counts = 4'096, .revolutions = 1 });
    hal::rotation_sensor& encoder = inner;

    // Exercise
    auto const count = encoder.read();
    auto const scale = encoder.scale();

    // Verify
    expect(that % -2'048 == count);
    expect(that % 4'096 == scale.counts);
    expect(that % 1 == scale.revolutions);
  };
}

void lambda_multi_function_test()
{
  using namespace boost::ut;

  "lambda_input_pin calls configure and level"_test = [] {
    // Setup
    hal::pin_settings configured{};
    bool high = true;
    hal::lambda_input_pin inner(hal::input_pin_lambdas{
      .configure =
        [&configured](hal::pin_settings const& p_settings) {
          configured = p_settings;
        },
      .level = [&high] { return high; },
    });
    hal::input_pin& pin = inner;

    // Exercise
    pin.configure({ .resistor = hal::pin_resistor::pull_down });
    auto const first = pin.level();
    high = false;
    auto const second = pin.level();

    // Verify
    expect(hal::pin_resistor::pull_down == configured.resistor);
    expect(that % true == first);
    expect(that % false == second);
  };

  "lambda_output_pin sets and reads back the level"_test = [] {
    // Setup
    bool high = false;
    hal::lambda_output_pin inner(hal::output_pin_lambdas{
      .configure = [](hal::pin_settings const&) {},
      .level = [&high](bool p_high) { high = p_high; },
      .read_level = [&high] { return high; },
    });
    hal::output_pin& pin = inner;

    // Exercise
    pin.level(true);
    auto const after_high = pin.level();
    pin.level(false);
    auto const after_low = pin.level();

    // Verify
    expect(that % true == after_high);
    expect(that % false == after_low);
  };

  "lambda_steady_clock reports frequency and uptime"_test = [] {
    // Setup
    hal::lambda_steady_clock inner(hal::steady_clock_lambdas{
      .frequency = [] { return hal::hertz{ 1'000'000, hal::hertz::unit }; },
      .uptime = [count = hal::u64{ 0 }]() mutable { return count += 10; },
    });
    hal::steady_clock& clock = inner;

    // Exercise
    auto const frequency = clock.frequency();
    auto const first = clock.uptime();
    auto const second = clock.uptime();

    // Verify
    expect(that % 1'000'000 == frequency.numerical_value_in(hal::hertz::unit));
    expect(that % 10 == first);
    expect(that % 20 == second);
  };

  "lambda_velocity_motor saturates before calling velocity"_test = [] {
    // Setup
    constexpr auto unit = hal::microdegrees_per_second::unit;
    bool enabled = true;
    hal::microdegrees_per_second commanded{ 0, unit };
    hal::lambda_velocity_motor inner(hal::velocity_motor_lambdas{
      .enable = [&enabled](bool p_state) { enabled = p_state; },
      .velocity =
        [&commanded](hal::microdegrees_per_second p_velocity) {
          commanded = p_velocity;
        },
      .status =
        [&commanded] { return hal::velocity_motor::status_t{ commanded }; },
      .velocity_range =
        [] {
          return hal::velocity_motor::range_t{
            { 1'000, hal::microdegrees_per_second::unit }
          };
        },
    });
    hal::velocity_motor& motor = inner;

    // Exercise + Verify
    motor.enable(false);
    expect(that % false == enabled);

    motor.velocity({ 400, unit });
    expect(that % 400 == commanded.numerical_value_in(unit));

    motor.velocity({ 5'000, unit });
    expect(that % 1'000 == commanded.numerical_value_in(unit));

    motor.velocity({ -5'000, unit });
    expect(that % -1'000 == commanded.numerical_value_in(unit));
    expect(that % -1'000 == motor.status().velocity.numerical_value_in(unit));
    expect(that % 1'000 == motor.velocity_range().max.numerical_value_in(unit));
  };

  "lambda_pwm16 reports its channels and sets each duty cycle"_test = [] {
    // Setup
    hal::hertz frequency{ 0, hal::hertz::unit };
    std::array<hal::u16, 3> duty_cycles{};
    hal::lambda_pwm16 inner(hal::pwm16_lambdas{
      .channel_count = 3,
      .frequency =
        [&frequency](hal::hertz p_frequency) { frequency = p_frequency; },
      .read_frequency = [&frequency] { return frequency; },
      .duty_cycle =
        [&duty_cycles](hal::u8 p_channel, hal::upercent16 p_duty_cycle) {
          duty_cycles.at(p_channel) = p_duty_cycle.value();
        },
    });
    hal::pwm16& pwm = inner;

    // Exercise
    pwm.frequency(hal::hertz{ 20'000, hal::hertz::unit });
    auto channels = pwm.channels();
    channels[2].duty_cycle(hal::upercent16(hal::u16{ 0x8000 }));
    std::array const both{ hal::upercent16(hal::u16{ 0x1111 }),
                           hal::upercent16(hal::u16{ 0x2222 }) };
    channels.duty_cycles(both);

    // Verify
    expect(that % 3 == channels.size());
    expect(that % 20'000 ==
           pwm.frequency().numerical_value_in(hal::hertz::unit));
    expect(that % 0x1111 == duty_cycles[0]);
    expect(that % 0x2222 == duty_cycles[1]);
    expect(that % 0x8000 == duty_cycles[2]);
  };
}
}  // namespace

int main()
{
  lambda_adc_test();
  lambda_output_test();
  lambda_sensor_test();
  lambda_multi_function_test();
}
