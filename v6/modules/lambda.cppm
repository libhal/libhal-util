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

export module hal.util:lambda;

import std;

import hal;
import scatter_span;

/**
 * @defgroup LambdaAdapters Lambda adapters
 *
 * Implement a libhal interface on the fly: each adapter calls a lambda, or any
 * callable, that you give it. The biggest use is wrapping another library's
 * API, such as a vendor SDK, as a libhal driver in a few lines:
 *
 * ```cpp
 * hal::static_ref<hal::adc16> battery_adc()
 * {
 *   static hal::lambda_adc16 adc([] {
 *     // A 12-bit reading, upscaled to 16 bits as hal::adc16 requires
 *     auto const sample = static_cast<hal::u16>(vendor_adc_read(3));
 *     return static_cast<hal::u16>((sample << 4U) | (sample >> 8U));
 *   });
 *   return adc;
 * }
 * ```
 *
 * They also control what a driver reads, from a test or a simulation:
 *
 * ```cpp
 * hal::u16 level = 0x8000;
 * hal::lambda_adc16 battery([&level] { return level; });
 * level = 0x4000;  // the next read() returns 0x4000
 * ```
 *
 * An interface with several functions takes one callable per function, given
 * as a named aggregate with designated initializers. The name lets the
 * template arguments be deduced; a bare `{ ... }` can't be:
 *
 * ```cpp
 * hal::lambda_output_pin led(hal::output_pin_lambdas{
 *   .configure = [](hal::pin_settings const&) {},
 *   .level = [](bool p_high) { vendor_gpio_write(13, p_high); },
 *   .read_level = [] { return vendor_gpio_read(13); },
 * });
 * ```
 *
 * - Each field is named after the function it implements. When a getter and
 *   a setter share a name, the getter's field is `read_<name>`.
 * - Designated initializers must follow the order of the fields, and every
 *   field is required.
 * - Something the interface promises never changes, such as a PWM's channel
 *   count, is a value rather than a callable.
 * - The callable is stored by value, with no heap. It's called in the context
 *   of whoever calls the interface. Protect state shared with an interrupt or
 *   another thread yourself.
 * - **Captured references aren't checked.** A static adapter must not capture
 *   a local by reference: the local is gone once its function returns.
 *   Capture nothing, or only objects that outlive the adapter.
 * - Return types must match exactly, as `hal::callable` requires. A lambda
 *   that returns `int` doesn't fit `hal::u16()`: cast, or write `-> hal::u16`.
 * - Exceptions the callable throws pass through. Turn another library's error
 *   codes into `hal::` exceptions inside the lambda.
 */

namespace hal::inline v6 {
/**
 * @ingroup LambdaAdapters
 * @brief A `hal::adc16` whose `read()` calls a callable
 *
 * ```cpp
 * hal::lambda_adc16 adc([] { return hal::u16{ 0x8000 }; });
 * ```
 *
 * @tparam Read - callable as `hal::u16()`; returns the sample, upscaled to 16
 * bits
 */
export template<class Read>
  requires hal::callable<Read, hal::u16()>
class lambda_adc16 final : public hal::adc16
{
public:
  /**
   * @param p_read - called by every `read()`
   */
  constexpr explicit lambda_adc16(Read p_read)
    : m_read(std::move(p_read))
  {
  }

private:
  hal::u16 driver_read() override
  {
    return m_read();
  }

  Read m_read;
};

/**
 * @ingroup LambdaAdapters
 * @brief A `hal::adc24` whose `read()` calls a callable
 *
 * ```cpp
 * hal::lambda_adc24 adc([] { return hal::u32{ 0x80'0000 }; });
 * ```
 *
 * `hal::adc24::read()` promises at most 2^24 - 1, so larger values saturate
 * at `max`.
 *
 * @tparam Read - callable as `hal::u32()`; returns the sample, upscaled to 24
 * bits
 */
export template<class Read>
  requires hal::callable<Read, hal::u32()>
class lambda_adc24 final : public hal::adc24
{
public:
  /// The largest value a 24-bit ADC reads
  static constexpr hal::u32 max = (hal::u32{ 1 } << 24U) - 1U;

  /**
   * @param p_read - called by every `read()`
   */
  constexpr explicit lambda_adc24(Read p_read)
    : m_read(std::move(p_read))
  {
  }

private:
  hal::u32 driver_read() override
  {
    return std::min(m_read(), max);
  }

