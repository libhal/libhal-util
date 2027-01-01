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

export module hal.util:can;

import std;

import hal;

/**
 * @defgroup CAN_Utilities CAN Utilities
 *
 */

namespace hal::inline v6 {
/**
 * @brief Generic settings for a can peripheral
 * @ingroup CAN_Utilities
 *
 * CAN Bit Quanta Timing Diagram of:
 *
 * @code{.text}
 *                               | <--- sjw ---> |
 *         ____    ______    __________    __________
 *      _/ SYNC \/  PROP  \/   PHASE1   \/   PHASE2   \_
 *       \______/\________/\____________/\____________/
 *                                       ^ Sample point
 * @endcode
 */
export struct can_bus_divider_t
{
  /**
   * @brief Bus clock rate in hertz
   *
   */
  std::uint8_t clock_divider;

  /**
   * @brief Sync Segment (always 1qt)
   *
   * Initial sync transition, the start of a CAN bit
   */
  static constexpr std::uint8_t sync_segment = 1;

  /**
   * @brief Propagation Delay (1qt ... 8qt)
   *
   * Propagation time It is used to compensate for signal delays across the
   * network.
   */
  std::uint8_t propagation_delay;

  /**
   * @brief Length of Phase Segment 1 (1qt ... 8qt)
   *
   * Determines the bit rate, phase segment 1 acts as a buffer that can be
   * lengthened to resynchronize with the bit stream via the
   * synchronization_jump_width. Includes propagation delay
   */
  std::uint8_t phase_segment1;

  /**
   * @brief Length of Phase Segment 2 (1qt ... 8qt)
   *
   * Determines the bit rate and is like phase segment 1 and occurs after the
   * sampling point. Phase segment 2 can be shortened to resynchronize with
   * the bit stream via the synchronization_jump_width.
   */
  std::uint8_t phase_segment2;

  /**
   * @brief Synchronization jump width (1qt ... 4qt)
   *
   * This is the maximum time by which the bit sampling period may be
   * lengthened or shortened during each cycle to adjust for oscillator
   * mismatch between nodes.
   *
   * This value must be smaller than phase_segment1 and phase_segment2
   */
  std::uint8_t synchronization_jump_width;

