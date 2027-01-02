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

module hal.util;

import std;

import hal;

import :serial_range;

namespace hal::inline v6 {
serial_range::serial_range(hal::ref<hal::serial> p_serial,
                           hal::time_duration p_timeout)
  : m_serial(p_serial)
  , m_timeout(p_timeout)
  , m_next(p_serial->receive_count())
  , m_received(m_next)
{
}

serial_range::serial_range(hal::ref<hal::serial> p_serial,
                           hal::ref<hal::serial_interrupt> p_interrupt,
                           hal::time_duration p_timeout)
  : serial_range(p_serial, p_timeout)
{
  m_subscription = p_interrupt->on_receive(
    *this, hal::serial_event::idle | hal::serial_event::high_water);
}

void serial_range::callback(hal::serial_event) noexcept
{
  m_notifier.notify();
}

char serial_range::peek()
{
  wait_for_byte();

  auto const buffer = m_serial->receive_buffer();
  auto const value = static_cast<char>(buffer[m_next]);
  // Check that the byte wasn't overwritten after copying it, so that one that
  // is overwritten during the copy is found too. The fence keeps that order.
  std::atomic_thread_fence(std::memory_order_acquire);
  m_received = m_serial->receive_count();
  if ((m_received - m_next) > buffer.size()) {
    m_next = m_received;
    throw hal::no_buffer_space(this);
  }
  return value;
}

void serial_range::skip()
{
  wait_for_byte();
  m_next++;
}

void serial_range::wait_for_byte()
{
  using namespace std::chrono_literals;

  auto const has_byte = [this]() {
    if (m_received == m_next) {
      m_received = m_serial->receive_count();
    }
    return m_received != m_next;
  };
  if (has_byte()) {
    return;
  }

  if (m_subscription) {
    hal::notifier::scope waiting(m_notifier, hal::notifier::no_disarm{});
    if (not waiting.wait_for(m_timeout, has_byte)) {
      throw hal::timed_out(this);
    }
    return;
  }

  auto const start = hal::current_waiter().now();
  while (not has_byte()) {
    if ((hal::current_waiter().now() - start) >= m_timeout) {
      throw hal::timed_out(this);
    }
    hal::sleep_for(1ms);
  }
}
}  // namespace hal::inline v6