  Read m_read;
};

/**
 * @ingroup LambdaAdapters
 * @brief A `hal::dac16` whose `write()` calls a callable
 *
 * ```cpp
 * hal::lambda_dac16 dac([](hal::upercent16 p_level) {
 *   // A 12-bit DAC keeps the top 12 bits
 *   vendor_dac_write(static_cast<hal::u16>(p_level.value() >> 4U));
 * });
 * ```
 *
 * @tparam Write - callable as `void(hal::upercent16)`; gets the level
 */
export template<class Write>
  requires hal::callable<Write, void(hal::upercent16)>
class lambda_dac16 final : public hal::dac16
{
public:
  /**
   * @param p_write - called by every `write()`
   */
  constexpr explicit lambda_dac16(Write p_write)
    : m_write(std::move(p_write))
  {
  }

private:
  void driver_write(hal::upercent16 p_level) override
  {
    m_write(p_level);
  }

  Write m_write;
};

/**
 * @ingroup LambdaAdapters
 * @brief A `hal::i2c` whose `transaction()` calls a callable
 *
 * ```cpp
 * hal::lambda_i2c bus([](hal::byte p_address,
 *                        mem::scatter_span<hal::byte const> p_data_out,
 *                        mem::scatter_span<hal::byte> p_data_in) {
 *   // Hand each span to the vendor's I2C calls here, and turn their error
 *   // codes into hal:: exceptions.
 * });
 * ```
 *
 * @tparam Transaction - callable as `void(hal::byte,
 * mem::scatter_span<hal::byte const>, mem::scatter_span<hal::byte>)`
 */
export template<class Transaction>
  requires hal::callable<Transaction,
                         void(hal::byte,
                              mem::scatter_span<hal::byte const>,
                              mem::scatter_span<hal::byte>)>
class lambda_i2c final : public hal::i2c
{
public:
  /**
   * @param p_transaction - called by every `transaction()`
   */
  constexpr explicit lambda_i2c(Transaction p_transaction)
    : m_transaction(std::move(p_transaction))
  {
  }

private:
  void driver_transaction(hal::byte p_address,
                          mem::scatter_span<hal::byte const> p_data_out,
                          mem::scatter_span<hal::byte> p_data_in) override
  {
    m_transaction(p_address, p_data_out, p_data_in);
  }

  Transaction m_transaction;
};

/**
 * @ingroup LambdaAdapters
 * @brief A `hal::motor` whose `power()` calls a callable
 *
 * ```cpp
 * hal::lambda_motor motor([](hal::spercent16 p_power) {
 *   vendor_motor_set(p_power.value());
 * });
 * ```
 *
 * @tparam Power - callable as `void(hal::spercent16)`
 */
export template<class Power>
  requires hal::callable<Power, void(hal::spercent16)>
class lambda_motor final : public hal::motor
{
public:
  /**
   * @param p_power - called by every `power()`
   */
  constexpr explicit lambda_motor(Power p_power)
    : m_power(std::move(p_power))
  {
  }

private:
  void driver_power(hal::spercent16 p_power) override
  {
    m_power(p_power);
  }

  Power m_power;
};

/**
 * @ingroup LambdaAdapters
 * @brief A `hal::current_sensor` whose `read()` calls a callable
 *
 * ```cpp
 * hal::lambda_current_sensor current([] {
 *   return hal::microamperes{ vendor_current_ua(), hal::microamperes::unit };
 * });
 * ```
 *
 * @tparam Read - callable as `hal::microamperes()`; returns the current
 */
export template<class Read>
  requires hal::callable<Read, hal::microamperes()>
class lambda_current_sensor final : public hal::current_sensor
{
public:
  /**
   * @param p_read - called by every `read()`
   */
  constexpr explicit lambda_current_sensor(Read p_read)
    : m_read(std::move(p_read))
  {
  }

private:
  hal::microamperes driver_read() override
  {
    return m_read();
  }

  Read m_read;
};

/**
 * @ingroup LambdaAdapters
 * @brief A `hal::volt_sensor` whose `read()` calls a callable
 *
 * ```cpp
 * hal::lambda_volt_sensor battery([] {
 *   return hal::microvolts{ vendor_battery_uv(), hal::microvolts::unit };
 * });
 * ```
 *
 * @tparam Read - callable as `hal::microvolts()`; returns the voltage
 */
export template<class Read>
  requires hal::callable<Read, hal::microvolts()>
class lambda_volt_sensor final : public hal::volt_sensor
{
public:
  /**
   * @param p_read - called by every `read()`
   */
  constexpr explicit lambda_volt_sensor(Read p_read)
    : m_read(std::move(p_read))
  {
  }

private:
  hal::microvolts driver_read() override
  {
    return m_read();
  }

