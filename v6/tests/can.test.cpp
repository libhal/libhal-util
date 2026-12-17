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
import test_util;

using namespace mp_units::si::unit_symbols;

namespace {

// Every dispatcher hands out the same slot type, whatever its slot count.
template<std::size_t SlotCount>
using can_slot_of = std::remove_reference_t<
  decltype(std::declval<hal::can_interrupt_dispatcher<SlotCount>&>()[0])>;
static_assert(std::is_same_v<can_slot_of<2>, hal::can_interrupt_slot>);
static_assert(std::is_same_v<can_slot_of<7>, hal::can_interrupt_slot>);

void check_validity(hal::hertz p_operating_frequency,
                    hal::hertz p_target_baud_rate)
{
  using namespace boost::ut;

  auto call_result =
    hal::calculate_can_bus_divider(p_operating_frequency, p_target_baud_rate);

  expect(that % call_result.has_value());

  auto test_subject = call_result.value();  // NOLINT

  auto const bit_width = hal::bit_width(test_subject);

  auto const calculated_bit_width =
    (test_subject.sync_segment + test_subject.propagation_delay +
     test_subject.phase_segment1 + test_subject.phase_segment2);
  auto const denominator =
    static_cast<float>(test_subject.clock_divider * calculated_bit_width);
  auto const operating_frequency_value =
    p_operating_frequency.numerical_value_in(hal::hertz::unit);
  auto const target_baud_rate_value =
    p_target_baud_rate.numerical_value_in(hal::hertz::unit);
  auto const calculated_baud_rate =
    static_cast<float>(operating_frequency_value) / denominator;

  expect(that % 8 <= bit_width && bit_width <= 25);
  expect(that % 8 <= test_subject.total_tq && test_subject.total_tq <= 25);
  expect(that % bit_width == test_subject.total_tq);
  expect(that % 1 <= test_subject.propagation_delay);
  expect(that % test_subject.propagation_delay <= 8);
  expect(that % 1 <= test_subject.phase_segment1);
  expect(that % test_subject.phase_segment1 <= 8);
  expect(that % 1 <= test_subject.phase_segment2);
  expect(that % test_subject.phase_segment2 <= 8);
  expect(that % 1 <= test_subject.synchronization_jump_width);
  expect(that % test_subject.synchronization_jump_width <=
         test_subject.phase_segment2);
  expect(that % static_cast<std::uint32_t>(calculated_baud_rate) ==
         static_cast<std::uint32_t>(target_baud_rate_value));
}

class test_can_transceiver : public hal::can_transceiver
{
public:
  ~test_can_transceiver() = default;

  void add_to_received_messages(hal::can_message const& p_message)
  {
    m_buffer[m_count++ % m_buffer.size()] = p_message;
  }

  hal::can_message m_last_sent_message{};
  std::array<hal::can_message, 12> m_buffer{};
  std::size_t m_count = 0;

private:
  hal::hertz driver_baud_rate() override
  {
    return 100'000 * Hz;
  }

  void driver_send(hal::can_message const& p_message) override
  {
    m_last_sent_message = p_message;
  }

  hal::circular_span<hal::can_message const> driver_receive_buffer() override
  {
    return m_buffer;
  }

