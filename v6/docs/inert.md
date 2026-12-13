# inert drivers

Implementations of libhal interfaces that do nothing and return fixed values.
They stand in for hardware an application doesn't have, such as a board without
a sensor, and make placeholders in demos and resource lists.

```{doxygenclass} hal::inert_adc16
```

```{doxygenclass} hal::inert_adc24
```