  Read m_read;
};

/**
 * @ingroup LambdaAdapters
 * @brief A `hal::distance_sensor` whose `read()` calls a callable
 *
 * ```cpp
 * hal::lambda_distance_sensor range([] {
 *   return hal::micrometers{ vendor_range_um(), hal::micrometers::unit };
 * });
 * ```
 *
 * @tparam Read - callable as `hal::micrometers()`; returns the distance
 */
export template<class Read>
  requires hal::callable<Read, hal::micrometers()>
class lambda_distance_sensor final : public hal::distance_sensor
{
public:
  /**
   * @param p_read - called by every `read()`
   */
  constexpr explicit lambda_distance_sensor(Read p_read)
    : m_read(std::move(p_read))
  {
  }

private:
  hal::micrometers driver_read() override
  {
    return m_read();
  }

  Read m_read;
};

/**
 * @ingroup LambdaAdapters
 * @brief A `hal::angular_velocity_sensor` whose `read()` calls a callable
 *
 * ```cpp
 * hal::lambda_angular_velocity_sensor speed([] {
 *   return hal::microdegrees_per_second{ vendor_speed(),
 *                                         hal::microdegrees_per_second::unit };
 * });
 * ```
 *
 * @tparam Read - callable as `hal::microdegrees_per_second()`; returns the
 * angular velocity
 */
export template<class Read>
  requires hal::callable<Read, hal::microdegrees_per_second()>
class lambda_angular_velocity_sensor final : public hal::angular_velocity_sensor
{
public:
  /**
   * @param p_read - called by every `read()`
   */
  constexpr explicit lambda_angular_velocity_sensor(Read p_read)
    : m_read(std::move(p_read))
  {
  }

private:
  hal::microdegrees_per_second driver_read() override
  {
    return m_read();
  }

  Read m_read;
};

/**
 * @ingroup LambdaAdapters
 * @brief A `hal::temperature_sensor` whose `read()` calls a callable
 *
 * ```cpp
 * hal::lambda_temperature_sensor board([] {
 *   return hal::nanokelvin{ vendor_temperature_nk(), hal::nanokelvin::unit };
 * });
 * ```
 *
 * @tparam Read - callable as `hal::nanokelvin()`; returns the temperature
 */
export template<class Read>
  requires hal::callable<Read, hal::nanokelvin()>
class lambda_temperature_sensor final : public hal::temperature_sensor
{
public:
  /**
   * @param p_read - called by every `read()`
   */
  constexpr explicit lambda_temperature_sensor(Read p_read)
    : m_read(std::move(p_read))
  {
  }

private:
  hal::nanokelvin driver_read() override
  {
    return m_read();
  }

  Read m_read;
};

/**
 * @ingroup LambdaAdapters
 * @brief A `hal::accelerometer` whose `read()` calls a callable
 *
 * ```cpp
 * hal::lambda_accelerometer accel([] {
 *   return hal::accelerometer::read_t{ .x = x(), .y = y(), .z = z() };
 * });
 * ```
 *
 * @tparam Read - callable as `hal::accelerometer::read_t()`; returns all three
 * axes
 */
export template<class Read>
  requires hal::callable<Read, hal::accelerometer::read_t()>
class lambda_accelerometer final : public hal::accelerometer
{
public:
  /**
   * @param p_read - called by every `read()`
   */
  constexpr explicit lambda_accelerometer(Read p_read)
    : m_read(std::move(p_read))
  {
  }

private:
  hal::accelerometer::read_t driver_read() override
  {
    return m_read();
  }

  Read m_read;
};

/**
 * @ingroup LambdaAdapters
 * @brief A `hal::gyroscope` whose `read()` calls a callable
 *
 * ```cpp
 * hal::lambda_gyroscope gyro([] {
 *   return hal::gyroscope::read_t{ .x = x(), .y = y(), .z = z() };
 * });
 * ```
 *
 * @tparam Read - callable as `hal::gyroscope::read_t()`; returns all three axes
 */
export template<class Read>
  requires hal::callable<Read, hal::gyroscope::read_t()>
class lambda_gyroscope final : public hal::gyroscope
{
public:
  /**
   * @param p_read - called by every `read()`
   */
  constexpr explicit lambda_gyroscope(Read p_read)
    : m_read(std::move(p_read))
  {
  }

private:
  hal::gyroscope::read_t driver_read() override
  {
    return m_read();
  }

