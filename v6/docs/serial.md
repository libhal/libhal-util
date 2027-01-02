# serial

```{doxygenfunction} hal::write(hal::serial &p_serial, mem::scatter_span< hal::byte const > p_data_out)
```

```{doxygenfunction} hal::write(hal::serial &p_serial, std::string_view p_data_out)
```

```{doxygenclass} hal::serial_range
```

## Example: a message with JSON

An ESP8266 passes on a network message as `+IPD,`, the message's length, a `:`
and the message. This reads one with JSON in it, such as
`+IPD,23:{"speed":42,"turn":-15}`. `hal::read_integer()` and
`hal::read_until()` are on the [text](text.md) page.

```cpp
struct drive_command
{
  int speed = 0;
  int turn = 0;
};

drive_command read_command(hal::serial_range& p_received)
{
  auto const length = hal::read_integer<int>(p_received).value();
  auto json = p_received | std::views::drop(1)  // the ':'
              | std::views::take(length);

  drive_command command;
  for (auto field : json | std::views::lazy_split(',')) {
    std::array<char, 16> buffer{};
    auto const name = hal::read_until(field, ":", buffer).value_or("");
    if (name.contains(R"("speed")")) {
      command.speed = hal::read_integer<int>(field).value();
    } else if (name.contains(R"("turn")")) {
      command.turn = hal::read_integer<int>(field).value();
    }
  }
  return command;
}
```
