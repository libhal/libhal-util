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

// Lambda adapter misuse that the type system rejects.

import hal;
import hal.util;

// A lambda returning int doesn't silently narrow into a u16 sample.
void int_returning_lambda()
{
  // expected-error@+1 {{no viable constructor or deduction guide}}
  hal::lambda_adc16 adc([] { return 5; });
}

// Every field of a multi-function adapter is required.
void missing_field()
{
  // expected-error@+1 {{no viable constructor or deduction guide}}
  hal::lambda_output_pin led(hal::output_pin_lambdas{
    .configure = [](hal::pin_settings const&) {},
    .level = [](bool) {},
  });
}

// A field's callable must match its function's signature.
void wrong_signature()
{
  // expected-error@+1 {{no viable constructor or deduction guide}}
  hal::lambda_input_pin button(hal::input_pin_lambdas{
    .configure = [](hal::pin_settings const&) {},
    .level = [] { return 1; },
  });
}