  Read m_read;
};

/**
 * @ingroup LambdaAdapters
 * @brief A `hal::magnetometer` whose `read()` calls a callable
 *
 * ```cpp
 * hal::lambda_magnetometer compass([] {
 *   return hal::magnetometer::read_t{ .x = x(), .y = y(), .z = z() };
 * });
 * ```
 *
 * @tparam Read - callable as `hal::magnetometer::read_t()`; returns all three
 * axes
 */
export template<class Read>
  requires hal::callable<Read, hal::magnetometer::read_t()>
class lambda_magnetometer final : public hal::magnetometer
{
public:
  /**
   * @param p_read - called by every `read()`
   */
  constexpr explicit lambda_magnetometer(Read p_read)
    : m_read(std::move(p_read))
  {
  }

private:
  hal::magnetometer::read_t driver_read() override
  {
    return m_read();
  }

  Read m_read;
};

/**
 * @ingroup LambdaAdapters
 * @brief A `hal::rotation_sensor` whose `read()` calls a callable
 *
 * The scale never changes, so it's a value, not a callable.
 *
 * ```cpp
 * hal::lambda_rotation_sensor encoder(
 *   [] { return hal::i64{ vendor_encoder_count() }; },
 *   { .counts = 4096, .revolutions = 1 });
 * ```
 *
 * @tparam Read - callable as `hal::i64()`; returns the count
 */
export template<class Read>
  requires hal::callable<Read, hal::i64()>
class lambda_rotation_sensor final : public hal::rotation_sensor
{
public:
  /**
   * @param p_read - called by every `read()`
   * @param p_scale - what `scale()` returns
   */
  constexpr lambda_rotation_sensor(Read p_read, hal::rotation_scale p_scale)
    : m_read(std::move(p_read))
    , m_scale(p_scale)
  {
  }

private:
  hal::i64 driver_read() override
  {
    return m_read();
  }

  hal::rotation_scale driver_scale() override
  {
    return m_scale;
  }

  Read m_read;
  hal::rotation_scale m_scale;
};

/**
 * @ingroup LambdaAdapters
 * @brief The callables a `hal::lambda_input_pin` calls
 *
 * Give it as a named aggregate, so the template arguments can be deduced:
 * `hal::lambda_input_pin pin(hal::input_pin_lambdas{ ... })`.
 *
 * @tparam Configure - callable as `void(hal::pin_settings const&)`
 * @tparam Level - callable as `bool()`
 */
export template<class Configure, class Level>
  requires hal::callable<Configure, void(hal::pin_settings const&)> and
           hal::callable<Level, bool()>
struct input_pin_lambdas
{
  /// Called by `configure()`
  Configure configure;
  /// Called by `level()`; returns true when the pin is high
  Level level;
};

/**
 * @ingroup LambdaAdapters
 * @brief A `hal::input_pin` whose functions call callables
 *
 * ```cpp
 * hal::lambda_input_pin button(hal::input_pin_lambdas{
 *   .configure = [](hal::pin_settings const&) {},
 *   .level = [] { return vendor_gpio_read(4); },
 * });
 * ```
 */
export template<class Configure, class Level>
class lambda_input_pin final : public hal::input_pin
{
public:
  /**
   * @param p_lambdas - the callables to call
   */
  constexpr explicit lambda_input_pin(
    input_pin_lambdas<Configure, Level> p_lambdas)
    : m_lambdas(std::move(p_lambdas))
  {
  }

private:
  void driver_configure(hal::pin_settings const& p_settings) override
  {
    m_lambdas.configure(p_settings);
  }

  bool driver_level() override
  {
    return m_lambdas.level();
  }

