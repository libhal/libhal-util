// Copyright 2024 - 2025 Khalil Estell and the libhal contributors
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
import test_util;

using namespace mp_units::si::unit_symbols;

namespace {

constexpr hal::byte successful_address{ 0x15 };
constexpr hal::byte failure_address{ 0x33 };
constexpr hal::byte filler_byte{ 0xA5 };

class test_i2c : public hal::i2c
{
public:
  ~test_i2c() = default;

  hal::byte m_address = hal::byte{ 0 };
  mem::scatter_span<hal::byte const> m_out{};
  mem::scatter_span<hal::byte> m_in{};

private:
  void driver_transaction(hal::byte p_address,
                          mem::scatter_span<hal::byte const> p_data_out,
                          mem::scatter_span<hal::byte> p_data_in) override
  {
    m_address = p_address;
    m_out = p_data_out;
    m_in = p_data_in;

    for (auto& elem : p_data_in) {
      elem = filler_byte;
    }

    if (m_address == failure_address) {
      throw hal::no_such_device(m_address, this);
    }
  }
};

constexpr auto empty_scatter_span = mem::scatter_span<hal::byte>{};
constexpr auto empty_const_scatter_span = mem::scatter_span<hal::byte const>{};

void write_test()
{
  using namespace boost::ut;

  "[success] write"_test = []() {
    // Setup
    test_i2c i2c;
    std::array<hal::byte, 4> const expected_payload{};
    mem::scatter_array<hal::byte const, 1> payload{ expected_payload };

    // Exercise
    hal::write(i2c, successful_address, payload);

    // Verify
    expect(successful_address == i2c.m_address);
    expect(that % payload == i2c.m_out);
    expect(that % empty_scatter_span == i2c.m_in);
  };

  "[failure] write"_test = []() {
    // Setup
    test_i2c i2c;
    std::array<hal::byte, 4> const expected_payload{};
    mem::scatter_array<hal::byte const, 1> payload{ expected_payload };

    // Exercise
    expect(throws<hal::no_such_device>(
      [&i2c, &payload]() { hal::write(i2c, failure_address, payload); }));

    // Verify
    expect(failure_address == i2c.m_address);
    expect(that % payload == i2c.m_out);
    expect(that % empty_scatter_span == i2c.m_in);
  };
}

void read_test()
{
  using namespace boost::ut;

  "[success] read"_test = []() {
    // Setup
    test_i2c i2c;
    std::array<hal::byte, 4> expected_buffer;
    mem::scatter_array<hal::byte, 1> payload{ expected_buffer };

    // Exercise
    hal::read(i2c, successful_address, payload);

    // Verify
    expect(successful_address == i2c.m_address);
    expect(that % payload == i2c.m_in);
    expect(that % empty_const_scatter_span == i2c.m_out);
  };

  "[failure] read"_test = []() {
    // Setup
    test_i2c i2c;
    std::array<hal::byte, 4> expected_buffer;
    mem::scatter_array<hal::byte, 1> payload{ expected_buffer };

    // Exercise
    expect(throws<hal::no_such_device>(
      [&i2c, &payload]() { hal::read(i2c, failure_address, payload); }));

    // Verify
    expect(failure_address == i2c.m_address);
    expect(that % payload == i2c.m_in);
    expect(that % empty_const_scatter_span == i2c.m_out);
  };

  "[success] read<Length>"_test = []() {
    // Setup
    test_i2c i2c;
    std::array<hal::byte, 5> expected;
    expected.fill(filler_byte);

    // Exercise
    auto actual = hal::read<expected.size()>(i2c, successful_address);

    // Verify
    expect(successful_address == i2c.m_address);
    expect(std::equal(expected.begin(), expected.end(), actual.begin()));
    expect(that % empty_const_scatter_span == i2c.m_out);
  };

  "[failure] read<Length>"_test = []() {
    // Setup
    test_i2c i2c;

    // Exercise
    expect(throws<hal::no_such_device>(
      [&i2c]() { std::ignore = hal::read<5>(i2c, failure_address); }));

    // Verify
    expect(failure_address == i2c.m_address);
    expect(that % empty_const_scatter_span == i2c.m_out);
  };
}

void write_then_read_test()
{
  using namespace boost::ut;

  "[success] write_then_read"_test = []() {
    // Setup
    test_i2c i2c;
    std::array<hal::byte, 4> const expected_payload{};
    std::array<hal::byte, 4> expected_buffer;
    mem::scatter_array<hal::byte const, 1> out_payload{ expected_payload };
    mem::scatter_array<hal::byte, 1> in_payload{ expected_buffer };

    // Exercise
    hal::write_then_read(i2c, successful_address, out_payload, in_payload);

    // Verify
    expect(successful_address == i2c.m_address);
    expect(that % out_payload == i2c.m_out);
    expect(that % in_payload == i2c.m_in);
  };

  "[failure] write_then_read"_test = []() {
    // Setup
    test_i2c i2c;
    std::array<hal::byte, 4> const expected_payload{};
    std::array<hal::byte, 4> expected_buffer;
    expected_buffer.fill(filler_byte);
    mem::scatter_array<hal::byte const, 1> out_payload{ expected_payload };
    mem::scatter_array<hal::byte, 1> in_payload{ expected_buffer };

    // Exercise
    expect(throws<hal::no_such_device>([&i2c, &out_payload, &in_payload]() {
      hal::write_then_read(i2c, failure_address, out_payload, in_payload);
    }));

    // Verify
    expect(failure_address == i2c.m_address);
    expect(that % out_payload == i2c.m_out);
    expect(that % in_payload == i2c.m_in);
  };

  "[success] write_then_read<Length>"_test = []() {
    // Setup
    test_i2c i2c;
    std::array<hal::byte, 4> const expected_payload{};
    std::array<hal::byte, 4> expected{};
    expected.fill(filler_byte);
    mem::scatter_array<hal::byte const, 1> out_payload{ expected_payload };

    // Exercise
    auto actual = hal::write_then_read<expected.size()>(
      i2c, successful_address, out_payload);

    // Verify
    expect(successful_address == i2c.m_address);
    expect(that % out_payload == i2c.m_out);
    expect(std::equal(expected.begin(), expected.end(), actual.begin()));
  };

  "[failure] write_then_read<Length>"_test = []() {
    // Setup
    test_i2c i2c;
    std::array<hal::byte, 4> const expected_payload{};
    mem::scatter_array<hal::byte const, 1> out_payload{ expected_payload };

    // Exercise
    expect(throws<hal::no_such_device>([&i2c, &out_payload]() {
      std::ignore = hal::write_then_read<5>(i2c, failure_address, out_payload);
    }));

    // Verify
    expect(failure_address == i2c.m_address);
    expect(that % out_payload == i2c.m_out);
  };
}

void probe_test()
{
  using namespace boost::ut;

  "[success] probe(i2c&)"_test = []() {
    // Setup
    test_i2c i2c;

    // Exercise
    auto exists = hal::probe(i2c, successful_address);

    // Verify
    expect(exists);
    expect(successful_address == i2c.m_address);
    expect(that % 1 == i2c.m_in.length());
    expect(that % 0 == i2c.m_out.length());
  };

  "[failure] probe(i2c&)"_test = []() {
    // Setup
    test_i2c i2c;

    // Exercise
    auto exists = hal::probe(i2c, failure_address);

    // Verify
    expect(!exists);
    expect(failure_address == i2c.m_address);
    expect(that % 1 == i2c.m_in.length());
    expect(that % 0 == i2c.m_out.length());
  };
}

/// Counts lock() and unlock() calls and tracks whether the lock is held
class counting_lock : public hal::basic_lock
{
public:
  int locks = 0;
  int unlocks = 0;
  bool held = false;

private:
  void driver_lock() override
  {
    locks++;
    held = true;
  }

