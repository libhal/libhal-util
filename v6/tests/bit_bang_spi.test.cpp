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

/**
 * @brief A simulated spi device in one mode
 *
 * It samples COPI and shifts out `reply` on the edges its mode says, and
 * records what it received.
 */
class spi_device
{
public:
  explicit spi_device(hal::spi_mode p_mode)
    : m_idle_high((std::to_underlying(p_mode) & 0b10U) != 0)
    , m_sample_on_trailing_edge((std::to_underlying(p_mode) & 0b01U) != 0)
    , m_sck(m_idle_high)
  {
  }

  /// Bytes the device sends, then 0x00 after they run out
  bytes reply;
  /// Bytes the device received
  bytes received;
  /// SCK edges seen, rising or falling
  std::size_t edges = 0;

  void sck(bool p_high)
  {
    if (p_high == m_sck) {
      return;
    }
    m_sck = p_high;
    edges++;
    bool const leading = (p_high != m_idle_high);
    if (m_sample_on_trailing_edge) {
      // CPHA = 1: shift out on the leading edge, sample on the trailing one
      if (leading) {
        m_out = next_out_bit();
      } else {
        sample();
      }
    } else {
      // CPHA = 0: sample on the leading edge, shift out on the trailing one
      if (leading) {
        sample();
      } else {
        m_out_bits++;
        m_out = next_out_bit();
      }
    }
  }

  void copi(bool p_high)
  {
    m_copi = p_high;
  }

  [[nodiscard]] bool cipo()
  {
    // With CPHA = 0 the first bit is out before the first edge
    if (not m_sample_on_trailing_edge and m_out_bits == 0) {
      return next_out_bit();
    }
    return m_out;
  }

  [[nodiscard]] bool sck_level() const
  {
    return m_sck;
  }

private:
  [[nodiscard]] bool next_out_bit()
  {
    auto const index = m_out_bits / 8;
    hal::u32 const value = (index < reply.size()) ? reply[index] : 0x00;
    auto const shift = 7U - static_cast<hal::u32>(m_out_bits % 8);
    if (m_sample_on_trailing_edge) {
      m_out_bits++;
    }
    return ((value >> shift) & 1U) != 0;
  }

  void sample()
  {
    m_shift = (m_shift << 1U) | hal::u32{ m_copi };
    m_in_bits++;
    if (m_in_bits == 8) {
      received.push_back(static_cast<hal::byte>(m_shift));
      m_shift = 0;
      m_in_bits = 0;
    }
  }

  bool m_idle_high;
  bool m_sample_on_trailing_edge;
  bool m_sck;
  bool m_copi = false;
  bool m_out = false;
  hal::u32 m_shift = 0;
  hal::u32 m_in_bits = 0;
  std::size_t m_out_bits = 0;
};

class clock_pin final : public hal::output_pin
{
public:
  explicit clock_pin(spi_device& p_device)
    : m_device(&p_device)
  {
  }

  hal::pin_settings settings{ .open_drain = true };

private:
  void driver_configure(hal::pin_settings const& p_settings) override
  {
    settings = p_settings;
  }

  bool driver_level() override
  {
    return m_device->sck_level();
  }

  void driver_level(bool p_high) override
  {
    m_device->sck(p_high);
  }

  spi_device* m_device;
};

class copi_pin final : public hal::output_pin
{
public:
  explicit copi_pin(spi_device& p_device)
    : m_device(&p_device)
  {
  }

  hal::pin_settings settings{ .open_drain = true };

private:
  void driver_configure(hal::pin_settings const& p_settings) override
  {
    settings = p_settings;
  }

  bool driver_level() override
  {
    return m_level;
  }

  void driver_level(bool p_high) override
  {
    m_level = p_high;
    m_device->copi(p_high);
  }

  spi_device* m_device;
  bool m_level = false;
};

class cipo_pin final : public hal::input_pin
{
public:
  explicit cipo_pin(spi_device& p_device)
    : m_device(&p_device)
  {
  }

  bool configured = false;

private:
  void driver_configure(hal::pin_settings const&) override
  {
    configured = true;
  }

  bool driver_level() override
  {
    return m_device->cipo();
  }

  spi_device* m_device;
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

/// A device, its pins and a clock, wired to a bit-bang spi bus
struct fixture
{
  explicit fixture(hal::spi_mode p_mode)
    : device(p_mode)
    , spi(sck,
          copi,
          cipo,
          clock,
          { .clock_rate = 100 * kHz, .bus_mode = p_mode })
  {
  }