  input_pin_lambdas<Configure, Level> m_lambdas;
};

/**
 * @ingroup LambdaAdapters
 * @brief The callables a `hal::lambda_output_pin` calls
 *
 * `level()` and `level(bool)` share a name, so the getter's field is
 * `read_level`.
 *
 * @tparam Configure - callable as `void(hal::pin_settings const&)`
 * @tparam Level - callable as `void(bool)`
 * @tparam ReadLevel - callable as `bool()`
 */
export template<class Configure, class Level, class ReadLevel>
  requires hal::callable<Configure, void(hal::pin_settings const&)> and
           hal::callable<Level, void(bool)> and hal::callable<ReadLevel, bool()>
struct output_pin_lambdas
{
  /// Called by `configure()`
  Configure configure;
  /// Called by `level(bool)`; true sets the pin high
  Level level;
  /// Called by `level()`; returns true when the pin is high
  ReadLevel read_level;
};

/**
 * @ingroup LambdaAdapters
 * @brief A `hal::output_pin` whose functions call callables
 *
 * ```cpp
 * hal::lambda_output_pin led(hal::output_pin_lambdas{
 *   .configure = [](hal::pin_settings const&) {},
 *   .level = [](bool p_high) { vendor_gpio_write(13, p_high); },
 *   .read_level = [] { return vendor_gpio_read(13); },
 * });
 * ```
 */
export template<class Configure, class Level, class ReadLevel>
class lambda_output_pin final : public hal::output_pin
{
public:
  /**
   * @param p_lambdas - the callables to call
   */
  constexpr explicit lambda_output_pin(
    output_pin_lambdas<Configure, Level, ReadLevel> p_lambdas)
    : m_lambdas(std::move(p_lambdas))
  {
  }

private:
  void driver_configure(hal::pin_settings const& p_settings) override
  {
    m_lambdas.configure(p_settings);
  }

  bool driver_level() override
  {
    return m_lambdas.read_level();
  }

  void driver_level(bool p_high) override
  {
    m_lambdas.level(p_high);
  }

  output_pin_lambdas<Configure, Level, ReadLevel> m_lambdas;
};

/**
 * @ingroup LambdaAdapters
 * @brief The callables a `hal::lambda_steady_clock` calls
 *
 * @tparam Frequency - callable as `hal::hertz()`
 * @tparam Uptime - callable as `hal::u64()`
 */
export template<class Frequency, class Uptime>
  requires hal::callable<Frequency, hal::hertz()> and
           hal::callable<Uptime, hal::u64()>
struct steady_clock_lambdas
{
  /// Called by `frequency()`; must return a positive frequency
  Frequency frequency;
  /// Called by `uptime()`; must never decrease
  Uptime uptime;
};

/**
 * @ingroup LambdaAdapters
 * @brief A `hal::steady_clock` whose functions call callables
 *
 * ```cpp
 * hal::lambda_steady_clock clock(hal::steady_clock_lambdas{
 *   .frequency = [] { return hal::hertz{ 1'000'000, hal::hertz::unit }; },
 *   .uptime = [] { return vendor_microseconds_since_boot(); },
 * });
 * ```
 */
export template<class Frequency, class Uptime>
class lambda_steady_clock final : public hal::steady_clock
{
public:
  /**
   * @param p_lambdas - the callables to call
   */
  constexpr explicit lambda_steady_clock(
    steady_clock_lambdas<Frequency, Uptime> p_lambdas)
    : m_lambdas(std::move(p_lambdas))
  {
  }

private:
  hal::hertz driver_frequency() override
  {
    return m_lambdas.frequency();
  }

  hal::u64 driver_uptime() override
  {
    return m_lambdas.uptime();
  }

  steady_clock_lambdas<Frequency, Uptime> m_lambdas;
};

/**
 * @ingroup LambdaAdapters
 * @brief The callables a `hal::lambda_velocity_motor` calls
 *
 * @tparam Enable - callable as `void(bool)`
 * @tparam Velocity - callable as `void(hal::microdegrees_per_second)`
 * @tparam Status - callable as `hal::velocity_motor::status_t()`
 * @tparam VelocityRange - callable as `hal::velocity_motor::range_t()`
 */
export template<class Enable, class Velocity, class Status, class VelocityRange>
  requires hal::callable<Enable, void(bool)> and
           hal::callable<Velocity, void(hal::microdegrees_per_second)> and
           hal::callable<Status, hal::velocity_motor::status_t()> and
           hal::callable<VelocityRange, hal::velocity_motor::range_t()>
struct velocity_motor_lambdas
{
  /// Called by `enable()`
  Enable enable;
  /// Called by `velocity()`, with the velocity already saturated
  Velocity velocity;
  /// Called by `status()`
  Status status;
  /// Called by `velocity_range()`, and by `velocity()` to saturate
  VelocityRange velocity_range;
};

/**
 * @ingroup LambdaAdapters
 * @brief A `hal::velocity_motor` whose functions call callables
 *
 * `velocity()` saturates at `velocity_range().max` before it calls the
 * `velocity` callable, so the callable never sees a velocity out of range.
 *
 * ```cpp
 * hal::lambda_velocity_motor wheel(hal::velocity_motor_lambdas{
 *   .enable = [](bool p_state) { vendor_motor_enable(p_state); },
 *   .velocity =
 *     [](hal::microdegrees_per_second p_velocity) {
 *       vendor_motor_set_rpm(hal::to_rpm(p_velocity));
 *     },
 *   .status = [] { return hal::velocity_motor::status_t{ read_velocity() }; },
 *   .velocity_range =
 *     [] { return hal::velocity_motor::range_t{ max_velocity }; },
 * });
 * ```
 */
export template<class Enable, class Velocity, class Status, class VelocityRange>
class lambda_velocity_motor final : public hal::velocity_motor
{
public:
  /**
   * @param p_lambdas - the callables to call
   */
  constexpr explicit lambda_velocity_motor(
    velocity_motor_lambdas<Enable, Velocity, Status, VelocityRange> p_lambdas)
    : m_lambdas(std::move(p_lambdas))
  {
  }

private:
  void driver_enable(bool p_state) override
  {
    m_lambdas.enable(p_state);
  }

