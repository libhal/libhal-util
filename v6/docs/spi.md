# spi

```{doxygenclass} hal::bit_bang_spi
```

```{doxygenfunction} hal::write(spi_channel &p_spi, mem::scatter_span< hal::byte const > p_data_out)
```

```{doxygenfunction} hal::read(spi_channel &p_spi, mem::scatter_span< hal::byte > p_data_in, hal::byte p_filler=spi_channel::default_filler)
```

```{doxygenfunction} hal::read(spi_channel &p_spi, hal::byte p_filler=spi_channel::default_filler)
```

```{doxygenfunction} hal::write_then_read(spi_channel &p_spi, mem::scatter_span< hal::byte const > p_data_out, mem::scatter_span< hal::byte > p_data_in, hal::byte p_filler=spi_channel::default_filler)
```

```{doxygenfunction} hal::write_then_read(spi_channel &p_spi, mem::scatter_span< hal::byte const > p_data_out, hal::byte p_filler=spi_channel::default_filler)
```
