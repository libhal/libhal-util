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
using namespace std::literals;

constexpr hal::usize buffer_size = 16;

/// A port that receives what the test gives it
class fake_serial final : public hal::serial
{
public:
  explicit fake_serial(hal::usize p_count = 0)
    : m_count(p_count)
  {
  }

  void receive(std::string_view p_text)
  {
    for (char const letter : p_text) {
      m_buffer[m_count % m_buffer.size()] = static_cast<hal::byte>(letter);
      m_count++;
    }
  }

  /// Received while the next byte is being read, after its arrival was checked
  std::string_view during_next_read;

private:
  void driver_configure(settings const&) override
  {
  }
  void driver_write(mem::scatter_span<hal::byte const>) override
  {
  }
  hal::circular_span<hal::byte const> driver_receive_buffer() override
  {
    receive(std::exchange(during_next_read, ""));
    return m_buffer;
  }
  hal::usize driver_receive_count() override
  {
    return m_count;
  }

  std::array<hal::byte, buffer_size> m_buffer{};
  hal::usize m_count;
};

class fake_interrupt final : public hal::serial_interrupt
{
public:
  void report(hal::serial_event p_event)
  {
    if (m_callback != nullptr) {
      m_callback->callback(p_event);
    }
  }

private:
  void driver_on_receive(hal::serial_receive_callback& p_callback,
                         hal::serial_event) override
  {
    if (m_callback != nullptr) {
      throw hal::subscription_busy(this);
    }
    m_callback = &p_callback;
  }
  void driver_clear_receive() noexcept override
  {
    m_callback = nullptr;
  }

  hal::serial_receive_callback* m_callback = nullptr;
};

/// Time only passes while something waits, and the next piece of the data
/// arrives each time
class fake_waiter final : public hal::waiter
{
public:
  std::function<void()> while_waiting = []() {};
  time_point time{};
  int sleeps = 0;
  int waits = 0;

private:
  void driver_notify() noexcept override
  {
    m_notified = true;
  }
  void driver_wait() override
  {
    // A range always has a time limit
    std::terminate();
  }
  time_point driver_now() override
  {
    return time;
  }
  bool driver_wait_until(time_point p_deadline) override
  {
    waits++;
    while_waiting();
    if (not m_notified) {
      time = std::max(time, p_deadline);
    }
    return std::exchange(m_notified, false);
  }
  void driver_sleep_for(hal::time_duration p_duration) override
  {
    sleeps++;
    time += p_duration;
    while_waiting();
  }
  void driver_clear() noexcept override
  {
    m_notified = false;
  }

  bool m_notified = false;
};

// The waiter provider is a plain function, so it can't refer to a test's waiter
fake_waiter* active_waiter = nullptr;

/// A port, its interrupt, and the data that is still to arrive
struct test_bench
{
  explicit test_bench(hal::usize p_count = 0)
    : serial(p_count)
  {
    waiter.while_waiting = [this]() {
      if (pieces.empty()) {
        return;
      }
      serial.receive(pieces.front());
      pieces.pop_front();
      interrupt.report(hal::serial_event::idle);
    };
    active_waiter = &waiter;
    hal::set_waiter_provider([]() -> hal::waiter& { return *active_waiter; });
  }
  test_bench(test_bench const&) = delete;
  test_bench& operator=(test_bench const&) = delete;
  test_bench(test_bench&&) = delete;
  test_bench& operator=(test_bench&&) = delete;
  ~test_bench()
  {
    hal::set_waiter_provider(previous_provider);
  }

  void send(std::string_view p_text, hal::usize p_piece_size)
  {
    while (not p_text.empty()) {
      auto const piece = p_text.substr(0, p_piece_size);
      pieces.emplace_back(piece);
      p_text.remove_prefix(piece.size());
    }
  }

  hal::waiter_provider previous_provider = hal::get_waiter_provider();
  fake_waiter waiter;
  fake_serial serial;
  fake_interrupt interrupt;
  std::deque<std::string> pieces;
};

std::string read(hal::serial_range& p_range, std::ptrdiff_t p_length)
{
  return std::ranges::to<std::string>(p_range | std::views::take(p_length));
}

struct drive_command
{
  int speed = 0;
  int turn = 0;
  bool operator==(drive_command const&) const = default;
};