  void driver_unlock() override
  {
    unlocks++;
    held = false;
  }
};

struct fast_device
{
  static constexpr hal::hertz max_clock_rate = 400 * kHz;
};

struct slow_device
{
  static constexpr hal::hertz max_clock_rate = 100 * kHz;
};

struct unrated_device
{};

static_assert(hal::i2c_rated_device<fast_device>);
static_assert(not hal::i2c_rated_device<unrated_device>);

void i2c_bus_rate_test()
{
  using namespace boost::ut;

  "[success] i2c_bus_rate picks the slowest device"_test = []() {
    // Exercise
    constexpr auto rate =
      hal::i2c_bus_rate<fast_device, slow_device>(1000 * kHz);

    // Verify
    expect(rate == 100 * kHz);
  };

  "[success] i2c_bus_rate is limited by the board"_test = []() {
    // Exercise
    constexpr auto rate = hal::i2c_bus_rate<fast_device>(200 * kHz);

    // Verify
    expect(rate == 200 * kHz);
  };

  "[success] i2c_bus_rate with no devices is the board limit"_test = []() {
    // Exercise
    constexpr auto rate = hal::i2c_bus_rate<>(400 * kHz);

    // Verify
    expect(rate == 400 * kHz);
  };
}

/// Holds SCL low while it measures, like the SHT21 in hold-master mode
struct long_stretching_device
{
  static constexpr hal::time_duration max_clock_stretch =
    std::chrono::milliseconds(85);
};

struct brief_stretching_device
{
  static constexpr hal::time_duration max_clock_stretch =
    std::chrono::microseconds(500);
};

struct non_stretching_device
{
  static constexpr hal::time_duration max_clock_stretch =
    hal::time_duration::zero();
};

static_assert(hal::i2c_stretching_device<long_stretching_device>);
static_assert(not hal::i2c_stretching_device<unrated_device>);

void i2c_bus_slack_test()
{
  using namespace boost::ut;
  using namespace std::chrono_literals;

  "[success] i2c_bus_slack adds the longest stretch to the allowance"_test =
    []() {
      // Exercise
      constexpr auto slack = hal::i2c_bus_slack<brief_stretching_device,
                                                long_stretching_device,
                                                non_stretching_device>(1ms);

      // Verify
      expect(slack == 86ms);
    };

  "[success] i2c_bus_slack for devices that don't stretch is the allowance"_test =
    []() {
      // Exercise
      constexpr auto slack = hal::i2c_bus_slack<non_stretching_device>(1ms);

      // Verify
      expect(slack == 1ms);
    };

  "[success] i2c_bus_slack with no devices is the allowance"_test = []() {
    // Exercise
    constexpr auto slack = hal::i2c_bus_slack<>(2ms);

    // Verify
    expect(slack == 2ms);
  };

  "[success] i2c_bus_slack allows 1 ms by default"_test = []() {
    // Exercise
    constexpr auto slack = hal::i2c_bus_slack<long_stretching_device>();

    // Verify
    expect(slack == 86ms);
  };
}

void i2c_transaction_clocks_test()
{
  using namespace boost::ut;

  "[success] i2c_transaction_clocks counts 9 per byte and the conditions"_test =
    []() {
      // Exercise
      // The address and 2 bytes, a start and a stop
      constexpr auto write = hal::i2c_transaction_clocks(2, 0);
      constexpr auto read = hal::i2c_transaction_clocks(0, 2);
      // Two addresses and 3 bytes, a start, a repeated start and a stop
      constexpr auto write_then_read = hal::i2c_transaction_clocks(1, 2);
      // A 4 KB write: the address and 4,096 bytes, a start and a stop
      constexpr auto long_write = hal::i2c_transaction_clocks(4'096, 0);

      // Verify
      expect(that % 29 == write);
      expect(that % 29 == read);
      expect(that % 48 == write_then_read);
      expect(that % 36'875 == long_write);
    };

  "[success] i2c_transaction_clocks is 0 with nothing to write or read"_test =
    []() {
      // Exercise
      constexpr auto empty = hal::i2c_transaction_clocks(0, 0);

      // Verify
      expect(that % 0 == empty);
    };

  "[success] i2c_transaction_clocks counts in the type asked for"_test = []() {
    // Exercise
    constexpr auto write = hal::i2c_transaction_clocks<hal::u32>(2, 0);
    constexpr auto write_then_read =
      hal::i2c_transaction_clocks<hal::u32>(1, 2);
    constexpr auto empty = hal::i2c_transaction_clocks<hal::u32>(0, 0);

    // Verify
    static_assert(std::is_same_v<decltype(write), hal::u32 const>);
    static_assert(
      std::is_same_v<decltype(hal::i2c_transaction_clocks(2, 0)), hal::u64>);
    expect(that % 29 == write);
    expect(that % 48 == write_then_read);
    expect(that % 0 == empty);
  };
}

/// Records whether the lock was held when each call reached the bus
class lock_checking_i2c : public test_i2c
{
public:
  explicit lock_checking_i2c(counting_lock& p_lock)
    : m_lock(&p_lock)
  {
  }

  lock_checking_i2c(lock_checking_i2c const&) = delete;
  lock_checking_i2c& operator=(lock_checking_i2c const&) = delete;
  lock_checking_i2c(lock_checking_i2c&&) = delete;
  lock_checking_i2c& operator=(lock_checking_i2c&&) = delete;
  ~lock_checking_i2c() = default;

  int calls_without_lock = 0;

private:
  void driver_transaction(hal::byte p_address,
                          mem::scatter_span<hal::byte const> p_data_out,
                          mem::scatter_span<hal::byte> p_data_in) override
  {
    if (not m_lock->held) {
      calls_without_lock++;
    }
    m_address = p_address;
    m_out = p_data_out;
    m_in = p_data_in;
    if (p_address == failure_address) {
      throw hal::no_such_device(p_address, this);
    }
  }

  counting_lock* m_lock;
};

void thread_safe_i2c_test()
{
  using namespace boost::ut;

  "[success] thread_safe_i2c holds the lock for a transaction"_test = []() {
    // Setup
    counting_lock lock;
    lock_checking_i2c bus(lock);
    hal::thread_safe_i2c i2c(bus, lock);
    std::array<hal::byte, 2> const out_buffer{ 1, 2 };
    std::array<hal::byte, 3> in_buffer{};
    mem::scatter_array<hal::byte const, 1> out{ out_buffer };
    mem::scatter_array<hal::byte, 1> in{ in_buffer };

    // Exercise
    hal::write_then_read(i2c, successful_address, out, in);

    // Verify
    expect(that % 0 == bus.calls_without_lock);
    expect(that % 1 == lock.locks);
    expect(that % 1 == lock.unlocks);
    expect(successful_address == bus.m_address);
    expect(that % out_buffer.size() == bus.m_out.length());
    expect(that % in_buffer.size() == bus.m_in.length());
  };

  "[failure] thread_safe_i2c releases the lock when the bus throws"_test =
    []() {
      // Setup
      counting_lock lock;
      lock_checking_i2c bus(lock);
      hal::thread_safe_i2c i2c(bus, lock);

      // Exercise
      expect(throws<hal::no_such_device>(
        [&] { hal::write(i2c, failure_address, {}); }));

      // Verify
      expect(that % 1 == lock.locks);
      expect(that % 1 == lock.unlocks);
      expect(not lock.held);
    };

  "[success] thread_safe_i2c owns a non-movable bus built by a factory"_test =
    []() {
      // Setup
      counting_lock lock;
      hal::thread_safe_i2c i2c([&lock] { return lock_checking_i2c(lock); },
                               lock);
      static_assert(
        std::is_same_v<decltype(i2c), hal::thread_safe_i2c<lock_checking_i2c>>);

      // Exercise
      auto const found = hal::probe(i2c, successful_address);
      auto const missing = hal::probe(i2c, failure_address);

      // Verify
      expect(found);
      expect(not missing);
      expect(that % 2 == lock.locks);
      expect(that % 2 == lock.unlocks);
    };
}

/// A 1 MHz clock that only moves when the fake waiter sleeps
hal::u64 fake_uptime = 0;
std::vector<hal::time_duration> sleeps;

class sleep_advances_clock final : public hal::blocking_waiter
{
private:
  void driver_notify() noexcept override
  {
  }
  void driver_block() override
  {
  }
  hal::u64 driver_start_timeout(hal::time_duration) override
  {
    return 0;
  }
  bool driver_block_until(timeout&) override
  {
    return true;
  }
  void driver_sleep_for(hal::time_duration p_duration) override
  {
    sleeps.push_back(p_duration);
    fake_uptime += static_cast<hal::u64>(
      std::chrono::duration_cast<std::chrono::microseconds>(p_duration)
        .count());
  }
  void driver_clear() noexcept override
  {
  }
};

hal::blocking_waiter& fake_waiter()
{
  static sleep_advances_clock waiter;
  return waiter;
}

void retrying_i2c_test()
{
  using namespace boost::ut;
  using namespace std::chrono_literals;

  auto const previous_provider = hal::set_waiter_provider(fake_waiter);
  hal::lambda_steady_clock clock(hal::steady_clock_lambdas{
    .frequency = [] { return hal::hertz{ 1'000'000, hal::hertz::unit }; },
    .uptime = [] { return fake_uptime; },
  });

  "[success] retrying_i2c forwards a transaction to the bus"_test = [&]() {
    // Setup
    fake_uptime = 0;
    sleeps.clear();
    int calls = 0;
    hal::byte address{ 0 };
    hal::lambda_i2c bus([&](hal::byte p_address,
                            mem::scatter_span<hal::byte const>,
                            mem::scatter_span<hal::byte>) {
      address = p_address;
      calls++;
    });
    hal::retrying_i2c i2c(bus, clock);

    // Exercise
    hal::write(i2c, successful_address, empty_const_scatter_span);

    // Verify
    expect(that % 1 == calls);
    expect(successful_address == address);
    expect(sleeps.empty());
  };

  "[success] retrying_i2c sleeps and retries while the bus is taken"_test =
    [&]() {
      // Setup
      fake_uptime = 0;
      sleeps.clear();
      int calls = 0;
      hal::lambda_i2c bus([&](hal::byte,
                              mem::scatter_span<hal::byte const>,
                              mem::scatter_span<hal::byte>) {
        calls++;
        if (calls < 3) {
          throw hal::resource_unavailable_try_again(nullptr);
        }
      });
      hal::retrying_i2c i2c(bus, clock, { .retry_delay = 2ms });

      // Exercise
      hal::write(i2c, successful_address, empty_const_scatter_span);

      // Verify
      expect(that % 3 == calls);
      expect(that % 2U == sleeps.size());
      expect(sleeps == std::vector<hal::time_duration>{ 2ms, 2ms });
    };

  "[failure] retrying_i2c throws io_error once the bus is taken too long"_test =
    [&]() {
      // Setup
      fake_uptime = 0;
      sleeps.clear();
      hal::lambda_i2c bus([&](hal::byte,
                              mem::scatter_span<hal::byte const>,
                              mem::scatter_span<hal::byte>) {
        throw hal::resource_unavailable_try_again(nullptr);
      });
      hal::retrying_i2c i2c(bus, clock);
      bool threw_io_error = false;

      // Exercise
      try {
        hal::write(i2c, successful_address, empty_const_scatter_span);
      } catch (hal::io_error const& p_error) {
        threw_io_error = (p_error.instance() == &i2c);
      }

      // Verify
      expect(threw_io_error);
      // The default settings: 1 ms between tries, 25 ms limit
      expect(that % fake_uptime >= 25'000U);
      expect(that % fake_uptime <= 26'000U);
      expect(sleeps.front() == 1ms);
    };

  "[failure] retrying_i2c passes other exceptions through at once"_test =
    [&]() {
      // Setup
      fake_uptime = 0;
      sleeps.clear();
      int calls = 0;
      hal::lambda_i2c bus([&](hal::byte p_address,
                              mem::scatter_span<hal::byte const>,
                              mem::scatter_span<hal::byte>) {
        calls++;
        throw hal::no_such_device(p_address, nullptr);
      });
      hal::retrying_i2c i2c(bus, clock);

      // Exercise + Verify
      expect(throws<hal::no_such_device>(
        [&] { hal::write(i2c, failure_address, empty_const_scatter_span); }));
      expect(that % 1 == calls);
      expect(sleeps.empty());
    };

  hal::set_waiter_provider(previous_provider);
}

}  // namespace

int main()
{
  write_test();
  read_test();
  write_then_read_test();
  probe_test();
  thread_safe_i2c_test();
  retrying_i2c_test();
  i2c_bus_rate_test();
  i2c_bus_slack_test();
  i2c_transaction_clocks_test();
}
