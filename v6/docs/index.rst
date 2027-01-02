libhal-util v6 API documentation
================================

This reference covers the v6 module APIs. Import ``hal.util`` to use them.
Inline version namespaces are shown with their public ``hal::`` spelling.

Interface utilities
-------------------

.. list-table::
   :widths: 30 70
   :header-rows: 0
   :stub-columns: 1

   * - Buses
     - :doc:`I2C <i2c>`, :doc:`SPI <spi>`
   * - Messaging
     - :doc:`CAN <can>`, :doc:`Serial <serial>`
   * - Timing and events
     - :doc:`Steady clock <steady_clock>`, :doc:`Interrupts <interrupts>`
   * - Drivers on the fly
     - :doc:`Lambda adapters <lambda>`
   * - Stand-ins
     - :doc:`Inert drivers <inert>`

General utilities
-----------------

.. list-table::
   :widths: 30 70
   :header-rows: 0
   :stub-columns: 1

   * - Bits and fields
     - :doc:`Bit operations <bit>`, :doc:`Bit ranges <bit_ranges>`
   * - Data conversion
     - :doc:`Byte views <as_bytes>`, :doc:`Enums <enum>`, :doc:`Arrays <to_array>`
   * - Text
     - :doc:`Reading text <text>`
   * - Math and quantities
     - :doc:`Math <math>`, :doc:`Comparison <comparison>`, :doc:`Rescale <rescale>`, :doc:`Units <units>`
   * - State and counting
     - :doc:`Busy scope <busy_scope>`, :doc:`Overflow counter <overflow_counter>`

.. toctree::
   :hidden:
   :maxdepth: 1
   :caption: Interface utilities

   can
   i2c
   inert
   interrupts
   lambda
   serial
   spi
   steady_clock

.. toctree::
   :hidden:
   :maxdepth: 1
   :caption: General utilities

   as_bytes
   bit
   bit_ranges
   busy_scope
   comparison
   enum
   math
   overflow_counter
   rescale
   text
   to_array
   units
