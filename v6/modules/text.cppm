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

export module hal.util:text;

import std;

import hal;

/**
 * @defgroup Text Text
 *
 */

namespace hal::inline v6 {
/**
 * @ingroup Text
 * @brief A range of `char` that can be read at least once, front to back
 *
 * For example, a `std::string_view`, or part of one from a standard view such
 * as `std::views::take`.
 */
export template<typename T>
concept char_range = std::ranges::input_range<T> and
                     std::same_as<std::ranges::range_value_t<T>, char>;

/**
 * @ingroup Text
 * @brief Skip to the next integer and read it
 *
 * Usage:
 *
 * ```cpp
 * // distance is 42
 * auto const distance = hal::read_integer<int>("distance: 42 mm"sv);
 * ```
 *
 * The integer starts at the first digit or `-`, and ends before the next
 * character that isn't a digit. So this has to look at the character after the
 * integer, unless the range ends there. Zeros in front don't matter: `007` is
 * 7.
 *
 * If the range keeps its own position, like a stream does, the next read
 * continues at the character after the integer, even if the integer isn't
 * valid.
 *
 * It doesn't read decimals: `4.5` is the integer 4, and then the integer 5. In
 * the same way, `12-34` is the integer 12, and then the integer -34.
 *
 * @tparam T - the type of the integer
 * @param p_chars - the characters to read
 * @return std::optional<T> - the integer, or `std::nullopt` in these cases:
 *
 * - there is no integer in the range
 * - it doesn't fit in a `T`, such as -1 for an unsigned type
 * - there is no digit after the `-`
 */
export template<std::integral T, char_range Range>
[[nodiscard]] std::optional<T> read_integer(Range&& p_chars)
{
  constexpr auto is_digit = [](char p_char) {
    return (p_char >= '0') and (p_char <= '9');
  };
  // std::from_chars needs the characters in one piece. The longest T has one
  // more digit than digits10, and a '-'.
  std::array<char, std::numeric_limits<T>::digits10 + 2> text{};
  hal::usize length = 0;

  auto const last = std::ranges::end(p_chars);
  auto next = std::ranges::find_if(
    std::ranges::begin(p_chars), last, [is_digit](char p_char) {
      return (p_char == '-') or is_digit(p_char);
    });
  if ((next != last) and (*next == '-')) {
    text[length] = '-';
    length++;
    ++next;
  }

  auto const first_digit = length;
  while ((next != last) and is_digit(*next)) {
    // Replace a zero in front, so that zeros don't use up the space
    if ((length == (first_digit + 1)) and (text[first_digit] == '0')) {
      length = first_digit;
    }
    // Skip the rest of an integer that is too long, so that the next read
    // doesn't take it for another integer
    if (length < text.size()) {
      text[length] = *next;
    }
    length++;
    ++next;
  }
  if (length > text.size()) {
    return std::nullopt;
  }

  T value{};
  auto const result = std::from_chars(text.data(), text.data() + length, value);
  if (std::to_underlying(result.ec) != 0) {
    return std::nullopt;
  }
  return value;
}

/**
 * @ingroup Text
 * @brief Read up to and including an ending, such as the end of a line
 *
 * Usage:
 *
 * ```cpp
 * std::array<char, 32> buffer{};
 * // name is "speed"
 * auto const name = hal::read_until("speed: 42"sv, ": ", buffer);
 * ```
 *
 * This doesn't look at the character after the ending. If the range keeps its
 * own position, like a stream does, the next read continues there. If this
 * returns `std::nullopt`, the characters it read are in `p_buffer`, and the
 * next read continues after them.
 *
 * @param p_chars - the characters to read
 * @param p_ending - what to stop after
 * @param p_buffer - where to store the text. It must have room for the ending
 * too.
 * @return std::optional<std::string_view> - the text before the ending, which
 * is in `p_buffer`, or `std::nullopt` if the buffer fills up or the range ends
 * first
 */
export template<char_range Range>
[[nodiscard]] std::optional<std::string_view> read_until(
  Range&& p_chars,
  std::string_view p_ending,
  std::span<char> p_buffer [[clang::lifetimebound]])
{
  auto next = std::ranges::begin(p_chars);
  auto const last = std::ranges::end(p_chars);
  hal::usize length = 0;
  // How much of the ending the newest characters match
  hal::usize matched = 0;
  while (matched != p_ending.size()) {
    if ((length == p_buffer.size()) or (next == last)) {
      return std::nullopt;
    }
    p_buffer[length] = *next;
    length++;
    ++next;

    if (p_buffer[length - 1] == p_ending[matched]) {
      matched++;
    } else {
      // A shorter part of the ending can still match: after "\r\r", the second
      // '\r' can be the start of "\r\n"
      while (not std::ranges::equal(p_buffer.subspan(length - matched, matched),
                                    p_ending | std::views::take(matched))) {
        matched--;
      }
    }
  }
  return std::string_view(p_buffer.data(), length - matched);
}
}  // namespace hal::inline v6