/// The example in docs/serial.md. A bad message makes value() throw.
// NOLINTBEGIN(bugprone-unchecked-optional-access)
drive_command read_command(hal::serial_range& p_received)
{
  auto const length = hal::read_integer<int>(p_received).value();
  auto json = p_received | std::views::drop(1)  // the ':'
              | std::views::take(length);

  drive_command command;
  for (auto field : json | std::views::lazy_split(',')) {
    std::array<char, 16> buffer{};
    auto const name = hal::read_until(field, ":", buffer).value_or("");
    if (name.contains(R"("speed")")) {
      command.speed = hal::read_integer<int>(field).value();
    } else if (name.contains(R"("turn")")) {
      command.turn = hal::read_integer<int>(field).value();
    }
  }
  return command;
}
// NOLINTEND(bugprone-unchecked-optional-access)

void read_messages(test_bench& p_bench, hal::serial_range& p_range)
{
  using namespace boost::ut;

  constexpr auto messages = R"(+IPD,23:{"speed":42,"turn":-15})"
                            R"(+IPD,24:{"turn":7,"speed":-1200})"sv;
  static_assert(messages.size() > (2 * buffer_size));

  for (hal::usize size = 1; size <= buffer_size; size++) {
    // Setup
    p_bench.send(messages, size);

    // Exercise
    auto const first = read_command(p_range);
    auto const second = read_command(p_range);

    // Verify
    expect(first == drive_command{ .speed = 42, .turn = -15 }) << size;
    expect(second == drive_command{ .speed = -1200, .turn = 7 }) << size;
    expect(p_bench.pieces.empty()) << size;
  }
}

