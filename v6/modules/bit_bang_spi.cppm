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

export module hal.util:bit_bang_spi;

import std;

import hal;
import scatter_span;

namespace hal::inline v6 {
/**
 * @ingroup SPI
 * @brief An spi bus driven in software on three pins
 *
 * For a board whose processor has no spi peripheral on the pins it needs, or
 * whose platform library doesn't have an spi driver yet. A hardware spi
 * peripheral is much faster and doesn't tie up the processor, so prefer one
 * when it exists.
 *
 * SCK and COPI are output pins, and CIPO is an input pin. Like any
 * `hal::raw_spi_bus`, the bus has no chip select: give it to
 * `hal::spi_bus_manager` with each device's chip select pin. Each half of an
 * SCK period is timed by busy-waiting on a steady clock. All four spi modes
 * are supported.
 *
 * `clock_rate()` reports the rate of the half periods, rounded down to whole
 * hertz. Each half period is counted from when the previous edge was due, so
 * the time the driver's calls take falls inside it. The real rate drops below
 * `clock_rate()` only when those calls take longer than a half period, as they
 * do at high rates or with slow pins, such as an I/O expander's. The bus is
 * never faster than the rate asked for.
 *
 * The bus can't run faster than the driver's own work allows. Each bit makes
 * eight virtual calls: three pin writes, one pin read and four `uptime()`
 * calls. For example, on an STM32F103 at 72 MHz, each call takes about 35
 * cycles and a bit takes about 395 cycles in all, so the bus tops out near
 * 180 kHz, whatever rate is asked for.
 *
 * The processor busy-waits for the whole transfer, so only interrupts can run
 * until it ends. An interrupt in the middle stretches one SCK period. That's
 * acceptable for spi: devices shift data on SCK's edges, whenever they come.
 *
 * ```cpp
 * hal::bit_bang_spi spi(sck_pin, copi_pin, cipo_pin, steady_clock, {
 *   .clock_rate = 250 * kHz,
 *   .bus_mode = hal::spi_mode::m0,
 * });
 * ```
 */
export class bit_bang_spi final : public hal::raw_spi_bus
{
public:
  /**
   * @brief Create an spi bus on three pins and configure it
   *
   * Configures the pins, then the bus, which sets SCK to its idle level.
   *
   * @param p_sck - the clock pin. It must outlive the bus.
   * @param p_copi - the controller out, peripheral in pin. It must outlive
   * the bus.
   * @param p_cipo - the controller in, peripheral out pin. It must outlive
   * the bus.
   * @param p_steady_clock - the clock that times each half period. It must
   * outlive the bus.
   * @param p_settings - the bus's clock rate and mode
   * @throws hal::operation_not_supported - if a pin can't be configured, or
   * the clock rate is 0 Hz.
   */
  bit_bang_spi(hal::ref<hal::output_pin> p_sck [[clang::lifetimebound]],
               hal::ref<hal::output_pin> p_copi [[clang::lifetimebound]],
               hal::ref<hal::input_pin> p_cipo [[clang::lifetimebound]],
               hal::ref<hal::steady_clock> p_steady_clock
               [[clang::lifetimebound]],
               hal::spi_settings const& p_settings = {});

  bit_bang_spi(bit_bang_spi const&) = delete;
  bit_bang_spi& operator=(bit_bang_spi const&) = delete;
  bit_bang_spi(bit_bang_spi&&) = delete;
  bit_bang_spi& operator=(bit_bang_spi&&) = delete;
  ~bit_bang_spi() = default;

private:
  void driver_configure(hal::spi_settings const& p_settings) override;
  hal::hertz driver_clock_rate(hal::spi_settings const& p_settings) override;
  void driver_transfer(mem::scatter_span<hal::byte const> p_data_out,
                       mem::scatter_span<hal::byte> p_data_in,
                       hal::byte p_filler) override;

  /// Steady clock ticks in half an SCK period for a clock rate
  [[nodiscard]] hal::u64 half_period_ticks(hal::hertz p_clock_rate);
  /// Busy-wait until half an SCK period after the previous edge
  void wait_half_period();
  /// Send one byte and return the byte received with it
  hal::byte exchange(hal::byte p_byte);

  hal::ref<hal::output_pin> m_sck;
  hal::ref<hal::output_pin> m_copi;
  hal::ref<hal::input_pin> m_cipo;
  hal::ref<hal::steady_clock> m_steady_clock;
  /// Steady clock ticks in half an SCK period, rounded up
  hal::u64 m_half_period_ticks = 1;
  /// When the latest edge was due, in steady clock ticks
  hal::u64 m_edge = 0;
  /// SCK's level between transfers: CPOL
  bool m_idle_high = false;
  /// Change COPI on the leading edge and sample on the trailing one: CPHA
  bool m_sample_on_trailing_edge = false;
};
}  // namespace hal::inline v6