  hal::usize driver_receive_count() override
  {
    return m_count;
  }
};

void divider_test()
{
  using namespace boost::ut;

  "calculate_can_bus_divider(operation_frequency, desired_baud_rate)"_test =
    []() {
      check_validity(8'000'000 * Hz, 100'000 * Hz);
      check_validity(8'000'000 * Hz, 250'000 * Hz);
      check_validity(8'000'000 * Hz, 500'000 * Hz);
      check_validity(8'000'000 * Hz, 1'000'000 * Hz);

      check_validity(16'000'000 * Hz, 100'000 * Hz);
      check_validity(16'000'000 * Hz, 250'000 * Hz);
      check_validity(16'000'000 * Hz, 500'000 * Hz);
      check_validity(16'000'000 * Hz, 1'000'000 * Hz);

      check_validity(36'000'000 * Hz, 100'000 * Hz);
      check_validity(36'000'000 * Hz, 125'000 * Hz);
      check_validity(36'000'000 * Hz, 250'000 * Hz);
      check_validity(36'000'000 * Hz, 500'000 * Hz);
      check_validity(36'000'000 * Hz, 1'000'000 * Hz);

      check_validity(46'000'000 * Hz, 100'000 * Hz);
      check_validity(46'000'000 * Hz, 250'000 * Hz);
      check_validity(46'000'000 * Hz, 500'000 * Hz);
      check_validity(46'000'000 * Hz, 1'000'000 * Hz);

      check_validity(64'000'000 * Hz, 100'000 * Hz);
      check_validity(64'000'000 * Hz, 250'000 * Hz);
      check_validity(64'000'000 * Hz, 500'000 * Hz);
      check_validity(64'000'000 * Hz, 1'000'000 * Hz);

      check_validity(96'000'000 * Hz, 100'000 * Hz);
      check_validity(96'000'000 * Hz, 250'000 * Hz);
      check_validity(96'000'000 * Hz, 500'000 * Hz);
      check_validity(96'000'000 * Hz, 1'000'000 * Hz);

      check_validity(120'000'000 * Hz, 100'000 * Hz);
      check_validity(120'000'000 * Hz, 250'000 * Hz);
      check_validity(120'000'000 * Hz, 500'000 * Hz);
      check_validity(120'000'000 * Hz, 1'000'000 * Hz);

      // Failure
      auto fail0 = hal::calculate_can_bus_divider(500'000 * Hz, 100'000 * Hz);
      auto fail1 = hal::calculate_can_bus_divider(500'000 * Hz, 250'000 * Hz);
      auto fail2 = hal::calculate_can_bus_divider(500'000 * Hz, 500'000 * Hz);
      auto fail3 = hal::calculate_can_bus_divider(500'000 * Hz, 1'000'000 * Hz);
      auto fail4 =
        hal::calculate_can_bus_divider(8'000'000 * Hz, 1'250'000 * Hz);

      expect(that % not fail0.has_value());
      expect(that % not fail1.has_value());
      expect(that % not fail2.has_value());
      expect(that % not fail3.has_value());
      expect(that % not fail4.has_value());
    };
}

void message_finder_test()
{
  using namespace boost::ut;

  "hal::can_message_finder::find() two messages"_test = []() {
    // Setup
    constexpr hal::u32 search_id = 0x115;
    test_can_transceiver test_transceiver;
    hal::can_message_finder reader(test_transceiver, search_id);
    hal::can_message findable_message0{
      .id = search_id,
      .extended = false,
      .remote_request = false,
      .length = 3,
      .payload = { 0xAB, 0xCD, 0xEF },
    };

    hal::can_message findable_message1 = {
      .id = search_id,
      .extended = false,
      .remote_request = false,
      .length = 2,
      .payload = { 0xDE, 0xAD },
    };

    hal::can_message skipped_message = {
      .id = search_id + 5,
      .extended = false,
      .remote_request = false,
      .length = 1,
      .payload = { 0xCC },
    };

    // Ensure
    auto const ensure_message = reader.find();
    expect(not ensure_message.has_value());

    // Exercise
    test_transceiver.add_to_received_messages(skipped_message);
    test_transceiver.add_to_received_messages(findable_message0);
    test_transceiver.add_to_received_messages(skipped_message);
    test_transceiver.add_to_received_messages(skipped_message);
    test_transceiver.add_to_received_messages(findable_message1);
    test_transceiver.add_to_received_messages(findable_message1);
    test_transceiver.add_to_received_messages(skipped_message);
    test_transceiver.add_to_received_messages(skipped_message);
    test_transceiver.add_to_received_messages(skipped_message);
    test_transceiver.add_to_received_messages(findable_message0);
    test_transceiver.add_to_received_messages(skipped_message);
    auto const found_message0 = reader.find();
    auto const found_message1 = reader.find();
    auto const found_message2 = reader.find();
    auto const found_message3 = reader.find();
    auto const no_message_found0 = reader.find();
    auto const no_message_found1 = reader.find();

    test_transceiver.add_to_received_messages(skipped_message);
    test_transceiver.add_to_received_messages(skipped_message);
    test_transceiver.add_to_received_messages(skipped_message);
    test_transceiver.add_to_received_messages(findable_message1);
    test_transceiver.add_to_received_messages(skipped_message);

    auto const found_message4 = reader.find();

    test_transceiver.add_to_received_messages(skipped_message);
    test_transceiver.add_to_received_messages(skipped_message);
    test_transceiver.add_to_received_messages(skipped_message);
    test_transceiver.add_to_received_messages(skipped_message);
    test_transceiver.add_to_received_messages(skipped_message);
    test_transceiver.add_to_received_messages(skipped_message);
    test_transceiver.add_to_received_messages(skipped_message);

    auto const no_message_found2 = reader.find();

    // Verify
    expect(found_message0.has_value());
    expect(found_message0.value() == findable_message0);
    expect(found_message1.has_value());
    expect(found_message1.value() == findable_message1);
    expect(found_message2.has_value());
    expect(found_message2.value() == findable_message1);
    expect(found_message3.has_value());
    expect(found_message3.value() == findable_message0);
    expect(found_message4.has_value());
    expect(found_message4.value() == findable_message1);
    expect(not no_message_found0.has_value());
    expect(not no_message_found1.has_value());
    expect(not no_message_found2.has_value());
  };

  "hal::can_message_finder::find() overflow cursor"_test = []() {
    // Setup
    constexpr hal::u32 expected_id = 0x115;
    test_can_transceiver test_transceiver;
    hal::can_message_finder reader(test_transceiver, expected_id);
    hal::can_message desired_message{
      .id = expected_id,
      .extended = false,
      .remote_request = false,
      .length = 3,
      .payload = { 0xAB, 0xCD, 0xEF },
    };

    hal::can_message undesired_message = desired_message;
    undesired_message.id = expected_id + 1;
    // Setup: 13 messages into the 12 message buffer overwrite the desired
    // message, so find() starts from the oldest message still in the buffer
    // and finds nothing.

    // Ensure
    auto const ensure_message0 = reader.find();
    expect(not ensure_message0.has_value());
    auto const ensure_message1 = reader.find();
    expect(not ensure_message1.has_value());

    // Exercise
    test_transceiver.add_to_received_messages(desired_message);
    for (std::size_t i = 0; i < test_transceiver.m_buffer.size(); i++) {
      test_transceiver.add_to_received_messages(undesired_message);
    }

    auto const found_message0 = reader.find();

    // Verify
    expect(not found_message0.has_value());
  };

  "hal::can_message_finder::find() after the buffer laps several times"_test =
    []() {
      // Setup
      constexpr hal::u32 expected_id = 0x115;
      test_can_transceiver test_transceiver;
      hal::can_message_finder reader(test_transceiver, expected_id);
      hal::can_message desired_message{
        .id = expected_id,
        .extended = false,
        .remote_request = false,
        .length = 1,
        .payload = { 0xAB },
      };
      hal::can_message undesired_message = desired_message;
      undesired_message.id = expected_id + 1;

      // Exercise: 30 messages lap the 12 message buffer twice, then the
      // desired message arrives among the last 12.
      for (std::size_t i = 0; i < 30; i++) {
        test_transceiver.add_to_received_messages(undesired_message);
      }
      test_transceiver.add_to_received_messages(desired_message);
      test_transceiver.add_to_received_messages(undesired_message);
      auto const found_message = reader.find();
      auto const no_message_found = reader.find();

      // Verify
      expect(found_message.has_value());
      expect(found_message.value() == desired_message);
      expect(not no_message_found.has_value());
    };

  "hal::can_message_finder::transceiver() should work"_test = []() {
    // Setup
    test_can_transceiver test_transceiver;
    hal::can_message_finder reader(test_transceiver, 0x111);
    hal::can_message expected_message{
      .id = 0x111,
      .extended = false,
      .remote_request = false,
      .length = 3,
      .payload = { 0xAB, 0xCD, 0xEF },
    };

    // Exercise
    reader.transceiver().send(expected_message);

    // Verify
    expect(expected_message == test_transceiver.m_last_sent_message);
  };

  "hal::can_message_finder::id()"_test = []() {
    // Setup
    constexpr auto desired_id = 0x087;
    test_can_transceiver test_transceiver;
    hal::can_message_finder reader(test_transceiver, desired_id);

    // Exercise
    auto const actual_id = reader.id();

    // Verify
    expect(desired_id == actual_id);
  };
}

struct fake_can_interrupt final : hal::can_interrupt
{
  void receive(hal::can_message const& p_message)
  {
    if (callback != nullptr) {
      callback->callback(p_message);
    }
  }

  hal::can_receive_callback* callback = nullptr;
  hal::can_receive_filter filter{};

private:
  void driver_on_receive(hal::can_receive_callback& p_callback,
                         hal::can_receive_filter p_filter) override
  {
    if (callback != nullptr) {
      throw hal::subscription_busy(this);
    }
    callback = &p_callback;
    filter = p_filter;
  }
  void driver_clear_receive() noexcept override
  {
    callback = nullptr;
  }
};

struct message_recorder final : hal::can_receive_callback
{
  void callback(hal::can_message const& p_message) noexcept override
  {
    ids.push_back(p_message.id);
  }
  std::vector<hal::u32> ids;
};

void can_interrupt_dispatcher_test()
{
  using namespace boost::ut;

  "subscribes to the interrupt for its lifetime"_test = []() {
    // Setup
    fake_can_interrupt interrupt;

    // Exercise
    {
      hal::can_interrupt_dispatcher<2> dispatcher(interrupt);

      // Verify
      expect(interrupt.callback != nullptr);
    }

    // Verify
    expect(interrupt.callback == nullptr) << "destroying it unsubscribes";
  };

  "throws when the interrupt already has a subscriber"_test = []() {
    // Setup
    fake_can_interrupt interrupt;
    message_recorder other;
    auto subscription = interrupt.on_receive(other);

    // Exercise + Verify
    expect(throws<hal::subscription_busy>(
      [&]() { hal::can_interrupt_dispatcher<2> dispatcher(interrupt); }));
  };

  "forwards every message to every subscribed slot"_test = []() {
    // Setup
    fake_can_interrupt interrupt;
    hal::can_interrupt_dispatcher<3> dispatcher(interrupt);
    message_recorder first;
    message_recorder third;
    auto first_subscription = dispatcher[0].on_receive(first);
    auto third_subscription = dispatcher[2].on_receive(third);

    // Exercise
    interrupt.receive({ .id = 0x111 });
    interrupt.receive({ .id = 0x222 });

    // Verify
    expect(that % first.ids == std::vector<hal::u32>{ 0x111, 0x222 });
    expect(that % third.ids == std::vector<hal::u32>{ 0x111, 0x222 });
  };

  "a slot accepts one subscriber at a time"_test = []() {
    // Setup
    fake_can_interrupt interrupt;
    hal::can_interrupt_dispatcher<1> dispatcher(interrupt);
    message_recorder first;
    message_recorder second;

    // Exercise + Verify
    {
      auto subscription = dispatcher[0].on_receive(first);
      expect(throws<hal::subscription_busy>(
        [&]() { auto busy = dispatcher[0].on_receive(second); }));
    }
    auto subscription = dispatcher[0].on_receive(second);
    interrupt.receive({ .id = 0x333 });
    expect(that % first.ids.size() == 0);
    expect(that % second.ids == std::vector<hal::u32>{ 0x333 });
  };

  "operator[] throws out_of_range past the last slot"_test = []() {
    // Setup
    fake_can_interrupt interrupt;
    hal::can_interrupt_dispatcher<2> dispatcher(interrupt);

    // Exercise + Verify
    expect(
      throws<hal::out_of_range>([&]() { static_cast<void>(dispatcher[2]); }));
    expect(that % dispatcher.size() == 2);
  };

  "the dispatcher subscribes to every message"_test = []() {
    // Setup
    fake_can_interrupt interrupt;
    interrupt.filter = { .id = 0x1, .mask = 0x1 };

    // Exercise
    hal::can_interrupt_dispatcher<1> dispatcher(interrupt);

    // Verify
    expect(interrupt.filter == hal::can_receive_filter{});
  };

  "a slot only receives messages its subscriber's filter passes"_test = []() {
    // Setup
    fake_can_interrupt interrupt;
    hal::can_interrupt_dispatcher<3> dispatcher(interrupt);
    message_recorder block;
    message_recorder exact;
    message_recorder everything;
    auto block_subscription =
      dispatcher[0].on_receive(block, { .id = 0x100, .mask = 0x7F0 });
    auto exact_subscription =
      dispatcher[1].on_receive(exact, { .id = 0x123, .mask = 0x1FFF'FFFF });
    auto everything_subscription = dispatcher[2].on_receive(everything);

    // Exercise
    interrupt.receive({ .id = 0x100 });
    interrupt.receive({ .id = 0x10F });
    interrupt.receive({ .id = 0x110 });
    interrupt.receive({ .id = 0x123 });

    // Verify
    expect(that % block.ids == std::vector<hal::u32>{ 0x100, 0x10F });
    expect(that % exact.ids == std::vector<hal::u32>{ 0x123 });
    expect(that % everything.ids ==
           std::vector<hal::u32>{ 0x100, 0x10F, 0x110, 0x123 });
  };

  "one filter works for standard and extended IDs"_test = []() {
    // Setup
    fake_can_interrupt interrupt;
    hal::can_interrupt_dispatcher<2> dispatcher(interrupt);
    message_recorder low_bits;
    message_recorder whole_id;
    auto low_subscription =
      dispatcher[0].on_receive(low_bits, { .id = 0x123, .mask = 0x7FF });
    auto whole_subscription =
      dispatcher[1].on_receive(whole_id, { .id = 0x123, .mask = 0x1FFF'FFFF });

    // Exercise
    interrupt.receive({ .id = 0x123, .extended = false });
    interrupt.receive({ .id = 0x123, .extended = true });
    interrupt.receive({ .id = 0x1000'0123, .extended = true });

    // Verify
    expect(that % low_bits.ids ==
           std::vector<hal::u32>{ 0x123, 0x123, 0x1000'0123 })
      << "an 11-bit mask also passes extended IDs with the same low bits";
    expect(that % whole_id.ids == std::vector<hal::u32>{ 0x123, 0x123 })
      << "a 29-bit mask rejects extended IDs with other upper bits";
  };

  "a new subscriber brings its own filter"_test = []() {
    // Setup
    fake_can_interrupt interrupt;
    hal::can_interrupt_dispatcher<1> dispatcher(interrupt);
    message_recorder first;
    message_recorder second;
    {
      auto subscription =
        dispatcher[0].on_receive(first, { .id = 0x10, .mask = 0x7FF });
      interrupt.receive({ .id = 0x10 });
      interrupt.receive({ .id = 0x20 });
    }

    // Exercise
    auto subscription = dispatcher[0].on_receive(second);
    interrupt.receive({ .id = 0x10 });
    interrupt.receive({ .id = 0x20 });

    // Verify
    expect(that % first.ids == std::vector<hal::u32>{ 0x10 });
    expect(that % second.ids == std::vector<hal::u32>{ 0x10, 0x20 })
      << "the second subscriber's default filter replaces the first one's";
  };
}
}  // namespace

int main()
{
  divider_test();
  message_finder_test();
  can_interrupt_dispatcher_test();
}
