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

using namespace mp_units::si::unit_symbols;

namespace {
using bytes = std::vector<hal::byte>;
constexpr hal::byte device_address = 0x48;
/// The address byte for a write: the address, then a 0
constexpr hal::byte write_address_byte = 0x90;
/// The address byte for a read: the address, then a 1
constexpr hal::byte read_address_byte = 0x91;

/// One transaction as the simulated device saw it, from START to STOP
struct seen_transaction
{
  hal::byte address_byte = 0;
  bytes written;
  bool stopped = false;
};

/**
 * @brief Two open-drain lines with one simulated i2c device on them
 *
 * The device watches the controller's edges, acknowledges its address,
 * records what it's sent and sends `reply` back. Each line reads low if
 * anyone pulls it low.
 */
class i2c_bus
{
public:
  /// Bytes the device sends when read
  bytes reply;
  /// The device stops acknowledging after this many written bytes
  std::size_t acknowledge_limit = std::numeric_limits<std::size_t>::max();
  /// The device acknowledges a write but not a read
  bool refuse_read = false;
  /// Reads of SCL, during a transaction, that come back low while the device
  /// stretches the clock
  std::size_t stretch_reads = 0;
  /// The device starts stretching only once SCL has risen this many times
  std::size_t stretch_from_rise = 0;
  /// Something outside the controller holds SDA low, like another controller
  bool sda_held_low = false;
  /// Hold SDA low from the next start condition on, like another controller
  /// that started at the same time and is sending a 0
  bool hold_sda_after_start = false;
  /// Every transaction the device saw
  std::vector<seen_transaction> seen;

  void scl(bool p_high)
  {
    bool const rising = p_high and not m_controller_scl;
    bool const falling = not p_high and m_controller_scl;
    m_controller_scl = p_high;
    if (rising) {
      m_rises++;
      on_scl_rise();
    } else if (falling) {
      on_scl_fall();
    }
  }

  bool scl()
  {
    // A device only stretches the clock during a transaction
    if (m_controller_scl and stretch_reads > 0 and m_state != state::idle and
        m_rises >= stretch_from_rise) {
      stretch_reads--;
      return false;
    }
    return m_controller_scl;
  }

  void sda(bool p_high)
  {
    bool const was_high = sda();
    m_controller_sda = p_high;
    if (m_controller_scl) {
      if (was_high and not sda()) {
        on_start();
      } else if (not was_high and sda()) {
        on_stop();
      }
    }
  }

  [[nodiscard]] bool sda() const
  {
    return m_controller_sda and not m_device_sda_low and not sda_held_low;
  }

  [[nodiscard]] bool controller_released_both() const
  {
    return m_controller_scl and m_controller_sda;
  }

private:
  enum class state : hal::u8
  {
    idle,
    receiving,
    acknowledging,
    sending,
    controller_acknowledging,
  };

  void on_start()
  {
    if (hold_sda_after_start) {
      sda_held_low = true;
    }
    seen.push_back({});
    m_state = state::receiving;
    m_bits = 0;
    m_shift = 0;
    m_address_phase = true;
  }

  void on_stop()
  {
    if (not seen.empty()) {
      seen.back().stopped = true;
    }
    m_state = state::idle;
  }

  void on_scl_rise()
  {
    if (m_state == state::receiving) {
      m_shift =
        static_cast<hal::byte>((hal::u32{ m_shift } << 1U) | hal::u32{ sda() });
      m_bits++;
    } else if (m_state == state::controller_acknowledging) {
      m_controller_acknowledged = not sda();
    }
  }

  void on_scl_fall()
  {
    switch (m_state) {
      case state::receiving:
        if (m_bits == 8) {
          finish_received_byte();
        }
        break;
      case state::acknowledging:
        m_device_sda_low = false;
        m_bits = 0;
        if (m_reading) {
          m_state = state::sending;
          drive_next_bit();
        } else {
          m_state = state::receiving;
        }
        break;
      case state::sending:
        m_bits++;
        if (m_bits < 8) {
          drive_next_bit();
        } else {
          m_device_sda_low = false;
          m_state = state::controller_acknowledging;
        }
        break;
      case state::controller_acknowledging:
        if (m_controller_acknowledged) {
          m_sent++;
          m_bits = 0;
          m_state = state::sending;
          drive_next_bit();
        } else {
          m_state = state::idle;
        }
        break;
      case state::idle:
        break;
    }
  }

  void finish_received_byte()
  {
    bool acknowledge = false;
    if (m_address_phase) {
      m_address_phase = false;
      seen.back().address_byte = m_shift;
      m_reading = (hal::u32{ m_shift } & 1U) != 0;
      m_sent = 0;
      acknowledge =
        ((m_shift >> 1U) == device_address) and not(m_reading and refuse_read);
    } else {
      seen.back().written.push_back(m_shift);
      acknowledge = seen.back().written.size() <= acknowledge_limit;
    }
    m_shift = 0;
    if (acknowledge) {
      m_device_sda_low = true;
      m_state = state::acknowledging;
    } else {
      m_state = state::idle;
    }
  }