  void driver_velocity(hal::microdegrees_per_second p_velocity) override
  {
    auto const max = m_lambdas.velocity_range().max;
    m_lambdas.velocity(std::clamp(p_velocity, -max, max));
  }

  status_t driver_status() override
  {
    return m_lambdas.status();
  }

  range_t driver_velocity_range() override
  {
    return m_lambdas.velocity_range();
  }

  velocity_motor_lambdas<Enable, Velocity, Status, VelocityRange> m_lambdas;
};

/**
 * @ingroup LambdaAdapters
 * @brief The channel count and callables a `hal::lambda_pwm16` calls
 *
 * The channel count never changes, so it's a value, not a callable.
 * `frequency()` and `frequency(hertz)` share a name, so the getter's field is
 * `read_frequency`.
 *
 * @tparam Frequency - callable as `void(hal::hertz)`
 * @tparam ReadFrequency - callable as `hal::hertz()`
 * @tparam DutyCycle - callable as `void(hal::u8, hal::upercent16)`
 */
export template<class Frequency, class ReadFrequency, class DutyCycle>
  requires hal::callable<Frequency, void(hal::hertz)> and
           hal::callable<ReadFrequency, hal::hertz()> and
           hal::callable<DutyCycle, void(hal::u8, hal::upercent16)>
struct pwm16_lambdas
{
  /// The number of channels
  hal::u8 channel_count;
  /// Called by `frequency(hertz)`
  Frequency frequency;
  /// Called by `frequency()`; returns the frequency the hardware makes
  ReadFrequency read_frequency;
  /// Called with a channel number, always less than `channel_count`, and a
  /// duty cycle
  DutyCycle duty_cycle;
};

/**
 * @ingroup LambdaAdapters
 * @brief A `hal::pwm16` whose functions call callables
 *
 * Setting several channels at once calls `duty_cycle` once per channel.
 *
 * ```cpp
 * hal::lambda_pwm16 pwm(hal::pwm16_lambdas{
 *   .channel_count = 4,
 *   .frequency = [](hal::hertz p_frequency) {
 * vendor_pwm_frequency(p_frequency); }, .read_frequency = [] { return
 * vendor_pwm_read_frequency(); }, .duty_cycle = [](hal::u8 p_channel,
 * hal::upercent16 p_duty_cycle) { vendor_pwm_duty(p_channel,
 * p_duty_cycle.value());
 *   },
 * });
 * ```
 */
export template<class Frequency, class ReadFrequency, class DutyCycle>
class lambda_pwm16 final : public hal::pwm16
{
public:
  /**
   * @param p_lambdas - the channel count and callables
   */
  constexpr explicit lambda_pwm16(
    pwm16_lambdas<Frequency, ReadFrequency, DutyCycle> p_lambdas)
    : m_lambdas(std::move(p_lambdas))
  {
  }

private:
  hal::u8 driver_channel_count() override
  {
    return m_lambdas.channel_count;
  }

  void driver_frequency(hal::hertz p_frequency) override
  {
    m_lambdas.frequency(p_frequency);
  }

  hal::hertz driver_frequency() override
  {
    return m_lambdas.read_frequency();
  }

  void driver_duty_cycle(hal::u8 p_channel,
                         hal::upercent16 p_duty_cycle) override
  {
    m_lambdas.duty_cycle(p_channel, p_duty_cycle);
  }

  pwm16_lambdas<Frequency, ReadFrequency, DutyCycle> m_lambdas;
};
}  // namespace hal::inline v6
