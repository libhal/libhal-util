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

export module hal.util:bit_bang_i2c;

import std;

import hal;
import scatter_span;

namespace hal::inline v6 {
/**
 * @ingroup I2CUtils
 * @brief An i2c bus driven in software on two pins
 *
 * For a board whose processor has no i2c peripheral on the pins it needs, or
 * whose platform library doesn't have an i2c driver yet. A hardware i2c
 * peripheral is faster and doesn't tie up the processor, so prefer one when it
 * exists.
 *
 * SCL and SDA are output pins in open-drain mode with pull-ups. The driver
 * reads each pin back to see what the bus is doing, so an output pin's
 * `level()` must report the pin's real state, as it does in open-drain mode.
 * The low and high parts of each SCL period are timed by busy-waiting on a
 * steady clock.
 *
 * The bus runs at or below the clock rate in `hal::i2c_settings`. SCL is low
 * for 52% of each period and high for 48%, which meets the minimum low and
 * high times of standard mode, fast mode and fast mode plus. Each part is
 * rounded up to whole ticks of the steady clock, so pick a steady clock much
 * faster than the bus: at least 20 times the clock rate keeps the rounding
 * under 10%. Each part is counted from when the previous edge was due, so the
 * time the driver's calls take falls inside it. A part runs long only when
 * those calls take longer than the part itself.
 *
 * The bus can't run faster than the driver's own work allows. Each bit makes
 * at least seven virtual calls: three pin writes, two pin reads and two
 * `uptime()` calls, plus more `uptime()` calls while it waits. For example,
 * on an STM32F103 at 72 MHz, each call takes about 35 cycles and a bit takes
 * about 400 cycles in all, so the bus tops out near 180 kHz. Asking for fast
 * mode's 400 kHz there gives about 180 kHz. The low and high times still meet
 * their minimums; the bus is only slower than asked. On processors like this,
 * use 100 kHz, and measure the real rate.
 *
 * The driver follows `hal::i2c`'s rules for every failure. It throws
 * `hal::resource_unavailable_try_again` if SCL or SDA is low when a
 * transaction starts, or if it loses arbitration: it sent a 1 and read a 0.
 * The time limit counts only the bus's own time and the time devices hold SCL
 * low. When the driver runs late, because its calls are slow or an interrupt
 * ran, the deadline moves back by as much. So a slow processor or slow pins
 * never cause `hal::timed_out`; only a device holding SCL low does.
 *
 * The processor busy-waits for the whole transaction, so only interrupts can
 * run until it ends. An interrupt in the middle holds SCL where it is, which
 * stretches the bus. i2c allows this. Its time counts toward the time limit
 * only if it runs while a device is holding SCL low.
 *
 * ```cpp
 * hal::bit_bang_i2c i2c(scl_pin, sda_pin, steady_clock, {
 *   .clock_rate = 100 * kHz,
 * });
 * hal::sensor::tmp102 thermometer(i2c);
 * ```
 */
export class bit_bang_i2c final : public hal::i2c
{
public:
  /**
   * @brief Create an i2c bus on two pins and release both lines
   *
   * Configures both pins as open drain with pull-ups, and sets both high, so
   * the bus is idle.
   *
   * @pre `p_settings.clock_rate` is above 0 Hz.
   * @param p_scl - the clock pin. It must outlive the bus.
   * @param p_sda - the data pin. It must outlive the bus.
   * @param p_steady_clock - the clock that times each SCL period. It must
   * outlive the bus.
   * @param p_settings - the bus's clock rate and slack
   * @throws hal::operation_not_supported - if a pin can't be configured as
   * open drain with a pull-up.
   */
  bit_bang_i2c(hal::ref<hal::output_pin> p_scl [[clang::lifetimebound]],
               hal::ref<hal::output_pin> p_sda [[clang::lifetimebound]],
               hal::ref<hal::steady_clock> p_steady_clock
               [[clang::lifetimebound]],
               hal::i2c_settings const& p_settings = {});

  bit_bang_i2c(bit_bang_i2c const&) = delete;
  bit_bang_i2c& operator=(bit_bang_i2c const&) = delete;
  bit_bang_i2c(bit_bang_i2c&&) = delete;
  bit_bang_i2c& operator=(bit_bang_i2c&&) = delete;
  ~bit_bang_i2c() = default;

private:
  void driver_transaction(hal::byte p_address,
                          mem::scatter_span<hal::byte const> p_data_out,
                          mem::scatter_span<hal::byte> p_data_in) override;

  /// Busy-wait until this many steady clock ticks after the previous edge;
  /// if that's already past, move the deadline back by how late it is
  void wait(hal::u64 p_ticks);
  /// Release SCL and wait for it to go high, while a device stretches it
  void release_scl();
  /// Release both lines, so a failed transaction doesn't hold the bus
  void release_bus();
  /// Send a start condition, from an idle bus
  void start();
  /// Send a repeated start, with SCL low
  void repeated_start();
  /// Send a stop condition, with SCL low
  void stop();
  /// Send one bit; throws on lost arbitration
  void write_bit(bool p_bit);
  /// Read one bit
  bool read_bit();
  /// Send one byte; returns true if the device acknowledged it
  bool write_byte(hal::byte p_byte);
  /// Read one byte, then acknowledge it or not
  hal::byte read_byte(bool p_acknowledge);

  hal::ref<hal::output_pin> m_scl;
  hal::ref<hal::output_pin> m_sda;
  hal::ref<hal::steady_clock> m_steady_clock;
  /// Steady clock ticks SCL stays low in each period, rounded up
  hal::u64 m_low_ticks;
  /// Steady clock ticks SCL stays high in each period, rounded up
  hal::u64 m_high_ticks;
  /// Steady clock ticks in the slack, rounded up
  hal::u64 m_slack_ticks;
  /// When the current transaction runs out of time, in steady clock ticks;
  /// moves back whenever the driver runs late
  hal::u64 m_deadline = 0;
  /// When the latest edge was due, or went out if it was late, in steady
  /// clock ticks
  hal::u64 m_edge = 0;
  /// Bytes the current transaction has transferred, for exceptions
  hal::u32 m_progress = 0;
};
}  // namespace hal::inline v6