void serial_range_test()
{
  using namespace boost::ut;

  "[success] messages arrive in pieces of any size"_test = []() {
    // Setup
    test_bench bench;
    hal::serial_range range(bench.serial, 100ms);

    // Exercise + Verify
    read_messages(bench, range);
    expect(bench.waiter.sleeps > 0);
    expect(that % 0 == bench.waiter.waits);
  };

  "[success] messages arrive in pieces, with the interrupt"_test = []() {
    // Setup
    test_bench bench;
    hal::serial_range range(bench.serial, bench.interrupt, 100ms);

    // Exercise + Verify
    read_messages(bench, range);
    expect(that % 0 == bench.waiter.sleeps);
    expect(bench.waiter.waits > 0);
  };

  "[success] receive_count() wraps to 0"_test = []() {
    // Setup
    // The count wraps at each position in the messages
    for (hal::usize before = 0; before < 64; before++) {
      test_bench bench(std::numeric_limits<hal::usize>::max() - before);
      hal::serial_range range(bench.serial, 100ms);

      // Exercise + Verify
      read_messages(bench, range);
    }
  };

  "[success] it starts at the next byte to arrive"_test = []() {
    // Setup
    test_bench bench;
    bench.serial.receive("old");
    hal::serial_range range(bench.serial, 100ms);
    bench.serial.receive("new");

    // Exercise + Verify
    expect(read(range, 3) == "new"s);
  };

  "[success] it doesn't wait for the byte after a message"_test = []() {
    // Setup
    test_bench bench;
    hal::serial_range range(bench.serial, 100ms);
    bench.serial.receive("ready\r\n");
    std::array<char, 16> buffer{};

    // Exercise
    auto const line = hal::read_until(range, "\r\n", buffer);

    // Verify
    expect(line == "ready"sv);
    expect(that % 0 == bench.waiter.sleeps);
  };

  "[success] it can skip bytes that haven't arrived"_test = []() {
    // Setup
    test_bench bench;
    hal::serial_range range(bench.serial, 100ms);
    bench.send("0123456789", 1);

    // Exercise
    auto const rest = std::ranges::to<std::string>(range | std::views::drop(6) |
                                                   std::views::take(4));

    // Verify
    expect(rest == "6789"s);
  };

  "[success] the other standard views work"_test = []() {
    // Setup
    test_bench bench;
    hal::serial_range range(bench.serial, 100ms);
    bench.send("  ab,cd;e f g", 2);

    // Exercise
    auto const is_space = [](char p_letter) { return p_letter == ' '; };
    auto const upper = [](char p_letter) {
      return static_cast<char>(p_letter - 'a' + 'A');
    };
    auto const first = std::ranges::to<std::string>(
      range | std::views::drop_while(is_space) |
      std::views::take_while([](char p_letter) { return p_letter != ','; }));
    // take_while left the ','
    auto const second = read(range, 4);
    // take is in front, because filter reads on after its last match
    auto const third = std::ranges::to<std::string>(
      range | std::views::take(5) | std::views::filter(std::not_fn(is_space)) |
      std::views::transform(upper));

    // Verify
    expect(first == "ab"s);
    expect(second == ",cd;"s);
    expect(third == "EFG"s);
  };

  "[failure] a byte doesn't arrive in time"_test = []() {
    // Setup
    test_bench bench;
    hal::serial_range range(bench.serial, 100ms);
    bench.serial.receive("ab");

    // Exercise + Verify
    expect(throws<hal::timed_out>([&]() { read(range, 3); }));
    expect(bench.waiter.time.time_since_epoch() == 100ms);
    expect(throws<hal::timed_out>([&]() { ++range.begin(); }));

    // Reading continues with the byte that was missing
    bench.serial.receive("cd");
    expect(read(range, 2) == "cd"s);
  };

  "[failure] a byte doesn't arrive in time, with the interrupt"_test = []() {
    // Setup
    test_bench bench;
    hal::serial_range range(bench.serial, bench.interrupt, 100ms);

    // Exercise + Verify
    expect(throws<hal::timed_out>([&]() { read(range, 1); }));
    expect(bench.waiter.time.time_since_epoch() == 100ms);
    bench.send("cd", 1);
    expect(read(range, 2) == "cd"s);
  };

  "[success] the time limit is for each byte"_test = []() {
    // Setup
    test_bench bench;
    hal::serial_range range(bench.serial, 10ms);
    int checks = 0;
    // A byte arrives every 8 ms
    bench.waiter.while_waiting = [&]() {
      checks++;
      if ((checks % 8) == 0) {
        bench.serial.receive("x");
      }
    };

    // Exercise + Verify
    expect(read(range, 5) == "xxxxx"s);
    expect(bench.waiter.time.time_since_epoch() == 40ms);
  };

  "[success] a byte arrives without an event"_test = []() {
    // Setup
    test_bench bench;
    hal::serial_range range(bench.serial, bench.interrupt, 100ms);
    bench.waiter.while_waiting = [&]() { bench.serial.receive("x"); };

    // Exercise + Verify
    expect(read(range, 1) == "x"s);
  };

  "[success] the longest time limit doesn't overflow"_test = []() {
    // Setup
    test_bench bench;
    bench.waiter.time += 1h;

    // Exercise + Verify
    bench.send("ab", 1);
    {
      hal::serial_range range(bench.serial, hal::time_duration::max());
      expect(read(range, 1) == "a"s);
    }
    hal::serial_range range(
      bench.serial, bench.interrupt, hal::time_duration::max());
    expect(read(range, 1) == "b"s);
  };

  "[failure] bytes are lost"_test = []() {
    // Setup
    test_bench bench;
    hal::serial_range range(bench.serial, 100ms);

    // Exercise + Verify
    // A full buffer is the most that can be unread
    bench.serial.receive("0123456789abcdef");
    expect(read(range, 16) == "0123456789abcdef"s);

    bench.serial.receive("0123456789abcdefg");
    expect(throws<hal::no_buffer_space>([&]() { read(range, 1); }));
    // Everything that had arrived is skipped
    bench.serial.receive("new");
    expect(read(range, 3) == "new"s);
  };

  "[failure] a byte is overwritten while it's read"_test = []() {
    // Setup
    test_bench bench;
    hal::serial_range range(bench.serial, 100ms);
    bench.serial.receive("a");
    bench.serial.during_next_read = "0123456789abcdef";

    // Exercise + Verify
    expect(throws<hal::no_buffer_space>([&]() { read(range, 1); }));
  };

  "[failure] the interrupt has one subscription"_test = []() {
    // Setup
    test_bench bench;
    std::optional<hal::serial_range> range;
    range.emplace(bench.serial, bench.interrupt, 100ms);

    // Exercise + Verify
    expect(throws<hal::subscription_busy>(
      [&]() { hal::serial_range(bench.serial, bench.interrupt, 100ms); }));
    range.reset();
    expect(nothrow(
      [&]() { hal::serial_range(bench.serial, bench.interrupt, 100ms); }));
  };
}

// Algorithms that have to go back don't compile
template<typename T>
concept can_split = requires(T& p_range) { p_range | std::views::split(','); };
template<typename T>
concept can_reverse = requires(T& p_range) { p_range | std::views::reverse; };
static_assert(can_split<std::string_view> and can_reverse<std::string_view>);
static_assert(not can_split<hal::serial_range>);
static_assert(not can_reverse<hal::serial_range>);
static_assert(not std::ranges::forward_range<hal::serial_range>);
static_assert(not std::movable<hal::serial_range>);
}  // namespace

int main()
{
  serial_range_test();
}