  void drive_next_bit()
  {
    hal::byte const value = (m_sent < reply.size()) ? reply[m_sent] : 0xFF;
    m_device_sda_low = ((hal::u32{ value } >> (7U - m_bits)) & 1U) == 0;
  }

  bool m_controller_scl = true;
  bool m_controller_sda = true;
  bool m_device_sda_low = false;
  bool m_address_phase = false;
  bool m_reading = false;
  bool m_controller_acknowledged = false;
  state m_state = state::idle;
  hal::u32 m_bits = 0;
  hal::byte m_shift = 0;
  std::size_t m_sent = 0;
  std::size_t m_rises = 0;
};

/// A 1 MHz steady clock that ticks once every time it's read
class ticking_clock final : public hal::steady_clock
{
public:
  hal::u64 ticks = 0;

private:
  hal::hertz driver_frequency() override
  {
    return 1 * MHz;
  }

  hal::u64 driver_uptime() override
  {
    return ticks++;
  }
};

/// One edge the controller drove on a line: when, and the new level
struct edge
{
  hal::u64 ticks;
  bool high;
};

/// One line of the bus as an output pin
class bus_pin final : public hal::output_pin
{
public:
  bus_pin(i2c_bus& p_bus, bool p_is_scl)
    : m_bus(&p_bus)
    , m_is_scl(p_is_scl)
  {
  }

  /// Make every call take this many ticks of the clock, like a GPIO driver
  /// that takes real time, and log the edges the controller drives
  void slow_down(ticking_clock& p_clock, hal::u64 p_ticks_per_call)
  {
    m_clock = &p_clock;
    m_ticks_per_call = p_ticks_per_call;
  }

  hal::pin_settings settings{};
  /// Edges the controller drove, once `slow_down()` gives the pin a clock
  std::vector<edge> edges;

private:
  void driver_configure(hal::pin_settings const& p_settings) override
  {
    settings = p_settings;
  }

  bool driver_level() override
  {
    take_time();
    return m_is_scl ? m_bus->scl() : m_bus->sda();
  }

  void driver_level(bool p_high) override
  {
    take_time();
    if (m_clock != nullptr and (m_high != p_high)) {
      edges.push_back({ .ticks = m_clock->ticks, .high = p_high });
    }
    m_high = p_high;
    if (m_is_scl) {
      m_bus->scl(p_high);
    } else {
      m_bus->sda(p_high);
    }
  }

  void take_time()
  {
    if (m_clock != nullptr) {
      m_clock->ticks += m_ticks_per_call;
    }
  }

  i2c_bus* m_bus;
  ticking_clock* m_clock = nullptr;
  hal::u64 m_ticks_per_call = 0;
  bool m_is_scl;
  bool m_high = true;
};

/// A bus, its pins and a clock, wired to a bit-bang i2c
struct fixture
{
  i2c_bus bus;
  bus_pin scl{ bus, true };
  bus_pin sda{ bus, false };
  ticking_clock clock;
  hal::bit_bang_i2c i2c{ scl, sda, clock };
};
}  // namespace

