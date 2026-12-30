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
 * Implementations of libhal interfaces that control no hardware. Inputs return
 * a fixed value, and outputs only remember what they were set to. They stand in
 * for hardware an application doesn't have, such as a board without a sensor,
 * and make placeholders in demos and resource lists.
 */

namespace hal::inline v6 {
/**
 * @ingroup InertDrivers
 * @brief A `hal::adc16` that always reads the same value
 *
 * ```cpp
 * hal::inert_adc16 battery(0.5f);  // always reads 50%
 * ```
 */
export class inert_adc16 final : public hal::adc16
{
public:
  /**
   * @brief Read a fixed value
   *
   * @param p_value - what `read()` returns
   */
  constexpr explicit inert_adc16(hal::upercent16 p_value)
    : m_value(p_value)
  {
  }

private:
  hal::upercent16 driver_read() override
  {
    return m_value;
  }

  hal::upercent16 m_value;
};

/**
 * @ingroup InertDrivers
 * @brief A `hal::output_pin` that controls nothing
 *
 * `level()` returns the last level that was set, as the interface promises.
 * `configure()` accepts every setting and does nothing.
 * `level(bool)` changes the pin level
 *
 * For example, it can replace the status LED of a board that has none, or whose
 * pin driver isn't written yet:
 *
 * ```cpp
 * hal::inert_output_pin led;
 * led.level(true);
 * ```
 */
export class inert_output_pin final : public hal::output_pin
{
public:
  /**
   * @brief Construct inert output pin
   *
   * @param p_initial_level - the initial output pin level state
   */
  constexpr inert_output_pin(bool p_initial_level = false)
    : m_level(p_initial_level)
  {
  }

private:
  void driver_configure(hal::pin_settings const&) override
  {
  }

  bool driver_level() override
  {
    return m_level;
  }

  void driver_level(bool p_high) override
  {
    m_level = p_high;
  }

  bool m_level = false;
};
}  // namespace hal::inline v6
