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

import :bit_bang_i2c;
import :i2c;
import :math;
import :steady_clock;

// The bus's timing and conditions follow the I2C specification, UM10204
// revision 7.0, section 3.1: https://www.nxp.com/docs/en/user-guide/UM10204.pdf
namespace hal::inline v6 {
// Swapped pins fail on the first transaction, since no device acknowledges
// its address, and the parameter names say which is which.
// NOLINTNEXTLINE(bugprone-easily-swappable-parameters)
bit_bang_i2c::bit_bang_i2c(hal::ref<hal::output_pin> p_scl,
                           hal::ref<hal::output_pin> p_sda,
                           hal::ref<hal::steady_clock> p_steady_clock,
                           hal::i2c_settings const& p_settings)
  : m_scl(p_scl)
  , m_sda(p_sda)
  , m_steady_clock(p_steady_clock)
{
  constexpr hal::pin_settings open_drain{
    .resistor = hal::pin_resistor::pull_up,
    .open_drain = true,
  };
  m_scl->configure(open_drain);
  m_sda->configure(open_drain);
  m_sda->level(true);
  m_scl->level(true);

  hal::u64 const clock_hz =
    m_steady_clock->frequency().numerical_value_in(hal::hertz::unit);
  hal::u64 const bus_hz =
    p_settings.clock_rate.numerical_value_in(hal::hertz::unit);
  // SCL is low for 52% of each period and high for 48%. That meets the
  // minimum low and high times of standard mode (4.7 µs and 4.0 µs of 10 µs),
  // fast mode (1.3 µs and 0.6 µs of 2.5 µs) and fast mode plus (0.5 µs and
  // 0.26 µs of 1 µs). Rounding up to whole ticks keeps each part at least that
  // long, so the bus never runs faster than asked.
  constexpr hal::u64 low_percent = 52;
  constexpr hal::u64 high_percent = 100 - low_percent;
  m_low_ticks = hal::divide<hal::rounding::ceil, hal::u64>(
    { .num = clock_hz * low_percent, .den = bus_hz * 100 });
  m_high_ticks = hal::divide<hal::rounding::ceil, hal::u64>(
    { .num = clock_hz * high_percent, .den = bus_hz * 100 });
  m_slack_ticks =
    hal::deadline_ticks(m_steady_clock->frequency(), p_settings.slack);
}

void bit_bang_i2c::wait(hal::u64 p_ticks)
{
  // A part of the period lasts p_ticks from the previous edge. That covers
  // the time the pin calls took to change the pins, plus the time remaining
  // until the next edge, which this waits out.
  //
  // It also sets up the next edge: m_edge becomes when the caller's next pin
  // change goes out, p_ticks after the previous edge, or now if the pin calls
  // ran late. The wait after that edge counts from it, so a late edge doesn't
  // shorten the part that follows.
  auto const due = m_edge + p_ticks;
  auto const now = m_steady_clock->uptime();
  if (now >= due) {
    // The pin calls ran late, so the driver is slow, not the bus. The
    // deadline moves back by as much, so the time limit counts only the
    // bus's own time and the time devices hold SCL low.
    auto const late = now - due;
    auto const room = std::numeric_limits<hal::u64>::max() - m_deadline;
    m_deadline += std::min(late, room);
    m_edge = now;
    return;
  }
  m_edge = due;
  while (m_steady_clock->uptime() < m_edge) {
    continue;
  }
}

void bit_bang_i2c::release_bus()
{
  m_sda->level(true);
  m_scl->level(true);
}

void bit_bang_i2c::release_scl()
{
  m_scl->level(true);
  if (m_scl->level()) {
    return;
  }
  // A device holding SCL low is stretching the clock (UM10204 section 3.1.9)
  while (not m_scl->level()) {
    if (m_steady_clock->uptime() >= m_deadline) {
      release_bus();
      throw hal::timed_out(this, m_progress);
    }
  }
  // The high time counts from when SCL really rose
  m_edge = m_steady_clock->uptime();
}

void bit_bang_i2c::start()
{
  // Both lines high means the bus is free (UM10204 section 3.1.4)
  if (not m_scl->level() or not m_sda->level()) {
    throw hal::resource_unavailable_try_again(this);
  }
  // START: SDA falls while SCL is high
  m_edge = m_steady_clock->uptime();
  m_sda->level(false);
  wait(m_high_ticks);
  m_scl->level(false);
  wait(m_low_ticks);
}

void bit_bang_i2c::repeated_start()
{
  m_sda->level(true);
  wait(m_low_ticks);
  release_scl();
  // Another controller holding SDA low has the bus
  if (not m_sda->level()) {
    release_bus();
    throw hal::resource_unavailable_try_again(this);
  }
  wait(m_high_ticks);
  m_sda->level(false);
  wait(m_high_ticks);
  m_scl->level(false);
  wait(m_low_ticks);
}

void bit_bang_i2c::stop()
{
  m_sda->level(false);
  wait(m_low_ticks);
  release_scl();
  wait(m_high_ticks);
  // STOP: SDA rises while SCL is high. Then the bus stays free for at least
  // the low time before the next start, as the bus free time requires.
  m_sda->level(true);
  wait(m_low_ticks);
}

void bit_bang_i2c::write_bit(bool p_bit)
{
  // SDA changes only while SCL is low (UM10204 section 3.1.3)
  m_sda->level(p_bit);
  wait(m_low_ticks);
  release_scl();
  // Sending a 1 and reading a 0 means another controller is sending a 0 and
  // has won arbitration (UM10204 section 3.1.8)
  if (p_bit and not m_sda->level()) {
    release_bus();
    throw hal::resource_unavailable_try_again(this);
  }
  wait(m_high_ticks);
  m_scl->level(false);
}

bool bit_bang_i2c::read_bit()
{
  m_sda->level(true);
  wait(m_low_ticks);
  release_scl();
  // The device set SDA before SCL rose, and holds it while SCL is high
  bool const bit = m_sda->level();
  wait(m_high_ticks);
  m_scl->level(false);
  return bit;
}

bool bit_bang_i2c::write_byte(hal::byte p_byte)
{
  // Most significant bit first (UM10204 section 3.1.5)
  for (hal::u32 bit = 8; bit > 0; bit--) {
    write_bit(((hal::u32{ p_byte } >> (bit - 1U)) & 1U) != 0);
  }
  // The device acknowledges by pulling SDA low (UM10204 section 3.1.6)
  return not read_bit();
}

hal::byte bit_bang_i2c::read_byte(bool p_acknowledge)
{
  hal::u32 value = 0;
  for (hal::u32 bit = 0; bit < 8; bit++) {
    value = (value << 1U) | hal::u32{ read_bit() };
  }
  // Acknowledge is active low: SDA low acknowledges, SDA high doesn't
  // (UM10204 section 3.1.6)
  write_bit(not p_acknowledge);
  return static_cast<hal::byte>(value);
}

void bit_bang_i2c::driver_transaction(
  hal::byte p_address,
  mem::scatter_span<hal::byte const> p_data_out,
  mem::scatter_span<hal::byte> p_data_in)
{
  if (p_data_out.empty() and p_data_in.empty()) {
    return;
  }

  // The time limit from hal::i2c: twice the transaction's own length, plus
  // the slack, counted from now
  auto const clocks =
    hal::i2c_transaction_clocks(p_data_out.length(), p_data_in.length());
  auto const period_ticks = m_low_ticks + m_high_ticks;
  auto const limit = (2 * clocks * period_ticks) + m_slack_ticks;
  auto const now = m_steady_clock->uptime();
  auto const max_ticks = std::numeric_limits<hal::u64>::max();
  m_deadline = (limit > (max_ticks - now)) ? max_ticks : (now + limit);
  m_progress = 0;

  start();

  if (not p_data_out.empty()) {
    if (not write_byte(
          hal::to_8_bit_address(p_address, hal::i2c_operation::write))) {
      stop();
      throw hal::no_such_device(p_address, this);
    }
    for (auto const byte : p_data_out) {
      if (not write_byte(byte)) {
        stop();
        throw hal::broken_pipe(this, m_progress);
      }
      m_progress++;
    }
    if (not p_data_in.empty()) {
      repeated_start();
    }
  }

  if (not p_data_in.empty()) {
    if (not write_byte(
          hal::to_8_bit_address(p_address, hal::i2c_operation::read))) {
      stop();
      // A device that took the write but not the read address answered, so
      // the device is there: that's a refusal, not a missing device.
      if (not p_data_out.empty()) {
        throw hal::broken_pipe(this, m_progress);
      }
      throw hal::no_such_device(p_address, this);
    }
    auto remaining = p_data_in.length();
    for (auto& byte : p_data_in) {
      remaining--;
      // Acknowledge every byte but the last, which tells the device to stop
      // sending (UM10204 section 3.1.6)
      byte = read_byte(remaining != 0);
      m_progress++;
    }
  }

  stop();
}
}  // namespace hal::inline v6
