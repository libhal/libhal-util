# Copyright 2024 - 2025 Khalil Estell and the libhal contributors
#
# Licensed under the Apache License, Version 2.0 (the "License");
# you may not use this file except in compliance with the License.
# You may obtain a copy of the License at
#
# http://www.apache.org/licenses/LICENSE-2.0
#
# Unless required by applicable law or agreed to in writing, software
# distributed under the License is distributed on an "AS IS" BASIS,
# WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
# See the License for the specific language governing permissions and
# limitations under the License.

cmake_minimum_required(VERSION 4.5)

project(libhal-util LANGUAGES CXX)

# libhal cmake utilities from libhal-cmake-util
# Source: https://github.com/libhal/libhal-cmake-util
find_package(LibhalCMakeUtil REQUIRED)

find_package(libhal REQUIRED)

libhal_project_init()
libhal_add_library(util
    MODULES
        modules/hal.util.cppm
        modules/as_bytes.cppm
        modules/bit.cppm
        modules/bit_bang_i2c.cppm
        modules/bit_bang_spi.cppm
        modules/bit_ranges.cppm
        modules/busy_scope.cppm
        modules/can.cppm
        modules/comparison.cppm
        modules/enum.cppm
        modules/i2c.cppm
        modules/inert.cppm
        modules/interrupts.cppm
        modules/lambda.cppm
        modules/math.cppm
        modules/overflow_counter.cppm
        modules/rescale.cppm
        modules/serial.cppm
        modules/serial_range.cppm
        modules/spi.cppm
        modules/steady_clock.cppm
        modules/text.cppm
        modules/to_array.cppm
        modules/units.cppm
    SOURCES
        src/bit_bang_i2c.cpp
        src/bit_bang_spi.cpp
        src/serial_range.cpp
)

target_link_libraries(util
    PUBLIC
        libhal::libhal
)

libhal_apply_compile_options(util)
libhal_install_library(util NAMESPACE libhal PACKAGE_NAME libhal-util)
libhal_add_tests(util
    TEST_NAMES
        main
        as_bytes
        bit
        bit_bang_i2c
        bit_bang_spi
        bit_functions
        bit_ranges
        busy_scope
        can
        enum
        i2c
        inert
        interrupts
        lambda
        math
        overflow_counter
        rescale
        serial
        serial_range
        spi
        steady_clock
        text
        to_array
        units
    MODULES
        tests/util.cppm
    LINK_LIBRARIES
        libhal::libhal
    PACKAGES
        libhal
)

libhal_add_compile_checks(util
    FILES
        tests/compile_checks/dispatcher_rejects.cpp
        tests/compile_checks/dispatcher_analysis.cpp
        tests/compile_checks/bit_rejects.cpp
        tests/compile_checks/lambda_rejects.cpp
)
