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
}  // namespace hal::inline v6
