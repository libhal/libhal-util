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

export module hal.util:inplace_string;

import std;

/**
 * @defgroup InplaceString Inplace String
 *
 */
export namespace hal::inline v6 {
/**
 * @ingroup InplaceString
 * @brief A string of up to `Capacity` characters, stored in the object
 *
 * Named after C++26's `std::inplace_vector`: a size that changes, within a
 * capacity fixed at compile time, and no allocation. Everything is
 * `constexpr`, so text can be built at compile time, in a loop or from a
 * table, whose length isn't known until it is built. A string whose length is
 * part of its type, such as mp-units' `fixed_string`, can't do that.
 *
 * Its main use is a `static_assert` message that says what would have worked,
 * such as the valid choices from a table:
 *
 * ```cpp
 * consteval hal::inplace_string<64> pins_message()
 * {
 *   hal::inplace_string<64> text("TIM3 has these pins:");
 *   for (auto const pin : { 6, 7 }) {
 *     text.append(" PA").append_number(pin);
 *   }
 *   return text;
 * }
 * static_assert(pins_are_valid, pins_message());
 * ```
 *
 * A message built this way is a C++26 feature (P2741). GCC 14 and Clang 20
 * also accept it in C++23, but warn with `-Wc++26-extensions`; turn that
 * warning off around the `static_assert` with
 * `#pragma GCC diagnostic ignored "-Wc++26-extensions"`, which Clang also
 * reads. The message is only built if the assertion fails.
 *
 * Text past the capacity is dropped, so appending never fails. `truncated()`
 * says whether any was.
 *
 * @tparam Capacity - the most characters it holds, not counting the null
 * terminator that `data()` ends with
 */
template<std::size_t Capacity>
class inplace_string
{
public:
  /// An empty string
  constexpr inplace_string() = default;

  /**
   * @brief A string holding `p_text`, cut off at the capacity
   *
   * @param p_text - the text
   */
  constexpr explicit inplace_string(std::string_view p_text)
  {
    append(p_text);
  }

  /// @return std::size_t - the most characters it holds
  [[nodiscard]] static constexpr std::size_t capacity() noexcept
  {
    return Capacity;
  }

  /// @return std::size_t - the number of characters
  [[nodiscard]] constexpr std::size_t size() const noexcept
  {
    return m_size;
  }

  /// @return true - it holds no characters
  [[nodiscard]] constexpr bool empty() const noexcept
  {
    return m_size == 0;
  }

  /// @return true - text was dropped because the capacity was reached
  [[nodiscard]] constexpr bool truncated() const noexcept
  {
    return m_truncated;
  }

  /// @return char const* - the characters, followed by a null terminator
  [[nodiscard]] constexpr char const* data() const noexcept
  {
    return m_characters.data();
  }

  /// @return std::string_view - the characters
  [[nodiscard]] constexpr std::string_view view() const noexcept
  {
    return { m_characters.data(), m_size };
  }

  /**
   * @brief Add a character, if there is room
   *
   * @param p_character - the character
   * @return inplace_string& - this string, for chaining
   */
  constexpr inplace_string& push_back(char p_character) noexcept
  {
    if (m_size < Capacity) {
      m_characters[m_size] = p_character;
      m_size++;
    } else {
      m_truncated = true;
    }
    return *this;
  }

  /**
   * @brief Add text, as much as there is room for
   *
   * @param p_text - the text
   * @return inplace_string& - this string, for chaining
   */
  constexpr inplace_string& append(std::string_view p_text) noexcept
  {
    for (char const character : p_text) {
      push_back(character);
    }
    return *this;
  }

  /**
   * @brief Add an integer in decimal, such as "-42", as much as there is
   * room for
   *
   * @param p_number - the number
   * @return inplace_string& - this string, for chaining
   */
  constexpr inplace_string& append_number(std::integral auto p_number) noexcept
  {
    // Digits of the magnitude, last digit first. 20 digits hold any 64-bit
    // magnitude.
    std::array<char, 20> digits{};
    std::size_t count = 0;
    bool const negative = p_number < 0;
    auto magnitude = static_cast<std::uint64_t>(p_number);
    if (negative) {
      // Two's complement negation, which also works for the most negative
      // number
      magnitude = (~magnitude) + 1U;
    }
    do {
      digits[count] = static_cast<char>('0' + (magnitude % 10U));
      count++;
      magnitude = magnitude / 10U;
    } while (magnitude != 0U);
    if (negative) {
      push_back('-');
    }
    while (count > 0) {
      count--;
      push_back(digits[count]);
    }
    return *this;
  }

  /// Compare the characters with another string's
  [[nodiscard]] constexpr bool operator==(
    std::string_view p_other) const noexcept
  {
    return view() == p_other;
  }

private:
  std::array<char, Capacity + 1> m_characters{};
  std::size_t m_size = 0;
  bool m_truncated = false;
};
}  // namespace hal::inline v6