  /**
   * @brief The total tq of the structure
   *
   */
  std::uint8_t total_tq;
};

/**
 * @ingroup CAN_Utilities
 * @brief Compares two CAN bus settings.
 *
 * @param p_lhs CAN bus settings
 * @param p_rhs A CAN bus setting to compare against another
 * @return A boolean if they are the same or not.
 */
export [[nodiscard]] constexpr auto operator==(can_bus_divider_t const& p_lhs,
                                               can_bus_divider_t const& p_rhs)
{
  return p_lhs.clock_divider == p_rhs.clock_divider &&
         p_lhs.propagation_delay == p_rhs.propagation_delay &&
         p_lhs.phase_segment1 == p_rhs.phase_segment1 &&
         p_lhs.phase_segment2 == p_rhs.phase_segment2 &&
         p_lhs.synchronization_jump_width == p_rhs.synchronization_jump_width;
}

/// Total CAN bit length in time quanta, including the synchronization segment.
export [[nodiscard]] constexpr std::uint16_t bit_width(
  can_bus_divider_t const& p_settings)
{
  // The sum of 4x 8-bit numbers can never exceed uint16_t and thus this
  // operation is always safe.
  return static_cast<std::uint16_t>(
    p_settings.sync_segment + p_settings.propagation_delay +
    p_settings.phase_segment1 + p_settings.phase_segment2);
}

/**
 * @brief Calculates the can bus divider values
 * @ingroup CAN_Utilities
 *
 * Preferred method of calculating the bus divider values for a can bus
 * peripheral or device. The algorithm checks each possible time quanta (tq)
 * width from 25tq to 8tq. The algorithm always checks starting with the
 * greatest time quanta in order to achieve the longest bit width and sync
 * jump value. The aim is to provide the most flexibility in the sync jump
 * value which should help in most topologies.
 *
 * @param p_operating_frequency - frequency of the input clock to the can bus
 * bit timing module.
 * @param p_target_baud_rate - the baud (bit) rate to set the can bus to.
 * @return std::optional<can_bus_divider_t> - the resulting dividers for the
 * can bus peripheral. Returns std::nullopt if the target baud rate is not
 * achievable with the provided operating frequency.
 */
export [[nodiscard]] std::optional<can_bus_divider_t> calculate_can_bus_divider(
  hertz p_operating_frequency,
  hertz p_target_baud_rate)
{
  can_bus_divider_t timing{};

  // use a value of zero in total tq to know if no tq and divider combo worked
  timing.total_tq = 0;

  auto const operating_frequency_value =
    p_operating_frequency.numerical_value_in(hertz::unit);
  auto const target_baud_rate_value =
    p_target_baud_rate.numerical_value_in(hertz::unit);

  if (operating_frequency_value <= 0 || target_baud_rate_value <= 0 ||
      operating_frequency_value <= target_baud_rate_value) {
    return std::nullopt;
  }

  auto const operating_frequency = static_cast<i32>(operating_frequency_value);
  auto const desired_baud_rate = static_cast<i32>(target_baud_rate_value);

  using inner_div_t =
    decltype(std::div(operating_frequency, desired_baud_rate));
  inner_div_t division{};

  for (i32 total_tq = 25; total_tq >= 8; total_tq--) {
    division = std::div(operating_frequency, (desired_baud_rate * total_tq));

    if (division.rem == 0) {
      timing.total_tq = total_tq;
      break;
    }
  }

  if (timing.total_tq == 0) {
    return std::nullopt;
  }

  timing.clock_divider = static_cast<std::uint8_t>(division.quot);

  // Split what follows the sync segment evenly between the phase segments, up
  // to the 8tq each can hold. The propagation delay gets the rest: 1tq to 8tq.
  constexpr u32 max_phase_segment = 8;
  u32 const after_sync = timing.total_tq - timing.sync_segment;
  u32 const phase_segment = std::min((after_sync - 1U) / 2U, max_phase_segment);
  timing.phase_segment1 = static_cast<std::uint8_t>(phase_segment);
  timing.phase_segment2 = static_cast<std::uint8_t>(phase_segment);
  timing.propagation_delay =
    static_cast<std::uint8_t>(after_sync - (2U * phase_segment));

  // Adjust synchronization jump width (sjw) to a safe value
  timing.synchronization_jump_width =
    std::min<std::uint8_t>(timing.phase_segment1, 4U);

  return timing;
}

/**
 * @brief A hal::can_transceiver wrapper class that makes finding message via
 * ID easier with a find API
 *
 * If your driver plans to use this wrapper, rather than storing both the
 * pointer to the hal::can_transceiver and this object, simply construct this
 * object with the hal::can_transceiver object's address and use this object's
 * transceiver() API to get access to the underlying transceiver
 * implementation. This will ensure that the driver doesn't store the
 * implementation's address twice.
 *
 */
export class can_message_finder
{
public:
  /**
   * @brief Construct a new can reader object
   *
   * @param p_transceiver - the transceiver to read messages from
   * @param p_id - the message ID to search for
   */
  can_message_finder(hal::can_transceiver& p_transceiver, hal::u32 p_id)
    : m_transceiver(&p_transceiver)
    , m_id(p_id)
  {
  }

