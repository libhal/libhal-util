# bit

Use these helpers for almost all bitwise operations in libhal, especially when
working with register fields. Named masks describe the fields being changed,
and operations such as `set`, `clear`, `insert`, and `bit_extract` express the
intent without making readers decode repeated shifts and numeric masks.

Define each mask from the bit positions in the device's documentation. The
endpoints of `hal::bit_mask::from<first, last>()` are inclusive; a single position
selects one bit. For example, given a control register:

```cpp
constexpr auto enable = hal::bit_mask::from<0>();
constexpr auto mode = hal::bit_mask::from<4, 5>();

hal::bit_modify(control).set<enable>().insert<mode>(0b10U);
```

`hal::bit_modify` reads the register when constructed, applies the requested
changes to that value, and writes it back when destroyed at the end of this
statement. Use `hal::bit_value` to build or modify an ordinary value, and
`hal::bit_extract` or `hal::bit_is_set` to read fields. Keeping field names next
to their use makes the code easier to compare with the register description.

```{doxygenstruct} hal::bit_limits
```

```{doxygenstruct} hal::bit_mask
```

```{doxygenclass} hal::bit_modify
```

```{doxygenclass} hal::bit_value
```

```{doxygenstruct} hal::byte_mask
```

```{doxygenstruct} hal::nibble_mask
```

```{doxygenvariable} hal::byte_m
```

```{doxygenvariable} hal::nibble_m
```

```{doxygenfunction} hal::generate_field_of_ones
```

```{doxygenfunction} hal::bit_extract(std::unsigned_integral auto p_value)
```

```{doxygenfunction} hal::bit_is_set
```

```{doxygenfunction} hal::bit_extract(bit_mask p_field, std::unsigned_integral auto p_value)
```
