# inert drivers

Implementations of libhal interfaces that control no hardware. Inputs return a
fixed value, and outputs only remember what they were set to. They stand in for
hardware an application doesn't have, such as a board without a sensor, and make
placeholders in demos and resource lists.

```{doxygenclass} hal::inert_adc16
```

```{doxygenclass} hal::inert_output_pin
```
