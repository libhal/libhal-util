// Copyright 2024 - 2026 Khalil Estell and the libhal contributors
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

export module hal.util:rescale;

import std;
import hal;

/**
 * @defgroup Rescale Rescale
 *
 */
namespace hal::inline v6 {
/**
 * @ingroup Rescale
 * @brief The end points of a range, from `first` to `last`
 *
 * `hal::rescale()` moves a value onto a range: the bottom of the value's
 * scale goes to `first` and the top to `last`. `last` may be below `first`,
 * which reverses the direction, such as to flip a joystick axis.
 *
 * @tparam T - the type of the end points
 */
export template<class T>
struct range
{
  /**
   * @brief A range from `p_first` to `p_last`
   *
   * @param p_first - where the bottom of a scale goes
   * @param p_last - where the top of a scale goes
   */
  // NOLINTNEXTLINE(bugprone-easily-swappable-parameters): read in this order
  constexpr range(T p_first, T p_last)
    : first(p_first)
    , last(p_last)
  {
  }

  /// Where the bottom of a scale goes
  T first;
  /// Where the top of a scale goes
  T last;
};

/// What `rescale()` returns: `Out`, or the scale's own type if `Out` is void
template<class Out, class In>
using rescale_t = std::conditional_t<std::is_void_v<Out>, In, Out>;

/**
 * @ingroup Rescale
 * @brief Move a value from its scale onto a range
 *
 * The bottom of the scale goes to `p_to.first`, the top to `p_to.last`, and
 * everything between in proportion:
 *
 * ```cpp
 * // An ADC reading onto a servo pulse, in microseconds
 * auto const pulse = hal::rescale(hal::scale{ adc, 0, 4095 }, { 1000, 2000 });
 * // Into another type: name it
 * auto const angle =
 *   hal::rescale<hal::i16>(hal::scale{ adc, 0, 4095 }, { -90, 90 });
 * // Reversed: 0 goes to 100 and 10 to 0
 * auto const y = hal::rescale(hal::scale<float>{ x, 0.0f, 10.0f },
 *                             { 100.0f, 0.0f });
 * ```
 *
 * A value outside its scale is clamped to it, so the result is always within
 * the range. Integers round to the nearest value. A scale whose upper bound
 * isn't above its lower bound, or a NaN value, gives `p_to.first`.
 *
 * Integers are computed in an integer twice as wide: 32 bits when the scale
 * and the range are 16 bits or narrower, a multiply and a hardware divide on a
 * 32-bit microcontroller, and 64 bits otherwise. A floating point scale or
 * range is computed in floating point.
 *
 * @tparam Out - the type of the range and the result: an integer of 32 bits
 * or fewer, or a floating point type. Defaults to the scale's type.
 * @tparam In - the scale's type, deduced
 * @param p_scale - the value and the scale it is on
 * @param p_to - the range to move it onto
 * @return rescale_t<Out, In> - the value on the range
 */
export template<class Out = void, class In>
  requires((std::integral<rescale_t<Out, In>> and
            (sizeof(rescale_t<Out, In>) <= 4)) or
           std::floating_point<rescale_t<Out, In>>)
[[nodiscard]] constexpr rescale_t<Out, In> rescale(
  hal::scale<In> p_scale,
  range<rescale_t<Out, In>> p_to)
{
  using out_t = rescale_t<Out, In>;
  if constexpr (std::floating_point<In>) {
    if (std::isnan(p_scale.value)) {
      return p_to.first;
    }
  }
  if (not(p_scale.upper > p_scale.lower)) {
    return p_to.first;
  }
  auto const clamped = std::clamp(p_scale.value, p_scale.lower, p_scale.upper);

  if constexpr (std::floating_point<In> or std::floating_point<out_t>) {
    using float_t = std::conditional_t<std::floating_point<out_t>, out_t, In>;

    // Each input once, in the type it's computed in
    auto const value = static_cast<float_t>(clamped);
    auto const lower = static_cast<float_t>(p_scale.lower);
    auto const upper = static_cast<float_t>(p_scale.upper);
    auto const first = static_cast<float_t>(p_to.first);
    auto const last = static_cast<float_t>(p_to.last);

    // The ratio first, as the old map() did: it is exactly 1 when the scale
    // and the range are the same, so the value comes back unchanged
    float_t const ratio = (last - first) / (upper - lower);
    float_t const result = ((value - lower) * ratio) + first;
    if constexpr (std::floating_point<out_t>) {
      // Rounding can land just past an end; keep it within the range
      return std::clamp(result, std::min(first, last), std::max(first, last));
    } else {
      // Clamped first, so the cast can't overflow, then rounded half away from
      // zero by hand: std::round() isn't constexpr in every standard library
      auto const low = std::min(p_to.first, p_to.last);
      auto const high = std::max(p_to.first, p_to.last);
      if (result <= static_cast<float_t>(low)) {
        return low;
      }
      if (result >= static_cast<float_t>(high)) {
        return high;
      }
      auto const half =
        (result < float_t{ 0 }) ? float_t{ -0.5 } : float_t{ 0.5 };
      return static_cast<out_t>(result + half);
    }
  } else {
    using wide =
      std::conditional_t<((sizeof(In) <= 2) and (sizeof(out_t) <= 2)),
                         std::uint32_t,
                         std::uint64_t>;
    using signed_wide =
      std::conditional_t<(sizeof(out_t) <= 2), std::int32_t, std::int64_t>;

    // Each input once, in the type it's computed in. A signed bound that wraps
    // in `wide` still subtracts exactly, modulo 2^n.
    auto const value = static_cast<wide>(clamped);
    auto const lower = static_cast<wide>(p_scale.lower);
    auto const upper = static_cast<wide>(p_scale.upper);
    auto const first = static_cast<signed_wide>(p_to.first);
    auto const last = static_cast<signed_wide>(p_to.last);

    // Never negative: the value is clamped to the scale
    wide const steps = value - lower;
    wide const span = upper - lower;
    // Negative for a reversed range
    signed_wide const delta = last - first;
    auto const magnitude = static_cast<wide>((delta < 0) ? -delta : delta);
    auto const offset =
      static_cast<signed_wide>(((steps * magnitude) + (span / 2)) / span);
    return static_cast<out_t>((delta < 0) ? (first - offset)
                                          : (first + offset));
  }
}

/**
 * @ingroup Rescale
 * @brief Move a percentage onto a range
 *
 * 0% goes to `p_to.first`, 100% to `p_to.last`, and everything between in
 * proportion. A percentage already has its scale, so it needs no `hal::scale`:
 *
 * ```cpp
 * using namespace mp_units::angular::unit_symbols;
 *
 * hal::upercent16 const position = 0.5f;
 * // The position of a knob that turns 270 degrees: 135 deg
 * auto const angle = hal::rescale(position, { 0, 270 }) * deg;
 * // Into another type: name it
 * auto const steering = hal::rescale<hal::i16>(position, { -90, 90 });
 * ```
 *
 * Integers round to the nearest value.
 *
 * @tparam Out - the type of the range and the result: an integer of 32 bits
 * or fewer, or a floating point type. Defaults to the percentage's type.
 * @tparam T - the integer that holds the percentage, deduced
 * @param p_percent - the percentage
 * @param p_to - the range to move it onto
 * @return rescale_t<Out, T> - the value on the range
 */
export template<class Out = void, std::unsigned_integral T>
  requires((sizeof(T) <= 4) and ((std::integral<rescale_t<Out, T>> and
                                  (sizeof(rescale_t<Out, T>) <= 4)) or
                                 std::floating_point<rescale_t<Out, T>>))
[[nodiscard]] constexpr rescale_t<Out, T> rescale(hal::upercent<T> p_percent,
                                                  range<rescale_t<Out, T>> p_to)
{
  return hal::rescale<Out>(
    hal::scale<T>{ p_percent.value(), hal::upercent<T>::full }, p_to);
}
}  // namespace hal::inline v6
