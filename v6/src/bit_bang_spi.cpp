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

module hal.util;

import std;

import hal;
import scatter_span;

import :bit_bang_spi;
import :math;

namespace hal::inline v6 {
// The pins have different roles, and swapping SCK and COPI fails the first
// transfer, so the names are enough to keep them apart.
// NOLINTNEXTLINE(bugprone-easily-swappable-parameters)
bit_bang_spi::bit_bang_spi(hal::ref<hal::output_pin> p_sck,
                           hal::ref<hal::output_pin> p_copi,
                           hal::ref<hal::input_pin> p_cipo,
                           hal::ref<hal::steady_clock> p_steady_clock,
                           hal::spi_settings const& p_settings)
  : m_sck(p_sck)
  , m_copi(p_copi)
  , m_cipo(p_cipo)
  , m_steady_clock(p_steady_clock)
{
  constexpr hal::pin_settings push_pull{ .open_drain = false };
  m_sck->configure(push_pull);
  m_copi->configure(push_pull);
  m_cipo->configure({});
  bit_bang_spi::driver_configure(p_settings);
}

hal::u64 bit_bang_spi::half_period_ticks(hal::hertz p_clock_rate)
{
  hal::u64 const clock_hz =
    m_steady_clock->frequency().numerical_value_in(hal::hertz::unit);
  hal::u64 const bus_hz = p_clock_rate.numerical_value_in(hal::hertz::unit);
  // Rounding up keeps each half period at least as long as the clock rate's,
  // so the bus never runs faster than asked. One tick is the shortest.
  return std::max(hal::u64{ 1 },
                  hal::divide<hal::rounding::ceil, hal::u64>(
                    { .num = clock_hz, .den = 2 * bus_hz }));
}

hal::hertz bit_bang_spi::driver_clock_rate(hal::spi_settings const& p_settings)
{
  // Any rate down to 1 Hz is a whole number of ticks. 0 Hz never clocks.
  if (p_settings.clock_rate.numerical_value_in(hal::hertz::unit) == 0) {
    return { 1, hal::hertz::unit };
  }
  hal::u64 const clock_hz =
    m_steady_clock->frequency().numerical_value_in(hal::hertz::unit);
  auto const ticks = half_period_ticks(p_settings.clock_rate);
  return { static_cast<hal::u32>(clock_hz / (2 * ticks)), hal::hertz::unit };
}

void bit_bang_spi::driver_configure(hal::spi_settings const& p_settings)
{
  if (driver_clock_rate(p_settings) > p_settings.clock_rate) {
    throw hal::operation_not_supported(this);
  }
  m_half_period_ticks = half_period_ticks(p_settings.clock_rate);
  // CPOL is bit 1 of the mode number, and CPHA is bit 0
  auto const mode = std::to_underlying(p_settings.bus_mode);
  m_idle_high = (mode & 0b10U) != 0;
  m_sample_on_trailing_edge = (mode & 0b01U) != 0;
  m_sck->level(m_idle_high);
}

void bit_bang_spi::wait_half_period()
{
  // A half period lasts its ticks from the previous edge. That covers the
  // time the pin calls took to change the pins, plus the time remaining
  // until the next edge, which this waits out. If the pin calls took longer
  // than a half period, nothing is left to wait.
  //
  // It also sets up the next edge: m_edge becomes when the caller's next pin
  // change goes out, a half period after the previous edge, or now if the pin
  // calls ran late. The wait after that edge counts from it, so a late edge
  // doesn't shorten the half period that follows.
  m_edge = std::max(m_edge + m_half_period_ticks, m_steady_clock->uptime());
  while (m_steady_clock->uptime() < m_edge) {
    continue;
  }
}

hal::byte bit_bang_spi::exchange(hal::byte p_byte)
{
  hal::u32 received = 0;
  // Most significant bit first, as hal::raw_spi_bus requires
  for (hal::u32 bit = 8; bit > 0; bit--) {
    bool const out = ((hal::u32{ p_byte } >> (bit - 1U)) & 1U) != 0;
    bool in = false;
    if (m_sample_on_trailing_edge) {
      // CPHA = 1: change COPI on the leading edge, sample on the trailing
      // one. The device holds CIPO until the next leading edge, so reading it
      // just after the trailing edge keeps that edge straight out of the wait.
      m_sck->level(not m_idle_high);
      m_copi->level(out);
      wait_half_period();
      m_sck->level(m_idle_high);
      in = m_cipo->level();
      wait_half_period();
    } else {
      // CPHA = 0: COPI is ready before the leading edge, which samples it
      m_copi->level(out);
      wait_half_period();
      m_sck->level(not m_idle_high);
      in = m_cipo->level();
      wait_half_period();
      m_sck->level(m_idle_high);
    }
    received = (received << 1U) | hal::u32{ in };
  }
  return static_cast<hal::byte>(received);
}

void bit_bang_spi::driver_transfer(
  mem::scatter_span<hal::byte const> p_data_out,
  mem::scatter_span<hal::byte> p_data_in,
  hal::byte p_filler)
{
  m_edge = m_steady_clock->uptime();
  auto out = p_data_out.begin();
  auto const out_end = p_data_out.end();
  auto in = p_data_in.begin();
  auto const in_end = p_data_in.end();
  while ((out != out_end) or (in != in_end)) {
    hal::byte to_send = p_filler;
    if (out != out_end) {
      to_send = *out;
      ++out;
    }
    auto const received = exchange(to_send);
    if (in != in_end) {
      *in = received;
      ++in;
    }
  }
}
}  // namespace hal::inline v6
