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

export module hal.util:serial_range;

import std;

import hal;

namespace hal::inline v6 {
/**
 * @ingroup Serial
 * @brief The bytes that a serial port receives, as a standard range of `char`
 *
 * Reading past the newest byte waits for the next one, like
 * `std::views::istream` does for `std::cin`. So a parser never sees that data
 * arrives in pieces, and a message can be longer than the receive buffer.
 *
 * Usage:
 *
 * ```cpp
 * // Wait up to 1 s for each byte
 * hal::serial_range received(serial, 1s);
 *
 * // Send a command and read its reply, such as "+CWJAP:-57\r\n"
 * hal::write(serial, "AT+CWJAP?\r\n");
 * std::array<char, 16> buffer{};
 * auto const name = hal::read_until(received, ":", buffer);
 * auto const signal_strength = hal::read_integer<int>(received);
 *
 * // Read exactly 4 characters
 * for (char const letter : received | std::views::take(4)) {
 *   handle(letter);
 * }
 * ```
 *
 * It starts at the next byte to arrive, so construct it before sending a
 * command, and keep it for as long as the port is in use.
 *
 * # Which algorithms work
 *
 * The position is stored in the range, not in its iterators. Each byte can be
 * read once, and every algorithm continues where the last one stopped.
 *
 * - These standard views work: `take`, `take_while`, `drop`, `drop_while`,
 *   `filter`, `transform` and `lazy_split`.
 * - Put `take` in front of `filter`: `received | take(5) | filter(is_digit)`.
 *   After each match, `filter` reads on until the next one. So with
 *   `filter(is_digit) | take(3)`, everything between the third digit and the
 *   fourth is lost, and it can time out waiting for the fourth. `stride` reads
 *   on in the same way.
 * - Anything that has to go back doesn't compile, such as `split`, `reverse`,
 *   `slide` and `std::ranges::search`.
 * - The range never ends, so an algorithm needs another reason to stop, such as
 *   `take` or `take_while`. `take_while` leaves the character that stopped it
 *   for the next read.
 *
 * For a binary protocol, `std::views::transform` can turn each `char` into a
 * `hal::byte`.
 *
 * # Waiting
 *
 * With the port's interrupt, the thread sleeps until the port reports received
 * bytes. Without it, this checks the port every millisecond.
 *
 * Reading a byte waits until it arrives, and so does skipping one that hasn't
 * been read. Moving past a byte that was read never waits. So a parser can
 * finish a message without waiting for the byte after it.
 *
 * # Lost bytes
 *
 * If more bytes arrive than the port's receive buffer holds before they're
 * read, the oldest are lost. Reading a lost byte throws `hal::no_buffer_space`.
 * Then the range continues at the next byte to arrive, which is probably in the
 * middle of a message.
 *
 * Give the port a receive buffer with a size that is a power of two. With
 * another size, the range reads wrong bytes after the port's `receive_count()`
 * wraps to 0. On a 32-bit chip, that's after 4 GB.
 *
 * Only one thread can use a range at a time.
 */
export class serial_range final : private hal::serial_receive_callback
{
public:
  /**
   * @brief Reads the range's next byte
   *
   * All iterators of a range share its position, so moving one moves them all.
   */
  class iterator
  {
  public:
    /// The iterator's category: each byte can be read once
    using iterator_concept = std::input_iterator_tag;
    /// The type of a received byte
    using value_type = char;
    /// The type of the distance between two iterators
    using difference_type = std::ptrdiff_t;

    /**
     * @brief An iterator at the next byte of a range
     *
     * @param p_range - the range to read from
     */
    explicit iterator(serial_range& p_range [[clang::lifetimebound]])
      : m_range(&p_range)
    {
    }

    /**
     * @brief Look at the next byte, and wait until it arrives
     *
     * @return char - the byte. Reading again returns the same one.
     * @throws hal::timed_out - if it doesn't arrive in time
     * @throws hal::no_buffer_space - if it was lost
     */
    [[nodiscard]] char operator*() const
    {
      return m_range->peek();
    }

    /**
     * @brief Move past the next byte, and wait until it arrives
     *
     * @return this iterator
     * @throws hal::timed_out - if it doesn't arrive in time
     */
    iterator& operator++()
    {
      m_range->skip();
      return *this;
    }

    /**
     * @brief Move past the next byte, and wait until it arrives
     *
     * @throws hal::timed_out - if it doesn't arrive in time
     */
    void operator++(int)
    {
      m_range->skip();
    }

  private:
    serial_range* m_range;
  };

  /**
   * @brief Read a port by checking it every millisecond
   *
   * The port's receive buffer must have room for the bytes that arrive between
   * two checks. At 115,200 baud, that's 12 bytes for each millisecond.
   *
   * @param p_serial - the port to read
   * @param p_timeout - how long to wait for each byte. This isn't a limit for a
   * whole message.
   */
  serial_range(hal::ref<hal::serial> p_serial [[clang::lifetimebound]],
               hal::time_duration p_timeout);

  /**
   * @brief Read a port, and sleep until its interrupt reports received bytes
   *
   * This takes the interrupt's only subscription until the range is destroyed.
   *
   * @param p_serial - the port to read
   * @param p_interrupt - the receive interrupt of the same port
   * @param p_timeout - how long to wait for each byte. This isn't a limit for a
   * whole message.
   * @throws hal::subscription_busy - if something has already subscribed to
   * `p_interrupt`
   * @throws hal::operation_not_supported - if `p_interrupt` can't report both
   * events of `hal::serial_event`
   */
  serial_range(hal::ref<hal::serial> p_serial [[clang::lifetimebound]],
               hal::ref<hal::serial_interrupt> p_interrupt
               [[clang::lifetimebound]],
               hal::time_duration p_timeout);

  serial_range(serial_range const&) = delete;
  serial_range& operator=(serial_range const&) = delete;
  serial_range(serial_range&&) = delete;
  serial_range& operator=(serial_range&&) = delete;
  ~serial_range() = default;

  /**
   * @brief Continue at the next byte that hasn't been read
   *
   * @return iterator - an iterator at that byte
   */
  [[nodiscard]] iterator begin() [[clang::lifetimebound]]
  {
    return iterator(*this);
  }

  /**
   * @brief The end, which this range never reaches
   *
   * @return std::unreachable_sentinel_t - a value that no iterator equals
   */
  [[nodiscard]] std::unreachable_sentinel_t end() const
  {
    return std::unreachable_sentinel;
  }

private:
  void callback(hal::serial_event p_events) noexcept override;
  /// Return the next byte, and wait until it arrives
  char peek();
  /// Move past the next byte, and wait until it arrives
  void skip();
  void wait_for_byte();

  hal::ref<hal::serial> m_serial;
  hal::time_duration m_timeout;
  /// The receive count of the next byte to read
  hal::usize m_next;
  /// The port's receive count when it was last checked. It's never behind
  /// m_next, and the next byte is known to have arrived if they differ.
  hal::usize m_received;
  hal::notifier m_notifier;
  /// Destroyed before the notifier, which the interrupt uses
  hal::subscription m_subscription;
};

static_assert(std::ranges::input_range<serial_range>);
static_assert(std::ranges::viewable_range<serial_range&>);
}  // namespace hal::inline v6