int main()
{
  using namespace boost::ut;

  "constructor makes both pins open drain and releases the bus"_test = []() {
    // Setup + Exercise
    fixture f;

    // Verify
    constexpr hal::pin_settings open_drain{
      .resistor = hal::pin_resistor::pull_up,
      .open_drain = true,
    };
    expect(open_drain == f.scl.settings);
    expect(open_drain == f.sda.settings);
    expect(f.bus.controller_released_both());
  };

  "write sends the address and the bytes, then a stop"_test = []() {
    // Setup
    fixture f;

    // Exercise
    std::array<hal::byte, 2> const out{ 0xA5, 0x01 };
    hal::write(f.i2c, device_address, { out });

    // Verify
    expect(that % 1 == f.bus.seen.size());
    expect(that % write_address_byte == f.bus.seen[0].address_byte);
    expect(bytes{ 0xA5, 0x01 } == f.bus.seen[0].written);
    expect(f.bus.seen[0].stopped);
    expect(f.bus.controller_released_both());
  };

  "read acknowledges every byte but the last"_test = []() {
    // Setup
    fixture f;
    f.bus.reply = { 0x12, 0x80, 0xFE };

    // Exercise
    auto const data = hal::read<3>(f.i2c, device_address);

    // Verify
    expect(std::array<hal::byte, 3>{ 0x12, 0x80, 0xFE } == data);
    expect(that % 1 == f.bus.seen.size());
    expect(that % read_address_byte == f.bus.seen[0].address_byte);
    expect(f.bus.seen[0].stopped);
  };

  "write-then-read uses a repeated start and one stop"_test = []() {
    // Setup
    fixture f;
    f.bus.reply = { 0x19, 0x0F };
    std::array<hal::byte, 1> const register_address{ 0x00 };

    // Exercise
    auto const data =
      hal::write_then_read<2>(f.i2c, device_address, { register_address });

    // Verify
    expect(std::array<hal::byte, 2>{ 0x19, 0x0F } == data);
    // A repeated start begins a second transaction without a stop between
    expect(that % 2 == f.bus.seen.size());
    expect(bytes{ 0x00 } == f.bus.seen[0].written);
    expect(not f.bus.seen[0].stopped);
    expect(that % read_address_byte == f.bus.seen[1].address_byte);
    expect(f.bus.seen[1].stopped);
  };

  "an empty transaction doesn't touch the bus"_test = []() {
    // Setup
    fixture f;

    // Exercise
    f.i2c.transaction(device_address, {}, {});

    // Verify
    expect(f.bus.seen.empty());
  };

  "an unanswered address throws no_such_device and stops"_test = []() {
    // Setup
    fixture f;

    // Exercise + Verify
    expect(throws<hal::no_such_device>([&f]() {
      std::array<hal::byte, 1> const out{ 0x00 };
      hal::write(f.i2c, 0x21, { out });
    }));
    expect(f.bus.seen[0].stopped);
    expect(f.bus.controller_released_both());
  };

  "a refused byte throws broken_pipe with the bytes taken"_test = []() {
    // Setup
    fixture f;
    f.bus.acknowledge_limit = 1;
    hal::u32 progress = 99;

    // Exercise
    try {
      std::array<hal::byte, 3> const out{ 1, 2, 3 };
      hal::write(f.i2c, device_address, { out });
    } catch (hal::broken_pipe const& p_error) {
      progress = p_error.progress;
    }

    // Verify
    expect(that % 1 == progress);
    expect(bytes{ 1, 2 } == f.bus.seen[0].written);
    expect(f.bus.seen[0].stopped);
  };

  "a refused read address after a write throws broken_pipe"_test = []() {
    // Setup
    fixture f;
    f.bus.refuse_read = true;
    std::array<hal::byte, 1> const register_address{ 0x00 };
    hal::u32 progress = 99;

    // Exercise
    try {
      std::ignore =
        hal::write_then_read<1>(f.i2c, device_address, { register_address });
    } catch (hal::broken_pipe const& p_error) {
      progress = p_error.progress;
    }

    // Verify
    expect(that % 1 == progress);
  };

  "clock stretching waits for the device"_test = []() {
    // Setup
    fixture f;
    f.bus.reply = { 0x5A };
    f.bus.stretch_reads = 50;

    // Exercise
    auto const data = hal::read<1>(f.i2c, device_address);

    // Verify
    expect(that % 0x5A == data[0]);
    expect(that % 0 == f.bus.stretch_reads);
  };

  "stretching past the time limit throws timed_out and releases"_test = []() {
    // Setup
    fixture f;
    // Far more reads than 1 ms of slack at 1 MHz
    f.bus.stretch_reads = 1'000'000;

    // Exercise + Verify
    expect(throws<hal::timed_out>([&f]() {
      std::array<hal::byte, 1> const out{ 0x00 };
      hal::write(f.i2c, device_address, { out });
    }));
    expect(f.bus.controller_released_both());
  };

  "a low line at the start throws resource_unavailable_try_again"_test = []() {
    // Setup
    fixture f;
    f.bus.sda_held_low = true;

    // Exercise + Verify
    expect(throws<hal::resource_unavailable_try_again>([&f]() {
      std::array<hal::byte, 1> const out{ 0x00 };
      hal::write(f.i2c, device_address, { out });
    }));
    expect(f.bus.seen.empty());
  };

  "losing arbitration throws resource_unavailable_try_again"_test = []() {
    // Setup
    fixture f;
    f.bus.hold_sda_after_start = true;

    // Exercise + Verify
    // The address's first bit is a 1, so the bus reads back a 0 and loses
    expect(throws<hal::resource_unavailable_try_again>([&f]() {
      std::array<hal::byte, 1> const out{ 0x00 };
      hal::write(f.i2c, device_address, { out });
    }));
    expect(that % 1 == f.bus.seen.size());
    expect(that % 0 == f.bus.seen[0].address_byte);
    expect(f.bus.controller_released_both());
  };

  "the bus runs no faster than the clock rate"_test = []() {
    // Setup
    i2c_bus bus;
    bus_pin scl{ bus, true };
    bus_pin sda{ bus, false };
    ticking_clock clock;
    hal::bit_bang_i2c i2c(scl, sda, clock, { .clock_rate = 100 * kHz });
    auto const start = clock.ticks;

    // Exercise
    std::array<hal::byte, 1> const out{ 0x00 };
    hal::write(i2c, device_address, { out });

    // Verify
    // 2 bytes of 9 clocks, plus a start and a stop, at 10 µs per clock
    auto const elapsed_us = clock.ticks - start;
    expect(that % elapsed_us >= ((2 * 9) + 2) * 10);
  };

  "slow pin calls fit inside each period instead of adding to it"_test = []() {
    // Setup
    i2c_bus bus;
    bus_pin scl{ bus, true };
    bus_pin sda{ bus, false };
    ticking_clock clock;
    // 1 µs per pin call, in a 10 µs period
    scl.slow_down(clock, 1);
    sda.slow_down(clock, 1);
    hal::bit_bang_i2c i2c(scl, sda, clock, { .clock_rate = 100 * kHz });
    scl.edges.clear();

    // Exercise
    std::array<hal::byte, 1> const out{ 0x5A };
    hal::write(i2c, device_address, { out });

    // Verify
    // At 1 MHz, the 52% low and 48% high parts of 10 µs round up to 6 and 5
    // ticks, an 11 tick period. A part may run 1 tick long, from the clock
    // read that ends the wait.
    constexpr hal::u64 low_ticks = 6;
    constexpr hal::u64 high_ticks = 5;
    constexpr hal::u64 period_ticks = low_ticks + high_ticks;
    std::size_t short_parts = 0;
    std::size_t long_periods = 0;
    hal::u64 previous_rise = 0;
    for (std::size_t i = 1; i < scl.edges.size(); i++) {
      auto const& last = scl.edges[i - 1];
      auto const& next = scl.edges[i];
      auto const length = next.ticks - last.ticks;
      if (length < (last.high ? high_ticks : low_ticks)) {
        short_parts++;
      }
      if (next.high) {
        if ((previous_rise != 0) and
            ((next.ticks - previous_rise) > (period_ticks + 1))) {
          long_periods++;
        }
        previous_rise = next.ticks;
      }
    }
    expect(that % 1 == bus.seen.size());
    expect(bytes{ 0x5A } == bus.seen[0].written);
    // The fall after the start, a rise and a fall for each of 9 clocks per
    // byte, then the rise before the stop
    constexpr std::size_t scl_edge_count = 1 + (2 * 2 * 9) + 1;
    expect(that % scl_edge_count == scl.edges.size());
    expect(that % 0 == short_parts);
    expect(that % 0 == long_periods);
  };

  "slow pin calls don't count toward the time limit"_test = []() {
    // Setup
    i2c_bus bus;
    bus_pin scl{ bus, true };
    bus_pin sda{ bus, false };
    ticking_clock clock;
    // 20 µs per pin call, in a 10 µs period, so the bus runs at about a tenth
    // of its clock rate. Writing 3 bytes is 38 clocks, so the time limit in
    // nominal periods is 2 × 38 × 11 µs + 1 ms = 1,836 µs. By the 30th clock
    // the slow bus is well past that, where the device stretches briefly.
    scl.slow_down(clock, 20);
    sda.slow_down(clock, 20);
    hal::bit_bang_i2c i2c(scl, sda, clock, { .clock_rate = 100 * kHz });
    bus.stretch_from_rise = 30;
    bus.stretch_reads = 5;
    auto const start = clock.ticks;

    // Exercise
    std::array<hal::byte, 3> const out{ 0x5A, 0xA5, 0x3C };
    hal::write(i2c, device_address, { out });

    // Verify
    expect(that % (clock.ticks - start) > 1'836);
    expect(that % 0 == bus.stretch_reads);
    expect(that % 1 == bus.seen.size());
    expect(bytes{ 0x5A, 0xA5, 0x3C } == bus.seen[0].written);
  };

  "a device holding SCL low still times out with slow pin calls"_test = []() {
    // Setup
    i2c_bus bus;
    bus_pin scl{ bus, true };
    bus_pin sda{ bus, false };
    ticking_clock clock;
    scl.slow_down(clock, 20);
    sda.slow_down(clock, 20);
    hal::bit_bang_i2c i2c(scl, sda, clock, { .clock_rate = 100 * kHz });
    bus.stretch_reads = 1'000'000;

    // Exercise + Verify
    expect(throws<hal::timed_out>([&i2c]() {
      std::array<hal::byte, 1> const out{ 0x00 };
      hal::write(i2c, device_address, { out });
    }));
    expect(bus.controller_released_both());
    expect(that % bus.stretch_reads > 0);
  };
}
