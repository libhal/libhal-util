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

export module hal.util:inert;

import std;

import hal;

/**
 * @defgroup InertDrivers Inert drivers
 *
 * Implementations of libhal interfaces that do nothing and return fixed
 * values. They stand in for hardware an application doesn't have, such as a
 * board without a sensor, and make placeholders in demos and resource lists.
 */

namespace hal::inline v6 {
/**
 * @ingroup InertDrivers
 * @brief A `hal::adc16` that always reads the same value
 *
 * ```cpp
 * hal::inert_adc16 battery(0x8000);  // always reads half of full scale
 * ```
 */
export class inert_adc16 final : public hal::adc16
{
public:
  /**
   * @brief Read a fixed value
   *
   * @param p_value - what `read()` returns, 0 to 65,535
   */
  constexpr explicit inert_adc16(hal::u16 p_value)
    : m_value(p_value)
  {
  }

private:
  hal::u16 driver_read() override
  {
    return m_value;
  }

  hal::u16 m_value;
};

/**
 * @ingroup InertDrivers
 * @brief A `hal::adc24` that always reads the same value
 *
 * ```cpp
 * hal::inert_adc24 load_cell(0x80'0000);  // always reads half of full scale
 * ```
 */
export class inert_adc24 final : public hal::adc24
{
public:
  /// The largest value a 24-bit ADC reads
  static constexpr hal::u32 max = (hal::u32{ 1 } << 24U) - 1U;

  /**
   * @brief Read a fixed value
   *
   * @param p_value - what `read()` returns. Values above `max` (2^24 - 1)
   * saturate at it.
   */
  constexpr explicit inert_adc24(hal::u32 p_value)
    : m_value(std::min(p_value, max))
  {
  }

private:
  hal::u32 driver_read() override
  {
    return m_value;
  }

  hal::u32 m_value;
};
}  // namespace hal::inline v6
