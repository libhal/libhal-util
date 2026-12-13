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

// Bit API misuse that the type system rejects.

import std;
import hal.util;

// "Set" is ambiguous for a field wider than one bit: any bit, or all of them?
bool wide_field_is_set(std::uint32_t p_value)
{
  // expected-error@*:* {{bit_is_set() checks one bit}}
  return hal::bit_is_set<hal::bit_mask::from<4, 5>()>(p_value);
}

// A field has at least one bit.
std::int32_t zero_width(std::uint32_t p_value)
{
  // expected-error@*:* {{sign_extend() needs a field at least 1 bit wide}}
  return hal::sign_extend<0>(p_value);
}

// A field can't be wider than the value that holds it.
std::int8_t too_wide(std::uint8_t p_value)
{
  // expected-error@*:* {{sign_extend()'s field is wider than the value}}
  return hal::sign_extend<9>(p_value);
}

// A signed input already has a sign; extending it again is a mistake.
std::int32_t signed_input(std::int32_t p_value)
{
  // expected-error@+1 {{no matching function for call to 'sign_extend'}}
  return hal::sign_extend<12>(p_value);
}