  spi_device device;
  clock_pin sck{ device };
  copi_pin copi{ device };
  cipo_pin cipo{ device };
  ticking_clock clock;
  hal::bit_bang_spi spi;
};
}  // namespace

int main()
{
  using namespace boost::ut;

  "constructor configures the pins and idles SCK low in mode 0"_test = []() {
    // Setup + Exercise
    fixture f(hal::spi_mode::m0);

    // Verify
    expect(not f.sck.settings.open_drain);
    expect(not f.copi.settings.open_drain);
    expect(f.cipo.configured);
    expect(not f.device.sck_level());
  };

  "every mode exchanges bytes in both directions"_test = []() {
    for (auto const mode : { hal::spi_mode::m0,
                             hal::spi_mode::m1,
                             hal::spi_mode::m2,
                             hal::spi_mode::m3 }) {
      // Setup
      fixture f(mode);
      f.device.reply = { 0x5A, 0xC3 };
      std::array<hal::byte, 2> const out{ 0xA5, 0x3C };
      std::array<hal::byte, 2> in{};

      // Exercise
      f.spi.transfer({ out }, { in });

      // Verify
      auto const mode_number = std::to_underlying(mode);
      expect(bytes{ 0xA5, 0x3C } == f.device.received) << "mode" << mode_number;
      expect(std::array<hal::byte, 2>{ 0x5A, 0xC3 } == in)
        << "mode" << mode_number;
      // Two edges per bit, and SCK back at its idle level
      expect(that % 32 == f.device.edges) << "mode" << mode_number;
      bool const idle_high = (mode_number & 0b10U) != 0;
      expect(idle_high == f.device.sck_level()) << "mode" << mode_number;
    }
  };

  "the filler goes out once the data runs out"_test = []() {
    // Setup
    fixture f(hal::spi_mode::m0);
    f.device.reply = { 1, 2, 3 };
    std::array<hal::byte, 1> const out{ 0x9F };
    std::array<hal::byte, 3> in{};

    // Exercise
    f.spi.transfer({ out }, { in }, 0xEE);

    // Verify
    expect(bytes{ 0x9F, 0xEE, 0xEE } == f.device.received);
    expect(std::array<hal::byte, 3>{ 1, 2, 3 } == in);
  };

  "received bytes past the input buffer are dropped"_test = []() {
    // Setup
    fixture f(hal::spi_mode::m0);
    f.device.reply = { 7, 8, 9 };
    std::array<hal::byte, 3> const out{ 1, 2, 3 };
    std::array<hal::byte, 1> in{};

    // Exercise
    f.spi.transfer({ out }, { in });

    // Verify
    expect(bytes{ 1, 2, 3 } == f.device.received);
    expect(that % 7 == in[0]);
  };

  "clock_rate rounds to whole ticks, never faster"_test = []() {
    // Setup
    fixture f(hal::spi_mode::m0);

    // Exercise + Verify
    // 5 ticks per half period of a 1 MHz clock
    expect(100 * kHz == f.spi.clock_rate({ .clock_rate = 100 * kHz }));
    // 300 kHz needs 1.67 ticks, so 2 ticks: 250 kHz
    expect(250 * kHz == f.spi.clock_rate({ .clock_rate = 300 * kHz }));
    // One tick is the shortest half period
    expect(500 * kHz == f.spi.clock_rate({ .clock_rate = 10 * MHz }));
    // The bus can't stop the clock
    expect(1 * Hz == f.spi.clock_rate({ .clock_rate = 0 * Hz }));
  };

  "configure rejects 0 Hz"_test = []() {
    // Setup
    fixture f(hal::spi_mode::m0);

    // Exercise + Verify
    expect(throws<hal::operation_not_supported>(
      [&f]() { f.spi.configure({ .clock_rate = 0 * Hz }); }));
  };

  "configure changes the idle level"_test = []() {
    // Setup
    fixture f(hal::spi_mode::m0);

    // Exercise
    f.spi.configure({ .clock_rate = 100 * kHz, .bus_mode = hal::spi_mode::m3 });

    // Verify
    expect(f.device.sck_level());
  };

  "each half period lasts at least the clock rate's"_test = []() {
    // Setup
    fixture f(hal::spi_mode::m0);
    std::array<hal::byte, 1> const out{ 0x00 };
    auto const start = f.clock.ticks;

    // Exercise
    f.spi.transfer({ out });

    // Verify
    // 8 bits of two 5 µs halves at 100 kHz
    expect(that % (f.clock.ticks - start) >= 80);
  };
}