  /**
   * @brief Find a message within the receive buffer matching the input
   * message ID.
   *
   * This API performs a double copy of the can message in order to confirm
   * that the message did not get modified by the driver during the copy.
   *
   * @return std::optional<hal::can_message> - a copy of the can message
   * within the buffer. The return is set to std::nullopt if the message
   * could not be found OR was modified during the copy.
   */
  [[nodiscard]] std::optional<hal::can_message> find()
  {
    auto const buffer = m_transceiver->receive_buffer();
    auto count = m_transceiver->receive_count();
    hal::can_message message = {};

    // If more messages arrived than the buffer holds, the oldest ones were
    // overwritten. Start from the oldest message still in the buffer.
    if ((count - m_read_count) > buffer.size()) {
      m_read_count = count - buffer.size();
    }

    // Run through the circular buffer until every received message has been
    // read or until an ID match is found. The circular span wraps the index.
    while (m_read_count != count) {
      if (m_id == buffer[m_read_count].id) {
        message = buffer[m_read_count];
        // Can message buffers are typically updated via interrupt which can
        // happen at any time. If the cursor has moved past the received
        // message and changed its bits mid way To ensure that an interrupt
        // has not occurred and modified the bits of the buffer message, a
        // second copy is created in order to perform a stability check.
        hal::can_message const copy = buffer[m_read_count];
        bool const message_is_stable = copy == message;
        bool const copy_id_matches = copy.id == m_id;
        if (message_is_stable and copy_id_matches) {
          m_read_count++;
          return message;
        }
      }
      // Acquire latest count
      count = m_transceiver->receive_count();
      m_read_count++;
    }

    return std::nullopt;
  }

  /**
   * @brief Returns the underlying can hal::can_transceiver allowing
   *
   * This API makes it possible for drivers and applications using this
   * wrapper to fully access the hal::can_transceiver without needing to
   * store the pointer twice.
   *
   * @return hal::can_transceiver& - the underlying hal::can_transceiver
   */
  [[nodiscard]] inline hal::can_transceiver& transceiver() const
  {
    return *m_transceiver;
  }

  /**
   * @brief Returns the ID to being searched for
   *
   * @return auto - the ID being searched for
   */
  [[nodiscard]] inline auto id() const
  {
    return m_id;
  }

private:
  hal::can_transceiver* m_transceiver;
  hal::u32 m_id;
  /// receive_count() at the last message this finder read
  hal::usize m_read_count = 0;
};

export template<std::size_t SlotCount>
class can_interrupt_dispatcher;

/**
 * @brief One subscriber's view of a CAN receive interrupt shared by
 * `hal::can_interrupt_dispatcher`
 * @ingroup CAN_Utilities
 *
 * Only a dispatcher can create slots; get them from its `operator[]`. Every
 * dispatcher, whatever its slot count, uses this one type.
 *
 * To choose which messages a slot passes to its callback, pass a
 * `hal::can_receive_filter` to `on_receive()`:
 *
 * ```cpp
 * hal::can_interrupt_dispatcher<2> dispatcher(can_interrupt);
 *
 * // Only ID 0x120
 * auto const motor_subscription =
 *   dispatcher[0].on_receive(motor, { .id = 0x120, .mask = 0x1FFF'FFFF });
 *
 * // No filter: every message
 * auto const logger_subscription = dispatcher[1].on_receive(logger);
 * ```
 *
 * To change the filter, call `reset()` on the subscription, then call
 * `on_receive()` with the new filter.
 */
export class can_interrupt_slot final : public can_interrupt
{
public:
  can_interrupt_slot(can_interrupt_slot const&) = delete;
  can_interrupt_slot& operator=(can_interrupt_slot const&) = delete;
  can_interrupt_slot(can_interrupt_slot&&) = delete;
  can_interrupt_slot& operator=(can_interrupt_slot&&) = delete;
  ~can_interrupt_slot() = default;

private:
  template<std::size_t SlotCount>
  friend class can_interrupt_dispatcher;

  can_interrupt_slot() = default;

  void dispatch(can_message const& p_message) noexcept
  {
    // Read the callback once: a subscriber can be removed between messages.
    auto* const callback = m_callback;
    if (callback == nullptr) {
      return;
    }
    // Pairs with the fence in driver_on_receive(): the filter is read after
    // the callback, so it is never one written for an earlier subscriber.
    std::atomic_thread_fence(std::memory_order_acquire);
    if (not m_filter.matches(p_message)) {
      return;
    }
    callback->callback(p_message);
  }

