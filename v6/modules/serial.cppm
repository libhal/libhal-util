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

export module hal.util:serial;

import std;

import hal;
import scatter_span;

import :as_bytes;

/**
 * @defgroup Serial Serial
 *
 */

namespace hal::inline v6 {
/**
 * @ingroup Serial
 * @brief Write bytes to a serial port
 *
 * @param p_serial - the serial port that will be written to
 * @param p_data_out - the data to be written out the port
 */
export void write(hal::serial& p_serial,
                  mem::scatter_span<hal::byte const> p_data_out)
{
  p_serial.write(p_data_out);
}

/**
 * @ingroup Serial
 * @brief Write std::string_view of const char to a serial port
 *
 * @param p_serial - the serial port that will be written to
 * @param p_data_out - chars to be written out the port
 */
export void write(hal::serial& p_serial, std::string_view p_data_out)
{
  write(p_serial, mem::scatter_span<hal::byte const>{ as_bytes(p_data_out) });
}
}  // namespace hal::inline v6
