# i2c

```{doxygenclass} hal::thread_safe_i2c
```

```{doxygenclass} hal::thread_safe_i2c_base
```

```{doxygenclass} hal::retrying_i2c
```

```{doxygenstruct} hal::retrying_i2c_settings
```

```{doxygenclass} hal::bit_bang_i2c
```

```{doxygenconcept} hal::i2c_rated_device
```

```{doxygenconcept} hal::i2c_stretching_device
```

```{doxygenfunction} hal::thread_safe_i2c(hal::i2c &, hal::basic_lock &) -> thread_safe_i2c< hal::i2c >
```

```{doxygenfunction} hal::thread_safe_i2c(Factory, hal::basic_lock &) -> thread_safe_i2c< std::invoke_result_t< Factory & > >
```

```{doxygenenum} hal::i2c_operation
```

```{doxygenfunction} hal::write(hal::i2c &p_i2c, hal::byte p_address, mem::scatter_span< hal::byte const > p_data_out)
```

```{doxygenfunction} hal::read(hal::i2c &p_i2c, hal::byte p_address, mem::scatter_span< hal::byte > p_data_in)
```

```{doxygenfunction} hal::read(hal::i2c &p_i2c, hal::byte p_address)
```

```{doxygenfunction} hal::write_then_read(hal::i2c &p_i2c, hal::byte p_address, mem::scatter_span< hal::byte const > p_data_out, mem::scatter_span< hal::byte > p_data_in)
```

```{doxygenfunction} hal::write_then_read(hal::i2c &p_i2c, hal::byte p_address, mem::scatter_span< hal::byte const > p_data_out)
```

```{doxygenfunction} hal::probe
```

```{doxygenfunction} hal::to_8_bit_address
```

```{doxygenfunction} hal::i2c_bus_rate
```

```{doxygenfunction} hal::i2c_bus_slack
```

```{doxygenfunction} hal::i2c_transaction_clocks
```