  void driver_on_receive(can_receive_callback& p_callback,
                         can_receive_filter p_filter) override
  {
    if (m_callback != nullptr) {
      throw subscription_busy(this);
    }
    // The slot has no subscriber, so the interrupt ignores it while the
    // filter is written. The fence keeps the compiler and the CPU
    // from moving that write after the callback store that makes the slot live.
    m_filter = p_filter;
    std::atomic_thread_fence(std::memory_order_release);
    m_callback = &p_callback;
  }

  void driver_clear_receive() noexcept override
  {
    m_callback = nullptr;
  }

  can_receive_callback* m_callback = nullptr;
  can_receive_filter m_filter{};
};

/**
 * @brief Shares one CAN receive interrupt among several subscribers
 * @ingroup CAN_Utilities
 *
 * A `hal::can_interrupt` holds one callback at a time. The dispatcher registers
 * itself as that callback and provides `SlotCount` slots. Each slot is a
 * `hal::can_interrupt` with its own callback and its own
 * `hal::can_receive_filter`.
 *
 * When a message is received, the driver's interrupt handler calls the
 * dispatcher. The dispatcher checks the filter of each slot, in slot order, and
 * calls the slot's callback if the message passes. If the CAN controller's
 * hardware filters reject a message, then it never reaches the dispatcher.
 *
 * Neither the dispatcher nor its slots may outlive the real interrupt, and
 * the slots may not outlive the dispatcher.
 *
 * Usage:
 *
 * ```cpp
 * hal::can_interrupt_dispatcher<2> dispatcher(can_interrupt);
 * // Each driver calls on_receive() on its slot, with a filter for its own IDs
 * motor_controller motor(dispatcher[0]);
 * bus_logger logger(dispatcher[1]);
 * ```
 *
 * See `hal::can_interrupt_slot` for how to pass a filter to a slot.
 *
 * @tparam SlotCount - number of slots
 */
export template<std::size_t SlotCount>
class can_interrupt_dispatcher final : private can_receive_callback
{
public:
  /**
   * @brief Subscribe to a CAN receive interrupt and provide its slots
   *
   * @pre Not constructed in an interrupt handler or a callback.
   *
   * @param p_interrupt - the CAN receive interrupt to share
   * @throws hal::subscription_busy - if the interrupt already has a subscriber
   */
  explicit can_interrupt_dispatcher(can_interrupt& p_interrupt
                                    [[clang::lifetimebound]])
    : m_subscription(p_interrupt.on_receive(*this))
  {
  }

  can_interrupt_dispatcher(can_interrupt_dispatcher const&) = delete;
  can_interrupt_dispatcher& operator=(can_interrupt_dispatcher const&) = delete;
  can_interrupt_dispatcher(can_interrupt_dispatcher&&) = delete;
  can_interrupt_dispatcher& operator=(can_interrupt_dispatcher&&) = delete;
  ~can_interrupt_dispatcher() = default;

  /**
   * @brief Access a slot
   *
   * @param p_index - index of the slot
   * @return can_interrupt_slot& - the slot, which must not outlive the
   * dispatcher
   * @throws hal::out_of_range - if p_index is not less than SlotCount
   */
  [[nodiscard]] can_interrupt_slot& operator[](
    std::size_t p_index) & [[clang::lifetimebound]]
  {
    if (p_index >= SlotCount) {
      throw hal::out_of_range(this,
                              { .m_index = p_index, .m_capacity = SlotCount });
    }
    return m_slots[p_index];
  }

  /// A slot of a temporary dispatcher would dangle immediately.
  can_interrupt_slot& operator[](std::size_t p_index) && = delete;

  /// @return std::size_t - number of slots
  [[nodiscard]] static constexpr std::size_t size() noexcept
  {
    return SlotCount;
  }

private:
  void callback(can_message const& p_message) noexcept override
  {
    for (auto& slot : m_slots) {
      slot.dispatch(p_message);
    }
  }

  std::array<can_interrupt_slot, SlotCount> m_slots{};
  // Last, so the real interrupt stops calling the dispatcher before the slots
  // are destroyed.
  subscription m_subscription;
};
}  // namespace hal::inline v6
